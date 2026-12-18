#ifdef NDEBUG
#undef NDEBUG
#endif
#include "decode.h"
#include "verify.h"
#include "worker_service.h"
#include "typed_worker_fixture.h"
#include "typed_native.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *send_params[] = {"endpoint", "data"};
static char *receive_params[] = {"endpoint"};
static Instruction send_code[] = {{.op = OP_LOAD, .name = "endpoint"},
                                  {.op = OP_LOAD, .name = "data"},
                                  {.op = OP_AWAIT_CALL, .name = "worker_send_async", .arity = 2},
                                  {.op = OP_RETURN}};
static Instruction receive_code[] = {
    {.op = OP_LOAD, .name = "endpoint"},
    {.op = OP_AWAIT_CALL, .name = "worker_receive_async", .arity = 1},
    {.op = OP_RETURN}};
static char *twice_params[] = {"endpoint", "second", "data"};
static Instruction twice_code[] = {{.op = OP_LOAD, .name = "endpoint"},
                                   {.op = OP_LOAD, .name = "data"},
                                   {.op = OP_AWAIT_CALL, .name = "worker_send_async", .arity = 2},
                                   {.op = OP_STORE, .name = "first"},
                                   {.op = OP_LOAD, .name = "second"},
                                   {.op = OP_LOAD, .name = "data"},
                                   {.op = OP_AWAIT_CALL, .name = "worker_send_async", .arity = 2},
                                   {.op = OP_RETURN}};
static Instruction retry_code[] = {{.op = OP_LOAD, .name = "endpoint"},
                                   {.op = OP_LOAD, .name = "data"},
                                   {.op = OP_AWAIT_CALL, .name = "worker_send_async", .arity = 2},
                                   {.op = OP_STORE, .name = "first"},
                                   {.op = OP_LOAD, .name = "second"},
                                   {.op = OP_LOAD, .name = "data"},
                                   {.op = OP_AWAIT_CALL, .name = "worker_send_async", .arity = 2},
                                   {.op = OP_STORE, .name = "rejected"},
                                   {.op = OP_LOAD, .name = "second"},
                                   {.op = OP_LOAD, .name = "data"},
                                   {.op = OP_AWAIT_CALL, .name = "worker_send_async", .arity = 2},
                                   {.op = OP_RETURN}};
static Function functions[] = {{.name = "send",
                                .is_async = true,
                                .params = send_params,
                                .param_count = 2,
                                .ins = send_code,
                                .ins_count = 4},
                               {.name = "receive",
                                .is_async = true,
                                .params = receive_params,
                                .param_count = 1,
                                .ins = receive_code,
                                .ins_count = 3},
                               {.name = "twice",
                                .is_async = true,
                                .params = twice_params,
                                .param_count = 3,
                                .ins = twice_code,
                                .ins_count = 8},
                               {.name = "retry",
                                .is_async = true,
                                .params = twice_params,
                                .param_count = 3,
                                .ins = retry_code,
                                .ins_count = 12}};
static Program program = {.functions = functions, .count = 4};

static bool variant(Value *value, const char *name)
{
    return value && value->kind == V_VARIANT && !strcmp(value->as.named.name, name) &&
           value->as.named.count == 1;
}

static size_t drain(VMWorkerService *service)
{
    size_t count = 0;
    VMServiceOutcome outcome;
    while (vm_worker_service_next(service, &outcome)) {
        count++;
        if (outcome.receive && outcome.message.id) {
            assert(vm_worker_service_release(service, outcome.queue, outcome.message));
        }
    }
    return count;
}

static void finish(VMWorkerService *service, VMWorkerGroup *group, size_t queues)
{
    vm_worker_group_stop(group);
    vm_worker_service_source_poll(service);
    drain(service);
    for (size_t q = 0; q < queues; q++) {
        assert(vm_worker_service_abort(service, q));
        VMQueueTicket message;
        while (vm_worker_service_discarded(service, q, &message)) {
            assert(vm_worker_service_release(service, q, message));
        }
    }
    assert(vm_worker_service_destroy(service));
    vm_worker_group_destroy(group);
}

static Value *endpoint(VMWorkerService *service, size_t queue, uint8_t *grants, size_t queues,
                       VMServiceInvocation *token)
{
    assert(vm_worker_service_prepare(service, 0, grants, queues, token));
    Value *value = vm_worker_service_endpoint(service, *token, queue);
    assert(value && value->kind == V_WORKER_ENDPOINT);
    return value;
}

