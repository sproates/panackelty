/* Async source effects and typed host completions must survive forged bytecode. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "tasks.h"
#include "numeric.h"
#include "host_capabilities.h"
#include "verify.h"

#include <assert.h>
#include <string.h>

/* These lifetime assertions deliberately exercise heap-owned inputs. */
static Value *owned_bool(bool flag)
{
    Value *value = value_new(V_BOOL);
    assert(value);
    value->as.boolean = flag;
    return value;
}

static char *parameters[] = {"fail"};
static Instruction read_code[] = {{.op = OP_LOAD, .name = "fail"},
                                  {.op = OP_AWAIT_CALL, .name = "async_fake_read", .arity = 1},
                                  {.op = OP_RETURN}};
static Instruction helper_code[] = {{.op = OP_LOAD, .name = "fail"},
                                    {.op = OP_AWAIT_CALL, .name = "read", .arity = 1},
                                    {.op = OP_RETURN}};
static Function async_functions[] = {
    {.name = "helper", .is_async = true, .param_count = 1, .params = parameters,
     .ins = helper_code, .ins_count = 3},
    {.name = "read", .is_async = true, .param_count = 1, .params = parameters,
     .ins = read_code, .ins_count = 3}};
static Program async_program = {.count = 2, .functions = async_functions};

static void completion_lifetimes(void)
{
    /* Success, typed error, malformed result, and cancellation at every boundary. */
    for (size_t mode = 0; mode < 8; mode++) {
        const char *error;
        VM vm = {.program = &async_program};
        VMTasks *tasks = vm_tasks_create(&vm, 2, 1, &error);
        assert(tasks && !error);
        Value *input = owned_bool(mode == 1);
        Value *result = mode == 2 ? value_size(42) : vm_fake_read_result(mode == 1);
        assert(input && result);
        VMTaskId first = vm_tasks_spawn(tasks, (VMTaskId){0}, &async_functions[0], &input,
                                       UINT64_MAX, &error);
        VMTaskId second = vm_tasks_spawn(tasks, (VMTaskId){0}, &async_functions[1], &input,
                                        UINT64_MAX, &error);
        assert(first.slot && second.slot && !error);
        if (mode == 3) {
            assert(vm_tasks_cancel(tasks, first));
        }
        for (size_t step = 0; step < 8; step++) {
            assert(vm_tasks_pump(tasks, 0, 1));
        }
        VMOperationId operation, other;
        Value *borrowed;
        assert(vm_tasks_pending(tasks, second, &other, &borrowed) && borrowed == input);
        /* Independent work reaches a wait even while the first task is waiting. */
        assert(vm_tasks_status(tasks, second) == TASK_WAITING);
        if (mode != 3) {
            assert(vm_tasks_pending(tasks, first, &operation, &borrowed));
            assert(!vm_tasks_complete(tasks, operation, NULL));
            VMOperationId wrong = operation;
            wrong.task.session++;
            assert(!vm_tasks_complete_read(tasks, wrong, result));
            wrong = operation;
            wrong.generation++;
            assert(!vm_tasks_complete_read(tasks, wrong, result));
            if (mode == 4) {
                assert(vm_tasks_cancel(tasks, first));
            } else {
                assert(vm_tasks_complete_read(tasks, operation, result));
                assert(result->refs == 2);
                assert(!vm_tasks_complete_read(tasks, operation, result));
                assert(!vm_tasks_complete_read(tasks, other, result)); /* full queue */
                if (mode == 5) {
                    assert(vm_tasks_cancel(tasks, first));
                }
                if (mode == 6) { /* destroy with a typed result queued */
                    assert(vm_tasks_destroy(tasks));
                    assert(result->refs == 1 && input->refs == 1);
                    release(result);
                    release(input);
                    continue;
                }
                assert(vm_tasks_pump(tasks, 0, mode == 7 ? 0 : 100));
                if (mode == 7) {
                    assert(vm_tasks_cancel(tasks, first));
                }
            }
            assert(!vm_tasks_complete_read(tasks, operation, result));
        }
        VMTaskStatus expected = mode >= 3 ? TASK_CANCELLED : mode == 2 ? TASK_TRAPPED : TASK_COMPLETED;
        assert(vm_tasks_status(tasks, first) == expected);
        if (expected == TASK_COMPLETED) {
            assert(vm_tasks_result(tasks, first) == result);
        }
        if (mode == 2) {
            assert(strstr(vm_tasks_error(tasks, first), "completion type"));
        }
        Value *valid = vm_fake_read_result(false);
        assert(valid && vm_tasks_complete_read(tasks, other, valid));
        release(valid);
        assert(vm_tasks_pump(tasks, 0, 100));
        assert(vm_tasks_status(tasks, second) == TASK_COMPLETED);
        VMTaskStats stats = vm_tasks_stats(tasks);
        assert(stats.registered == stats.released && !stats.queued);
        assert(vm_tasks_destroy(tasks));
        assert(input->refs == 1 && result->refs == 1);
        release(input);
        release(result);
    }
}

