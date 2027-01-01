#include "worker_queue.h"
#include "snapshot.h"
#include "value.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    uint64_t id;
    VMQueueStatus state;
    union { uint8_t *data; Value *value; } payload;
    size_t length;
    bool sender_done, released, reported;
} Message;

typedef struct {
    uint64_t id, message;
    VMQueueStatus state;
} Receiver;

struct VMWorkerQueue {
    uint64_t identity, sequence, scope_owner;
    VMSnapshotReason transfer_reason;
    VMSnapshotAuthority authority;
    void *authority_context;
    Message *messages;
    Receiver *receivers;
    size_t message_limit, buffer_limit, receiver_limit, byte_limit, bytes;
    bool closed, aborted;
    VMSchemaHandle *type;
    VMSnapshotBudget *snapshots;
};

static uint64_t last_queue;

#ifdef PANACK_TEST_INJECT
VMQueueTestStats vm_worker_queue_test_stats(const VMWorkerQueue *q)
{
    VMQueueTestStats stats={0};
    if(!q) return stats;
    for(size_t i=0;i<q->message_limit;i++) if(q->messages[i].id) {
        stats.buffered+=q->messages[i].state==QUEUE_COMMITTED;
        stats.sends+=q->messages[i].state==QUEUE_PENDING;
        stats.leases+=q->messages[i].state==QUEUE_RECEIVED && !q->messages[i].released;
    }
    for(size_t i=0;i<q->receiver_limit;i++) if(q->receivers[i].id)
        stats.receives+=q->receivers[i].state==QUEUE_PENDING;
    return stats;
}
#endif

static VMQueueTicket ticket(const VMWorkerQueue *queue, uint64_t id)
{
    return (VMQueueTicket){queue->identity, id};
}

static Message *message_for(const VMWorkerQueue *queue, VMQueueTicket id)
{
    if (!queue || id.owner != queue->identity || !id.id) {
        return NULL;
    }
    for (size_t i = 0; i < queue->message_limit; i++) {
        if (queue->messages[i].id == id.id) {
            return &queue->messages[i];
        }
    }
    return NULL;
}

static Receiver *receiver_for(const VMWorkerQueue *queue, VMQueueTicket id)
{
    if (!queue || id.owner != queue->identity || !id.id) {
        return NULL;
    }
    for (size_t i = 0; i < queue->receiver_limit; i++) {
        if (queue->receivers[i].id == id.id) {
            return &queue->receivers[i];
        }
    }
    return NULL;
}

static Message *first_message(VMWorkerQueue *queue, VMQueueStatus state)
{
    Message *first = NULL;
    for (size_t i = 0; i < queue->message_limit; i++) {
        Message *item = &queue->messages[i];
        if (item->id && item->state == state && (!first || item->id < first->id)) {
            first = item;
        }
    }
    return first;
}

static Receiver *first_receiver(VMWorkerQueue *queue)
{
    Receiver *first = NULL;
    for (size_t i = 0; i < queue->receiver_limit; i++) {
        Receiver *item = &queue->receivers[i];
        if (item->id && item->state == QUEUE_PENDING && (!first || item->id < first->id)) {
            first = item;
        }
    }
    return first;
}

static size_t buffered(const VMWorkerQueue *queue)
{
    size_t count = 0;
    for (size_t i = 0; i < queue->message_limit; i++) {
        if (queue->messages[i].id && queue->messages[i].state == QUEUE_COMMITTED) {
            count++;
        }
    }
    return count;
}

