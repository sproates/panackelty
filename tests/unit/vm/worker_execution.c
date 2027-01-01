#include "platform.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "worker_group.h"
#include "worker_queue.h"
#include "worker_wait.h"

#include <assert.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static char *parameters[] = {"value"};
static Instruction wait_code[] = {{.op = OP_LOAD, .name = "value"},
                                  {.op = OP_CALL, .name = "print", .arity = 1},
                                  {.op = OP_RETURN}};
static Instruction return_code[] = {{.op = OP_LOAD, .name = "value"}, {.op = OP_RETURN}};
static Instruction trap_code[] = {{.op = OP_MATCH_FAIL}};
static Instruction exit_code[] = {{.op = OP_LOAD, .name = "value"},
                                  {.op = OP_CALL, .name = "process_exit", .arity = 1}};
static Instruction loop_code[] = {{.op = OP_JUMP, .target = 0}};
static Function functions[] = {
    {.name = "waiting", .params = parameters, .param_count = 1, .ins = wait_code, .ins_count = 3},
    {.name = "returning",
     .params = parameters,
     .param_count = 1,
     .ins = return_code,
     .ins_count = 2},
    {.name = "trapping", .params = parameters, .param_count = 1, .ins = trap_code, .ins_count = 1},
    {.name = "looping", .params = parameters, .param_count = 1, .ins = loop_code, .ins_count = 1},
    {.name = "exiting", .params = parameters, .param_count = 1, .ins = exit_code, .ins_count = 2}};
static Program program = {.functions = functions, .count = 5};

static void supervision_retains_outcomes_and_preserves_the_caller(void)
{
    VM vm = {.program = &program};
    const char *error;
    assert(!vm_worker_group_create(&vm, 0, 1, &error) && error);
    assert(!vm_worker_group_create(&vm, SIZE_MAX, 1, &error) && error);
    assert(!vm_worker_group_create(&vm, 1, 0, &error) && error);
    Value *value = value_size(42);
    for (size_t mode = 0; mode < 6; mode++) {
        VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error);
        assert(group && !error && !vm_worker_group_start(group));
        size_t target = mode == 0 ? 0 : mode == 1 ? 1 : mode == 2 ? 2 : mode == 5 ? 4 : 3;
        VMTaskId first = vm_worker_group_add(group, &functions[target], &value,
                                             mode == 3 ? 2 : UINT64_MAX, &error);
        VMTaskId second = vm_worker_group_add(group, &functions[0], &value, UINT64_MAX, &error);
        assert(first.slot && second.slot);
        assert(!vm_worker_group_pump(group, 0, 100));
        if (mode == 0) {
            assert(vm_worker_group_expect_completion(group, first));
        }
        assert(vm_worker_group_start(group) && !vm_worker_group_start(group));
        assert(!vm_worker_group_add(group, &functions[0], &value, UINT64_MAX, &error).slot);
        assert(vm_worker_group_pump(group, 0, 100));
        if (mode == 0) {
            VMOperationId operation;
            Value *input;
            assert(vm_worker_group_pending(group, first, &operation, &input) && input == value);
            assert(vm_worker_group_complete(group, operation, NULL));
            assert(!vm_worker_group_complete(group, operation, NULL));
            assert(vm_worker_group_pump(group, 1, 100));
            VMWorkerOutcome outcome;
            assert(vm_worker_group_next(group, &outcome) && outcome.reason == WORKER_EXPECTED);
            assert(vm_worker_group_result(group, first)->kind == V_VOID);
            assert(!vm_worker_group_failed(group) && !vm_worker_group_done(group));
            vm_worker_group_stop(group);
            assert(vm_worker_group_done(group) && !vm_worker_group_failed(group));
            assert(vm_worker_group_next(group, &outcome) && outcome.reason == WORKER_STOPPED);
            assert(!vm_worker_group_next(group, &outcome));
            assert(!vm_worker_group_complete(group, operation, NULL));
        } else if (mode == 4) {
            vm_worker_group_stop(group);
            vm_worker_group_stop(group);
            assert(vm_worker_group_done(group) && !vm_worker_group_failed(group));
        } else {
            if (mode == 3) {
                assert(vm_worker_group_pump(group, 2, 100));
            }
            assert(vm_worker_group_failed(group) && vm_worker_group_done(group));
            VMWorkerOutcome outcome;
            assert(vm_worker_group_next(group, &outcome) && outcome.task.slot == first.slot);
            assert(outcome.reason == (mode == 1 ? WORKER_PREMATURE_RETURN : WORKER_FAILED));
            if (mode == 5) {
                assert(outcome.status == TASK_EXITED && outcome.exit_status == 42);
            }
            assert(vm_worker_group_next(group, &outcome) && outcome.reason == WORKER_STOPPED);
            assert(!vm_worker_group_next(group, &outcome));
        }
        /* Host caller survives each outcome and retains its original VM/value. */
        assert(vm.program == &program && !vm.error);
        vm_worker_group_destroy(group);
        assert(value->refs == 1);
    }
    release(value);
}