static void binding_exclusion(void)
{
    char *params[] = {"fail"};
    Instruction code[] = {{.op = OP_LOAD, .name = "fail"},
                          {.op = OP_AWAIT_CALL, .name = "async_fake_read", .arity = 1},
                          {.op = OP_RETURN}};
    Function function = {.name = "legacy",
                         .is_async = true,
                         .params = params,
                         .param_count = 1,
                         .ins = code,
                         .ins_count = 3};
    Program program = {.functions = &function, .count = 1};
    VM vm = {.program = &program};
    for (size_t mode = 0; mode < 2; mode++) {
        const char *error;
        VMWorkerGroup *group = vm_worker_group_create(&vm, 1, 1, &error);
        VMWorkerQueueLimits limits = {1, 1, 1, 16};
        VMWorkerService *service = vm_worker_service_create(&group, 1, 2, &limits, 1);
        uint8_t grants[] = {VM_SERVICE_RECEIVE};
        VMServiceInvocation prepared, active, competing;
        assert(service && vm_worker_service_prepare(service, 0, grants, 1, &prepared));
        Value *argument = value_bool(false);
        VMTaskId task = vm_worker_group_add(group, &function, &argument, UINT64_MAX, &error);
        release(argument);
        assert(task.slot);
        if (!mode) {
            assert(vm_worker_service_bind(service, prepared, task));
        }
        assert(vm_worker_group_expect_completion(group, task) && vm_worker_group_start(group));
        assert(vm_worker_group_pump(group, 0, 100));
        VMOperationId operation;
        Value *input;
        assert(vm_worker_group_pending(group, task, &operation, &input));
        if (!mode) {
            assert(!vm_worker_service_begin(service, 0, operation, grants, 1, &competing));
            active = prepared;
        } else {
            assert(vm_worker_service_begin(service, 0, operation, grants, 1, &active));
            assert(!vm_worker_service_bind(service, prepared, task));
            assert(vm_worker_service_end(service, prepared));
        }
        assert(vm_worker_service_prepare(service, 0, grants, 1, &competing));
        assert(!vm_worker_service_bind(service, competing, task));
        assert(vm_worker_service_invoke_receive(service, active, operation, 0));
        assert(vm_worker_service_close(service, 0));
        vm_worker_service_poll(service);
        assert(vm_worker_group_pump(group, 0, 0));
        assert(vm_worker_group_status(group, task) == TASK_READY);
        assert(vm_worker_service_end(service, active));
        /* Same task is ready, but its old transfer outcome must still be drained. */
        assert(!vm_worker_service_bind(service, competing, task));
        assert(drain(service) == 1);
        assert(vm_worker_service_bind(service, competing, task));
        assert(!vm_worker_service_bind(service, competing, task));
        finish(service, group, 1);
    }
}

static void stale_and_unbound_endpoints(Value *bytes)
{
    VM vm = {.program = &program};
    const char *error;
    VMWorkerQueueLimits limits = {1, 1, 1, 16};
    uint8_t grants[] = {VM_SERVICE_SEND};
    VMWorkerGroup *old_group = vm_worker_group_create(&vm, 1, 1, &error);
    VMWorkerService *old_service = vm_worker_service_create(&old_group, 1, 1, &limits, 1);
    VMServiceInvocation old_token;
    Value *stale = endpoint(old_service, 0, grants, 1, &old_token);
    assert(!vm_worker_service_destroy(old_service));
    assert(vm_worker_service_end(old_service, old_token));
    assert(vm_worker_service_destroy(old_service));
    vm_worker_group_destroy(old_group);
    for (size_t mode = 0; mode < 2; mode++) {
        VMWorkerGroup *group = vm_worker_group_create(&vm, 1, 1, &error);
        VMWorkerService *service = vm_worker_service_create(&group, 1, 1, &limits, 1);
        VMServiceInvocation token;
        Value *current = endpoint(service, 0, grants, 1, &token);
        Value *arguments[] = {mode ? stale : current, bytes};
        VMTaskId task = vm_worker_group_add(group, &functions[0], arguments, UINT64_MAX, &error);
        assert(task.slot);
        if (mode) {
            assert(vm_worker_service_bind(service, token, task));
        }
        assert(vm_worker_group_expect_completion(group, task) && vm_worker_group_start(group));
        assert(vm_worker_group_pump(group, 0, 100));
        vm_worker_service_source_poll(service);
        assert(vm_worker_group_pump(group, 0, 100) && vm_worker_group_done(group));
        assert(variant(vm_worker_group_result(group, task), "Error"));
        assert(vm_worker_service_usage(service, 0).messages == 0 && drain(service) == 0);
        if (!mode) {
            assert(vm_worker_service_end(service, token));
        }
        finish(service, group, 1);
        release(current);
    }
    release(stale);
    /* No native owner means a terminal unavailable-service diagnostic, not a stranded wait. */
    VMTasks *tasks = vm_tasks_create(&vm, 1, 1, &error);
    Value *fake = value_new(V_WORKER_ENDPOINT);
    Value *arguments[] = {fake, bytes};
    VMTaskId task =
        vm_tasks_spawn(tasks, (VMTaskId){0}, &functions[0], arguments, UINT64_MAX, &error);
    assert(task.slot && vm_tasks_pump(tasks, 0, 100));
    assert(vm_tasks_status(tasks, task) == TASK_TRAPPED);
    assert(!strcmp(vm_tasks_error(tasks, task), "VM trap: worker service is unavailable"));
    assert(vm_tasks_destroy(tasks));
    release(fake);
}

static void blocked_send_progress(Value *bytes)
{
    VM vm = {.program = &program};
    const char *error;
    VMWorkerGroup *producers = vm_worker_group_create(&vm, 2, 1, &error);
    VMWorkerGroup *consumer = vm_worker_group_create(&vm, 1, 1, &error);
    VMWorkerGroup *groups[] = {producers, consumer};
    VMWorkerQueueLimits limits = {2, 1, 1, 32};
    VMWorkerService *service = vm_worker_service_create(groups, 2, 2, &limits, 1);
    VMTaskId tasks[3];
    uint8_t grants[] = {VM_SERVICE_SEND};
    for (size_t i = 0; i < 2; i++) {
        VMServiceInvocation token;
        Value *cap = endpoint(service, 0, grants, 1, &token);
        Value *arguments[] = {cap, bytes};
        tasks[i] = vm_worker_group_add(producers, &functions[0], arguments, UINT64_MAX, &error);
        assert(tasks[i].slot && vm_worker_service_bind(service, token, tasks[i]));
        assert(vm_worker_group_expect_completion(producers, tasks[i]));
        release(cap);
    }
    VMServiceInvocation token;
    grants[0] = VM_SERVICE_RECEIVE;
    assert(vm_worker_service_prepare(service, 1, grants, 1, &token));
    Value *cap = vm_worker_service_endpoint(service, token, 0);
    tasks[2] = vm_worker_group_add(consumer, &functions[1], &cap, UINT64_MAX, &error);
    release(cap);
    assert(tasks[2].slot && vm_worker_service_bind(service, token, tasks[2]));
    assert(vm_worker_group_expect_completion(consumer, tasks[2]));
    assert(vm_worker_group_start(producers) && vm_worker_group_pump(producers, 0, 100));
    vm_worker_service_source_poll(service);
    assert(vm_worker_group_pump(producers, 0, 100));
    assert(vm_worker_group_status(producers, tasks[0]) == TASK_COMPLETED);
    assert(vm_worker_group_status(producers, tasks[1]) == TASK_WAITING);
    assert(vm_worker_group_start(consumer) && vm_worker_group_pump(consumer, 0, 100));
    vm_worker_service_source_poll(service);
    assert(vm_worker_group_pump(producers, 0, 100) && vm_worker_group_done(producers));
    assert(vm_worker_group_pump(consumer, 0, 100) && vm_worker_group_done(consumer));
    assert(variant(vm_worker_group_result(producers, tasks[1]), "Ok"));
    assert(drain(service) == 3);
    finish(service, producers, 1);
    vm_worker_group_destroy(consumer);
}

