#include "tasks.h"
#include "process_async.h"
#include "io_owner.h"

#include <stdlib.h>

typedef struct {
    VMTasks *owner;
    VM vm;
    VMExecution *execution;
    VMProcessOwner *process_owner;
    VMIOOwner *io_owner;
    bool unsupported_service;
    size_t slot, parent;
    uint64_t deadline, generation, incarnation;
    VMTaskStatus status, outcome;
    Value *result, *input;
    const char *error;
    size_t exit_status;
    bool pending, queued, async_read;
    VMWorkerOperation worker_operation;
    Value *endpoint;
} Task;

typedef struct {
    VMOperationId operation;
    const char *error;
    Value *result;
} Completion;

struct VMTasks {
    VM template_vm;
    Task *tasks;
    Completion *events;
    size_t count, capacity, event_capacity, event_head, event_count, cursor;
    uint64_t identity, now;
    size_t registered, released, terminal_count, ready_roots;
    bool pumping, pumped, settle_dirty, reusable, process_enabled;
    unsigned io_grants;
    uint64_t worker_owner;
    VMWorkerAdmission worker_admission;
    void *worker_context;
};

/* This experiment, including session creation, belongs to one owning thread.
 * Exhaustion fails closed; addresses are never used as durable identities. */
static uint64_t last_session;
static uint64_t last_worker_owner;

uint64_t vm_worker_owner_identity(void)
{
    return last_worker_owner == UINT64_MAX ? 0 : ++last_worker_owner;
}

static const Task *lookup(const VMTasks *tasks, VMTaskId id)
{
    if (!tasks || id.session != tasks->identity || !id.slot || id.slot > tasks->count) {
        return NULL;
    }
    const Task *task = &tasks->tasks[id.slot - 1];
    return task->status != TASK_INVALID && task->incarnation == id.incarnation ? task : NULL;
}

static Task *mutable_task(VMTasks *tasks, VMTaskId id)
{
    return (Task *)lookup(tasks, id);
}

/* Initial admission is counted only after execution creation succeeds. */
static void set_status(Task *task, VMTaskStatus status)
{
    if (!task->parent && task->status != status) {
        if (task->status == TASK_READY) task->owner->ready_roots--;
        if (status == TASK_READY) task->owner->ready_roots++;
    }
    task->status = status;
}

static bool terminal(const Task *task)
{
    return task->status >= TASK_COMPLETED;
}

static void release_request(Task *task)
{
    if (task->pending) {
        task->pending = false;
        task->queued = false;
        release(task->input);
        task->input = NULL;
        release(task->endpoint);
        task->endpoint = NULL;
        task->worker_operation = VM_WORKER_NONE;
        task->owner->released++;
    }
}

static bool register_request(void *context, Value *value, const char **error)
{
    Task *task = context;
    if (task->pending || task->generation == UINT64_MAX || task->owner->registered == SIZE_MAX) {
        *error = "task pending-operation limit reached";
        return false;
    }
    task->generation++;
    task->input = retain(value);
    task->pending = true;
    task->owner->registered++;
    return true;
}

static bool register_worker(void *context, VMWorkerOperation operation, Value *endpoint,
                            Value *input, const char **error)
{
    Task *task = context;
    if (!task->owner->worker_owner) {
        *error = "VM trap: worker service is unavailable";
        return false;
    }
    bool typed = value_schema(endpoint) != NULL;
    if (typed && !task->owner->worker_admission) {
        *error = "VM trap: typed worker admission unavailable";
        return false;
    }
    if (!register_request(context, typed ? NULL : input, error)) {
        return false;
    }
    task->endpoint = retain(endpoint);
    task->worker_operation = operation;
    if (typed && !task->owner->worker_admission(task->owner->worker_context,
        (VMOperationId){{task->owner->identity, task->slot, task->incarnation}, task->generation},
        operation, endpoint, input)) {
        release_request(task);
        *error = "VM trap: typed worker admission failed";
        return false;
    }
    return true;
}