static void completion_schemas(void)
{
    Value *bytes = vm_fake_read_result(false);
    Value *error = vm_fake_read_result(true);
    assert(bytes && error && vm_fake_read_result_valid(bytes) && vm_fake_read_result_valid(error));
    Value *wrong = named_value(V_VARIANT, "Ok", NULL, error->as.named.values, 1);
    assert(wrong && !vm_fake_read_result_valid(wrong));
    release(wrong);
    wrong = named_value(V_VARIANT, "Error", NULL, bytes->as.named.values, 1);
    assert(wrong && !vm_fake_read_result_valid(wrong));
    release(wrong);
    wrong = named_value(V_VARIANT, "Other", NULL, bytes->as.named.values, 1);
    assert(wrong && !vm_fake_read_result_valid(wrong));
    release(wrong);
    wrong = named_value(V_VARIANT, "Ok", NULL, NULL, 0);
    assert(wrong && !vm_fake_read_result_valid(wrong));
    release(wrong);
    release(bytes);
    release(error);
}

static void call_effect_matrix(void)
{
    /* Independently enumerate all 18 caller/callee/activation combinations. */
    for (size_t caller = 0; caller < 3; caller++) {
        for (size_t callee = 0; callee < 3; callee++) {
            for (size_t await = 0; await < 2; await++) {
                bool allowed = await ? caller == 2 && callee == 2
                                     : callee != 2 && (caller == 0 || callee == 1);
                for (size_t indirect = 0; indirect < 2; indirect++) {
                    Instruction target_code[] = {{.op = OP_CALL, .name = "$unit"}, {.op = OP_RETURN}};
                    Instruction code[3] = {0};
                    size_t index = 0;
                    if (indirect) {
                        code[index++] = (Instruction){.op = OP_CONST,
                            .constant = {.tag = 3, .text = "target", .text_length = 6}};
                    }
                    code[index++] = (Instruction){.op = indirect ? (await ? OP_AWAIT_VALUE : OP_CALL_VALUE)
                                                                : (await ? OP_AWAIT_CALL : OP_CALL),
                                                  .name = "target"};
                    code[index++] = (Instruction){.op = OP_RETURN};
                    Function functions[] = {
                        {.name = "main", .pure = caller == 1, .is_async = caller == 2,
                         .ins = code, .ins_count = index},
                        {.name = "target", .pure = callee == 1, .is_async = callee == 2,
                         .ins = target_code, .ins_count = 2}};
                    Program program = {.count = 2, .functions = functions};
                    const char *error = NULL;
                    bool verified = verify(&program, &error);
                    if (!indirect) {
                        assert(verified == allowed);
                    }
                    /* Deliberately execute even rejected direct edges: runtime must also fail closed. */
                    VM vm = {.program = &program};
                    Value *result = execute(&vm, &functions[0], NULL);
                    assert((result != NULL) == allowed);
                    assert((vm.error == NULL) == allowed);
                    release(result);
                }
            }
        }
    }
}

typedef struct {
    VMExecution *execution;
    Value *result;
} AsyncHost;

