#include "worker_group.h"

#include <stdlib.h>

typedef struct {
    VMTaskId task;
    bool expected, recorded, reported;
    VMWorkerOutcome outcome;
} Worker;

struct VMWorkerGroup {
    VMTasks *tasks;
    Program *program;
    Worker *workers;
    size_t count, capacity, collected_terminal_count;
    bool started, stopping, failed;
};

static Worker *find_worker(const VMWorkerGroup *group, VMTaskId task)
{
    if (!group) {
        return NULL;
    }
    for (size_t i = 0; i < group->count; i++) {
        Worker *worker = &group->workers[i];
        if (worker->task.session == task.session && worker->task.slot == task.slot) {
            return worker;
        }
    }
    return NULL;
}

bool vm_worker_group_enable_network(VMWorkerGroup *group, VMTaskId task)
{
    return group && !group->started && !group->stopping && find_worker(group, task) &&
           vm_tasks_enable_network(group->tasks, task);
}

VMWorkerGroup *vm_worker_group_create(const VM *vm, size_t workers, size_t events,
                                      const char **error)
{
    *error = NULL;
    if (!workers || workers > SIZE_MAX / sizeof(Worker)) {
        *error = "invalid worker capacity";
        return NULL;
    }
    VMWorkerGroup *group = calloc(1, sizeof(*group));
    if (group) {
        group->workers = calloc(workers, sizeof(Worker));
    }
    if (!group || !group->workers) {
        vm_worker_group_destroy(group);
        *error = "native VM out of memory";
        return NULL;
    }
    group->capacity = workers;
    group->tasks = vm_tasks_create(vm, workers, events, error);
    if (!group->tasks) {
        vm_worker_group_destroy(group);
        return NULL;
    }
    group->program = vm->program;
    return group;
}

VMTaskId vm_worker_group_add(VMWorkerGroup *group, Function *function, Value **arguments,
                             uint64_t deadline, const char **error)
{
    *error = NULL;
    if (!group || group->started || group->stopping || group->count == group->capacity ||
        !function) {
        *error = "worker registration closed";
        return (VMTaskId){0};
    }
    VMTaskId task =
        vm_tasks_spawn(group->tasks, (VMTaskId){0}, function, arguments, deadline, error);
    if (task.slot) {
        group->workers[group->count++].task = task;
    }
    return task;
}

VMTaskId vm_worker_group_add_callable(VMWorkerGroup *group, Value *callable, Value **arguments,
                                      size_t arity, uint64_t deadline, const char **error)
{
    *error = NULL;
    if (!group || group->started || group->stopping || group->count == group->capacity) {
        *error = "worker registration closed";
        return (VMTaskId){0};
    }
    VMTaskId task = vm_tasks_spawn_callable(group->tasks, (VMTaskId){0}, callable, arguments, arity,
                                            deadline, error);
    if (task.slot) {
        group->workers[group->count++].task = task;
    }
    return task;
}

VMTaskId vm_worker_group_add_received(VMWorkerGroup *group, VMWorkerQueue *queue,
                                     VMQueueTicket message, Function *function,
                                     uint64_t deadline, const char **error)
{
    return vm_worker_group_add_received_typed(group, queue, message, function, NULL, 0, deadline, error);
}