VMTasks *vm_tasks_create(const VM *template_vm, size_t task_limit, size_t event_limit,
                         const char **error)
{
    *error = NULL;
    if (!template_vm || !template_vm->program || template_vm->execution || !task_limit ||
        !event_limit || task_limit > SIZE_MAX / sizeof(Task) ||
        event_limit > SIZE_MAX / sizeof(Completion) || last_session == UINT64_MAX) {
        *error = "invalid task session configuration";
        return NULL;
    }
    VMTasks *tasks = calloc(1, sizeof(VMTasks));
    if (tasks) {
        tasks->tasks = calloc(task_limit, sizeof(Task));
        tasks->events = calloc(event_limit, sizeof(Completion));
        if (!tasks->tasks || !tasks->events) {
            free(tasks->tasks);
            free(tasks->events);
            free(tasks);
            tasks = NULL;
        }
    }
    if (!tasks) {
        *error = "native VM out of memory";
        return NULL;
    }
    tasks->template_vm = *template_vm;
    tasks->template_vm.failure = NULL; /* Each task requires its own diagnostic owner. */
    tasks->template_vm.filesystem_stages = NULL;
    tasks->template_vm.gzip_streams = NULL;
    tasks->template_vm.http_streams = NULL;
    tasks->template_vm.digests = NULL;
    tasks->template_vm.resource_parent = NULL;
    tasks->template_vm.crawl_registries = NULL; tasks->template_vm.crawl_active_registry = NULL;
    tasks->template_vm.crawl_registries_borrowed = false;
    if (!template_vm->coverage_run) vm_coverage_gap(template_vm->coverage);
    tasks->template_vm.coverage = NULL;
    tasks->template_vm.error = NULL;
    tasks->capacity = task_limit;
    tasks->event_capacity = event_limit;
    tasks->identity = ++last_session;
    return tasks;
}

VMTasks *vm_tasks_create_reusable(const VM *vm, size_t tasks, size_t events, const char **error)
{
    VMTasks *result = vm_tasks_create(vm, tasks, events, error);
    if (result) result->reusable = true;
    return result;
}

static VMTaskId spawn(VMTasks *tasks, VMTaskId parent, VMCallable callable, Value **arguments,
                      size_t arity, bool captured, uint64_t deadline, const char **error,
                      bool typed, VMSchemaHandle *const *types, size_t type_count)
{
    *error = NULL;
    Function *function = callable.function;
    const Task *ancestor = lookup(tasks, parent);
    bool root = !parent.session && !parent.slot && !parent.incarnation;
    if (!tasks || !function || (arity && !arguments) || tasks->pumping ||
        (!tasks->reusable && tasks->count == tasks->capacity) || (tasks->reusable && !root) ||
        (!root &&
         (!ancestor || (ancestor->status != TASK_READY && ancestor->status != TASK_WAITING)))) {
        *error = "task admission rejected";
        return (VMTaskId){0};
    }
    if (ancestor && ancestor->deadline < deadline) {
        deadline = ancestor->deadline;
    }
    size_t index = tasks->count;
    if (tasks->reusable) {
        for (size_t i = 0; i < tasks->count; i++) {
            if (tasks->tasks[i].status == TASK_INVALID && tasks->tasks[i].incarnation < UINT64_MAX) {
                index = i;
                break;
            }
        }
    }
    if (index == tasks->capacity) {
        *error = "task admission rejected";
        return (VMTaskId){0};
    }
    Task *task = &tasks->tasks[index];
    uint64_t previous_incarnation = task->incarnation;

    *task = (Task){.owner = tasks,
                   .vm = tasks->template_vm,
                   .slot = index + 1, .incarnation = previous_incarnation + 1,
                   .parent = parent.slot,
                   .deadline = deadline,
                   .status = TASK_READY};
    task->vm.coverage_run =
        vm_coverage_child(ancestor ? ancestor->vm.coverage_run : tasks->template_vm.coverage_run,
                          task->vm.program, NULL, 0, "task\n");
    task->vm.coverage = vm_coverage_run_collector(task->vm.coverage_run);
    task->async_read = function->is_async;
    task->execution =
        typed && function->is_async ? vm_execution_create_typed_async(&task->vm, function, arguments,
            types, type_count, register_request, task, error)
        : typed ? vm_execution_create_typed_pending(&task->vm, function, arguments, types, type_count,
                                                   register_request, task, error)
        : captured ? vm_execution_create_callable_async(&task->vm, callable, arguments, arity,
                                                      register_request, task, error)
        : function->is_async ? vm_execution_create_async(&task->vm, function, arguments,
                                                         register_request, task, error)
                             : vm_execution_create_pending(&task->vm, function, arguments,
                                                           register_request, task, error);
    if (!task->execution) {
        if (!vm_coverage_run_close(task->vm.coverage_run)) {
            vm_coverage_gap(tasks->template_vm.coverage);
        }
        *task = (Task){.incarnation = previous_incarnation};
        return (VMTaskId){0};
    }
    if(tasks->process_enabled) {
        if(!vm_execution_enable_owned_process(task->execution,&task->process_owner)) {
            vm_execution_destroy(task->execution);
            process_owner_release(task->process_owner);
            io_owner_release(task->io_owner);
            if(!vm_coverage_run_close(task->vm.coverage_run)) vm_coverage_gap(tasks->template_vm.coverage);
            *task=(Task){.incarnation=previous_incarnation};
            *error="native VM out of memory"; return (VMTaskId){0};
        }
    }
    if(tasks->io_grants) vm_execution_enable_owned_io(task->execution,&task->io_owner,tasks->io_grants);
    vm_execution_enable_worker(task->execution, register_worker, task);
    if (index == tasks->count) tasks->count++;
    if (!task->parent) tasks->ready_roots++;
    return (VMTaskId){tasks->identity, task->slot, task->incarnation};
}