static bool reentrant_read(void *context, Value *input, const char **error)
{
    AsyncHost *host = context;
    (void)error;
    assert(input->kind == V_BOOL);
    assert(vm_execution_advance(host->execution, 1) == VM_BUSY);
    assert(!vm_execution_complete_read(host->execution, host->result));
    assert(!vm_execution_destroy(host->execution));
    return true;
}

static void read_execution_contracts(void)
{
    const char *error;
    VM vm = {.program = &async_program};
    Value *input = owned_bool(false);
    AsyncHost host = {.result = vm_fake_read_result(false)};
    assert(input && host.result);
    host.execution = vm_execution_create_async(&vm, &async_functions[1], &input,
                                               reentrant_read, &host, &error);
    assert(host.execution && !error);
    assert(vm_execution_advance(host.execution, 100) == VM_WAITING);
    assert(vm_execution_advance(host.execution, 0) == VM_WAITING);
    assert(!vm_execution_complete_print(host.execution, NULL));
    assert(vm_execution_complete_read(host.execution, host.result));
    assert(!vm_execution_complete_read(host.execution, host.result));
    assert(vm_execution_advance(host.execution, 100) == VM_COMPLETED);
    assert(vm_execution_result(host.execution) == host.result);
    assert(vm_execution_destroy(host.execution));
    assert(host.result->refs == 1 && input->refs == 1);
    release(host.result);
    release(input);

    input = value_size(1); /* forged Bool argument */
    host.execution = vm_execution_create_async(&vm, &async_functions[1], &input,
                                               NULL, NULL, &error);
    assert(host.execution && vm_execution_advance(host.execution, 100) == VM_TRAPPED);
    assert(strstr(vm.error, "requires Bool"));
    assert(vm_execution_destroy(host.execution));
    release(input);

    Instruction wrong_main[] = {{.op = OP_CONST, .constant = {.tag = 4}}, {.op = OP_RETURN}};
    Function function = {.name = "main", .is_async = true, .ins = wrong_main, .ins_count = 2};
    vm.error = NULL;
    assert(!execute(&vm, &function, NULL) && strstr(vm.error, "return Unit"));
}

static void independent_progress(void)
{
    const char *error;
    VM vm = {.program = &async_program};
    VMTasks *tasks = vm_tasks_create(&vm, 2, 1, &error);
    Value *input = owned_bool(false);
    Value *result = vm_fake_read_result(false);
    assert(tasks && input && result);
    VMTaskId first = vm_tasks_spawn(tasks, (VMTaskId){0}, &async_functions[0], &input,
                                   UINT64_MAX, &error);
    VMTaskId second = vm_tasks_spawn(tasks, (VMTaskId){0}, &async_functions[1], &input,
                                    UINT64_MAX, &error);
    assert(first.slot && second.slot && vm_tasks_pump(tasks, 0, 100));
    VMOperationId operation;
    Value *borrowed;
    assert(vm_tasks_pending(tasks, second, &operation, &borrowed));
    assert(vm_tasks_complete_read(tasks, operation, result));
    assert(vm_tasks_pump(tasks, 0, 100));
    assert(vm_tasks_status(tasks, second) == TASK_COMPLETED);
    assert(vm_tasks_status(tasks, first) == TASK_WAITING);
    assert(vm_tasks_destroy(tasks));
    assert(input->refs == 1 && result->refs == 1);
    release(input);
    release(result);
}