VMTaskId vm_worker_group_add_received_typed(VMWorkerGroup *group, VMWorkerQueue *queue,
    VMQueueTicket message, Function *function, VMSchemaHandle *const *types, size_t type_count,
    uint64_t deadline, const char **error)
{
    *error = "typed worker admission rejected";
    if (!group || group->started || group->stopping || group->count == group->capacity ||
        !function || function->param_count != 1 || function->is_async || (type_count && !types)) return (VMTaskId){0};
    Program *program = group->program;
    if (!program || !program->verified_typed || program->typed_version != 10 || !program->schema_owner)
        return (VMTaskId){0};
    size_t index = 0;
    while (index < program->count && &program->functions[index] != function) index++;
    if (index == program->count || index > UINT32_MAX) return (VMTaskId){0};
    Value *value = NULL;
    VMSchemaHandle *type = NULL;
    if (!vm_worker_queue_received_value(queue, message, &value, &type)) return (VMTaskId){0};
    VMSchemaCall *call = NULL;
    VMSchemaStatus status = vm_schema_call_create(program->schema_owner, (uint32_t)index, types, type_count, &call);
    bool equal = false;
    if (status == SCHEMA_OK) status = vm_schema_handle_equal(type, vm_schema_call_parameter(call, 0), &equal);
    vm_schema_call_release(call);
    if (status != SCHEMA_OK || !equal) {
        if (status == SCHEMA_NO_MEMORY) *error = "native VM out of memory";
        return (VMTaskId){0};
    }
    VMTaskId task = vm_tasks_spawn_typed(group->tasks, (VMTaskId){0}, function, &value,
                                         types, type_count, deadline, error);
    if (task.slot) group->workers[group->count++].task = task;
    return task;
}

bool vm_worker_group_start(VMWorkerGroup *group)
{
    if (!group || !group->count || group->started || group->stopping) {
        return false;
    }
    group->started = true;
    return true;
}

bool vm_worker_group_expect_completion(VMWorkerGroup *group, VMTaskId task)
{
    Worker *worker = find_worker(group, task);
    if (!worker || group->stopping || worker->recorded) {
        return false;
    }
    worker->expected = true;
    return true;
}

/* Snapshot every already-terminal worker before cancelling siblings, preserving
 * simultaneous failures and successful completions rather than relabelling them. */
static void collect(VMWorkerGroup *group)
{
    size_t terminal_count = vm_tasks_terminal_count(group->tasks);
    if (terminal_count == group->collected_terminal_count) {
        return;
    }
    for (size_t i = 0; i < group->count; i++) {
        Worker *worker = &group->workers[i];
        VMTaskStatus status = vm_tasks_status(group->tasks, worker->task);
        if (worker->recorded || status < TASK_COMPLETED) {
            continue;
        }
        VMWorkerReason reason = WORKER_FAILED;
        if (status == TASK_COMPLETED) {
            reason = worker->expected ? WORKER_EXPECTED : WORKER_PREMATURE_RETURN;
        } else if (status == TASK_CANCELLED && group->stopping) {
            reason = WORKER_STOPPED;
        }
        worker->outcome = (VMWorkerOutcome){worker->task, status, reason,
                                            vm_tasks_exit_status(group->tasks, worker->task)};
        worker->recorded = true;
        if (reason == WORKER_FAILED || reason == WORKER_PREMATURE_RETURN) {
            group->failed = true;
        }
    }
    group->collected_terminal_count = terminal_count;
}

void vm_worker_group_stop(VMWorkerGroup *group)
{
    if (!group || group->stopping) {
        return;
    }
    collect(group);
    group->stopping = true;
    for (size_t i = 0; i < group->count; i++) {
        if (!group->workers[i].recorded) {
            vm_tasks_cancel(group->tasks, group->workers[i].task);
        }
    }
    collect(group);
}

bool vm_worker_group_pump(VMWorkerGroup *group, uint64_t now, size_t budget)
{
    if (!group || !group->started) {
        return false;
    }
    /* Deliver completions and deadlines before dispatching any worker. An error
     * completion may already have made a root terminal. */
    if (!vm_tasks_pump(group->tasks, now, 0)) {
        return false;
    }
    collect(group);
    if (group->failed) {
        vm_worker_group_stop(group);
    }
    while (budget && !group->stopping) {
        /* This private session contains exactly the registered worker roots. */
        if (!vm_tasks_ready_roots(group->tasks)) {
            break;
        }
        /* Observe each instruction boundary so an independent root cannot run
         * another instruction after a sibling's unexpected terminal outcome. */
        if (!vm_tasks_pump(group->tasks, now, 1)) {
            return false;
        }
        budget--;
        collect(group);
        if (group->failed) {
            vm_worker_group_stop(group);
        }
    }
    return true;
}