VMTaskId vm_tasks_spawn(VMTasks *tasks, VMTaskId parent, Function *function, Value **arguments,
                        uint64_t deadline, const char **error)
{
    return spawn(tasks, parent, (VMCallable){function, NULL}, arguments,
                 function ? function->param_count : 0, false, deadline, error, false, NULL, 0);
}

bool vm_tasks_enable_network(VMTasks *tasks, VMTaskId id)
{
    Task *task = mutable_task(tasks, id);
    return task && !tasks->pumped && !tasks->pumping && task->status == TASK_READY &&
           vm_execution_enable_tcp(task->execution);
}

bool vm_tasks_enable_process(VMTasks *tasks)
{
    if(!tasks || tasks->count || tasks->pumping || tasks->pumped) return false;
    tasks->process_enabled=true; return true;
}
bool vm_tasks_enable_io(VMTasks *tasks,unsigned grants)
{
    if(!tasks || tasks->count || tasks->pumping || tasks->pumped || grants&~7u) return false;
    tasks->io_grants=grants; return true;
}
bool vm_tasks_host_wait(const VMTasks *tasks,VMTaskId id)
{ const Task *t=lookup(tasks,id); return t && vm_execution_host_wait(t->execution); }

VMTaskId vm_tasks_spawn_typed(VMTasks *tasks, VMTaskId parent, Function *function, Value **arguments,
    VMSchemaHandle *const *types, size_t type_count, uint64_t deadline, const char **error)
{
    if (function && function->is_async) {
        *error = "invalid synchronous typed worker entry";
        return (VMTaskId){0};
    }
    return spawn(tasks, parent, (VMCallable){function, NULL}, arguments,
                 function ? function->param_count : 0, false, deadline, error, true, types, type_count);
}

VMTaskId vm_tasks_spawn_typed_async(VMTasks *tasks, Function *function, Value **arguments,
    VMSchemaHandle *const *types, size_t type_count, uint64_t deadline, const char **error)
{
    if (!function || !function->is_async || function->pure) {
        *error = "invalid typed async worker entry";
        return (VMTaskId){0};
    }
    return spawn(tasks, (VMTaskId){0}, (VMCallable){function, NULL}, arguments,
                 function->param_count, false, deadline, error, true, types, type_count);
}

