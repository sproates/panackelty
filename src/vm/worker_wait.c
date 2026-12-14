#include "worker_wait.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    VMWorkerWaitOutcome outcome;
    VMQueueTicket ticket;
    Value *result;
    bool used, done, read, prepared, typed;
    VMWorkerOperation source;
} Wait;

struct VMWorkerWaits {
    VMWorkerGroup *group;
    Wait *records;
    size_t capacity, next;
};

static bool same_operation(VMOperationId left, VMOperationId right)
{
    return left.task.session == right.task.session && left.task.slot == right.task.slot &&
           left.generation == right.generation;
}

VMWorkerWaits *vm_worker_waits_create(VMWorkerGroup *group, size_t capacity)
{
    if (!group || !capacity || capacity > SIZE_MAX / sizeof(Wait)) {
        return NULL;
    }
    VMWorkerWaits *waits = calloc(1, sizeof(*waits));
    if (!waits) {
        return NULL;
    }
    waits->records = calloc(capacity, sizeof(Wait));
    if (!waits->records) {
        free(waits);
        return NULL;
    }
    waits->group = group;
    waits->capacity = capacity;
    return waits;
}

static Wait *reserve_kind(VMWorkerWaits *waits, VMOperationId operation, VMWorkerQueue *queue,
                          VMTaskWait kind)
{
    if (!waits || !queue || vm_worker_group_wait(waits->group, operation) != kind) {
        return NULL;
    }
    Wait *available = NULL;
    for (size_t i = 0; i < waits->capacity; i++) {
        Wait *record = &waits->records[i];
        if (record->used && same_operation(record->outcome.operation, operation)) {
            return NULL;
        }
        if (!record->used && !available) {
            available = record;
        }
    }
    if (available) {
        *available = (Wait){.used = true,
                            .read = kind == TASK_WAIT_READ,
                            .outcome = {.operation = operation, .queue = queue}};
    }
    return available;
}

static Wait *reserve(VMWorkerWaits *waits, VMOperationId operation, VMWorkerQueue *queue, bool read)
{
    return reserve_kind(waits, operation, queue, read ? TASK_WAIT_READ : TASK_WAIT_VOID);
}

bool vm_worker_waits_source(VMWorkerWaits *waits, VMOperationId operation, VMWorkerQueue *queue,
                            bool send, const uint8_t *data, size_t length)
{
    if (vm_worker_queue_is_typed(queue) || (send && length && !data)) {
        return false;
    }
    Wait *record = reserve_kind(waits, operation, queue,
                                send ? TASK_WAIT_WORKER_SEND : TASK_WAIT_WORKER_RECEIVE);
    if (!record) {
        return false;
    }
    record->source = send ? VM_WORKER_SEND : VM_WORKER_RECEIVE;
    record->outcome.receive = !send;
    record->outcome.status = send ? vm_worker_queue_send(queue, data, length, &record->ticket)
                                  : vm_worker_queue_receive(queue, &record->ticket);
    if (send) {
        record->outcome.message = record->ticket;
    }
    return true;
}

bool vm_worker_waits_source_value(VMWorkerWaits *waits, VMOperationId operation,
                                 VMWorkerQueue *queue, bool send, const Value *value)
{
    if (!vm_worker_queue_is_typed(queue) || (send && !value)) return false;
    Wait *record = reserve_kind(waits, operation, queue,
        send ? TASK_WAIT_WORKER_SEND : TASK_WAIT_WORKER_RECEIVE);
    if (!record) return false;
    record->typed = true;
    record->source = send ? VM_WORKER_SEND : VM_WORKER_RECEIVE;
    record->outcome.receive = !send;
    record->outcome.status = send ? vm_worker_queue_send_value(queue, value, &record->ticket)
                                  : vm_worker_queue_receive(queue, &record->ticket);
    if (send) record->outcome.message = record->ticket;
    return true;
}

bool vm_worker_waits_send(VMWorkerWaits *waits, VMOperationId operation, VMWorkerQueue *queue,
                          const uint8_t *data, size_t length)
{
    if (vm_worker_queue_is_typed(queue) || (length && !data)) {
        return false;
    }
    Wait *record = reserve(waits, operation, queue, false);
    if (!record) {
        return false;
    }
    record->outcome.status = vm_worker_queue_send(queue, data, length, &record->ticket);
    record->outcome.message = record->ticket;
    return true;
}