/* FIFO admission/receive matching has no allocation and never invokes user code. */
static void advance(VMWorkerQueue *queue)
{
    for (;;) {
        Receiver *receiver = first_receiver(queue);
        Message *message = first_message(queue, QUEUE_COMMITTED);
        if (receiver && message) {
            receiver->message = message->id;
            receiver->state = QUEUE_RECEIVED;
            message->state = QUEUE_RECEIVED;
            continue;
        }
        message = first_message(queue, QUEUE_PENDING);
        if (!queue->closed && message && buffered(queue) < queue->buffer_limit) {
            message->state = QUEUE_COMMITTED;
            continue;
        }
        if (receiver && queue->closed && !first_message(queue, QUEUE_COMMITTED)) {
            receiver->state = queue->aborted ? QUEUE_ABORTED : QUEUE_CLOSED;
            continue;
        }
        break;
    }
}

static void release_payload(VMWorkerQueue *queue, Message *message)
{
    if (message->released) {
        return;
    }
    queue->bytes -= message->length;
    if (queue->snapshots) {
        release(message->payload.value);
        message->payload.value = NULL;
    } else {
        free(message->payload.data);
        message->payload.data = NULL;
    }
    message->released = true;
}

static void reclaim(Message *message)
{
    if (message->sender_done && message->released) {
        *message = (Message){0};
    }
}

VMWorkerQueue *vm_worker_queue_create(size_t messages, size_t buffer, size_t receivers,
                                      size_t bytes)
{
    if (!messages || !buffer || buffer > messages || !receivers ||
        messages > SIZE_MAX / sizeof(Message) || receivers > SIZE_MAX / sizeof(Receiver) ||
        last_queue == UINT64_MAX) {
        return NULL;
    }
    VMWorkerQueue *queue = calloc(1, sizeof(*queue));
    if (!queue) {
        return NULL;
    }
    queue->messages = calloc(messages, sizeof(Message));
    queue->receivers = calloc(receivers, sizeof(Receiver));
    if (!queue->messages || !queue->receivers) {
        vm_worker_queue_destroy(queue);
        return NULL;
    }
    queue->message_limit = messages;
    queue->buffer_limit = buffer;
    queue->receiver_limit = receivers;
    queue->byte_limit = bytes;
    queue->identity = ++last_queue;
    return queue;
}

VMQueueStatus vm_worker_queue_send(VMWorkerQueue *queue, const uint8_t *data, size_t length,
                                   VMQueueTicket *out)
{
    if (out) {
        *out = (VMQueueTicket){0};
    }
    if (!queue || queue->snapshots || !out || (length && !data)) {
        return QUEUE_INVALID;
    }
    if (queue->closed) {
        return queue->aborted ? QUEUE_ABORTED : QUEUE_CLOSED;
    }
    if (length > queue->byte_limit - queue->bytes || queue->sequence == UINT64_MAX) {
        return QUEUE_LIMIT;
    }
    Message *message = NULL;
    for (size_t i = 0; i < queue->message_limit; i++) {
        if (!queue->messages[i].id) {
            message = &queue->messages[i];
            break;
        }
    }
    if (!message) {
        return QUEUE_LIMIT;
    }
    uint8_t *copy = length ? malloc(length) : NULL;
    if (length && !copy) {
        return QUEUE_NO_MEMORY;
    }
    if (length) {
        memcpy(copy, data, length);
    }
    *message =
        (Message){.id = ++queue->sequence, .state = QUEUE_PENDING, .payload.data = copy, .length = length};
    queue->bytes += length;
    *out = ticket(queue, message->id);
    advance(queue);
    return vm_worker_queue_send_status(queue, *out);
}

VMWorkerQueue *vm_worker_queue_create_typed(size_t messages, size_t buffer, size_t receivers,
    size_t bytes, VMSchemaHandle *type, size_t max_nodes, size_t max_work)
{
    if (!type) return NULL;
    VMWorkerQueue *queue = vm_worker_queue_create(messages, buffer, receivers, bytes);
    if (!queue) return NULL;
    queue->snapshots = vm_snapshot_budget_create(bytes, max_nodes, max_work);
    if (!queue->snapshots || !vm_schema_handle_retain(type)) {
        vm_worker_queue_destroy(queue);
        return NULL;
    }
    queue->type = type;
    return queue;
}