VMTaskId vm_tasks_spawn_callable(VMTasks *tasks, VMTaskId parent, Value *value, Value **arguments,
                                 size_t arity, uint64_t deadline, const char **error)
{
    *error = NULL;
    VMCallable callable =
        tasks ? vm_resolve_callable(&tasks->template_vm, value, arity) : (VMCallable){0};
    if (!callable.function || !callable.function->is_async || callable.function->pure) {
        *error = "invalid async worker callable";
        return (VMTaskId){0};
    }
    return spawn(tasks, parent, callable, arguments, arity, true, deadline, error, false, NULL, 0);
}

static bool descendant(const VMTasks *tasks, const Task *task, size_t parent)
{
    size_t slot = task->slot;
    while (slot && slot != parent) {
        slot = tasks->tasks[slot - 1].parent;
    }
    return slot == parent;
}

/* Retain results before destroying frames; only completed scopes expose them. */
static void finish_body(Task *task, VMTaskStatus outcome)
{
    if (task->execution) {
        if (outcome == TASK_COMPLETED) {
            task->result = retain(vm_execution_result(task->execution));
        } else if (outcome == TASK_EXITED) {
            task->exit_status = vm_execution_exit_status(task->execution);
        } else if (outcome == TASK_TRAPPED) {
            task->error = task->vm.error;
        }
        task->unsupported_service=vm_execution_unsupported_service(task->execution);
        vm_execution_destroy(task->execution);
        task->execution = NULL;
    }
    if (outcome != TASK_COMPLETED) {
        release(task->result);
        task->result = NULL;
    }
    if (!vm_coverage_run_close(task->vm.coverage_run)) vm_coverage_gap(task->owner->template_vm.coverage);
    task->vm.coverage_run = NULL;
    task->vm.coverage = NULL;
    release_request(task);
    task->outcome = outcome;
    set_status(task, TASK_JOINING);
    task->owner->settle_dirty = true;
}

static bool quiescent(const Task *task)
{
    if(process_owner_active(task->process_owner) || io_owner_active(task->io_owner)) return false;
    for(size_t i=task->slot;i<task->owner->count;i++)
        if(task->owner->tasks[i].parent==task->slot && !terminal(&task->owner->tasks[i])) return false;
    return true;
}
static void finish_status(Task *task,VMTaskStatus status)
{
    if(io_owner_failed(task->io_owner)) {
        status=TASK_TRAPPED; task->error="VM trap: worker I/O cleanup failed";
        release(task->result); task->result=NULL;
    }
    set_status(task,status); task->owner->terminal_count++;
}
static void cancel_tree(VMTasks *tasks, size_t root)
{
    /* Reverse creation order is a non-recursive child-before-parent teardown. */
    for (size_t i = tasks->count; i-- > 0;) {
        Task *task = &tasks->tasks[i];
        if (task->status != TASK_INVALID && !terminal(task) && descendant(tasks, task, root)) {
            finish_body(task, TASK_CANCELLED);
            if(quiescent(task)) { finish_status(task,TASK_CANCELLED); }
        }
    }
}

static void cancel_children(VMTasks *tasks, size_t parent)
{
    for (size_t i = tasks->count; i-- > 0;) {
        Task *task = &tasks->tasks[i];
        if (task->status != TASK_INVALID && task->slot != parent && !terminal(task) && descendant(tasks, task, parent)) {
            finish_body(task, TASK_CANCELLED);
            if(quiescent(task)) { finish_status(task,TASK_CANCELLED); }
        }
    }
}