/* Exercise verified direct function and builtin links across a real host wait. */
static void verified_calls_survive_async_wait(void)
{
    Instruction main_code[] = {{.op = OP_CONST, .constant = {.tag = 4}},
                               {.op = OP_AWAIT_CALL, .name = "read", .arity = 1},
                               {.op = OP_POP},
                               {.op = OP_CALL, .name = "$unit"},
                               {.op = OP_RETURN}};
    Instruction reader[] = {{.op = OP_LOAD, .name = "fail"},
                            {.op = OP_AWAIT_CALL, .name = "async_fake_read", .arity = 1},
                            {.op = OP_STORE, .name = "result"},
                            {.op = OP_LOAD, .name = "fail"},
                            {.op = OP_POP},
                            {.op = OP_LOAD, .name = "result"},
                            {.op = OP_RETURN}};
    Function functions[] = {{.name = "main", .is_async = true, .ins = main_code, .ins_count = 5},
                            {.name = "read", .is_async = true, .params = parameters,
                             .param_count = 1, .ins = reader, .ins_count = 7}};
    Program program = {.count = 2, .functions = functions};
    const char *error = NULL;
    assert(verify(&program, &error) && program.resolved_calls);
    assert(main_code[1].resolved_function == &functions[1]);
    assert(reader[1].resolved_builtin);
    assert(program.resolved_locals && reader[0].local_slot == reader[3].local_slot);
    assert(reader[2].local_slot == reader[5].local_slot);
    VM vm = {.program = &program};
    VMTasks *tasks = vm_tasks_create(&vm, 1, 1, &error);
    assert(tasks && !error);
    VMTaskId task = vm_tasks_spawn(tasks, (VMTaskId){0}, &functions[0], NULL,
                                  UINT64_MAX, &error);
    assert(task.slot && !error);
    for (size_t i = 0; i < 20 && vm_tasks_status(tasks, task) == TASK_READY; i++) {
        assert(vm_tasks_pump(tasks, 0, 1));
    }
    assert(vm_tasks_status(tasks, task) == TASK_WAITING);
    VMOperationId operation;
    Value *input;
    assert(vm_tasks_pending(tasks, task, &operation, &input));
    assert(input->kind == V_BOOL && !input->as.boolean);
    Value *result = vm_fake_read_result(false);
    assert(result && vm_tasks_complete_read(tasks, operation, result));
    for (size_t i = 0; i < 20 && vm_tasks_status(tasks, task) != TASK_COMPLETED; i++) {
        assert(vm_tasks_pump(tasks, 0, 1));
    }
    assert(vm_tasks_status(tasks, task) == TASK_COMPLETED);
    assert(vm_tasks_result(tasks, task)->kind == V_UNIT);
    assert(vm_tasks_destroy(tasks));
    assert(result->refs == 1);
    release(result);
}

static void shared_booleans_survive_wait_and_cancellation(void)
{
    for (size_t cancel = 0; cancel < 2; cancel++) {
        const char *error;
        VM vm = {.program = &async_program};
        Value *input = value_bool(false);
        AsyncHost host = {.result = vm_fake_read_result(false)};
        assert(host.result);
        host.execution = vm_execution_create_async(&vm, &async_functions[1], &input,
                                                    reentrant_read, &host, &error);
        assert(host.execution && !error);
        release(input); /* Drop the caller's ownership before the VM suspends. */
        assert(vm_execution_advance(host.execution, 100) == VM_WAITING);
        assert(input == value_bool(false) && input->refs == SIZE_MAX && !input->as.boolean);
        if (!cancel) {
            assert(vm_execution_complete_read(host.execution, host.result));
            assert(vm_execution_advance(host.execution, 100) == VM_COMPLETED);
            assert(vm_execution_result(host.execution) == host.result);
        }
        assert(vm_execution_destroy(host.execution));
        assert(host.result->refs == 1 && input->refs == SIZE_MAX);
        release(host.result);
        assert(!value_bool(false)->as.boolean && value_bool(true)->as.boolean);
    }
}