VMWorkerQueue *vm_worker_queue_create_shared(size_t messages,size_t buffer,size_t receivers,
    VMSnapshotBudget *root,size_t bytes,VMSchemaHandle *type,size_t nodes,size_t work,
    size_t value_bytes,size_t depth)
{
    if(!type || !vm_schema_channel_snapshot_eligible(type)) return NULL;
    VMWorkerQueue *queue=vm_worker_queue_create(messages,buffer,receivers,bytes);
    if(!queue) return NULL;
    queue->snapshots=vm_snapshot_budget_child(root,bytes,nodes,work,value_bytes,depth);
    if(!queue->snapshots || !vm_schema_handle_retain(type)) {
        vm_worker_queue_destroy(queue); return NULL;
    }
    queue->type=type; return queue;
}

bool vm_worker_queue_scope(VMWorkerQueue *q,uint64_t owner)
{ if(!q || !q->snapshots || !owner || q->sequence) return false; q->scope_owner=owner; return true; }
bool vm_worker_queue_authority(VMWorkerQueue *q,VMSnapshotAuthority authority,void *context)
{
    if(!q || !q->scope_owner || q->sequence || !authority) return false;
    q->authority=authority; q->authority_context=context; return true;
}
VMSnapshotReason vm_worker_queue_transfer_reason(const VMWorkerQueue *q)
{ return q?q->transfer_reason:SNAPSHOT_REASON_SCHEMA; }
VMQueueStatus vm_worker_queue_send_value(VMWorkerQueue *queue, const Value *value, VMQueueTicket *out)
{
    if(queue) queue->transfer_reason=SNAPSHOT_REASON_BYTES;
    if (out) *out = (VMQueueTicket){0};
    if (!queue || !queue->snapshots || !value || !out) return QUEUE_INVALID;
    if (queue->closed) return queue->aborted ? QUEUE_ABORTED : QUEUE_CLOSED;
    if (queue->sequence == UINT64_MAX) return QUEUE_LIMIT;
    Message *message = NULL;
    for (size_t i = 0; i < queue->message_limit; i++) {
        if (!queue->messages[i].id) { message = &queue->messages[i]; break; }
    }
    if (!message) return QUEUE_LIMIT;
    Value *copy = NULL;
    VMSnapshotStatus status = queue->authority ? vm_snapshot_create_authorized(queue->snapshots,queue->type,value,queue->scope_owner,queue->authority,queue->authority_context,&copy) : queue->scope_owner ? vm_snapshot_create_scoped(queue->snapshots, queue->type, value, queue->scope_owner, &copy) : vm_snapshot_create(queue->snapshots, queue->type, value, &copy);
    queue->transfer_reason=vm_snapshot_reason(queue->snapshots);
    switch (status) {
    case SNAPSHOT_INVALID: return QUEUE_INVALID;
    case SNAPSHOT_LIMIT: return QUEUE_LIMIT;
    case SNAPSHOT_CLOSED: return QUEUE_CLOSED;
    case SNAPSHOT_NO_MEMORY: return QUEUE_NO_MEMORY;
    case SNAPSHOT_OK: break;
    }
    /* No callbacks, suspension or allocation can intervene between admission and
     * publication. The slot also owns the eventual cancellation/disposition record. */
    *message = (Message){.id = ++queue->sequence, .state = QUEUE_PENDING, .payload.value = copy};
    *out = ticket(queue, message->id);
    advance(queue);
    return vm_worker_queue_send_status(queue, *out);
}

bool vm_worker_queue_value(const VMWorkerQueue *queue, VMQueueTicket id, Value **value)
{
    if (value) *value = NULL;
    Message *message = message_for(queue, id);
    if (!queue || !queue->snapshots || !value || !message || message->released ||
        (message->state != QUEUE_RECEIVED && message->state != QUEUE_DISCARDED)) return false;
    *value = message->payload.value;
    return true;
}