static void settle(VMTasks *tasks)
{
    if (!tasks->settle_dirty) {
        return;
    }
    tasks->settle_dirty = false;
    /* Parent ids precede children, so one reverse traversal propagates failure
     * and joins all ancestors without recursive native calls. */
    for (size_t i = tasks->count; i-- > 0;) {
        Task *task = &tasks->tasks[i];
        if (task->status == TASK_JOINING) {
            if (quiescent(task)) {
                finish_status(task,task->outcome);
            } else if(process_owner_active(task->process_owner) || io_owner_active(task->io_owner)) {
                /* Producer acknowledgement is external to the VM event queue.
                 * Pure task trees retain event-driven settlement. */
                tasks->settle_dirty = true;
            }
        }
        if (terminal(task) && task->status != TASK_COMPLETED && task->parent) {
            Task *parent = &tasks->tasks[task->parent - 1];
            if (!terminal(parent) && parent->outcome != TASK_TRAPPED &&
                parent->outcome != TASK_EXITED && parent->outcome != TASK_CANCELLED) {
                finish_body(parent, TASK_TRAPPED);
                parent->error = "child task did not complete successfully";
                cancel_children(tasks, parent->slot);
            }
        }
    }
}

bool vm_tasks_cancel(VMTasks *tasks, VMTaskId id)
{
    Task *task = mutable_task(tasks, id);
    if (!task || tasks->pumping) {
        return false;
    }
    cancel_tree(tasks, task->slot);
    settle(tasks);
    return true;
}

bool vm_tasks_retire(VMTasks *tasks, VMTaskId id)
{
    Task *task = mutable_task(tasks, id);
    if (!task || !tasks->reusable || tasks->pumping || !terminal(task) ||
        task->execution || task->pending || task->parent) return false;
    release(task->result);
    process_owner_release(task->process_owner);
    io_owner_release(task->io_owner);
    uint64_t incarnation = task->incarnation;
    *task = (Task){.incarnation = incarnation};
    tasks->terminal_count--;
    return true;
}

bool vm_tasks_pending(const VMTasks *tasks, VMTaskId id, VMOperationId *operation, Value **input)
{
    const Task *task = lookup(tasks, id);
    if (!task || !task->pending) {
        return false;
    }
    *operation = (VMOperationId){id, task->generation};
    *input = task->input;
    return true;
}

VMTaskWait vm_tasks_wait(const VMTasks *tasks, VMOperationId operation)
{
    const Task *task = lookup(tasks, operation.task);
    if (!task || !task->pending || task->generation != operation.generation) {
        return TASK_WAIT_NONE;
    }
    if (task->queued) {
        return TASK_WAIT_QUEUED;
    }
    if (task->worker_operation == VM_WORKER_SEND) {
        return TASK_WAIT_WORKER_SEND;
    }
    if (task->worker_operation == VM_WORKER_RECEIVE) {
        return TASK_WAIT_WORKER_RECEIVE;
    }
    return task->async_read ? TASK_WAIT_READ : TASK_WAIT_VOID;
}

static bool complete(VMTasks *tasks, VMOperationId operation, const char *error, Value *result,
                     VMTaskWait kind)
{
    Task *task = mutable_task(tasks, operation.task);
    if (!task || tasks->pumping || vm_tasks_wait(tasks, operation) != kind || !task->pending ||
        task->queued || task->generation != operation.generation ||
        tasks->event_count == tasks->event_capacity) {
        return false;
    }
    size_t tail = (tasks->event_head + tasks->event_count) % tasks->event_capacity;
    tasks->events[tail] = (Completion){operation, error, retain(result)};
    tasks->event_count++;
    task->queued = true;
    return true;
}

static void deliver_completions(VMTasks *tasks)
{
    while (tasks->event_count) {
        Completion event = tasks->events[tasks->event_head];
        tasks->event_head = (tasks->event_head + 1) % tasks->event_capacity;
        tasks->event_count--;
        Task *task = mutable_task(tasks, event.operation.task);
        if (!task || !task->pending || task->generation != event.operation.generation) {
            release(event.result);
            continue;
        }
        if (task->worker_operation != VM_WORKER_NONE) {
            vm_execution_complete_worker(task->execution, task->worker_operation, event.result);
        } else if (task->async_read) {
            vm_execution_complete_read(task->execution, event.result);
        } else {
            vm_execution_complete_print(task->execution, event.error);
        }
        release(event.result);
        release_request(task);
        if (task->vm.error) {
            finish_body(task, TASK_TRAPPED);
            cancel_children(tasks, task->slot);
            settle(tasks);
        } else {
            set_status(task, TASK_READY);
        }
    }
}

