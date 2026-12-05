#ifndef PANACKELTY_WORKER_QUEUE_H
#define PANACKELTY_WORKER_QUEUE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Single-owner native byte-message transport, not a language channel. Payloads
 * are copied before acceptance: no caller pointer or language authority escapes.
 * Tickets represent bounded waiters; the service bridges ready tickets to VM
 * completions. No thread blocking, polling loop, callback or scheduler is owned
 * here. Ticket identity is scoped to this queue and never reused. */
typedef struct VMWorkerQueue VMWorkerQueue;

typedef struct {
    uint64_t owner, id;
} VMQueueTicket;

typedef enum {
    QUEUE_INVALID,
    QUEUE_PENDING,
    QUEUE_COMMITTED,
    QUEUE_RECEIVED,
    QUEUE_DISCARDED,
    QUEUE_CANCELLED,
    QUEUE_CLOSED,
    QUEUE_ABORTED,
    QUEUE_LIMIT,
    QUEUE_NO_MEMORY
} VMQueueStatus;

typedef struct {
    size_t bytes, messages, receivers, buffered;
} VMQueueUsage;

/* Retained messages includes waiting sends, buffered data, received leases and
 * outcome records not yet acknowledged. Byte limit covers copied payload only;
 * fixed ticket arrays are separately bounded by messages/receivers. */
VMWorkerQueue *vm_worker_queue_create(size_t messages, size_t buffered, size_t receivers,
                                      size_t bytes);
VMQueueStatus vm_worker_queue_send(VMWorkerQueue *queue, const uint8_t *data, size_t length,
                                   VMQueueTicket *ticket);
VMQueueStatus vm_worker_queue_send_status(const VMWorkerQueue *queue, VMQueueTicket ticket);
/* Cancellation succeeds only before commitment. Finish acknowledges the sender's
 * terminal outcome; a committed payload remains charged until released below. */
bool vm_worker_queue_cancel_send(VMWorkerQueue *queue, VMQueueTicket ticket);
bool vm_worker_queue_finish_send(VMWorkerQueue *queue, VMQueueTicket ticket);
VMQueueStatus vm_worker_queue_receive(VMWorkerQueue *queue, VMQueueTicket *ticket);
VMQueueStatus vm_worker_queue_receive_status(const VMWorkerQueue *queue, VMQueueTicket ticket,
                                             VMQueueTicket *message);
bool vm_worker_queue_cancel_receive(VMWorkerQueue *queue, VMQueueTicket ticket);
/* A received message lease survives acknowledgement of the receiver ticket. */
bool vm_worker_queue_finish_receive(VMWorkerQueue *queue, VMQueueTicket ticket);
/* Borrowed bytes only for a received/discarded lease, valid until release or
 * destruction. Zero-length messages succeed with length zero and may have NULL data. */
bool vm_worker_queue_data(const VMWorkerQueue *queue, VMQueueTicket message, const uint8_t **data,
                          size_t *length);
bool vm_worker_queue_release(VMWorkerQueue *queue, VMQueueTicket message);
void vm_worker_queue_close(VMWorkerQueue *queue);
void vm_worker_queue_abort(VMWorkerQueue *queue);
/* Abort dispositions use existing message slots, never the full data queue.
 * Each discarded committed message is reported once; release it after accounting. */
bool vm_worker_queue_discarded(VMWorkerQueue *queue, VMQueueTicket *message);
VMQueueUsage vm_worker_queue_usage(const VMWorkerQueue *queue);
void vm_worker_queue_destroy(VMWorkerQueue *queue);

#endif