static void unchanged_collection_then_stop_reports_new_outcomes(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *value = value_size(7);
    VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error);
    assert(group && !error);
    VMTaskId first = vm_worker_group_add(group, &functions[1], &value, UINT64_MAX, &error);
    VMTaskId second = vm_worker_group_add(group, &functions[0], &value, UINT64_MAX, &error);
    assert(first.slot && second.slot && vm_worker_group_expect_completion(group, first));
    assert(vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
    VMWorkerOutcome outcome;
    assert(vm_worker_group_next(group, &outcome) && outcome.task.slot == first.slot);
    assert(outcome.reason == WORKER_EXPECTED && outcome.status == TASK_COMPLETED);
    assert(vm_worker_group_pump(group, 0, 0) && !vm_worker_group_next(group, &outcome));
    assert(!vm_worker_group_done(group) && !vm_worker_group_failed(group));
    vm_worker_group_stop(group);
    vm_worker_group_stop(group);
    assert(vm_worker_group_done(group) && !vm_worker_group_failed(group));
    assert(vm_worker_group_next(group, &outcome) && outcome.task.slot == second.slot);
    assert(outcome.reason == WORKER_STOPPED && outcome.status == TASK_CANCELLED);
    assert(!vm_worker_group_next(group, &outcome));
    vm_worker_group_destroy(group);
    assert(value->refs == 1);
    release(value);
}

static void failure_prevents_further_sibling_dispatch(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *value = value_size(19);
    for (size_t mode = 0; mode < 4; mode++) {
        VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error);
        assert(group && !error);
        size_t target = mode == 0 ? 2 : mode == 1 ? 0 : mode == 2 ? 3 : 1;
        VMTaskId first = vm_worker_group_add(group, &functions[target], &value,
                                             mode == 2 ? 1 : UINT64_MAX, &error);
        VMTaskId sibling = vm_worker_group_add(group, &functions[1], &value, UINT64_MAX, &error);
        assert(first.slot && sibling.slot);
        assert(vm_worker_group_expect_completion(group, sibling));
        assert(vm_worker_group_start(group));
        if (mode == 1) {
            /* First LOAD, sibling LOAD, first pending print: sibling RETURN is
             * still runnable when the error completion arrives. */
            assert(vm_worker_group_pump(group, 0, 3));
            VMOperationId operation;
            Value *input;
            assert(vm_worker_group_pending(group, first, &operation, &input));
            assert(vm_worker_group_complete(group, operation, "worker failed"));
        }
        assert(vm_worker_group_pump(group, 1, 10000));
        assert(vm_worker_group_failed(group) && vm_worker_group_done(group));
        VMWorkerOutcome outcome;
        assert(vm_worker_group_next(group, &outcome) && outcome.task.slot == first.slot);
        assert(outcome.reason == (mode == 3 ? WORKER_PREMATURE_RETURN : WORKER_FAILED));
        assert(vm_worker_group_next(group, &outcome) && outcome.task.slot == sibling.slot);
        assert(outcome.reason == WORKER_STOPPED);
        assert(vm_worker_group_result(group, sibling) == NULL);
        vm_worker_group_destroy(group);
        assert(value->refs == 1);
    }
    release(value);
}

static void failure_and_idle_waits_do_not_consume_the_remaining_budget(void)
{
    pid_t child = fork();
    assert(child >= 0);
    if (child == 0) {
        alarm(5);
        VM vm = {.program = &program};
        const char *error;
        Value *value = value_size(9);
        for (size_t mode = 0; mode < 2; mode++) {
            VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error);
            assert(group && !error);
            VMTaskId first =
                vm_worker_group_add(group, &functions[mode ? 0 : 2], &value, UINT64_MAX, &error);
            VMTaskId second =
                vm_worker_group_add(group, &functions[mode ? 0 : 3], &value, UINT64_MAX, &error);
            assert(first.slot && second.slot && vm_worker_group_start(group));
            assert(vm_worker_group_pump(group, 0, SIZE_MAX));
            if (mode == 0) {
                assert(vm_worker_group_failed(group) && vm_worker_group_done(group));
            } else {
                assert(!vm_worker_group_failed(group) && !vm_worker_group_done(group));
                VMOperationId operation;
                Value *input;
                assert(vm_worker_group_pending(group, first, &operation, &input));
                assert(vm_worker_group_pending(group, second, &operation, &input));
            }
            vm_worker_group_stop(group);
            vm_worker_group_destroy(group);
            assert(value->refs == 1);
        }
        release(value);
        _exit(0);
    }
    int status;
    assert(waitpid(child, &status, 0) == child);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
}

