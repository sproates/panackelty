#include "worker_queue.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    uint64_t id;
    VMQueueStatus state;
    uint8_t *data;
    size_t length;
    bool sender_done, released, reported;
} Message;

typedef struct {
    uint64_t id, message;
    VMQueueStatus state;
} Receiver;

struct VMWorkerQueue {
    uint64_t identity, sequence;
    Message *messages;
    Receiver *receivers;
    size_t message_limit, buffer_limit, receiver_limit, byte_limit, bytes;
    bool closed, aborted;
};

static uint64_t last_queue;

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
    free(message->data);
    message->data = NULL;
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
    if (!queue || !out || (length && !data)) {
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
        (Message){.id = ++queue->sequence, .state = QUEUE_PENDING, .data = copy, .length = length};
    queue->bytes += length;
    *out = ticket(queue, message->id);
    advance(queue);
    return vm_worker_queue_send_status(queue, *out);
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
    if (!message || !data || !length || message->released ||
        (message->state != QUEUE_RECEIVED && message->state != QUEUE_DISCARDED)) {
        return false;
    }
    *data = message->data;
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
    usage.bytes = queue->bytes;
    usage.buffered = buffered(queue);
    for (size_t i = 0; i < queue->message_limit; i++) {
        if (queue->messages[i].id) {
            usage.messages++;
        }
    }
    for (size_t i = 0; i < queue->receiver_limit; i++) {
        if (queue->receivers[i].id) {
            usage.receivers++;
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
        free(queue->messages[i].data);
    }
    free(queue->messages);
    free(queue->receivers);
    free(queue);
}
