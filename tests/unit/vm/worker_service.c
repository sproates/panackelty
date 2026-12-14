/* The native service transports typed byte results; application record dispatch
 * and invocation capabilities are intentionally not modelled by these fixtures. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "worker_service.h"

#include <assert.h>
#include <string.h>

static char *parameters[] = {"value"};
static Instruction send_code[] = {{.op = OP_LOAD, .name = "value"},
                                  {.op = OP_CALL, .name = "print", .arity = 1},
                                  {.op = OP_RETURN}};
static Instruction read_code[] = {{.op = OP_LOAD, .name = "value"},
                                  {.op = OP_AWAIT_CALL, .name = "async_fake_read", .arity = 1},
                                  {.op = OP_RETURN}};
static Function functions[] = {
    {.name = "sender", .params = parameters, .param_count = 1, .ins = send_code, .ins_count = 3},
    {.name = "reader",
     .is_async = true,
     .params = parameters,
     .param_count = 1,
     .ins = read_code,
     .ins_count = 3}};
static Program program = {.functions = functions, .count = 2};

static VMTaskId add(VMWorkerGroup *group, bool read, Value *input, uint64_t deadline)
{
    const char *error;
    VMTaskId task = vm_worker_group_add(group, &functions[read ? 1 : 0], &input, deadline, &error);
    assert(task.slot && !error && vm_worker_group_expect_completion(group, task));
    return task;
}

static VMOperationId pending(VMWorkerGroup *group, VMTaskId task)
{
    VMOperationId operation;
    Value *input;
    assert(vm_worker_group_pending(group, task, &operation, &input));
    return operation;
}

static void result_is(VMWorkerGroup *group, VMTaskId task, bool ok, const uint8_t *bytes,
                      size_t length)
{
    Value *result = vm_worker_group_result(group, task);
    assert(result && vm_fake_read_result_valid(result));
    assert(!strcmp(result->as.named.name, ok ? "Ok" : "Error"));
    Value *payload = result->as.named.values[0];
    assert(payload->as.bytes.length == length);
    assert(!length || !memcmp(payload->as.bytes.data, bytes, length));
}

static Value *read_input(void)
{
    Value *input = value_new(V_BOOL);
    assert(input);
    input->as.boolean = false;
    return input;
}

static void typed_delivery_survives_event_pressure_and_lease_release(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *input = read_input();
    VMWorkerGroup *groups[] = {vm_worker_group_create(&vm, 2, 1, &error),
                               vm_worker_group_create(&vm, 2, 1, &error)};
    VMTaskId senders[] = {add(groups[0], false, input, UINT64_MAX),
                          add(groups[0], false, input, UINT64_MAX)};
    VMTaskId readers[] = {add(groups[1], true, input, UINT64_MAX),
                          add(groups[1], true, input, UINT64_MAX)};
    for (size_t i = 0; i < 2; i++) {
        assert(vm_worker_group_start(groups[i]) && vm_worker_group_pump(groups[i], 0, 100));
    }
    VMWorkerQueueLimits limit = {.messages = 2, .buffered = 1, .receivers = 2, .bytes = 4};
    VMWorkerService *service = vm_worker_service_create(groups, 2, 2, &limit, 1);
    assert(service);
    uint8_t first[] = {0, 255, 9}, second[] = {3};
    assert(vm_worker_service_send(service, 0, 0, pending(groups[0], senders[0]), first, 3));
    assert(vm_worker_service_send(service, 0, 0, pending(groups[0], senders[1]), second, 1));
    assert(vm_worker_service_receive(service, 1, 0, pending(groups[1], readers[0])));
    assert(vm_worker_service_receive(service, 1, 0, pending(groups[1], readers[1])));
    assert(!vm_worker_service_destroy(service));
    for (size_t turn = 0; turn < 4; turn++) {
        vm_worker_service_poll(service);
        for (size_t i = 0; i < 2; i++) {
            assert(vm_worker_group_pump(groups[i], 0, 100));
        }
    }
    assert(vm_worker_service_usage(service, 0).bytes == 4);
    size_t sends = 0, receives = 0;
    VMServiceOutcome outcome;
    while (vm_worker_service_next(service, &outcome)) {
        assert(outcome.wake_enqueued && outcome.queue == 0);
        if (outcome.receive) {
            assert(outcome.group == 1 && outcome.status == QUEUE_RECEIVED);
            assert(vm_worker_service_release(service, 0, outcome.message));
            assert(!vm_worker_service_release(service, 0, outcome.message));
            receives++;
        } else {
            assert(outcome.group == 0 && outcome.status == QUEUE_COMMITTED);
            sends++;
        }
    }
    assert(sends == 2 && receives == 2);
    assert(!vm_worker_service_usage(service, 0).bytes);
    /* Delivered language values own copies, independent of released queue leases. */
    result_is(groups[1], readers[0], true, first, 3);
    result_is(groups[1], readers[1], true, second, 1);
    assert(vm_worker_service_destroy(service));
    for (size_t i = 0; i < 2; i++) {
        assert(vm_worker_group_done(groups[i]) && !vm_worker_group_failed(groups[i]));
        vm_worker_group_destroy(groups[i]);
    }
    assert(input->refs == 1);
    release(input);
}