bool vm_worker_queue_received_value(const VMWorkerQueue *queue, VMQueueTicket id,
                                     Value **value, VMSchemaHandle **type)
{
    if (value) *value = NULL;
    if (type) *type = NULL;
    Message *message = message_for(queue, id);
    if (!value || !type || !message || message->state != QUEUE_RECEIVED ||
        !vm_worker_queue_value(queue, id, value)) return false;
    *type = queue->type;
    return true;
}

VMSchemaHandle *vm_worker_queue_type(const VMWorkerQueue *queue)
{
    return queue ? queue->type : NULL;
}

bool vm_worker_queue_is_typed(const VMWorkerQueue *queue)
{
    return queue && queue->snapshots;
}

size_t vm_worker_queue_snapshot_workspace(const VMWorkerQueue *queue)
{
    return queue ? vm_snapshot_budget_workspace(queue->snapshots) : 0;
}

VMQueueStatus vm_worker_queue_send_status(const VMWorkerQueue *queue, VMQueueTicket id)
{
    Message *message = message_for(queue, id);
    if (!message || message->sender_done) {
        return QUEUE_INVALID;
    }
    if (message->state == QUEUE_RECEIVED || message->state == QUEUE_DISCARDED) {
        return QUEUE_COMMITTED;
    }
    return message->state;
}

bool vm_worker_queue_cancel_send(VMWorkerQueue *queue, VMQueueTicket id)
{
    Message *message = message_for(queue, id);
    if (!message || message->sender_done || message->state != QUEUE_PENDING) {
        return false;
    }
    message->state = QUEUE_CANCELLED;
    release_payload(queue, message);
    advance(queue);
    return true;
}

bool vm_worker_queue_finish_send(VMWorkerQueue *queue, VMQueueTicket id)
{
    Message *message = message_for(queue, id);
    if (!message || message->sender_done || message->state == QUEUE_PENDING) {
        return false;
    }
    message->sender_done = true;
    reclaim(message);
    return true;
}

VMQueueStatus vm_worker_queue_receive(VMWorkerQueue *queue, VMQueueTicket *out)
{
    if (out) {
        *out = (VMQueueTicket){0};
    }
    if (!queue || !out) {
        return QUEUE_INVALID;
    }
    if (queue->sequence == UINT64_MAX) {
        return QUEUE_LIMIT;
    }
    Receiver *receiver = NULL;
    for (size_t i = 0; i < queue->receiver_limit; i++) {
        if (!queue->receivers[i].id) {
            receiver = &queue->receivers[i];
            break;
        }
    }
    if (!receiver) {
        return QUEUE_LIMIT;
    }
    *receiver = (Receiver){.id = ++queue->sequence, .state = QUEUE_PENDING};
    *out = ticket(queue, receiver->id);
    advance(queue);
    return receiver->state;
}

VMQueueStatus vm_worker_queue_receive_status(const VMWorkerQueue *queue, VMQueueTicket id,
                                             VMQueueTicket *out)
{
    if (out) {
        *out = (VMQueueTicket){0};
    }
    Receiver *receiver = receiver_for(queue, id);
    if (!receiver) {
        return QUEUE_INVALID;
    }
    if (out && receiver->state == QUEUE_RECEIVED) {
        *out = ticket(queue, receiver->message);
    }
    return receiver->state;
}

bool vm_worker_queue_cancel_receive(VMWorkerQueue *queue, VMQueueTicket id)
{
    Receiver *receiver = receiver_for(queue, id);
    if (!receiver || receiver->state != QUEUE_PENDING) {
        return false;
    }
    receiver->state = QUEUE_CANCELLED;
    return true;
}

bool vm_worker_queue_finish_receive(VMWorkerQueue *queue, VMQueueTicket id)
{
    Receiver *receiver = receiver_for(queue, id);
    if (!receiver || receiver->state == QUEUE_PENDING) {
        return false;
    }
    *receiver = (Receiver){0};
    return true;
}

