#ifndef PANACKELTY_WORKER_QUEUE_H
#define PANACKELTY_WORKER_QUEUE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "schema.h"
#include "snapshot.h"

/* Single-owner native byte or typed-snapshot transport, not a language channel. Payloads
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
    size_t bytes, messages, receivers, buffered, operations;
} VMQueueUsage;

/* Retained messages includes waiting sends, buffered data, received leases and
 * outcome records not yet acknowledged. Byte limit covers copied payload only;
 * fixed ticket arrays are separately bounded by messages/receivers. */
VMWorkerQueue *vm_worker_queue_create(size_t messages, size_t buffered, size_t receivers,
                                      size_t bytes);
/* A typed queue retains one closed schema and owns a snapshot budget. Byte and
 * typed entry points are deliberately separate; neither accepts the other mode.
 * Workspace has a separate setup bound and is reported below. Source/service
 * adapters still need their own invocation and endpoint authority checks. */
VMWorkerQueue *vm_worker_queue_create_typed(size_t messages, size_t buffered, size_t receivers,
    size_t bytes, VMSchemaHandle *type, size_t max_nodes, size_t max_work);
VMWorkerQueue *vm_worker_queue_create_shared(size_t messages,size_t buffered,size_t receivers,
    VMSnapshotBudget *root,size_t bytes,VMSchemaHandle *type,size_t nodes,size_t work,
    size_t value_bytes,size_t depth);
/* Synchronous admission borrows input only until return. No original reference
 * survives success, rejection or allocation failure. A free message slot and
 * its outcome record are checked before copying; publication is allocation-free. */
/* Trusted registry configuration, before the first send/receive. Enables
 * same-scope endpoint transfer only; never expose owner selection to source. */
bool vm_worker_queue_scope(VMWorkerQueue *,uint64_t owner);
/* The context must outlive this queue. It validates against the queue owner's
 * ancestry, not the sender's, so child endpoints cannot escape upwards. */
bool vm_worker_queue_authority(VMWorkerQueue *,VMSnapshotAuthority,void *);
VMSnapshotReason vm_worker_queue_transfer_reason(const VMWorkerQueue *);
VMQueueStatus vm_worker_queue_send_value(VMWorkerQueue *queue, const Value *value, VMQueueTicket *ticket);
/* Borrowed received/discarded snapshot. Retain a value/member before releasing
 * the message lease. Its full reservation may outlive this queue. */
bool vm_worker_queue_value(const VMWorkerQueue *queue, VMQueueTicket message, Value **value);
/* Borrowed payload and declared schema only for a live received lease. Discarded
 * messages are inspectable through value(), but cannot authorise dispatch. */
bool vm_worker_queue_received_value(const VMWorkerQueue *, VMQueueTicket, Value **, VMSchemaHandle **);
/* Borrowed declared payload schema; NULL for byte queues. */
VMSchemaHandle *vm_worker_queue_type(const VMWorkerQueue *);
bool vm_worker_queue_is_typed(const VMWorkerQueue *queue);
size_t vm_worker_queue_snapshot_workspace(const VMWorkerQueue *queue);
VMQueueStatus vm_worker_queue_send(VMWorkerQueue *queue, const uint8_t *data, size_t length,
                                   VMQueueTicket *ticket);
VMQueueStatus vm_worker_queue_send_status(const VMWorkerQueue *queue, VMQueueTicket ticket);
/* Cancellation succeeds only before commitment. Finish acknowledges the sender's
 * terminal outcome. For typed queues, payload charge remains until the last
 * snapshot alias dies, independently of the message slot and lease. */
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
/* bytes reports copied byte payloads, or retained snapshot allocations in typed
 * mode. It can remain nonzero with zero messages while received aliases live. */
VMQueueUsage vm_worker_queue_usage(const VMWorkerQueue *queue);
void vm_worker_queue_destroy(VMWorkerQueue *queue);

#ifdef PANACK_TEST_INJECT
/* Sampling only in instrumented tests; no counters or hot-path work in releases. */
typedef struct { size_t buffered, sends, receives, leases; } VMQueueTestStats;
VMQueueTestStats vm_worker_queue_test_stats(const VMWorkerQueue *);
#endif

#endif