static void source_rejection_progress(void)
{
    VM vm = {.program = &program};
    const char *error;
    VMWorkerQueueLimits limits = {2, 1, 2, 32};
    Value *bytes = value_data(V_BYTES, (const uint8_t *)"abc", 3);
    Instruction code[] = {
        send_code[0], send_code[1], send_code[2], {.op = OP_POP}, {.op = OP_JUMP, .target = 0}};
    Function loop = functions[0];
    loop.ins = code;
    loop.ins_count = 5;
    for (size_t mode = 0; mode < 2; mode++) {
        uint8_t grants[] = {mode ? VM_SERVICE_SEND : 0};
        VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error);
        VMWorkerService *service = vm_worker_service_create(&group, 1, 2, &limits, 1);
        VMTaskId tasks[2];
        VMServiceInvocation tokens[2];
        for (size_t i = 0; i < 2; i++) {
            Value *cap = endpoint(service, 0, grants, 1, &tokens[i]);
            Value *args[] = {cap, bytes};
            tasks[i] = vm_worker_group_add(group, !mode && !i ? &loop : &functions[0], args,
                                           UINT64_MAX, &error);
            assert(tasks[i].slot && vm_worker_service_bind(service, tokens[i], tasks[i]));
            assert(vm_worker_group_expect_completion(group, tasks[i]));
            release(cap);
        }
        assert(vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
        if (!mode) {
            /* The looping first caller must not monopolise a one-event ring. */
            for (size_t i = 0; i < 2; i++) {
                vm_worker_service_source_poll(service);
                assert(drain(service) == 0);
                assert(vm_worker_group_pump(group, 0, 100));
            }
            assert(vm_worker_group_status(group, tasks[1]) == TASK_COMPLETED);
            assert(variant(vm_worker_group_result(group, tasks[1]), "Error"));
            vm_worker_service_source_poll(service);
            assert(vm_worker_group_pump(group, 0, 100));
            VMOperationId operation;
            Value *cap, *input;
            assert(vm_worker_group_request(group, tasks[0], &operation, &cap, &input));
            assert(operation.generation >= 3);
        } else {
            /* Requests exist before source_poll creates any records. */
            assert(vm_worker_service_end(service, tokens[0]));
            assert(vm_worker_service_end(service, tokens[1]));
            assert(!vm_worker_service_destroy(service));
            vm_worker_service_source_poll(service);
            assert(!vm_worker_service_destroy(service)); /* Includes queued wakes. */
            assert(vm_worker_group_pump(group, 0, 100));
            assert(!vm_worker_service_destroy(service)); /* Second request remains. */
            vm_worker_service_source_poll(service);
            assert(vm_worker_group_pump(group, 0, 100) && vm_worker_group_done(group));
            for (size_t i = 0; i < 2; i++) {
                assert(variant(vm_worker_group_result(group, tasks[i]), "Error"));
            }
            assert(drain(service) == 0);
        }
        finish(service, group, 1);
    }
    release(bytes);
}