static void stopped_producer_does_not_prevent_sink_drain(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *input = read_input();
    for (size_t mode = 0; mode < 2; mode++) {
        VMWorkerGroup *groups[] = {vm_worker_group_create(&vm, 2, 1, &error),
                                   vm_worker_group_create(&vm, 2, 1, &error)};
        VMTaskId first = add(groups[0], false, input, 1);
        VMTaskId second = add(groups[0], false, input, 1);
        VMTaskId reader = add(groups[1], true, input, UINT64_MAX);
        VMTaskId end = add(groups[1], true, input, UINT64_MAX);
        for (size_t i = 0; i < 2; i++) {
            assert(vm_worker_group_start(groups[i]) && vm_worker_group_pump(groups[i], 0, 100));
        }
        VMWorkerQueueLimits limit = {2, 1, 2, 2};
        VMWorkerService *service = vm_worker_service_create(groups, 2, 2, &limit, 1);
        uint8_t byte = 5;
        assert(vm_worker_service_send(service, 0, 0, pending(groups[0], first), &byte, 1));
        assert(vm_worker_service_send(service, 0, 0, pending(groups[0], second), &byte, 1));
        if (mode) {
            assert(vm_worker_group_pump(groups[0], 1, 0));
        } else {
            vm_worker_group_stop(groups[0]);
        }
        /* Deliberately omit manual polling: service receive supplies the barrier. */
        assert(vm_worker_service_receive(service, 1, 0, pending(groups[1], reader)));
        assert(vm_worker_service_close(service, 0));
        assert(vm_worker_service_receive(service, 1, 0, pending(groups[1], end)));
        for (size_t turn = 0; turn < 3; turn++) {
            vm_worker_service_poll(service);
            assert(vm_worker_group_pump(groups[1], 0, 100));
        }
        result_is(groups[1], reader, true, &byte, 1);
        const char *closed = "worker queue closed";
        result_is(groups[1], end, false, (const uint8_t *)closed, strlen(closed));
        assert(vm_worker_group_done(groups[1]) && !vm_worker_group_failed(groups[1]));
        VMServiceOutcome outcome;
        size_t cancelled = 0, committed = 0, received = 0, closed_count = 0;
        while (vm_worker_service_next(service, &outcome)) {
            if (outcome.status == QUEUE_CANCELLED) {
                cancelled++;
            }
            if (outcome.status == QUEUE_COMMITTED) {
                committed++;
            }
            if (outcome.status == QUEUE_CLOSED) {
                closed_count++;
            }
            if (outcome.status == QUEUE_RECEIVED) {
                received++;
                assert(vm_worker_service_release(service, 0, outcome.message));
            }
        }
        assert(cancelled == 1 && committed == 1 && received == 1 && closed_count == 1);
        assert(vm_worker_service_destroy(service));
        for (size_t i = 0; i < 2; i++) {
            vm_worker_group_destroy(groups[i]);
        }
        assert(input->refs == 1);
    }
    release(input);
}

static void ended_receiver_cannot_consume_later_submission(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *input = read_input();
    VMWorkerGroup *groups[] = {vm_worker_group_create(&vm, 1, 1, &error),
                               vm_worker_group_create(&vm, 1, 1, &error),
                               vm_worker_group_create(&vm, 1, 1, &error)};
    VMTaskId tasks[] = {add(groups[0], true, input, UINT64_MAX),
                        add(groups[1], false, input, UINT64_MAX),
                        add(groups[2], true, input, UINT64_MAX)};
    for (size_t i = 0; i < 3; i++) {
        assert(vm_worker_group_start(groups[i]) && vm_worker_group_pump(groups[i], 0, 100));
    }
    VMWorkerQueueLimits limit = {1, 1, 1, 0};
    VMWorkerService *service = vm_worker_service_create(groups, 3, 1, &limit, 1);
    assert(service && vm_worker_service_receive(service, 0, 0, pending(groups[0], tasks[0])));
    vm_worker_group_stop(groups[0]);
    assert(vm_worker_service_send(service, 1, 0, pending(groups[1], tasks[1]), NULL, 0));
    assert(vm_worker_service_receive(service, 2, 0, pending(groups[2], tasks[2])));
    vm_worker_service_poll(service);
    for (size_t i = 1; i < 3; i++) {
        assert(vm_worker_group_pump(groups[i], 0, 100));
    }
    result_is(groups[2], tasks[2], true, NULL, 0);
    VMServiceOutcome outcome;
    size_t cancelled = 0, received = 0;
    while (vm_worker_service_next(service, &outcome)) {
        if (outcome.status == QUEUE_CANCELLED) {
            cancelled++;
        }
        if (outcome.status == QUEUE_RECEIVED) {
            received++;
            assert(vm_worker_service_release(service, 0, outcome.message));
        }
    }
    assert(cancelled == 1 && received == 1 && vm_worker_service_destroy(service));
    for (size_t i = 0; i < 3; i++) {
        vm_worker_group_destroy(groups[i]);
    }
    assert(input->refs == 1);
    release(input);
}

