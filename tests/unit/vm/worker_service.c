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

void worker_service_contracts(void)
{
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