static void mixed_completion_progress(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *bytes = value_data(V_BYTES, (const uint8_t *)"abc", 3);
    Instruction send_loop[] = {
        send_code[0], send_code[1], send_code[2], {.op = OP_POP}, {.op = OP_JUMP, .target = 0}};
    Instruction receive_loop[] = {
        receive_code[0], receive_code[1], {.op = OP_POP}, {.op = OP_JUMP, .target = 0}};
    Function sender = functions[0], receiver = functions[1];
    sender.ins = send_loop;
    sender.ins_count = 5;
    receiver.ins = receive_loop;
    receiver.ins_count = 4;
    for (size_t closed = 0; closed < 2; closed++) {
        VMWorkerGroup *group = vm_worker_group_create(&vm, 3, 1, &error);
        VMWorkerQueueLimits limits = {2, 1, 2, 32};
        VMWorkerService *service = vm_worker_service_create(&group, 1, 4, &limits, 1);
        VMTaskId tasks[3];
        for (size_t i = 0; i < 3; i++) {
            uint8_t grants[] = {closed || !i ? VM_SERVICE_SEND : i == 1 ? VM_SERVICE_RECEIVE : 0};
            VMServiceInvocation token;
            Value *cap = endpoint(service, 0, grants, 1, &token);
            Value *arguments[] = {cap, bytes};
            tasks[i] = vm_worker_group_add(group, !closed && i == 1 ? &receiver : &sender,
                                           arguments, UINT64_MAX, &error);
            assert(tasks[i].slot && vm_worker_service_bind(service, token, tasks[i]));
            assert(vm_worker_group_expect_completion(group, tasks[i]));
            release(cap);
        }
        if (closed) {
            assert(vm_worker_service_close(service, 0));
        }
        assert(vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
        size_t transfers[3] = {0};
        for (size_t step = 0; step < 60; step++) {
            vm_worker_service_source_poll(service);
            VMServiceOutcome outcome;
            while (vm_worker_service_next(service, &outcome)) {
                assert(outcome.status == (closed            ? QUEUE_CLOSED
                                          : outcome.receive ? QUEUE_RECEIVED
                                                            : QUEUE_COMMITTED));
                for (size_t i = 0; i < 3; i++) {
                    if (outcome.operation.task.slot == tasks[i].slot) {
                        transfers[i]++;
                    }
                }
                if (outcome.receive && outcome.message.id) {
                    assert(vm_worker_service_release(service, outcome.queue, outcome.message));
                }
            }
            assert(vm_worker_group_pump(group, 0, 100));
        }
        for (size_t i = 0; i < 3; i++) {
            VMOperationId operation;
            Value *cap, *input;
            assert(vm_worker_group_request(group, tasks[i], &operation, &cap, &input));
            assert(operation.generation >= 10);
            assert(closed || i != 2 ? transfers[i] >= 10 : transfers[i] == 0);
        }
        finish(service, group, 1);
    }
    release(bytes);
}

static void standalone_bridge_progress(void)
{
    VM vm = {.program = &program};
    const char *error;
    Instruction code[] = {
        send_code[0], send_code[1], send_code[2], {.op = OP_POP}, {.op = OP_JUMP, .target = 0}};
    Function loop = functions[0];
    loop.ins = code;
    loop.ins_count = 5;
    VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error);
    assert(vm_worker_group_source_owner(group, UINT64_MAX, true));
    VMWorkerWaits *waits = vm_worker_waits_create(group, 2);
    VMWorkerQueue *queue = vm_worker_queue_create(2, 1, 1, 16);
    assert(waits && queue);
    vm_worker_queue_close(queue);
    Value *endpoint = value_new(V_WORKER_ENDPOINT);
    Value *bytes = value_data(V_BYTES, (const uint8_t *)"abc", 3);
    Value *arguments[] = {endpoint, bytes};
    VMTaskId tasks[2];
    for (size_t i = 0; i < 2; i++) {
        tasks[i] =
            vm_worker_group_add(group, i ? &functions[0] : &loop, arguments, UINT64_MAX, &error);
        assert(tasks[i].slot && vm_worker_group_expect_completion(group, tasks[i]));
    }
    assert(vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
    for (size_t step = 0; step < 4; step++) {
        for (size_t i = 0; i < 2; i++) {
            VMOperationId operation;
            Value *cap, *input;
            if (vm_worker_group_request(group, tasks[i], &operation, &cap, &input) &&
                !vm_worker_waits_has_task(waits, tasks[i])) {
                assert(vm_worker_waits_source(waits, operation, queue, true, input->as.bytes.data,
                                              input->as.bytes.length));
            }
        }
        vm_worker_waits_poll(waits);
        assert(vm_worker_group_pump(group, 0, 100));
        vm_worker_waits_reconcile(waits);
        VMWorkerWaitOutcome outcome;
        while (vm_worker_waits_next(waits, &outcome)) {
            assert(outcome.status == QUEUE_CLOSED);
        }
    }
    assert(vm_worker_group_status(group, tasks[1]) == TASK_COMPLETED);
    vm_worker_group_stop(group);
    vm_worker_waits_poll(waits);
    VMWorkerWaitOutcome outcome;
    while (vm_worker_waits_next(waits, &outcome)) {
        assert(outcome.status == QUEUE_CLOSED);
    }
    assert(vm_worker_waits_destroy(waits));
    vm_worker_queue_destroy(queue);
    vm_worker_group_destroy(group);
    release(endpoint);
    release(bytes);
}


static void typed_completion_rejections(void)
{
    TypedWorkerFixture f, foreign;
    assert(typed_worker_fixture_init(&f) && typed_worker_fixture_init(&foreign));
    assert(typed_worker_result_contract(f.sent, f.endpoint, true));
    assert(typed_worker_result_contract(f.received, f.endpoint, false));
    assert(!typed_worker_result_contract(f.sent, f.endpoint, false));
    assert(!typed_worker_result_contract(f.received, f.endpoint, true));
    assert(!typed_worker_result_contract(f.payload, f.endpoint, false));
    assert(!typed_worker_result_contract(foreign.received, f.endpoint, false));
    Value *text = value_data(V_STR, (const uint8_t *)"problem", 7);
    Value *raw = named_value(V_VARIANT, "Ok", NULL, &text, 1), *out = NULL;
    assert(text && raw);
    assert(typed_worker_result(f.received, raw, &out) != SCHEMA_OK && !out);
    release(raw);
    raw = named_value(V_VARIANT, "Error", NULL, &text, 1);
    assert(raw && typed_worker_result(f.received, raw, &out) == SCHEMA_OK && out);
    Value *again = NULL;
    assert(typed_worker_result(f.received, out, &again) != SCHEMA_OK && !again);
    release(out); release(raw);
    raw = named_value(V_VARIANT, "Ok", NULL, NULL, 0);
    assert(raw && typed_worker_result(f.received, raw, &out) != SCHEMA_OK && !out);
    release(raw); release(text);
    typed_worker_fixture_destroy(&foreign); typed_worker_fixture_destroy(&f);
}

static void typed_async_completions(void)
{
    for (size_t mode = 0; mode < 5; mode++) {
        TypedWorkerFixture f;
        assert(typed_worker_fixture_init(&f));
        VM vm = {.program = &f.program};
        const char *error = NULL;
        VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error);
        assert(group);
        VMWorkerQueueLimits limits = {1, 1, 1, mode == 2 ? 1 : 4096};
        VMWorkerQueueSchema schema = {f.payload, 16, 128};
        VMWorkerService *service =
            vm_worker_service_create_configured(&group, 1, 2, &limits, &schema, 1);
        assert(service);
        uint8_t sends[] = {VM_SERVICE_SEND}, receives[] = {VM_SERVICE_RECEIVE};
        VMServiceInvocation sender, receiver;
        assert(vm_worker_service_prepare(service, 0, sends, 1, &sender));
        assert(vm_worker_service_prepare(service, 0, receives, 1, &receiver));
        Value *send_endpoint = vm_worker_service_endpoint_typed(service, sender, 0, f.endpoint);
        Value *receive_endpoint =
            vm_worker_service_endpoint_typed(service, receiver, 0, f.endpoint);
        Value *text = value_data(V_STR, (const uint8_t *)"typed", 5);
        Value *empty = value_sequence(V_ARRAY, NULL, 0);
        Value *data = value_array_append(empty, text);
        size_t hidden_length = 1024 * 1024;
        uint8_t *hidden_bytes = malloc(hidden_length);
        assert(hidden_bytes);
        memset(hidden_bytes, 'h', hidden_length);
        Value *hidden = value_data(V_STR, hidden_bytes, hidden_length);
        free(hidden_bytes);
        Value *extended = value_array_append(data, hidden);
        assert(send_endpoint && receive_endpoint && text && empty && data && hidden && extended);
        assert(data->as.sequence.count == 1 && extended->as.sequence.count == 2);
        assert(data->as.sequence.storage &&
               data->as.sequence.storage == extended->as.sequence.storage);
        /* Keep the peer view alive: releasing it would correctly trim the
         * hidden suffix before source admission and invalidate this control. */
        release(empty);
        assert(hidden->refs == 2); /* Test marker plus the hidden backing suffix. */
        Value *args[] = {send_endpoint, data};
        VMTaskId send = vm_worker_group_add(group, &f.functions[2], args, UINT64_MAX, &error);
        VMTaskId receive =
            vm_worker_group_add(group, &f.functions[1], &receive_endpoint, UINT64_MAX, &error);
        assert(send.slot && receive.slot && vm_worker_service_bind(service, sender, send));
        assert(vm_worker_service_bind(service, receiver, receive));
        assert(vm_worker_group_expect_completion(group, send) &&
               vm_worker_group_expect_completion(group, receive));
        release(send_endpoint);
        release(receive_endpoint);
        release(data);
        release(text);
        if (mode == 1) {
            assert(vm_worker_service_close(service, 0));
        }
        assert(vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
        /* Admission has already decided the transfer, with no adapter-owned
         * original retained while waiting for completion publication. */
        VMOperationId operation;
        Value *endpoint, *input;
        assert(vm_worker_group_request(group, send, &operation, &endpoint, &input));
        assert(!input);
        /* The pending sender frame still owns its data parameter. This borrowed
         * pointer is valid until that await finishes; the service must retain no
         * additional original reference. Admission does not free live locals. */
        assert(data->refs == 1 && hidden->refs == 2);
        assert(hidden->as.bytes.length == hidden_length);
        assert(vm_worker_service_usage(service, 0).messages == (mode == 1 || mode == 2 ? 0 : 1));
        assert(vm_worker_service_usage(service, 0).bytes <= 4096);
        if (mode == 3 || mode == 4) {
            if (mode == 4) {
                vm_worker_service_source_poll(service);
            }
            vm_worker_group_stop(group);
            vm_worker_service_source_poll(service);
            VMServiceOutcome cancelled;
            while (vm_worker_service_next(service, &cancelled)) {
                if (cancelled.receive && cancelled.message.id) {
                    assert(vm_worker_service_release(service, 0, cancelled.message));
                }
            }
            assert(vm_worker_service_destroy(service));
            vm_worker_group_destroy(group);
            typed_worker_fixture_destroy(&f);
            assert(hidden->refs == 2); /* The independent peer still owns the backing. */
            release(extended);
            assert(hidden->refs == 1 && hidden->as.bytes.data[hidden_length - 1] == 'h');
            release(hidden);
            continue;
        }
        vm_worker_service_source_poll(service);
        if (mode == 2) {
            assert(vm_worker_service_close(service, 0));
        }
        for (size_t i = 0; i < 6; i++) {
            vm_worker_service_source_poll(service);
            assert(vm_worker_group_pump(group, 0, 100));
        }
        assert(vm_worker_group_done(group) && !vm_worker_group_failed(group));
        Value *sent = vm_worker_group_result(group, send),
              *received = vm_worker_group_result(group, receive);
        bool matches = false;
        assert(vm_schema_runtime_check(f.sent, sent, &matches) == SCHEMA_OK && matches);
        assert(vm_schema_runtime_check(f.received, received, &matches) == SCHEMA_OK && matches);
        assert(!strcmp(sent->as.named.name, mode ? "Error" : "Ok"));
        assert(!strcmp(received->as.named.name, mode ? "Error" : "Ok"));
        Value *escaped = retain(received->as.named.values[0]);
        if (!mode) {
            assert(value_snapshot(escaped) && escaped->kind == V_ARRAY);
            assert(escaped->as.sequence.count == 1 && !escaped->as.sequence.storage);
        }
        VMServiceOutcome outcome;
        size_t outcomes = 0;
        while (vm_worker_service_next(service, &outcome)) {
            assert(outcome.wake_enqueued);
            outcomes++;
            if (outcome.receive && outcome.message.id) {
                assert(vm_worker_service_release(service, 0, outcome.message));
            }
        }
        assert(outcomes == 2 && vm_worker_service_destroy(service));
        vm_worker_group_destroy(group);
        typed_worker_fixture_destroy(&f);
        assert(hidden->refs == 2);
        release(extended);
        assert(hidden->refs == 1 && hidden->as.bytes.data[hidden_length - 1] == 'h');
        release(hidden);
        if (!mode) {
            assert(escaped->as.sequence.items[0]->as.bytes.length == 5);
        } else {
            assert(escaped->kind == V_STR);
        }
        release(escaped);
    }
}

void worker_source_contracts(void)
{
    typed_completion_rejections();
    typed_async_completions();
    source_rejection_progress();
    mixed_completion_progress();
    standalone_bridge_progress();
    binding_exclusion();
    VM vm = {.program = &program};
    Value *bytes = value_data(V_BYTES, (const uint8_t *)"payload", 7);
    assert(bytes);
    stale_and_unbound_endpoints(bytes);
    blocked_send_progress(bytes);
    /* Event-ring and bridge capacity are deliberately independent. */
    for (size_t mode = 0; mode < 8; mode++) {
        const char *error;
        VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error);
        VMWorkerQueueLimits limits = {2, 1, 2, 32};
        VMWorkerGroup *extra = vm_worker_group_create(&vm, 1, 1, &error);
        VMWorkerGroup *groups[] = {group, extra};
        VMWorkerService *service =
            vm_worker_service_create(groups, 2, mode == 1 || mode == 4 ? 1 : 2, &limits, 1);
        assert(service);
        VMServiceInvocation tokens[2];
        uint8_t grants[] = {VM_SERVICE_SEND | VM_SERVICE_RECEIVE};
        Value *first = endpoint(service, 0, grants, 1, &tokens[0]);
        Value *second;
        second = endpoint(service, 0, grants, 1, &tokens[1]);
        Value *arguments[] = {first, bytes};
        VMTaskId sender = vm_worker_group_add(group, &functions[0], arguments,
                                              mode == 5 ? 1 : UINT64_MAX, &error);
        assert(sender.slot && vm_worker_service_bind(service, tokens[0], sender));
        assert(!vm_worker_service_bind(service, tokens[0], sender));
        Value *receive_endpoint = mode == 2 ? first : second;
        VMTaskId receiver =
            vm_worker_group_add(group, &functions[1], &receive_endpoint, UINT64_MAX, &error);
        assert(receiver.slot);
        assert(vm_worker_service_bind(service, tokens[1], receiver));
        assert(vm_worker_group_expect_completion(group, sender) &&
               vm_worker_group_expect_completion(group, receiver));
        assert(vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
        if (mode == 3) {
            assert(vm_worker_service_restrict(service, tokens[0], 0, 0));
        }
        if (mode == 7) {
            assert(vm_worker_service_end(service, tokens[0]));
        }
        if (mode == 6) {
            vm_worker_group_stop(group);
        }
        vm_worker_service_source_poll(service);
        if (mode == 3 || mode == 7) {
            assert(vm_worker_service_close(service, 0));
        }
        if (mode == 4) {
            vm_worker_group_stop(group); /* Retained rejection cannot revive cancelled task. */
        }
        for (size_t turn = 0; !vm_worker_group_done(group); turn++) {
            assert(turn < 30 && vm_worker_group_pump(group, mode == 5 ? 1 : 0, 100));
            vm_worker_service_source_poll(service);
            drain(service);
        }
        assert(vm_worker_group_failed(group) == (mode == 5));
        if (mode != 4 && mode != 5 && mode != 6) {
            assert(variant(vm_worker_group_result(group, sender),
                           mode == 3 || mode == 7 ? "Error" : "Ok"));
            assert(variant(vm_worker_group_result(group, receiver), mode == 0 ? "Ok" : "Error"));
        }
        /* No capturing or State storage, including a resource nested in a record. */
        CaptureCheck check;
        assert(!value_closure("send", &first, 1, &check) && check == CAPTURE_REJECTED);
        char *fields[] = {"endpoint"};
        Value *nested = named_value(V_RECORD, "Box", fields, &first, 1);
        assert(nested && value_capture_check(&nested, 1) == CAPTURE_REJECTED &&
               value_state_payload_check(nested) == CAPTURE_REJECTED && nested->key_forbidden);
        assert(value_equal(nested, nested) == VALUE_EQUALITY_ERROR);
        release(nested);
        finish(service, group, 1);
        vm_worker_group_destroy(extra);
        release(first);
        release(second); /* Aliases safely outlive the owner. */
    }
    /* Recover from a fresh call on a revoked endpoint and send to a different queue. */
    for (size_t mode = 0; mode < 3; mode++) {
        const char *error;
        VMWorkerGroup *group = vm_worker_group_create(&vm, 1, 1, &error);
        VMWorkerQueueLimits limits[] = {{2, 2, 1, 32}, {2, 2, 1, 32}};
        VMWorkerService *service = vm_worker_service_create(&group, 1, 1, limits, 2);
        uint8_t grants[] = {VM_SERVICE_SEND, VM_SERVICE_SEND};
        VMServiceInvocation token;
        Value *first = endpoint(service, 0, grants, 2, &token);
        Value *second = vm_worker_service_endpoint(service, token, 1);
        Value *arguments[] = {first, second, bytes};
        VMTaskId task = vm_worker_group_add(group, &functions[mode == 2 ? 3 : 2], arguments,
                                            UINT64_MAX, &error);
        assert(task.slot && vm_worker_service_bind(service, token, task));
        assert(vm_worker_group_expect_completion(group, task) && vm_worker_group_start(group));
        if (!mode) {
            assert(vm_worker_service_restrict(service, token, 0, 0));
        }
        assert(vm_worker_group_pump(group, 0, 100));
        vm_worker_service_source_poll(service);
        assert(vm_worker_group_pump(group, 0, 100));
        /* The first transfer outcome intentionally remains undrained in mode 1. */
        vm_worker_service_source_poll(service);
        if (mode == 2) {
            /* Deliver rejection, drain the old outcome, then permit an explicit new send. */
            assert(vm_worker_group_pump(group, 0, 0));
            assert(drain(service) == 1);
            assert(vm_worker_group_pump(group, 0, 100));
            vm_worker_service_source_poll(service);
        }
        assert(vm_worker_group_pump(group, 0, 100) && vm_worker_group_done(group));
        assert(variant(vm_worker_group_result(group, task), mode == 1 ? "Error" : "Ok"));
        assert(vm_worker_service_usage(service, 1).messages == (mode == 1 ? 0 : 1));
        finish(service, group, 2);
        release(first);
        release(second);
    }
    /* Malformed typed completion cannot be delivered through a legacy API. */
    for (size_t mode = 0; mode < 2; mode++) {
        const char *error;
        VMTasks *tasks = vm_tasks_create(&vm, 1, 1, &error);
        assert(vm_tasks_worker_owner(tasks, UINT64_MAX, true));
        Value *fake = value_new(V_WORKER_ENDPOINT);
        Value *arguments[] = {fake, bytes};
        VMTaskId task =
            vm_tasks_spawn(tasks, (VMTaskId){0}, &functions[mode], arguments, UINT64_MAX, &error);
        assert(task.slot && vm_tasks_pump(tasks, 0, 100));
        VMOperationId operation;
        Value *input;
        assert(vm_tasks_pending(tasks, task, &operation, &input));
        assert(!vm_tasks_complete(tasks, operation, NULL) &&
               !vm_tasks_complete_read(tasks, operation, bytes));
        assert(!vm_tasks_complete_worker(tasks, operation,
                                         mode ? VM_WORKER_SEND : VM_WORKER_RECEIVE, bytes));
        assert(vm_tasks_complete_worker(tasks, operation, mode ? VM_WORKER_RECEIVE : VM_WORKER_SEND,
                                        bytes));
        assert(vm_tasks_pump(tasks, 0, 100) && vm_tasks_status(tasks, task) == TASK_TRAPPED);
        assert(vm_tasks_destroy(tasks));
        release(fake);
    }
    assert(bytes->refs == 1);
    release(bytes);
}

static Function *find_function(Program *loaded, const char *suffix)
{
    Function *found = NULL;
    size_t length = strlen(suffix);
    for (size_t i = 0; i < loaded->count; i++) {
        const char *name = loaded->functions[i].name;
        size_t size = strlen(name);
        if (!strcmp(name, suffix) ||
            (size > length && name[size - length - 1] == '_' &&
             !strcmp(name + size - length, suffix))) {
            assert(!found);
            found = &loaded->functions[i];
        }
    }
    assert(found);
    return found;
}

static Value *artifact_endpoint(VMWorkerService *service, VMServiceInvocation token,
                                size_t queue, VMSchemaHandle *type)
{
    Value *value = type ? vm_worker_service_endpoint_typed(service, token, queue, type)
                        : vm_worker_service_endpoint(service, token, queue);
    assert(value);
    return value;
}

void worker_source_artifact(const char *path)
{
    FILE *file = fopen(path, "rb");
    assert(file && !fseek(file, 0, SEEK_END));
    long length = ftell(file);
    assert(length > 0 && length < 1048576 && !fseek(file, 0, SEEK_SET));
    uint8_t *bytes = malloc((size_t)length);
    assert(bytes && fread(bytes, 1, (size_t)length, file) == (size_t)length && !fclose(file));
    const char *error;
    Program loaded = {0};
    assert(decode(bytes, (size_t)length, &loaded, &error) && verify(&loaded, &error));
    free(bytes);
    VM vm = {.program = &loaded};
    Value *jobs = execute(&vm, find_function(&loaded, "jobs"), NULL);
    assert(jobs && jobs->kind == V_ARRAY && jobs->as.sequence.count == 2);
    VMWorkerGroup *groups[] = {vm_worker_group_create(&vm, 1, 1, &error),
                               vm_worker_group_create(&vm, 2, 1, &error),
                               vm_worker_group_create(&vm, 1, 1, &error)};
    assert(groups[0] && groups[1] && groups[2]);
    VMWorkerQueueLimits limits[] = {{3, 1, 2, 256}, {3, 1, 2, 256}};
    Function *supply = find_function(&loaded, "supply");
    VMSchemaHandle *endpoint = NULL;
    VMWorkerQueueSchema schemas[2] = {0};
    if (loaded.verified_typed) {
        const VMSchemaFunction *contract = vm_schema_function(loaded.schema_owner,
            (size_t)(supply - loaded.functions));
        uint32_t expression;
        assert(contract && vm_schema_parameter(loaded.schema_owner, contract->parameter_start, &expression));
        assert(vm_schema_resolve(loaded.schema_owner, expression, VM_SCHEMA_CLOSED, NULL, 0,
                                 &endpoint) == SCHEMA_OK);
        assert(vm_schema_handle_kind(endpoint) == SCHEMA_ENDPOINT);
        VMSchemaHandle *payload = vm_schema_handle_argument(endpoint, 0);
        assert(vm_schema_handle_kind(payload) == SCHEMA_CORE && vm_schema_handle_target(payload) == SCHEMA_BYTES);
        schemas[0] = schemas[1] = (VMWorkerQueueSchema){payload, 16, 128};
    }
    VMWorkerService *service = vm_worker_service_create_configured(groups, 3, 2, limits,
                                                                    endpoint ? schemas : NULL, 2);
    assert(service);
    VMTaskId tasks[4];
    Value *endpoints[6];
    VMServiceInvocation token;
    uint8_t supply_grants[] = {VM_SERVICE_SEND, 0};
    assert(vm_worker_service_prepare(service, 0, supply_grants, 2, &token));
    endpoints[0] = artifact_endpoint(service, token, 0, endpoint);
    tasks[0] = vm_worker_group_add(groups[0], supply, &endpoints[0],
                                   UINT64_MAX, &error);
    assert(tasks[0].slot && vm_worker_service_bind(service, token, tasks[0]));
    assert(vm_worker_group_expect_completion(groups[0], tasks[0]));
    for (size_t i = 0; i < 2; i++) {
        uint8_t grants[] = {VM_SERVICE_RECEIVE, VM_SERVICE_SEND};
        assert(vm_worker_service_prepare(service, 1, grants, 2, &token));
        endpoints[1 + i * 2] = artifact_endpoint(service, token, 0, endpoint);
        endpoints[2 + i * 2] = artifact_endpoint(service, token, 1, endpoint);
        tasks[1 + i] = vm_worker_group_add_callable(groups[1], jobs->as.sequence.items[i],
                                                    &endpoints[1 + i * 2], 2, UINT64_MAX, &error);
        assert(tasks[1 + i].slot && vm_worker_service_bind(service, token, tasks[1 + i]));
        assert(vm_worker_group_expect_completion(groups[1], tasks[1 + i]));
    }
    uint8_t sink_grants[] = {0, VM_SERVICE_RECEIVE};
    assert(vm_worker_service_prepare(service, 2, sink_grants, 2, &token));
    endpoints[5] = artifact_endpoint(service, token, 1, endpoint);
    tasks[3] = vm_worker_group_add(groups[2], find_function(&loaded, "consume"), &endpoints[5],
                                   UINT64_MAX, &error);
    assert(tasks[3].slot && vm_worker_service_bind(service, token, tasks[3]));
    assert(vm_worker_group_expect_completion(groups[2], tasks[3]));
    /* A valid opaque endpoint does not enable the service in an unrelated VM. */
    VM isolated = {.program = &loaded};
    VMExecution *execution =
        vm_execution_create_async(&isolated, supply, &endpoints[0], NULL, NULL, &error);
    assert(execution && vm_execution_advance(execution, 10000) == VM_TRAPPED);
    assert(isolated.error && !strcmp(isolated.error, "VM trap: worker service is unavailable"));
    vm_execution_destroy(execution);
    release(jobs);
    for (size_t i = 0; i < 6; i++) {
        release(endpoints[i]);
    }
    for (size_t i = 0; i < 3; i++) {
        assert(vm_worker_group_start(groups[i]));
    }
    /* Start with an empty output queue: the compiled consumer really suspends. */
    assert(vm_worker_group_pump(groups[2], 0, 1000));
    VMOperationId operation;
    Value *endpoint_value, *input;
    assert(vm_worker_group_request(groups[2], tasks[3], &operation, &endpoint_value, &input));
    assert(vm_worker_group_wait(groups[2], operation) == TASK_WAIT_WORKER_RECEIVE);
    size_t outcomes = 0;
    for (size_t turn = 0;; turn++) {
        assert(turn < 10000);
        vm_worker_service_source_poll(service);
        outcomes += drain(service);
        bool done = true;
        for (size_t i = 0; i < 3; i++) {
            assert(vm_worker_group_pump(groups[i], 0, 1) && !vm_worker_group_failed(groups[i]));
            done = done && vm_worker_group_done(groups[i]);
        }
        if (done) {
            break;
        }
    }
    vm_worker_service_source_poll(service);
    outcomes += drain(service);
    assert(outcomes == 8);
    assert(variant(vm_worker_group_result(groups[0], tasks[0]), "Ok"));
    for (size_t i = 0; i < 2; i++) {
        assert(variant(vm_worker_group_result(groups[1], tasks[i + 1]), "Ok"));
    }
    Value *result = vm_worker_group_result(groups[2], tasks[3]);
    assert(variant(result, "Ok"));
    Value *items = result->as.named.values[0];
    assert(items->kind == V_ARRAY && items->as.sequence.count == 2);
    const char *expected[] = {"food:page", "drinks:tea:page"};
    for (size_t i = 0; i < 2; i++) {
        bool found = false;
        for (size_t j = 0; j < 2; j++) {
            Value *item = items->as.sequence.items[j];
            found = found || (item->kind == V_STR && item->as.bytes.length == strlen(expected[i]) &&
                              !memcmp(item->as.bytes.data, expected[i], strlen(expected[i])));
        }
        assert(found);
    }
    assert(vm_worker_service_destroy(service));
    for (size_t i = 0; i < 3; i++) {
        vm_worker_group_destroy(groups[i]);
    }
    /* Compiled source recovery keeps output live after discovery permission closes. */
    VMWorkerGroup *recovery = vm_worker_group_create(&vm, 1, 1, &error);
    service = vm_worker_service_create_configured(&recovery, 1, 1, limits, endpoint ? schemas : NULL, 2);
    assert(service);
    uint8_t grants[] = {VM_SERVICE_SEND, VM_SERVICE_SEND};
    assert(vm_worker_service_prepare(service, 0, grants, 2, &token));
    Value *caps[] = {artifact_endpoint(service, token, 0, endpoint),
                     artifact_endpoint(service, token, 1, endpoint)};
    VMTaskId task =
        vm_worker_group_add(recovery, find_function(&loaded, "recover"), caps, UINT64_MAX, &error);
    assert(task.slot && vm_worker_service_bind(service, token, task));
    assert(vm_worker_group_expect_completion(recovery, task) && vm_worker_group_start(recovery));
    assert(vm_worker_service_restrict(service, token, 0, 0));
    for (size_t turn = 0; !vm_worker_group_done(recovery); turn++) {
        assert(turn < 100 && vm_worker_group_pump(recovery, 0, 1000));
        vm_worker_service_source_poll(service);
        drain(service);
    }
    assert(variant(vm_worker_group_result(recovery, task), "Ok"));
    assert(vm_worker_service_usage(service, 0).messages == 0 &&
           vm_worker_service_usage(service, 1).messages == 1);
    finish(service, recovery, 2);
    release(caps[0]);
    release(caps[1]);
    if (endpoint) vm_schema_handle_release(endpoint);
    free_program(&loaded);
    puts("compiled source worker send/receive: ok");
}