static void service_limits_abort_and_cancelled_typed_completions_are_accounted(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *input = read_input();
    for (size_t mode = 0; mode < 3; mode++) {
        VMWorkerGroup *groups[] = {vm_worker_group_create(&vm, 1, 1, &error),
                                   vm_worker_group_create(&vm, 1, 1, &error)};
        VMTaskId sender = add(groups[0], false, input, UINT64_MAX);
        VMTaskId reader = add(groups[1], true, input, UINT64_MAX);
        for (size_t i = 0; i < 2; i++) {
            assert(vm_worker_group_start(groups[i]) && vm_worker_group_pump(groups[i], 0, 100));
        }
        VMWorkerQueueLimits limit = {1, 1, 1, 1};
        VMWorkerGroup *duplicates[] = {groups[0], groups[0]};
        assert(!vm_worker_service_create(duplicates, 2, 1, &limit, 1));
        assert(!vm_worker_service_create(groups, 2, SIZE_MAX, &limit, 1));
        VMWorkerQueueLimits invalid = {1, 2, 1, 1};
        assert(!vm_worker_service_create(groups, 2, 1, &invalid, 1));
        VMWorkerService *service = vm_worker_service_create(groups, 2, 1, &limit, 1);
        VMOperationId send_op = pending(groups[0], sender), read_op = pending(groups[1], reader);
        uint8_t byte = 4;
        assert(!vm_worker_service_send(service, 1, 0, send_op, &byte, 1));
        assert(!vm_worker_service_send(service, 0, 1, send_op, &byte, 1));
        assert(!vm_worker_service_receive(service, 0, 0, send_op));
        assert(!vm_worker_service_usage(service, 0).messages);
        if (mode != 0) {
            assert(vm_worker_service_send(service, 0, 0, send_op, &byte, 1));
        }
        if (mode != 2) {
            assert(vm_worker_service_receive(service, 1, 0, read_op));
        }
        if (mode == 1) {
            vm_worker_service_poll(service); /* Typed copy now queued; cancellation wins. */
            vm_worker_group_stop(groups[1]);
        }
        assert(vm_worker_service_abort(service, 0));
        vm_worker_service_poll(service);
        if (mode == 0) {
            assert(vm_worker_group_pump(groups[1], 0, 100));
            const char *aborted = "worker queue aborted";
            result_is(groups[1], reader, false, (const uint8_t *)aborted, strlen(aborted));
            assert(!vm_worker_group_failed(groups[1]));
        }
        for (size_t i = 0; i < 2; i++) {
            vm_worker_group_stop(groups[i]);
        }
        assert(!vm_worker_service_destroy(service));
        VMServiceOutcome outcome;
        VMQueueTicket sent = {0};
        while (vm_worker_service_next(service, &outcome)) {
            if (!outcome.receive) {
                sent = outcome.message;
            }
            if (outcome.status == QUEUE_RECEIVED) {
                assert(mode == 1 && outcome.wake_enqueued);
                assert(vm_worker_service_usage(service, 0).bytes == 1);
                assert(vm_worker_service_release(service, 0, outcome.message));
            }
        }
        if (mode == 2) {
            VMQueueTicket discard;
            assert(!vm_worker_service_destroy(service));
            assert(!vm_worker_service_release(service, 0, sent)); /* Disposition first. */
            assert(vm_worker_service_discarded(service, 0, &discard));
            assert(discard.owner == sent.owner && discard.id == sent.id);
            assert(vm_worker_service_release(service, 0, discard));
            assert(!vm_worker_service_discarded(service, 0, &discard));
        }
        assert(!vm_worker_service_usage(service, 0).messages);
        assert(!vm_worker_service_usage(service, 0).receivers);
        assert(vm_worker_service_destroy(service));
        for (size_t i = 0; i < 2; i++) {
            vm_worker_group_destroy(groups[i]);
        }
        assert(input->refs == 1);
    }
    release(input);
}