bool vm_tasks_pump(VMTasks *tasks, uint64_t now, size_t budget)
{
    if (!tasks || tasks->pumping || now < tasks->now) {
        return false;
    }
    tasks->pumping = true;
    tasks->pumped = true;
    tasks->now = now;
    deliver_completions(tasks);
    for (size_t i = 0; i < tasks->count; i++) {
        Task *task = &tasks->tasks[i];
        if (task->status != TASK_INVALID && !terminal(task) && task->deadline != UINT64_MAX && task->deadline <= now) {
            cancel_tree(tasks, task->slot);
        } else if (task->status == TASK_WAITING && !task->pending &&
                   vm_execution_poll_network(task->execution, 0)) {
            /* Poll real services without waiting. An unfinished operation will
             * return to TASK_WAITING on its next budgeted dispatch. */
            set_status(task, TASK_READY);
        }
    }
    settle(tasks);
    while (budget && tasks->count) {
        Task *task = NULL;
        for (size_t scanned = 0; scanned < tasks->count; scanned++) {
            size_t slot = tasks->cursor;
            tasks->cursor = (tasks->cursor + 1) % tasks->count;
            if (tasks->tasks[slot].status == TASK_READY) {
                task = &tasks->tasks[slot];
                break;
            }
        }
        if (!task) {
            break;
        }
        budget--;
        VMExecutionStatus status = vm_execution_advance(task->execution, 1);
        if (status == VM_WAITING) {
            set_status(task, TASK_WAITING);
        } else if (status != VM_YIELDED) {
            VMTaskStatus outcome = status == VM_COMPLETED ? TASK_COMPLETED
                                   : status == VM_EXITED  ? TASK_EXITED
                                                          : TASK_TRAPPED;
            finish_body(task, outcome);
            if (outcome != TASK_COMPLETED) {
                cancel_children(tasks, task->slot);
            }
            settle(tasks);
        }
    }
    tasks->pumping = false;
    return true;
}

size_t vm_tasks_ready_roots(const VMTasks *tasks)
{
    return tasks ? tasks->ready_roots : 0;
}

bool vm_tasks_idle(const VMTasks *tasks)
{ return tasks && tasks->reusable && !tasks->ready_roots && !tasks->event_count; }

size_t vm_tasks_terminal_count(const VMTasks *tasks)
{
    return tasks ? tasks->terminal_count : 0;
}

VMTaskStatus vm_tasks_status(const VMTasks *tasks, VMTaskId id)
{
    const Task *task = lookup(tasks, id);
    return task ? task->status : TASK_INVALID;
}

Value *vm_tasks_result(const VMTasks *tasks, VMTaskId id)
{
    const Task *task = lookup(tasks, id);
    return task && task->status == TASK_COMPLETED ? task->result : NULL;
}

const char *vm_tasks_error(const VMTasks *tasks, VMTaskId id)
{
    const Task *task = lookup(tasks, id);
    return task ? task->error : NULL;
}

size_t vm_tasks_exit_status(const VMTasks *tasks, VMTaskId id)
{
    const Task *task = lookup(tasks, id);
    return task ? task->exit_status : 0;
}

uint64_t vm_tasks_next_deadline(const VMTasks *tasks)
{
    uint64_t deadline = UINT64_MAX;
    for (size_t i = 0; i < tasks->count; i++) {
        const Task *task = &tasks->tasks[i];
        if (task->status != TASK_INVALID && !terminal(task) && task->deadline < deadline) {
            deadline = task->deadline;
        }
    }
    return deadline;
}