static void immediate_host_reads(void)
{
    const char *names[] = {"instant_now_async", "environment_lookup_async"};
    char *environment[] = {"PRESENT=ready", "EMPTY="};
    for (size_t operation = 0; operation < 2; operation++) {
        for (size_t caller = 0; caller < 3; caller++) {
            for (size_t awaited = 0; awaited < 2; awaited++) {
                bool allowed = caller == 2 && awaited;
                Instruction code[] = {{.op = OP_CONST,
                    .constant = {.tag = 3, .text = "PRESENT", .text_length = 7}},
                    {.op = awaited ? OP_AWAIT_CALL : OP_CALL,
                     .name = (char *)names[operation], .arity = operation ? 1 : 0},
                    {.op = OP_RETURN}};
                Function fn = {.name = "read_host", .pure = caller == 1, .is_async = caller == 2,
                    .ins = code + (operation ? 0 : 1), .ins_count = operation ? 3 : 2};
                Instruction main_code[] = {{.op = OP_RETURN}};
                Function functions[] = {{.name = "main", .ins = main_code, .ins_count = 1}, fn};
                Program program = {.functions = functions, .count = 2};
                const char *error = NULL;
                assert(verify(&program, &error) == allowed);
                VM vm = {.program = &program, .environment = environment, .env_count = 2};
                Value *result = execute(&vm, &functions[1], NULL);
                assert((result != NULL) == allowed && (vm.error == NULL) == allowed);
                if (allowed) {
                    assert(result->kind == V_VARIANT);
                    assert(!strcmp(result->as.named.name, operation ? "Some" : "Ok"));
                    if (operation) assert(!strcmp((char *)result->as.named.values[0]->as.bytes.data, "ready"));
                    else assert(result->as.named.values[0]->kind == V_INSTANT);
                }
                release(result);
            }
        }
    }
    char *keys[] = {"EMPTY", "MISSING"};
    for (size_t i = 0; i < 2; i++) {
        Instruction code[] = {{.op = OP_CONST,
            .constant = {.tag = 3, .text = keys[i], .text_length = strlen(keys[i])}},
            {.op = OP_AWAIT_CALL, .name = "environment_lookup_async", .arity = 1},
            {.op = OP_RETURN}};
        Function fn = {.name = "read_host", .is_async = true, .ins = code, .ins_count = 3};
        Instruction main_code[] = {{.op = OP_RETURN}};
        Function functions[] = {{.name = "main", .ins = main_code, .ins_count = 1}, fn};
        Program program = {.functions = functions, .count = 2};
        VM vm = {.program = &program, .environment = environment, .env_count = 2};
        const char *error = NULL;
        assert(verify(&program, &error));
        VMExecution *run = vm_execution_create_async(&vm, &functions[1], NULL, NULL, NULL, &error);
        assert(run && !error);
        /* Immediate reads need no pending operation, worker, or console grant. */
        assert(vm_execution_advance(run, 10) == VM_COMPLETED);
        Value *result = vm_execution_result(run);
        assert(!strcmp(result->as.named.name, i ? "None" : "Some"));
        if (!i) assert(result->as.named.values[0]->as.bytes.length == 0);
        assert(vm_execution_destroy(run));
    }
}