static void invocation_permissions_are_task_bound_and_can_only_shrink(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *input = read_input();
    VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error);
    VMTaskId first = add(group, false, input, UINT64_MAX);
    VMTaskId second = add(group, false, input, UINT64_MAX);
    assert(vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
    VMOperationId first_op = pending(group, first), second_op = pending(group, second);
    VMWorkerQueueLimits limits[] = {{1, 1, 1, 1}, {1, 1, 1, 1}};
    VMWorkerService *service = vm_worker_service_create(&group, 1, 1, limits, 2);
    VMWorkerService *foreign = vm_worker_service_create(&group, 1, 1, limits, 2);
    uint8_t grants[] = {VM_SERVICE_SEND, VM_SERVICE_SEND};
    VMServiceInvocation token, refused;
    assert(!vm_worker_service_begin(service, 0, first_op, grants, 1, &refused));
    uint8_t invalid[] = {4, VM_SERVICE_SEND};
    assert(!vm_worker_service_begin(service, 0, first_op, invalid, 2, &refused));
    assert(vm_worker_service_begin(service, 0, first_op, grants, 2, &token));
    assert(
        !vm_worker_service_begin(service, 0, second_op, grants, 2, &refused)); /* fixed capacity */
    uint8_t byte = 6;
    assert(!vm_worker_service_invoke_send(service, token, second_op, 0, &byte, 1));
    assert(!vm_worker_service_invoke_send(foreign, token, first_op, 0, &byte, 1));
    assert(!vm_worker_service_send(service, 0, 0, first_op, &byte, 1)); /* no accidental bypass */
    assert(!vm_worker_service_invoke_receive(service, token, first_op, 0));
    assert(!vm_worker_service_restrict(service, token, 0, VM_SERVICE_SEND | VM_SERVICE_RECEIVE));
    assert(vm_worker_service_restrict(service, token, 0, 0));
    assert(!vm_worker_service_restrict(service, token, 0, VM_SERVICE_SEND));
    assert(!vm_worker_service_invoke_send(service, token, first_op, 0, &byte, 1));
    assert(!vm_worker_service_usage(service, 0).messages);
    /* Closing discovery permission leaves a separately granted output queue usable. */
    assert(vm_worker_service_invoke_send(service, token, first_op, 1, &byte, 1));
    assert(vm_worker_service_end(service, token));
    assert(!vm_worker_service_end(service, token));
    assert(!vm_worker_service_begin(service, 0, first_op, grants, 2,
                                    &refused)); /* old wait retained */
    assert(!vm_worker_service_invoke_send(service, token, second_op, 1, &byte, 1));
    assert(vm_worker_service_destroy(foreign));
    vm_worker_group_stop(group);
    VMServiceOutcome outcome;
    assert(vm_worker_service_next(service, &outcome) && outcome.status == QUEUE_COMMITTED);
    assert(!vm_worker_service_destroy(service));
    assert(vm_worker_service_abort(service, 1));
    VMQueueTicket discard;
    assert(vm_worker_service_discarded(service, 1, &discard));
    assert(discard.id == outcome.message.id);
    assert(vm_worker_service_release(service, 1, discard));
    assert(vm_worker_service_destroy(service));
    vm_worker_group_destroy(group);
    assert(input->refs == 1);
    release(input);
}