static VMQueueTicket receive_message(VMWorkerQueue *queue)
{
    VMQueueTicket receiver, message;
    assert(vm_worker_queue_receive(queue, &receiver) == QUEUE_RECEIVED);
    assert(vm_worker_queue_receive_status(queue, receiver, &message) == QUEUE_RECEIVED);
    assert(!vm_worker_queue_cancel_receive(queue, receiver));
    assert(vm_worker_queue_finish_receive(queue, receiver));
    return message;
}

static void queues_preserve_fifo_bytes_and_aliases(void)
{
    VMWorkerQueue *queue = vm_worker_queue_create(3, 1, 2, 6);
    assert(queue);
    uint8_t source[] = {1, 2, 3};
    VMQueueTicket first, second, third;
    assert(vm_worker_queue_send(queue, source, 3, &first) == QUEUE_COMMITTED);
    source[0] = 9;
    assert(vm_worker_queue_send(queue, source, 3, &second) == QUEUE_PENDING);
    assert(vm_worker_queue_send(queue, source, 1, &third) == QUEUE_LIMIT && !third.id);
    assert(!vm_worker_queue_finish_send(queue, second));
    assert(!vm_worker_queue_cancel_send(queue, first));
    VMQueueTicket message = receive_message(queue);
    assert(message.id == first.id);
    const uint8_t *bytes;
    size_t length;
    assert(vm_worker_queue_data(queue, message, &bytes, &length) && length == 3 && bytes[0] == 1);
    assert(vm_worker_queue_usage(queue).bytes == 6);
    assert(vm_worker_queue_send_status(queue, second) == QUEUE_COMMITTED);
    assert(vm_worker_queue_finish_send(queue, first));
    assert(vm_worker_queue_usage(queue).bytes == 6); /* Sender acknowledgement is not release. */
    assert(vm_worker_queue_release(queue, message));
    assert(!vm_worker_queue_release(queue, message));
    assert(vm_worker_queue_usage(queue).bytes == 3);
    assert(vm_worker_queue_send_status(queue, first) == QUEUE_INVALID);
    message = receive_message(queue);
    assert(message.id == second.id);
    assert(vm_worker_queue_data(queue, message, &bytes, &length) && bytes[0] == 9);
    assert(vm_worker_queue_release(queue, message));
    assert(vm_worker_queue_send_status(queue, second) ==
           QUEUE_COMMITTED); /* Lost sender ack is retained. */
    assert(vm_worker_queue_finish_send(queue, second));
    assert(vm_worker_queue_usage(queue).messages == 0 && vm_worker_queue_usage(queue).bytes == 0);
    for (size_t i = 0; i < 500; i++) {
        assert(vm_worker_queue_send(queue, source, 3, &third) == QUEUE_COMMITTED);
        assert(third.id != first.id && !vm_worker_queue_finish_send(queue, first));
        message = receive_message(queue);
        assert(vm_worker_queue_release(queue, message));
        assert(vm_worker_queue_finish_send(queue, third));
    }
    vm_worker_queue_destroy(queue);
}

static void waiting_receivers_cancel_without_consuming_messages(void)
{
    VMWorkerQueue *queue = vm_worker_queue_create(2, 1, 2, 4);
    VMWorkerQueue *other = vm_worker_queue_create(1, 1, 1, 1);
    VMQueueTicket cancelled, waiting, full, sent, message;
    assert(vm_worker_queue_receive(queue, &cancelled) == QUEUE_PENDING);
    assert(vm_worker_queue_receive(queue, &waiting) == QUEUE_PENDING);
    assert(vm_worker_queue_receive(queue, &full) == QUEUE_LIMIT);
    assert(!vm_worker_queue_cancel_receive(other, cancelled));
    assert(vm_worker_queue_cancel_receive(queue, cancelled));
    assert(!vm_worker_queue_cancel_receive(queue, cancelled));
    uint8_t byte = 7;
    assert(vm_worker_queue_send(queue, &byte, 1, &sent) == QUEUE_COMMITTED);
    assert(vm_worker_queue_receive_status(queue, waiting, &message) == QUEUE_RECEIVED);
    assert(message.id == sent.id);
    assert(vm_worker_queue_receive_status(queue, cancelled, NULL) == QUEUE_CANCELLED);
    assert(vm_worker_queue_finish_receive(queue, cancelled));
    assert(vm_worker_queue_finish_receive(queue, waiting));
    assert(vm_worker_queue_finish_send(queue, sent));
    assert(vm_worker_queue_release(queue, message));
    assert(vm_worker_queue_usage(queue).receivers == 0);
    vm_worker_queue_destroy(queue);
    vm_worker_queue_destroy(other);
}