bool vm_worker_group_failed(const VMWorkerGroup *group)
{
    return group && group->failed;
}

bool vm_worker_group_done(const VMWorkerGroup *group)
{
    if (!group || (!group->started && !group->stopping)) {
        return false;
    }
    for (size_t i = 0; i < group->count; i++) {
        if (!group->workers[i].recorded) {
            return false;
        }
    }
    return true;
}

bool vm_worker_group_next(VMWorkerGroup *group, VMWorkerOutcome *outcome)
{
    if (!group || !outcome) {
        return false;
    }
    for (size_t i = 0; i < group->count; i++) {
        Worker *worker = &group->workers[i];
        if (worker->recorded && !worker->reported) {
            *outcome = worker->outcome;
            worker->reported = true;
            return true;
        }
    }
    return false;
}

Value *vm_worker_group_result(const VMWorkerGroup *group, VMTaskId task)
{
    return find_worker(group, task) ? vm_tasks_result(group->tasks, task) : NULL;
}

VMTaskStatus vm_worker_group_status(const VMWorkerGroup *group, VMTaskId task)
{
    return find_worker(group, task) ? vm_tasks_status(group->tasks, task) : TASK_INVALID;
}

const char *vm_worker_group_error(const VMWorkerGroup *group, VMTaskId task)
{
    return find_worker(group, task) ? vm_tasks_error(group->tasks, task) : NULL;
}

bool vm_worker_group_pending(const VMWorkerGroup *group, VMTaskId task, VMOperationId *operation,
                             Value **input)
{
    return group && group->started && find_worker(group, task) && operation && input &&
           vm_tasks_pending(group->tasks, task, operation, input);
}

VMTaskWait vm_worker_group_wait(const VMWorkerGroup *group, VMOperationId operation)
{
    return group && group->started && find_worker(group, operation.task)
               ? vm_tasks_wait(group->tasks, operation)
               : TASK_WAIT_NONE;
}

bool vm_worker_group_complete(VMWorkerGroup *group, VMOperationId operation, const char *error)
{
    return group && group->started && !group->stopping && find_worker(group, operation.task) &&
           vm_tasks_complete(group->tasks, operation, error);
}

bool vm_worker_group_complete_read(VMWorkerGroup *group, VMOperationId operation, Value *result)
{
    return group && group->started && !group->stopping && find_worker(group, operation.task) &&
           vm_tasks_complete_read(group->tasks, operation, result);
}

void vm_worker_group_destroy(VMWorkerGroup *group)
{
    if (!group) {
        return;
    }
    if (group->tasks) {
        vm_tasks_destroy(group->tasks);
    }
    free(group->workers);
    free(group);
}

size_t vm_worker_group_capacity(const VMWorkerGroup *group)
{
    return group ? group->capacity : 0;
}

bool vm_worker_group_source_owner(VMWorkerGroup *group, uint64_t owner, bool enable)
{
    return group && vm_tasks_worker_owner(group->tasks, owner, enable);
}

VMTaskId vm_worker_group_at(const VMWorkerGroup *group, size_t index)
{
    return group && index < group->count ? group->workers[index].task : (VMTaskId){0};
}

bool vm_worker_group_request(const VMWorkerGroup *group, VMTaskId task, VMOperationId *operation,
                             Value **endpoint, Value **input)
{
    return group && vm_tasks_worker_request(group->tasks, task, operation, endpoint, input);
}

bool vm_worker_group_complete_worker(VMWorkerGroup *group, VMOperationId operation,
                                     VMWorkerOperation kind, Value *result)
{
    return group && vm_tasks_complete_worker(group->tasks, operation, kind, result);
}

bool vm_worker_group_source_admission(VMWorkerGroup *group, uint64_t owner,
                                      VMWorkerAdmission admission, void *context)
{
    return group && vm_tasks_worker_admission(group->tasks, owner, admission, context);
}