bool vm_worker_queue_data(const VMWorkerQueue *queue, VMQueueTicket id, const uint8_t **data,
                          size_t *length)
{
    Message *message = message_for(queue, id);
    if (!message || queue->snapshots || !data || !length || message->released ||
        (message->state != QUEUE_RECEIVED && message->state != QUEUE_DISCARDED)) {
        return false;
    }
    *data = message->payload.data;
    *length = message->length;
    return true;
}

bool vm_worker_queue_release(VMWorkerQueue *queue, VMQueueTicket id)
{
    Message *message = message_for(queue, id);
    if (message && message->state == QUEUE_DISCARDED && !message->reported) {
        return false;
    }
    if (!message || message->released ||
        (message->state != QUEUE_RECEIVED && message->state != QUEUE_DISCARDED)) {
        return false;
    }
    release_payload(queue, message);
    reclaim(message);
    return true;
}

void vm_worker_queue_close(VMWorkerQueue *queue)
{
    if (!queue || queue->closed) {
        return;
    }
    queue->closed = true;
    vm_snapshot_budget_close(queue->snapshots);
    for (size_t i = 0; i < queue->message_limit; i++) {
        Message *message = &queue->messages[i];
        if (message->id && message->state == QUEUE_PENDING) {
            message->state = QUEUE_CLOSED;
            release_payload(queue, message);
        }
    }
    advance(queue);
}

void vm_worker_queue_abort(VMWorkerQueue *queue)
{
    if (!queue || queue->aborted) {
        return;
    }
    queue->closed = queue->aborted = true;
    vm_snapshot_budget_close(queue->snapshots);
    for (size_t i = 0; i < queue->message_limit; i++) {
        Message *message = &queue->messages[i];
        if (!message->id) {
            continue;
        }
        if (message->state == QUEUE_PENDING) {
            message->state = QUEUE_ABORTED;
            release_payload(queue, message);
        } else if (message->state == QUEUE_COMMITTED) {
            message->state = QUEUE_DISCARDED;
        }
    }
    advance(queue);
}

bool vm_worker_queue_discarded(VMWorkerQueue *queue, VMQueueTicket *out)
{
    if (!queue || !out) {
        return false;
    }
    for (size_t i = 0; i < queue->message_limit; i++) {
        Message *message = &queue->messages[i];
        if (message->id && message->state == QUEUE_DISCARDED && !message->reported) {
            message->reported = true;
            *out = ticket(queue, message->id);
            return true;
        }
    }
    return false;
}

VMQueueUsage vm_worker_queue_usage(const VMWorkerQueue *queue)
{
    VMQueueUsage usage = {0};
    if (!queue) {
        return usage;
    }
    usage.bytes = queue->snapshots ? vm_snapshot_budget_used(queue->snapshots) : queue->bytes;
    usage.buffered = buffered(queue);
    for (size_t i = 0; i < queue->message_limit; i++) {
        if (queue->messages[i].id) {
            usage.messages++;
            if(!queue->messages[i].sender_done) usage.operations++;
        }
    }
    for (size_t i = 0; i < queue->receiver_limit; i++) {
        if (queue->receivers[i].id) {
            usage.receivers++;
            usage.operations++;
        }
    }
    return usage;
}

void vm_worker_queue_destroy(VMWorkerQueue *queue)
{
    if (!queue) {
        return;
    }
    for (size_t i = 0; i < queue->message_limit; i++) {
        if (queue->snapshots) release(queue->messages[i].payload.value);
        else free(queue->messages[i].payload.data);
    }
    free(queue->messages);
    free(queue->receivers);
    vm_snapshot_budget_close(queue->snapshots);
    vm_snapshot_budget_release(queue->snapshots);
    vm_schema_handle_release(queue->type);
    free(queue);
}