static void close_drains_committed_messages_and_abort_reconciles_discards(void)
{
    for (size_t mode = 0; mode < 2; mode++) {
        VMWorkerQueue *queue = vm_worker_queue_create(3, 1, 2, 8);
        VMQueueTicket first, pending, discard, receiver, received;
        uint8_t byte = 3;
        assert(vm_worker_queue_send(queue, &byte, 1, &first) == QUEUE_COMMITTED);
        assert(vm_worker_queue_send(queue, &byte, 1, &pending) == QUEUE_PENDING);
        if (mode == 0) {
            vm_worker_queue_close(queue);
            vm_worker_queue_close(queue);
            assert(vm_worker_queue_send_status(queue, pending) == QUEUE_CLOSED);
            received = receive_message(queue);
            assert(received.id == first.id && vm_worker_queue_release(queue, received));
            assert(vm_worker_queue_receive(queue, &receiver) == QUEUE_CLOSED);
        } else {
            vm_worker_queue_abort(queue);
            vm_worker_queue_abort(queue);
            assert(vm_worker_queue_send_status(queue, pending) == QUEUE_ABORTED);
            assert(vm_worker_queue_send_status(queue, first) == QUEUE_COMMITTED);
            assert(vm_worker_queue_usage(queue).bytes == 1);
            assert(!vm_worker_queue_release(queue, first));
            assert(vm_worker_queue_discarded(queue, &discard) && discard.id == first.id);
            assert(!vm_worker_queue_discarded(queue, &received));
            const uint8_t *bytes;
            size_t length;
            assert(vm_worker_queue_data(queue, discard, &bytes, &length) && length == 1 &&
                   *bytes == 3);
            assert(vm_worker_queue_release(queue, discard));
            assert(vm_worker_queue_receive(queue, &receiver) == QUEUE_ABORTED);
        }
        assert(vm_worker_queue_finish_receive(queue, receiver));
        assert(vm_worker_queue_finish_send(queue, first));
        assert(vm_worker_queue_finish_send(queue, pending));
        assert(vm_worker_queue_usage(queue).messages == 0 &&
               vm_worker_queue_usage(queue).bytes == 0);
        assert(vm_worker_queue_send(queue, &byte, 1, &first) ==
               (mode ? QUEUE_ABORTED : QUEUE_CLOSED));
        vm_worker_queue_destroy(queue);
    }
}

static void cancelling_sends_and_received_leases_have_distinct_commit_boundaries(void)
{
    VMWorkerQueue *queue = vm_worker_queue_create(2, 1, 1, 4);
    uint8_t bytes[] = {4, 5};
    VMQueueTicket first, pending, message, receiver;
    assert(vm_worker_queue_send(queue, bytes, 2, &first) == QUEUE_COMMITTED);
    assert(vm_worker_queue_send(queue, bytes, 2, &pending) == QUEUE_PENDING);
    assert(vm_worker_queue_cancel_send(queue, pending));
    assert(vm_worker_queue_send_status(queue, pending) == QUEUE_CANCELLED);
    assert(vm_worker_queue_usage(queue).bytes == 2);
    assert(vm_worker_queue_finish_send(queue, pending));
    message = receive_message(queue);
    vm_worker_queue_abort(queue);
    const uint8_t *data;
    size_t length;
    assert(vm_worker_queue_data(queue, message, &data, &length) && length == 2 && data[1] == 5);
    assert(!vm_worker_queue_discarded(queue, &receiver)); /* Already transferred. */
    assert(vm_worker_queue_release(queue, message));
    assert(vm_worker_queue_finish_send(queue, first));
    vm_worker_queue_destroy(queue);
    queue = vm_worker_queue_create(1, 1, 1, 0);
    assert(queue && vm_worker_queue_send(queue, NULL, 0, &first) == QUEUE_COMMITTED);
    message = receive_message(queue);
    assert(vm_worker_queue_data(queue, message, &data, &length) && length == 0);
    assert(vm_worker_queue_release(queue, message));
    assert(vm_worker_queue_finish_send(queue, first));
    vm_worker_queue_destroy(queue);
    assert(!vm_worker_queue_create(0, 1, 1, 1));
    assert(!vm_worker_queue_create(1, 2, 1, 1));
    assert(!vm_worker_queue_create(SIZE_MAX, 1, 1, 1));
    assert(!vm_worker_queue_create(1, 1, SIZE_MAX, 1));
}