VMTaskStats vm_tasks_stats(const VMTasks *tasks)
{
    return (VMTaskStats){tasks->registered, tasks->released, tasks->event_count};
}

bool vm_tasks_destroy(VMTasks *tasks)
{
    if (!tasks) {
        return true;
    }
    if (tasks->pumping) {
        return false;
    }
    for (size_t i = tasks->count; i-- > 0;) {
        Task *task = &tasks->tasks[i];
        vm_execution_destroy(task->execution);
        process_owner_release(task->process_owner);
        io_owner_release(task->io_owner);
        if (!vm_coverage_run_close(task->vm.coverage_run)) vm_coverage_gap(tasks->template_vm.coverage);
        release_request(task);
        release(task->result);
    }
    while (tasks->event_count) {
        release(tasks->events[tasks->event_head].result);
        tasks->event_head = (tasks->event_head + 1) % tasks->event_capacity;
        tasks->event_count--;
    }
    free(tasks->events);
    free(tasks->tasks);
    free(tasks);
    return true;
}

bool vm_tasks_complete(VMTasks *tasks, VMOperationId operation, const char *error)
{
    return complete(tasks, operation, error, NULL, TASK_WAIT_VOID);
}

bool vm_tasks_complete_read(VMTasks *tasks, VMOperationId operation, Value *result)
{
    return complete(tasks, operation, NULL, result, TASK_WAIT_READ);
}

bool vm_tasks_worker_request(const VMTasks *tasks, VMTaskId id, VMOperationId *operation,
                             Value **endpoint, Value **input)
{
    const Task *task = lookup(tasks, id);
    if (!task || task->worker_operation == VM_WORKER_NONE || !task->pending) {
        return false;
    }
    *operation = (VMOperationId){id, task->generation};
    *endpoint = task->endpoint;
    *input = task->input;
    return true;
}

bool vm_tasks_complete_worker(VMTasks *tasks, VMOperationId operation, VMWorkerOperation kind,
                              Value *result)
{
    if (kind != VM_WORKER_SEND && kind != VM_WORKER_RECEIVE) {
        return false;
    }
    return complete(tasks, operation, NULL, result,
                    kind == VM_WORKER_SEND ? TASK_WAIT_WORKER_SEND : TASK_WAIT_WORKER_RECEIVE);
}

bool vm_tasks_worker_owner(VMTasks *tasks, uint64_t owner, bool enable)
{
    if (!tasks || !owner || tasks->pumping ||
        (tasks->worker_owner && tasks->worker_owner != owner)) {
        return false;
    }
    tasks->worker_owner = enable ? owner : 0;
    if (!enable) {
        tasks->worker_admission = NULL;
        tasks->worker_context = NULL;
    }
    return true;
}

bool vm_tasks_worker_admission(VMTasks *tasks, uint64_t owner,
                               VMWorkerAdmission admission, void *context)
{
    if (!tasks || !owner || tasks->pumping || tasks->worker_owner != owner || !admission ||
        (tasks->worker_admission &&
         (tasks->worker_admission != admission || tasks->worker_context != context))) return false;
    tasks->worker_admission = admission;
    tasks->worker_context = context;
    return true;
}

const VMScopedRequest *vm_tasks_scoped_request(const VMTasks *tasks, VMTaskId id)
{
    const Task *task=lookup(tasks,id);
    return task && !tasks->pumping && task->status==TASK_WAITING ? vm_execution_scoped_request(task->execution):NULL;
}
bool vm_tasks_complete_scoped(VMTasks *tasks, VMTaskId id, Value *value, const char *error)
{
    Task *task=(Task *)lookup(tasks,id);
    if(!task || tasks->pumping || task->status!=TASK_WAITING || !vm_execution_complete_scoped(task->execution,value,error)) return false;
    set_status(task,TASK_READY);
    return true;
}

bool vm_tasks_unsupported_service(const VMTasks *tasks,VMTaskId id)
{ const Task *t=lookup(tasks,id); return t && (t->unsupported_service || vm_execution_unsupported_service(t->execution)); }