static void timer_contracts(void)
{
    char *parameters[] = {"duration"};
    Instruction code[] = {{.op = OP_LOAD, .name = "duration"},
                          {.op = OP_AWAIT_CALL, .name = "host_sleep_async", .arity = 1},
                          {.op = OP_RETURN}};
    Instruction main_code[] = {{.op = OP_RETURN}};
    Function functions[] = {{.name = "main", .ins = main_code, .ins_count = 1},
                            {.name = "sleep", .is_async = true, .params = parameters,
                             .param_count = 1, .ins = code, .ins_count = 3}};
    Program program = {.functions = functions, .count = 2};
    const char *error = NULL;
    assert(verify(&program, &error));
    Value *long_delay = value_size(86400000000000ULL);
    long_delay->kind = V_DURATION;
    VM waiting_vm = {.program = &program};
    VMExecution *waiting = vm_execution_create_async(&waiting_vm, &functions[1], &long_delay, NULL, NULL, &error);
    assert(waiting && vm_execution_advance(waiting, 10) == VM_WAITING);
    assert(vm_execution_poll_network(waiting, 0));
    assert(vm_execution_advance(waiting, 10) == VM_WAITING);
    /* A different execution completes while the first timer is still waiting. */
    for (size_t mode = 0; mode < 4; mode++) {
        Value *duration = value_size(mode == 3 ? 31536000000000001ULL : mode == 2 ? 1 : mode);
        duration->kind = V_DURATION;
        if (mode == 1) duration->as.integer.sign = -1;
        VM vm = {.program = &program};
        VMExecution *run = vm_execution_create_async(&vm, &functions[1], &duration, NULL, NULL, &error);
        assert(run);
        VMExecutionStatus status = vm_execution_advance(run, 10);
        if (mode == 2) {
            for (size_t polls = 0; polls < 10000 && status == VM_WAITING; polls++) {
                assert(vm_execution_poll_network(run, 0));
                status = vm_execution_advance(run, 10);
            }
        }
        assert(status == VM_COMPLETED);
        Value *result = vm_execution_result(run);
        assert(result && !strcmp(result->as.named.name, mode == 1 || mode == 3 ? "Error" : "Ok"));
        if (mode == 1 || mode == 3) {
            Value *problem = result->as.named.values[0]->as.named.values[1];
            assert(!strcmp((char *)problem->as.bytes.data, mode == 1 ? "negative_duration" : "out_of_range"));
        }
        assert(vm_execution_destroy(run));
        release(duration);
    }
    Value *fake = vm_fake_read_result(false);
    assert(!vm_execution_complete_read(waiting, fake));
    release(fake);
    assert(vm_execution_destroy(waiting));
    release(long_delay);
    VM template_vm = {.program = &program};
    VMTasks *tasks = vm_tasks_create(&template_vm, 2, 2, &error);
    Value *short_delay = value_size(1);
    short_delay->kind = V_DURATION;
    VMTaskId timer = vm_tasks_spawn(tasks, (VMTaskId){0}, &functions[1], &short_delay, UINT64_MAX, &error);
    assert(timer.slot && !error);
    for (size_t i = 0; i < 10000 && vm_tasks_status(tasks, timer) != TASK_COMPLETED; i++) {
        assert(vm_tasks_pump(tasks, i, 10));
    }
    assert(vm_tasks_status(tasks, timer) == TASK_COMPLETED);
    assert(vm_tasks_destroy(tasks));
    release(short_delay);
    /* Completion allocation failure is handled by the execution; an already due
     * deadline can be polled without sleeping or acquiring native resources. */
    Value *result = NULL;
    assert(host_sleep_poll(0, &result) && result);
    release(result);
}

void async_failure_capture_contracts(void)
{
    VMFailure failure = {0};
    VM vm = {.program = &async_program, .failure = &failure};
    const char *error = NULL;
    Value *input = value_bool(false);
    /* This native fixture has two actual await frames. Rejecting the delivered
     * result must retain both await PCs after the frames have been cleared. */
    AsyncHost host = {.result = value_size(7)};
    assert(host.result);
    host.execution = vm_execution_create_async(&vm, &async_functions[0], &input,
                                               reentrant_read, &host, &error);
    assert(host.execution && vm_execution_advance(host.execution, 100) == VM_WAITING);
    assert(vm_execution_complete_read(host.execution, host.result));
    assert(vm_execution_advance(host.execution, 100) == VM_TRAPPED);
    assert(failure.captured && failure.count == 2 && !failure.truncated);
    assert(failure.frames[0].function == 1 && failure.frames[0].instruction == 1);
    assert(failure.frames[1].function == 0 && failure.frames[1].instruction == 1);
    assert(vm_execution_destroy(host.execution));
    release(host.result);

    /* A task template cannot borrow its parent's writable failure storage. */
    VMFailure saved = failure;
    VMTasks *tasks = vm_tasks_create(&vm, 1, 1, &error);
    assert(tasks);
    VMTaskId task = vm_tasks_spawn(tasks, (VMTaskId){0}, &async_functions[0], &input,
                                  UINT64_MAX, &error);
    assert(task.slot && vm_tasks_pump(tasks, 0, 100));
    assert(vm_tasks_destroy(tasks));
    assert(!memcmp(&saved, &failure, sizeof(saved)));
}

void async_contracts(void)
{
    async_failure_capture_contracts();
    timer_contracts();
    immediate_host_reads();
    shared_booleans_survive_wait_and_cancellation();
    verified_calls_survive_async_wait();
    independent_progress();
    read_execution_contracts();
    completion_lifetimes();
    completion_schemas();
    call_effect_matrix();
}