static void queue_waits_retry_full_event_rings_without_repeating_transfers(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *value = value_size(7);
    VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error);
    VMTaskId sender = vm_worker_group_add(group, &functions[0], &value, UINT64_MAX, &error);
    VMTaskId receiver = vm_worker_group_add(group, &functions[0], &value, UINT64_MAX, &error);
    assert(vm_worker_group_expect_completion(group, sender));
    assert(vm_worker_group_expect_completion(group, receiver));
    assert(vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
    VMOperationId send_op, receive_op;
    Value *input;
    assert(vm_worker_group_pending(group, sender, &send_op, &input));
    assert(vm_worker_group_pending(group, receiver, &receive_op, &input));
    VMWorkerQueue *queue = vm_worker_queue_create(1, 1, 1, 3);
    VMWorkerWaits *waits = vm_worker_waits_create(group, 2);
    assert(waits && !vm_worker_waits_create(group, SIZE_MAX));
    const uint8_t bytes[] = {1, 0, 255};
    assert(vm_worker_waits_send(waits, send_op, queue, bytes, sizeof(bytes)));
    assert(!vm_worker_waits_send(waits, send_op, queue, bytes, sizeof(bytes)));
    assert(vm_worker_waits_receive(waits, receive_op, queue));
    assert(vm_worker_queue_usage(queue).messages == 1);
    assert(!vm_worker_waits_destroy(waits));
    assert(vm_worker_waits_poll(waits) == 1); /* Ring has only one event slot. */
    assert(vm_worker_waits_poll(waits) == 0);
    assert(vm_worker_group_wait(group, send_op) == TASK_WAIT_QUEUED);
    assert(vm_worker_group_wait(group, receive_op) == TASK_WAIT_VOID);
    VMWorkerWaitOutcome outcome;
    assert(!vm_worker_waits_next(waits, &outcome));
    assert(vm_worker_group_pump(group, 0, 100));
    assert(vm_worker_waits_poll(waits) == 2); /* Retire sender, enqueue receiver. */
    assert(vm_worker_waits_next(waits, &outcome));
    assert(!outcome.receive && outcome.wake_enqueued && outcome.status == QUEUE_COMMITTED);
    VMQueueTicket sent = outcome.message;
    assert(sent.id);
    assert(vm_worker_queue_usage(queue).bytes == 3);
    assert(vm_worker_group_pump(group, 0, 100));
    assert(vm_worker_waits_poll(waits) == 1);
    assert(vm_worker_waits_next(waits, &outcome));
    assert(outcome.receive && outcome.wake_enqueued && outcome.status == QUEUE_RECEIVED);
    assert(outcome.message.owner == sent.owner && outcome.message.id == sent.id);
    const uint8_t *received;
    size_t length;
    assert(vm_worker_queue_data(queue, outcome.message, &received, &length));
    assert(length == sizeof(bytes) && !memcmp(received, bytes, length));
    assert(vm_worker_queue_release(queue, outcome.message));
    assert(!vm_worker_waits_next(waits, &outcome));
    assert(vm_worker_queue_usage(queue).messages == 0);
    assert(vm_worker_queue_usage(queue).receivers == 0);
    assert(vm_worker_group_done(group) && !vm_worker_group_failed(group));
    assert(!vm_worker_waits_send(waits, send_op, queue, bytes, sizeof(bytes)));
    assert(vm_worker_waits_destroy(waits));
    vm_worker_queue_destroy(queue);
    vm_worker_group_destroy(group);
    assert(value->refs == 1);
    release(value);
}