bool vm_worker_waits_send_value(VMWorkerWaits *waits, VMOperationId operation,
                               VMWorkerQueue *queue, const Value *value)
{
    if (!value || !vm_worker_queue_is_typed(queue)) return false;
    Wait *record = reserve(waits, operation, queue, false);
    if (!record) return false;
    record->outcome.status = vm_worker_queue_send_value(queue, value, &record->ticket);
    record->outcome.message = record->ticket;
    return true;
}

bool vm_worker_waits_receive(VMWorkerWaits *waits, VMOperationId operation, VMWorkerQueue *queue)
{
    Wait *record = reserve(waits, operation, queue, false);
    if (!record) {
        return false;
    }
    record->outcome.receive = true;
    record->outcome.status = vm_worker_queue_receive(queue, &record->ticket);
    return true;
}

bool vm_worker_waits_receive_read(VMWorkerWaits *waits, VMOperationId operation,
                                  VMWorkerQueue *queue)
{
    if (vm_worker_queue_is_typed(queue)) return false;
    Wait *record = reserve(waits, operation, queue, true);
    if (!record) {
        return false;
    }
    record->outcome.receive = true;
    record->outcome.status = vm_worker_queue_receive(queue, &record->ticket);
    return true;
}

static void refresh(Wait *record)
{
    if (!record->ticket.id) {
        return;
    }
    VMWorkerWaitOutcome *out = &record->outcome;
    out->status = out->receive
                      ? vm_worker_queue_receive_status(out->queue, record->ticket, &out->message)
                      : vm_worker_queue_send_status(out->queue, record->ticket);
}

static const char *wake_error(VMQueueStatus status)
{
    switch (status) {
    case QUEUE_COMMITTED:
    case QUEUE_RECEIVED:
        return NULL;
    case QUEUE_CLOSED:
        return "worker queue closed";
    case QUEUE_ABORTED:
        return "worker queue aborted";
    case QUEUE_CANCELLED:
        return "worker queue wait cancelled";
    case QUEUE_LIMIT:
        return "worker queue resource limit";
    case QUEUE_NO_MEMORY:
        return "worker queue allocation failed";
    default:
        return "invalid worker queue wait";
    }
}

/* Allocate at most once per wait, retaining the result across event-ring pressure.
 * NULL is a deliberate OOM completion: the existing typed host protocol traps it. */
static void prepare_read(Wait *record)
{
    record->prepared = true;
    if (record->source && record->outcome.status == QUEUE_NO_MEMORY) {
        return; /* Fatal typed completion; the owner still drains this outcome. */
    }
    const uint8_t *bytes;
    size_t length;
    bool unit = record->source == VM_WORKER_SEND;
    bool success = record->outcome.status == (unit ? QUEUE_COMMITTED : QUEUE_RECEIVED);
    if (success && unit) {
        Value *payload = value_unit();
        record->result = named_value(V_VARIANT, "Ok", NULL, &payload, 1);
        release(payload);
        return;
    } else if (success && record->typed) {
        Value *payload = NULL;
        if (vm_worker_queue_value(record->outcome.queue, record->outcome.message, &payload))
            record->result = named_value(V_VARIANT, "Ok", NULL, &payload, 1);
        return;
    } else if (success) {
        if (!vm_worker_queue_data(record->outcome.queue, record->outcome.message, &bytes,
                                  &length)) {
            return;
        }
    } else {
        const char *error = wake_error(record->outcome.status);
        bytes = (const uint8_t *)error;
        length = strlen(error);
    }
    Value *payload = value_data(success ? V_BYTES : V_STR, bytes, length);
    if (payload) {
        record->result = named_value(V_VARIANT, success ? "Ok" : "Error", NULL, &payload, 1);
        release(payload);
    }
}