static void ending_invocations_cancels_only_uncommitted_transfers(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *input = read_input();
    VMWorkerGroup *groups[] = {vm_worker_group_create(&vm, 2, 1, &error),
                               vm_worker_group_create(&vm, 2, 1, &error)};
    VMTaskId first = add(groups[0], false, input, UINT64_MAX);
    VMTaskId second = add(groups[0], false, input, UINT64_MAX);
    VMTaskId reader = add(groups[1], true, input, UINT64_MAX);
    VMTaskId end = add(groups[1], true, input, UINT64_MAX);
    for (size_t i = 0; i < 2; i++) {
        assert(vm_worker_group_start(groups[i]) && vm_worker_group_pump(groups[i], 0, 100));
    }
    VMWorkerQueueLimits limits = {2, 1, 2, 2};
    VMWorkerService *service = vm_worker_service_create(groups, 2, 2, &limits, 1);
    uint8_t grants[] = {VM_SERVICE_SEND}, byte = 8;
    VMServiceInvocation a, b;
    VMOperationId first_op = pending(groups[0], first), second_op = pending(groups[0], second);
    assert(vm_worker_service_begin(service, 0, first_op, grants, 1, &a));
    assert(vm_worker_service_begin(service, 0, second_op, grants, 1, &b));
    assert(vm_worker_service_invoke_send(service, a, first_op, 0, &byte, 1));
    assert(vm_worker_service_invoke_send(service, b, second_op, 0, &byte, 1));
    assert(vm_worker_service_end(service, b));
    assert(vm_worker_service_end(service, a));
    /* Matching after revocation must not admit b, but a's committed data survives. */
    assert(vm_worker_service_receive(service, 1, 0, pending(groups[1], reader)));
    assert(vm_worker_service_close(service, 0));
    assert(vm_worker_service_receive(service, 1, 0, pending(groups[1], end)));
    for (size_t turn = 0; turn < 3; turn++) {
        vm_worker_service_poll(service);
        for (size_t i = 0; i < 2; i++) {
            assert(vm_worker_group_pump(groups[i], 0, 100));
        }
    }
    result_is(groups[1], reader, true, &byte, 1);
    const char *closed = "worker queue closed";
    result_is(groups[1], end, false, (const uint8_t *)closed, strlen(closed));
    VMServiceOutcome outcome;
    size_t cancelled = 0, committed = 0, received = 0;
    while (vm_worker_service_next(service, &outcome)) {
        if (outcome.status == QUEUE_CANCELLED) {
            cancelled++;
        }
        if (outcome.status == QUEUE_COMMITTED) {
            committed++;
        }
        if (outcome.status == QUEUE_RECEIVED) {
            received++;
            assert(vm_worker_service_release(service, 0, outcome.message));
        }
    }
    assert(cancelled == 1 && committed == 1 && received == 1);
    assert(vm_worker_service_destroy(service));
    for (size_t i = 0; i < 2; i++) {
        vm_worker_group_destroy(groups[i]);
    }
    assert(input->refs == 1);
    release(input);
}

static void revoked_receive_does_not_consume_later_data(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *input = read_input();
    VMWorkerGroup *groups[] = {vm_worker_group_create(&vm, 1, 1, &error),
                               vm_worker_group_create(&vm, 1, 1, &error)};
    VMTaskId reader = add(groups[0], true, input, UINT64_MAX);
    VMTaskId sender = add(groups[1], false, input, UINT64_MAX);
    for (size_t i = 0; i < 2; i++) {
        assert(vm_worker_group_start(groups[i]) && vm_worker_group_pump(groups[i], 0, 100));
    }
    VMWorkerQueueLimits limits = {1, 1, 1, 1};
    VMWorkerService *service = vm_worker_service_create(groups, 2, 1, &limits, 1);
    uint8_t grants[] = {VM_SERVICE_RECEIVE}, byte = 9;
    VMServiceInvocation token;
    VMOperationId read_op = pending(groups[0], reader);
    assert(vm_worker_service_begin(service, 0, read_op, grants, 1, &token));
    assert(vm_worker_service_invoke_receive(service, token, read_op, 0));
    assert(vm_worker_service_restrict(service, token, 0, 0));
    assert(vm_worker_service_send(service, 1, 0, pending(groups[1], sender), &byte, 1));
    vm_worker_service_poll(service);
    for (size_t i = 0; i < 2; i++) {
        assert(vm_worker_group_pump(groups[i], 0, 100));
    }
    const char *cancelled = "worker queue wait cancelled";
    result_is(groups[0], reader, false, (const uint8_t *)cancelled, strlen(cancelled));
    assert(!vm_worker_group_failed(groups[0]));
    vm_worker_service_poll(service); /* Terminal completion automatically expires token. */
    assert(!vm_worker_service_end(service, token));
    VMServiceOutcome outcome;
    size_t received = 0;
    while (vm_worker_service_next(service, &outcome)) {
        if (outcome.status == QUEUE_RECEIVED) {
            received++;
        }
    }
    assert(!received && vm_worker_service_usage(service, 0).buffered == 1);
    assert(vm_worker_service_abort(service, 0));
    VMQueueTicket discard;
    assert(vm_worker_service_discarded(service, 0, &discard));
    assert(vm_worker_service_release(service, 0, discard));
    assert(vm_worker_service_destroy(service));
    for (size_t i = 0; i < 2; i++) {
        vm_worker_group_destroy(groups[i]);
    }
    assert(input->refs == 1);
    release(input);
}