static void queue_wait_cancellation_preserves_committed_effects_and_received_leases(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *value = value_size(7);
    for (size_t mode = 0; mode < 5; mode++) {
        VMWorkerGroup *group = vm_worker_group_create(&vm, 1, 1, &error);
        VMTaskId task = vm_worker_group_add(group, &functions[0], &value, UINT64_MAX, &error);
        assert(vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
        VMOperationId operation;
        Value *input;
        assert(vm_worker_group_pending(group, task, &operation, &input));
        VMWorkerQueue *queue = vm_worker_queue_create(2, 1, 1, 2);
        VMWorkerWaits *waits = vm_worker_waits_create(group, 1);
        uint8_t byte = 8;
        VMQueueTicket existing = {0};
        if (mode == 0 || mode == 3 || mode == 4) {
            assert(vm_worker_queue_send(queue, &byte, 1, &existing) == QUEUE_COMMITTED);
        }
        bool receiving = mode >= 2;
        assert(receiving ? vm_worker_waits_receive(waits, operation, queue)
                         : vm_worker_waits_send(waits, operation, queue, &byte, 1));
        if (mode == 4) {
            assert(vm_worker_waits_poll(waits) == 1); /* Enqueue, then cancellation wins. */
        }
        vm_worker_group_stop(group);
        assert(vm_worker_waits_poll(waits) == 1);
        assert(vm_worker_waits_poll(waits) == 0);
        VMWorkerWaitOutcome outcome;
        assert(vm_worker_waits_next(waits, &outcome));
        assert(outcome.wake_enqueued == (mode == 4));
        assert(outcome.status == (mode == 0 || mode == 2 ? QUEUE_CANCELLED
                                  : mode == 1            ? QUEUE_COMMITTED
                                                         : QUEUE_RECEIVED));
        if (mode == 0) {
            /* Cancellation must not remove or duplicate the committed send. */
            VMQueueTicket message = receive_message(queue);
            assert(vm_worker_queue_release(queue, message));
        } else if (mode == 1) {
            vm_worker_queue_abort(queue);
            VMQueueTicket discarded;
            assert(vm_worker_queue_discarded(queue, &discarded));
            assert(discarded.owner == outcome.message.owner && discarded.id == outcome.message.id);
            assert(vm_worker_queue_release(queue, discarded));
            assert(!vm_worker_queue_discarded(queue, &discarded));
        } else if (mode >= 3) {
            assert(vm_worker_queue_usage(queue).bytes == 1);
            assert(vm_worker_queue_release(queue, outcome.message));
        }
        if (existing.id) {
            assert(vm_worker_queue_finish_send(queue, existing));
        }
        assert(vm_worker_queue_usage(queue).bytes == 0);
        assert(vm_worker_queue_usage(queue).messages == 0);
        assert(vm_worker_queue_usage(queue).receivers == 0);
        assert(vm_worker_waits_destroy(waits));
        vm_worker_queue_destroy(queue);
        vm_worker_group_destroy(group);
        assert(value->refs == 1);
    }
    release(value);
}

static void queue_wait_limits_and_terminal_errors_remain_reportable(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *value = value_size(7);
    for (size_t mode = 0; mode < 3; mode++) {
        VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error);
        VMTaskId task = vm_worker_group_add(group, &functions[0], &value, UINT64_MAX, &error);
        VMTaskId other = vm_worker_group_add(group, &functions[0], &value, UINT64_MAX, &error);
        assert(vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
        VMOperationId operation, second;
        Value *input;
        assert(vm_worker_group_pending(group, task, &operation, &input));
        assert(vm_worker_group_pending(group, other, &second, &input));
        VMWorkerQueue *queue = vm_worker_queue_create(1, 1, 1, 0);
        VMWorkerWaits *waits = vm_worker_waits_create(group, 1);
        uint8_t byte = 1;
        if (mode == 0) {
            assert(vm_worker_waits_send(waits, operation, queue, &byte, 1));
        } else {
            assert(vm_worker_waits_receive(waits, operation, queue));
            if (mode == 1) {
                vm_worker_queue_close(queue);
            } else {
                vm_worker_queue_abort(queue);
            }
        }
        assert(!vm_worker_waits_send(waits, second, queue, NULL, 0));
        assert(vm_worker_queue_usage(queue).messages == 0);
        assert(vm_worker_waits_poll(waits) == 1);
        assert(vm_worker_group_pump(group, 0, 100));
        assert(vm_worker_group_failed(group));
        assert(vm_worker_waits_poll(waits) == 1);
        VMWorkerWaitOutcome outcome;
        assert(vm_worker_waits_next(waits, &outcome) && outcome.wake_enqueued);
        assert(outcome.status == (mode == 0   ? QUEUE_LIMIT
                                  : mode == 1 ? QUEUE_CLOSED
                                              : QUEUE_ABORTED));
        assert(vm_worker_queue_usage(queue).receivers == 0);
        assert(vm_worker_waits_destroy(waits));
        vm_worker_queue_destroy(queue);
        vm_worker_group_destroy(group);
        assert(value->refs == 1);
    }
    release(value);
}

static void queue_wait_records_reuse_without_reusing_operation_generations(void)
{
    Instruction repeated[] = {{.op = OP_LOAD, .name = "value"},
                              {.op = OP_CALL, .name = "print", .arity = 1},
                              {.op = OP_STORE, .name = "ignored"},
                              {.op = OP_JUMP, .target = 0}};
    Function function = {
        .name = "repeat", .params = parameters, .param_count = 1, .ins = repeated, .ins_count = 4};
    Program repeat_program = {.functions = &function, .count = 1};
    VM vm = {.program = &repeat_program};
    const char *error;
    Value *value = value_size(7);
    VMWorkerGroup *group = vm_worker_group_create(&vm, 1, 1, &error);
    VMTaskId task = vm_worker_group_add(group, &function, &value, UINT64_MAX, &error);
    assert(vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
    VMWorkerQueue *queue = vm_worker_queue_create(1, 1, 1, 0);
    VMWorkerWaits *waits = vm_worker_waits_create(group, 1);
    VMOperationId old = {0};
    for (size_t i = 0; i < 500; i++) {
        VMOperationId operation;
        Value *input;
        assert(vm_worker_group_pending(group, task, &operation, &input));
        assert(operation.generation != old.generation);
        assert(!vm_worker_waits_receive(waits, old, queue));
        VMOperationId foreign = operation;
        foreign.task.session++;
        assert(!vm_worker_waits_receive(waits, foreign, queue));
        assert(vm_worker_waits_send(waits, operation, queue, NULL, 0));
        assert(vm_worker_waits_poll(waits) == 1);
        assert(vm_worker_group_pump(group, 0, 100));
        assert(vm_worker_group_wait(group, operation) == TASK_WAIT_NONE);
        assert(vm_worker_waits_poll(waits) == 1);
        VMWorkerWaitOutcome outcome;
        assert(vm_worker_waits_next(waits, &outcome) && outcome.status == QUEUE_COMMITTED);
        VMQueueTicket message = receive_message(queue);
        assert(vm_worker_queue_release(queue, message));
        assert(vm_worker_queue_usage(queue).messages == 0);
        old = operation;
    }
    vm_worker_group_stop(group);
    assert(vm_worker_waits_destroy(waits));
    vm_worker_queue_destroy(queue);
    vm_worker_group_destroy(group);
    assert(value->refs == 1);
    release(value);
}

static void queue_waits_refuse_typed_and_already_queued_operations(void)
{
    Instruction read[] = {{.op = OP_LOAD, .name = "value"},
                          {.op = OP_AWAIT_CALL, .name = "async_fake_read", .arity = 1},
                          {.op = OP_RETURN}};
    Function function = {.name = "read",
                         .is_async = true,
                         .params = parameters,
                         .param_count = 1,
                         .ins = read,
                         .ins_count = 3};
    Program read_program = {.functions = &function, .count = 1};
    VM vm = {.program = &read_program};
    const char *error;
    Value *value = value_new(V_BOOL);
    assert(value);
    value->as.boolean = false;
    VMWorkerGroup *group = vm_worker_group_create(&vm, 1, 1, &error);
    VMTaskId task = vm_worker_group_add(group, &function, &value, UINT64_MAX, &error);
    assert(vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
    VMOperationId operation;
    Value *input;
    assert(vm_worker_group_pending(group, task, &operation, &input));
    assert(vm_worker_group_wait(group, operation) == TASK_WAIT_READ);
    VMWorkerQueue *queue = vm_worker_queue_create(1, 1, 1, 0);
    VMWorkerWaits *waits = vm_worker_waits_create(group, 1);
    assert(!vm_worker_waits_send(waits, operation, queue, NULL, 0));
    assert(!vm_worker_waits_receive(waits, operation, queue));
    Value *result = vm_fake_read_result(false);
    assert(result && vm_worker_group_complete_read(group, operation, result));
    release(result);
    assert(vm_worker_group_wait(group, operation) == TASK_WAIT_QUEUED);
    assert(!vm_worker_waits_receive(waits, operation, queue));
    assert(vm_worker_queue_usage(queue).messages == 0);
    assert(vm_worker_queue_usage(queue).receivers == 0);
    vm_worker_group_stop(group);
    assert(vm_worker_waits_destroy(waits));
    vm_worker_queue_destroy(queue);
    vm_worker_group_destroy(group);
    assert(value->refs == 1);
    release(value);
}

static void reconciliation_barrier_prevents_transfers_to_ended_workers(void)
{
    VM vm = {.program = &program};
    const char *error;
    Value *value = value_size(7);
    for (size_t mode = 0; mode < 4; mode++) {
        bool receiving = mode % 2 != 0;
        VMWorkerGroup *ended = vm_worker_group_create(&vm, 1, 1, &error);
        VMWorkerGroup *live = vm_worker_group_create(&vm, 1, 1, &error);
        VMTaskId dead_task = vm_worker_group_add(ended, &functions[0], &value, 1, &error);
        VMTaskId live_task = vm_worker_group_add(live, &functions[0], &value, UINT64_MAX, &error);
        assert(vm_worker_group_expect_completion(live, live_task));
        assert(vm_worker_group_start(ended) && vm_worker_group_start(live));
        assert(vm_worker_group_pump(ended, 0, 100) && vm_worker_group_pump(live, 0, 100));
        VMOperationId dead_op, live_op;
        Value *input;
        assert(vm_worker_group_pending(ended, dead_task, &dead_op, &input));
        assert(vm_worker_group_pending(live, live_task, &live_op, &input));
        VMWorkerQueue *queue = vm_worker_queue_create(2, 1, 2, 2);
        VMWorkerWaits *dead_waits = vm_worker_waits_create(ended, 1);
        VMWorkerWaits *live_waits = vm_worker_waits_create(live, 1);
        uint8_t byte = 8;
        VMQueueTicket existing = {0};
        if (receiving) {
            assert(vm_worker_waits_receive(dead_waits, dead_op, queue));
        } else {
            assert(vm_worker_queue_send(queue, &byte, 1, &existing) == QUEUE_COMMITTED);
            assert(vm_worker_waits_send(dead_waits, dead_op, queue, &byte, 1));
        }
        if (mode < 2) {
            vm_worker_group_stop(ended);
        } else {
            assert(vm_worker_group_pump(ended, 1, 0)); /* Deadline ends the operation. */
        }
        /* Reconcile every affected bridge before another bridge or direct caller
         * mutates the shared queue. Polling only the live bridge is insufficient. */
        assert(vm_worker_waits_poll(dead_waits) == 1);
        assert(vm_worker_waits_poll(live_waits) == 0);
        VMWorkerWaitOutcome outcome;
        assert(vm_worker_waits_next(dead_waits, &outcome));
        assert(outcome.status == QUEUE_CANCELLED && !outcome.wake_enqueued);
        assert(receiving ? vm_worker_waits_send(live_waits, live_op, queue, &byte, 1)
                         : vm_worker_waits_receive(live_waits, live_op, queue));
        assert(vm_worker_waits_poll(live_waits) == 1);
        assert(vm_worker_group_pump(live, 0, 100));
        assert(vm_worker_waits_poll(live_waits) == 1);
        assert(vm_worker_waits_next(live_waits, &outcome) && outcome.wake_enqueued);
        assert(vm_worker_group_done(live) && !vm_worker_group_failed(live));
        if (receiving) {
            assert(outcome.status == QUEUE_COMMITTED);
            VMQueueTicket message = receive_message(queue);
            assert(message.id == outcome.message.id);
            assert(vm_worker_queue_release(queue, message));
        } else {
            assert(outcome.status == QUEUE_RECEIVED && outcome.message.id == existing.id);
            assert(vm_worker_queue_release(queue, outcome.message));
            assert(vm_worker_queue_finish_send(queue, existing));
        }
        /* No cancelled send was admitted, and no cancelled receive stole data. */
        VMQueueUsage usage = vm_worker_queue_usage(queue);
        assert(!usage.messages && !usage.receivers && !usage.bytes && !usage.buffered);
        assert(vm_worker_waits_destroy(dead_waits) && vm_worker_waits_destroy(live_waits));
        vm_worker_queue_destroy(queue);
        vm_worker_group_destroy(ended);
        vm_worker_group_destroy(live);
        assert(value->refs == 1);
    }
    release(value);
}

void worker_service_contracts(void);
void worker_callable_contracts(void);
void worker_source_contracts(void);

static void network_grants_freeze_before_dispatch(void)
{
    VM vm = {.program = &program};
    const char *error = NULL;
    VMTasks *session = vm_tasks_create(&vm, 1, 1, &error);
    assert(session && !error);
    Value *value = value_size(42);
    VMTaskId task = vm_tasks_spawn(session, (VMTaskId){0}, &functions[1], &value,
                                   UINT64_MAX, &error);
    assert(task.slot && !error);
    assert(!vm_tasks_enable_network(NULL, task));
    assert(!vm_tasks_enable_network(session, (VMTaskId){0}));
    assert(!vm_tasks_enable_network(session, (VMTaskId){task.session + 1, task.slot, task.incarnation}));
    assert(!vm_tasks_enable_network(session, (VMTaskId){task.session, task.slot, task.incarnation + 1}));
    assert(vm_tasks_enable_network(session, task));
    assert(vm_tasks_pump(session, 0, 0));
    assert(vm_tasks_status(session, task) == TASK_READY);
    assert(!vm_tasks_enable_network(session, task));
    vm_tasks_destroy(session);
    assert(value->refs == 1);
    release(value);
}

void worker_execution_contracts(void)
{
    network_grants_freeze_before_dispatch();
    unchanged_collection_then_stop_reports_new_outcomes();
    worker_callable_contracts();
    worker_source_contracts();
    worker_service_contracts();
    reconciliation_barrier_prevents_transfers_to_ended_workers();
    queue_wait_records_reuse_without_reusing_operation_generations();
    queue_waits_refuse_typed_and_already_queued_operations();
    queue_waits_retry_full_event_rings_without_repeating_transfers();
    queue_wait_cancellation_preserves_committed_effects_and_received_leases();
    queue_wait_limits_and_terminal_errors_remain_reportable();
    supervision_retains_outcomes_and_preserves_the_caller();
    failure_prevents_further_sibling_dispatch();
    failure_and_idle_waits_do_not_consume_the_remaining_budget();
    queues_preserve_fifo_bytes_and_aliases();
    waiting_receivers_cancel_without_consuming_messages();
    close_drains_committed_messages_and_abort_reconciles_discards();
    cancelling_sends_and_received_leases_have_distinct_commit_boundaries();
}
