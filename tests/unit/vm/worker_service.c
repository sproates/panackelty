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

void worker_service_contracts(void)
{
    service_limits_abort_and_cancelled_typed_completions_are_accounted();
    typed_delivery_survives_event_pressure_and_lease_release();
    stopped_producer_does_not_prevent_sink_drain();
    ended_receiver_cannot_consume_later_submission();
}