static void invocation_generations_expire_across_worker_reuse(void)
{
    Instruction loop[] = {{.op = OP_LOAD, .name = "value"},
                          {.op = OP_CALL, .name = "print", .arity = 1},
                          {.op = OP_STORE, .name = "ignored"},
                          {.op = OP_JUMP, .target = 0}};
    Function function = {
        .name = "loop", .params = parameters, .param_count = 1, .ins = loop, .ins_count = 4};
    Program repeated = {.functions = &function, .count = 1};
    VM vm = {.program = &repeated};
    const char *error;
    Value *input = read_input();
    VMWorkerGroup *group = vm_worker_group_create(&vm, 1, 1, &error);
    VMTaskId task = vm_worker_group_add(group, &function, &input, UINT64_MAX, &error);
    assert(task.slot && vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
    VMWorkerQueueLimits limits = {1, 1, 1, 0};
    VMWorkerService *service = vm_worker_service_create(&group, 1, 1, &limits, 1);
    uint8_t grants[] = {VM_SERVICE_SEND};
    VMServiceInvocation previous = {0};
    for (size_t i = 0; i < 200; i++) {
        VMOperationId operation = pending(group, task);
        VMServiceInvocation token;
        assert(vm_worker_service_begin(service, 0, operation, grants, 1, &token));
        assert(token.generation > previous.generation);
        assert(!vm_worker_service_invoke_send(service, previous, operation, 0, NULL, 0));
        assert(!vm_worker_service_destroy(service));
        assert(vm_worker_service_end(service, token));
        assert(!vm_worker_service_invoke_send(service, token, operation, 0, NULL, 0));
        /* Trusted owner advances to the next native invocation without a transfer. */
        assert(vm_worker_group_complete(group, operation, NULL));
        assert(vm_worker_group_pump(group, 0, 100));
        previous = token;
    }
    VMServiceInvocation active;
    assert(vm_worker_service_begin(service, 0, pending(group, task), grants, 1, &active));
    vm_worker_group_stop(group);
    vm_worker_service_poll(service);
    assert(!vm_worker_service_restrict(service, active, 0, 0));
    assert(vm_worker_service_destroy(service));
    vm_worker_group_destroy(group);
    assert(input->refs == 1);
    release(input);
}

static void invocation_expiry_preserves_committed_receive_and_rejects_deadlines(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *input = read_input();
    for (size_t mode = 0; mode < 2; mode++) {
        VMWorkerGroup *groups[] = {vm_worker_group_create(&vm, 1, 1, &error),
                                   vm_worker_group_create(&vm, 1, 1, &error)};
        VMTaskId reader = add(groups[0], true, input, 1);
        VMTaskId sender = add(groups[1], false, input, UINT64_MAX);
        for (size_t i = 0; i < 2; i++) {
            assert(vm_worker_group_start(groups[i]) && vm_worker_group_pump(groups[i], 0, 100));
        }
        VMWorkerQueueLimits limits = {1, 1, 1, 1};
        VMWorkerService *service = vm_worker_service_create(groups, 2, 1, &limits, 1);
        uint8_t grants[] = {VM_SERVICE_RECEIVE}, byte = 2;
        VMServiceInvocation token;
        VMOperationId operation = pending(groups[0], reader);
        assert(vm_worker_service_begin(service, 0, operation, grants, 1, &token));
        if (mode == 0) {
            assert(vm_worker_service_send(service, 1, 0, pending(groups[1], sender), &byte, 1));
            assert(vm_worker_service_invoke_receive(service, token, operation, 0));
            assert(vm_worker_service_end(service, token));
            assert(vm_worker_group_pump(groups[0], 0, 100));
            result_is(groups[0], reader, true, &byte, 1);
        } else {
            assert(vm_worker_group_pump(groups[0], 1, 0));
        }
        assert(!vm_worker_service_invoke_receive(service, token, operation, 0));
        for (size_t i = 0; i < 2; i++) {
            vm_worker_group_stop(groups[i]);
        }
        VMServiceOutcome outcome;
        size_t received = 0;
        while (vm_worker_service_next(service, &outcome)) {
            if (outcome.status == QUEUE_RECEIVED) {
                received++;
                assert(vm_worker_service_release(service, 0, outcome.message));
            }
        }
        assert(received == (mode == 0 ? 1 : 0));
        assert(vm_worker_service_destroy(service));
        for (size_t i = 0; i < 2; i++) {
            vm_worker_group_destroy(groups[i]);
        }
        assert(input->refs == 1);
    }
    release(input);
}


static void native_snapshot_service(void)
{
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
        {SCHEMA_ENDPOINT, 0, VM_SCHEMA_CLOSED, 1, 1},
        {SCHEMA_ENDPOINT, 0, VM_SCHEMA_CLOSED, 0, 1}};
    uint32_t arguments[] = {0, 1};
    VMSchemaInput schema = {.types = types, .type_count = 4, .arguments = arguments, .argument_count = 2};
    VMSchemaStatus status;
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    VMSchemaOwner *owner = vm_schema_owner_create(budget, &schema, &status);
    VMSchemaHandle *type = NULL;
    assert(owner && vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &type) == SCHEMA_OK);
    VMSchemaHandle *endpoint_type = NULL, *wrong_endpoint = NULL;
    assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &endpoint_type) == SCHEMA_OK);
    assert(vm_schema_resolve(owner, 3, VM_SCHEMA_CLOSED, NULL, 0, &wrong_endpoint) == SCHEMA_OK);
    VM vm = {.program = &program};
    const char *error;
    Value *input = read_input(), *text = value_data(V_STR, (const uint8_t *)"retained", 8);
    Value *array = value_sequence(V_ARRAY, &text, 1);
    assert(array);
    for (size_t stop = 0; stop < 2; stop++) {
        VMWorkerGroup *groups[] = {vm_worker_group_create(&vm, 2, 1, &error),
                                   vm_worker_group_create(&vm, 1, 1, &error)};
        VMTaskId first = add(groups[0], false, input, UINT64_MAX);
        VMTaskId second = add(groups[0], false, input, UINT64_MAX);
        VMTaskId reader = add(groups[1], false, input, UINT64_MAX);
        for (size_t i = 0; i < 2; i++) {
            assert(vm_worker_group_start(groups[i]) && vm_worker_group_pump(groups[i], 0, 100));
        }
        VMWorkerQueueLimits limits[] = {{2, 1, 1, 4096}, {1, 1, 1, 4}};
        VMWorkerQueueSchema schemas[] = {{type, 16, 128}, {0}};
        VMWorkerService *service = vm_worker_service_create_configured(groups, 2, 2, limits, schemas, 2);
        assert(service);
        VMOperationId a = pending(groups[0], first), b = pending(groups[0], second);
        VMOperationId r = pending(groups[1], reader);
        uint8_t grants[] = {VM_SERVICE_SEND, 0};
        VMServiceInvocation invocation;
        assert(vm_worker_service_begin(service, 0, a, grants, 2, &invocation));
        assert(!vm_worker_service_endpoint(service, invocation, 0));
        assert(!vm_worker_service_endpoint_typed(service, invocation, 0, wrong_endpoint));
        assert(!vm_worker_service_endpoint_typed(service, invocation, 1, endpoint_type));
        assert(!vm_worker_service_endpoint_typed(service, invocation, 0, type));
        Value *typed_endpoint = vm_worker_service_endpoint_typed(service, invocation, 0, endpoint_type);
        assert(typed_endpoint && value_schema(typed_endpoint) == endpoint_type);
        bool matches = false;
        assert(vm_schema_runtime_check(endpoint_type, typed_endpoint, &matches) == SCHEMA_OK && matches);
        assert(!vm_worker_service_send_value(service, 0, 0, a, array));
        assert(!vm_worker_service_invoke_send_value(service, invocation, b, 0, array));
        assert(!vm_worker_service_invoke_receive_value(service, invocation, a, 0));
        assert(!vm_worker_service_invoke_send_value(service, invocation, a, 1, array));
        assert(!vm_worker_service_invoke_send(service, invocation, a, 0, (const uint8_t *)"x", 1));
        assert(vm_worker_service_invoke_send_value(service, invocation, a, 0, array));
        assert(!vm_worker_service_invoke_send_value(service, invocation, a, 0, array));
        assert(vm_worker_service_send_value(service, 0, 0, b, array));
        assert(array->refs == 1 && text->refs == 2);
        size_t charge = vm_worker_service_usage(service, 0).bytes;
        assert(charge && vm_worker_service_usage(service, 0).messages == 2);
        if (stop) vm_worker_group_stop(groups[0]);
        else assert(vm_worker_service_end(service, invocation));
        /* Stop must cancel the second, pending send before matching the reader.
         * Ending the first invocation must preserve its already committed send. */
        assert(vm_worker_service_receive_value(service, 1, 0, r));
        assert(vm_worker_service_abort(service, 0));
        for (size_t turn = 0; turn < 4; turn++) {
            vm_worker_service_poll(service);
            for (size_t i = 0; i < 2; i++) assert(vm_worker_group_pump(groups[i], 0, 100));
        }
        VMServiceOutcome outcome;
        Value *escaped = NULL;
        size_t sends = 0, receives = 0;
        while (vm_worker_service_next(service, &outcome)) {
            if (outcome.receive) {
                Value *copy = NULL;
                assert(outcome.status == QUEUE_RECEIVED);
                assert(vm_worker_service_value(service, 0, outcome.message, &copy));
                assert(copy != array && value_equal(copy, array) == VALUE_EQUAL);
                escaped = retain(copy->as.sequence.items[0]);
                assert(vm_worker_service_release(service, 0, outcome.message));
                receives++;
            } else {
                if (outcome.operation.task.slot == a.task.slot) {
                    assert(outcome.status == QUEUE_COMMITTED);
                } else {
                    assert(outcome.operation.task.slot == b.task.slot);
                    assert(outcome.status == (stop ? QUEUE_CANCELLED : QUEUE_COMMITTED));
                }
                sends++;
            }
        }
        VMQueueTicket discarded;
        size_t discarded_count = 0;
        while (vm_worker_service_discarded(service, 0, &discarded)) {
            assert(vm_worker_service_release(service, 0, discarded));
            discarded_count++;
        }
        assert(discarded_count == (stop ? 0 : 1));
        assert(sends == 2 && receives == 1 && escaped);
        assert(!vm_worker_service_endpoint_typed(service, invocation, 0, endpoint_type));
        release(typed_endpoint);
        assert(!vm_worker_service_usage(service, 0).messages);
        assert(vm_worker_service_usage(service, 0).bytes > 0);
        assert(vm_worker_service_destroy(service));
        assert(escaped->as.bytes.length == 8 && !memcmp(escaped->as.bytes.data, "retained", 8));
        release(escaped);
        for (size_t i = 0; i < 2; i++) vm_worker_group_destroy(groups[i]);
    }
    /* A successful wake occupies the one-event ring before rejection is ready.
     * Both outcomes must survive backpressure, including the rejecting task trap. */
    for (size_t quota = 0; quota < 2; quota++) {
        VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error);
        VMTaskId first = add(group, false, input, UINT64_MAX);
        VMTaskId rejected = add(group, false, input, UINT64_MAX);
        assert(vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
        VMWorkerQueueLimits limit = {2, 2, 1, 4096};
        VMWorkerQueueSchema config = {type, 16, 128};
        VMWorkerService *service = vm_worker_service_create_configured(&group, 1, 2, &limit, &config, 1);
        assert(service);
        uint8_t large[4096] = {0};
        Value *large_text = value_data(V_STR, large, sizeof(large));
        Value *large_array = value_sequence(V_ARRAY, &large_text, 1);
        Value *bad = quota ? large_array : text;
        size_t refs = bad->refs;
        assert(vm_worker_service_send_value(service, 0, 0, pending(group, first), array));
        size_t charge = vm_worker_service_usage(service, 0).bytes;
        assert(vm_worker_service_send_value(service, 0, 0, pending(group, rejected), bad));
        assert(bad->refs == refs && vm_worker_service_usage(service, 0).bytes == charge);
        assert(vm_worker_service_usage(service, 0).messages == 1);
        for (size_t turn = 0; turn < 4; turn++) {
            vm_worker_service_poll(service);
            assert(vm_worker_group_pump(group, 0, 100));
        }
        VMServiceOutcome outcome;
        size_t committed = 0, failures = 0;
        while (vm_worker_service_next(service, &outcome)) {
            assert(outcome.wake_enqueued && !outcome.receive);
            if (outcome.operation.task.slot == first.slot) {
                assert(outcome.status == QUEUE_COMMITTED); committed++;
            } else {
                assert(outcome.operation.task.slot == rejected.slot);
                assert(outcome.status == (quota ? QUEUE_LIMIT : QUEUE_INVALID));
                assert(!outcome.message.id); failures++;
            }
        }
        assert(committed == 1 && failures == 1);
        assert(vm_worker_group_status(group, first) == TASK_COMPLETED);
        assert(vm_worker_group_status(group, rejected) == TASK_TRAPPED);
        assert(vm_worker_service_abort(service, 0));
        VMQueueTicket discarded;
        assert(vm_worker_service_discarded(service, 0, &discarded));
        assert(vm_worker_service_release(service, 0, discarded));
        assert(!vm_worker_service_discarded(service, 0, &discarded));
        assert(!vm_worker_service_usage(service, 0).bytes);
        assert(vm_worker_service_destroy(service));
        vm_worker_group_destroy(group);
        release(large_array); release(large_text);
    }
    release(array); release(text); release(input);
    vm_schema_handle_release(endpoint_type); vm_schema_handle_release(wrong_endpoint);
    vm_schema_handle_release(type); vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

void worker_service_contracts(void)
{
    native_snapshot_service();
    invocation_expiry_preserves_committed_receive_and_rejects_deadlines();
    invocation_permissions_are_task_bound_and_can_only_shrink();
    ending_invocations_cancels_only_uncommitted_transfers();
    revoked_receive_does_not_consume_later_data();
    invocation_generations_expire_across_worker_reuse();
    service_limits_abort_and_cancelled_typed_completions_are_accounted();
    typed_delivery_survives_event_pressure_and_lease_release();
    stopped_producer_does_not_prevent_sink_drain();
    ended_receiver_cannot_consume_later_submission();
}