size_t vm_worker_waits_reconcile(VMWorkerWaits *waits)
{
    if (!waits) {
        return 0;
    }
    size_t advanced = 0;
    for (size_t i = 0; i < waits->capacity; i++) {
        Wait *record = &waits->records[i];
        if (!record->used || record->done) {
            continue;
        }
        VMWorkerWaitOutcome *out = &record->outcome;
        refresh(record);
        if (vm_worker_group_wait(waits->group, out->operation) == TASK_WAIT_NONE) {
            if (out->status == QUEUE_PENDING) {
                if (out->receive) {
                    vm_worker_queue_cancel_receive(out->queue, record->ticket);
                } else {
                    vm_worker_queue_cancel_send(out->queue, record->ticket);
                }
                refresh(record);
            }
            if (record->ticket.id) {
                if (out->receive) {
                    vm_worker_queue_finish_receive(out->queue, record->ticket);
                } else {
                    vm_worker_queue_finish_send(out->queue, record->ticket);
                }
            }
            record->done = true;
            release(record->result);
            record->result = NULL;
            advanced++;
        }
    }
    return advanced;
}

static bool deliver(VMWorkerWaits *waits, Wait *record)
{
    VMWorkerWaitOutcome *out = &record->outcome;
    if (!record->used || record->done || out->wake_enqueued || out->status == QUEUE_PENDING) {
        return false;
    }
    if ((record->read || record->source) && !record->prepared) {
        prepare_read(record);
    }
    bool queued =
        record->source ? vm_worker_group_complete_worker(waits->group, out->operation,
                                                         record->source, record->result)
        : record->read
            ? vm_worker_group_complete_read(waits->group, out->operation, record->result)
            : vm_worker_group_complete(waits->group, out->operation, wake_error(out->status));
    if (queued) {
        out->wake_enqueued = true;
    }
    return queued;
}

bool vm_worker_waits_complete_task(VMWorkerWaits *waits, VMTaskId task)
{
    if (!waits || !task.slot) {
        return false;
    }
    for (size_t i = 0; i < waits->capacity; i++) {
        Wait *record = &waits->records[i];
        if (record->outcome.operation.task.session == task.session &&
            record->outcome.operation.task.slot == task.slot && deliver(waits, record)) {
            return true;
        }
    }
    return false;
}

size_t vm_worker_waits_poll(VMWorkerWaits *waits)
{
    size_t advanced = vm_worker_waits_reconcile(waits);
    if (!waits) {
        return advanced;
    }
    size_t start = waits->next;
    for (size_t offset = 0; offset < waits->capacity; offset++) {
        size_t i =
            offset < waits->capacity - start ? start + offset : offset - (waits->capacity - start);
        if (deliver(waits, &waits->records[i])) {
            waits->next = i + 1 == waits->capacity ? 0 : i + 1;
            advanced++;
        }
    }
    return advanced;
}

bool vm_worker_waits_next(VMWorkerWaits *waits, VMWorkerWaitOutcome *outcome)
{
    if (!waits || !outcome) {
        return false;
    }
    for (size_t i = 0; i < waits->capacity; i++) {
        Wait *record = &waits->records[i];
        if (record->used && record->done) {
            *outcome = record->outcome;
            *record = (Wait){0};
            return true;
        }
    }
    return false;
}

bool vm_worker_waits_destroy(VMWorkerWaits *waits)
{
    if (!waits) {
        return true;
    }
    for (size_t i = 0; i < waits->capacity; i++) {
        if (waits->records[i].used) {
            return false;
        }
    }
    free(waits->records);
    free(waits);
    return true;
}

bool vm_worker_waits_has_task(const VMWorkerWaits *waits, VMTaskId task)
{
    if (!waits) {
        return false;
    }
    for (size_t i = 0; i < waits->capacity; i++) {
        const Wait *record = &waits->records[i];
        VMTaskId owner = record->outcome.operation.task;
        if (record->used && owner.session == task.session && owner.slot == task.slot) {
            return true;
        }
    }
    return false;
}

void vm_worker_waits_revoke(VMWorkerWaits *waits, VMTaskId task, VMWorkerQueue *queue, bool sends,
                            bool receives)
{
    if (!waits || !queue) {
        return;
    }
    for (size_t i = 0; i < waits->capacity; i++) {
        Wait *record = &waits->records[i];
        VMTaskId owner = record->outcome.operation.task;
        if (!record->used || record->done || record->outcome.queue != queue ||
            owner.session != task.session || owner.slot != task.slot) {
            continue;
        }
        if (record->outcome.receive && receives) {
            vm_worker_queue_cancel_receive(queue, record->ticket);
        }
        if (!record->outcome.receive && sends) {
            vm_worker_queue_cancel_send(queue, record->ticket);
        }
    }
}
