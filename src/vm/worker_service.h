#ifndef PANACKELTY_WORKER_SERVICE_H
#define PANACKELTY_WORKER_SERVICE_H

#include "worker_wait.h"

/* Internal single-thread service: exclusively owns queues and their bridges,
 * borrowing independent worker groups that must outlive it. No queue pointers
 * escape. Every queue mutation first reconciles ALL groups, even if callers
 * pumped or stopped them directly. Do not externally complete bound operations.
 * Group indices identify failure domains; one failing group does not stop another.
 * Source endpoints are opaque arguments minted only by this native owner; no
 * source constructor, scheduler or stable embedding ABI is exposed. */
typedef struct VMWorkerService VMWorkerService;

typedef struct {
    size_t messages, buffered, receivers, bytes;
} VMWorkerQueueLimits;

/* Optional per-queue configuration. NULL type selects the byte queue and requires
 * zero snapshot limits. A non-NULL type is retained by the native typed queue. */
typedef struct {
    VMSchemaHandle *type;
    size_t max_nodes, max_work;
} VMWorkerQueueSchema;

typedef struct {
    size_t group, queue;
    VMOperationId operation;
    VMQueueStatus status;
    VMQueueTicket message;
    bool receive, wake_enqueued;
} VMServiceOutcome;

typedef struct {
    uint64_t service, generation;
} VMServiceInvocation;

enum { VM_SERVICE_SEND = 1, VM_SERVICE_RECEIVE = 2 };

/* Prepare consumes bounded authority capacity; bind once before pumping the
 * newly admitted worker. Failed binding leaves established authority untouched.
 * End also releases an unbound reservation. Endpoint values contain identities,
 * never borrowed service pointers, and cannot mint or expand authority. */
bool vm_worker_service_prepare(VMWorkerService *, size_t, const uint8_t *, size_t,
                               VMServiceInvocation *);
bool vm_worker_service_bind(VMWorkerService *, VMServiceInvocation, VMTaskId);
Value *vm_worker_service_endpoint(VMWorkerService *, VMServiceInvocation, size_t);
/* Native descriptor binding only; current source byte operations reject this
 * endpoint. The payload argument must exactly match the typed queue schema. */
Value *vm_worker_service_endpoint_typed(VMWorkerService *, VMServiceInvocation, size_t,
    VMSchemaHandle *endpoint_type);
/* Poll source requests/rejections without dispatching bytecode. The owner must
 * also drain next/release leases fairly while workers remain live. Rejections
 * reserve no transfer outcome and never retry the rejected transfer. */
void vm_worker_service_source_poll(VMWorkerService *);

/* Trusted native owner starts one invocation per task at a current, unqueued
 * wait. grants has exactly queue_count entries, each a SEND/RECEIVE bitmask.
 * Capacity is group_count * waits_per_group. Tokens never reuse generations.
 * Old waits/outcomes must be drained before beginning another invocation.
 * Caller operation IDs must come from the VM, never untrusted source values. */
bool vm_worker_service_begin(VMWorkerService *service, size_t group, VMOperationId current,
                             const uint8_t *grants, size_t count, VMServiceInvocation *invocation);
/* Only removes permissions; cannot restore them or change the owning task.
 * Revocation removes uncommitted waiters before any further queue matching.
 * Committed effects remain observable. End revokes every queue and expires token. */
bool vm_worker_service_restrict(VMWorkerService *service, VMServiceInvocation invocation,
                                size_t queue, uint8_t grants);
bool vm_worker_service_end(VMWorkerService *service, VMServiceInvocation invocation);
bool vm_worker_service_invoke_send(VMWorkerService *service, VMServiceInvocation invocation,
                                   VMOperationId caller, size_t queue, const uint8_t *data,
                                   size_t length);
bool vm_worker_service_invoke_receive(VMWorkerService *service, VMServiceInvocation invocation,
                                      VMOperationId caller, size_t queue);

VMWorkerService *vm_worker_service_create(VMWorkerGroup *const *groups, size_t group_count,
                                          size_t waits_per_group, const VMWorkerQueueLimits *queues,
                                          size_t queue_count);
/* schemas is NULL for all-byte service, or has exactly queue_count entries.
 * Typed queues currently expose native Void readiness and borrowed value leases,
 * not language Result completions. As with native byte sends, error readiness
 * traps the native waiting task; queue facts remain in owner outcomes. Source
 * endpoint minting refuses typed queues. */
VMWorkerService *vm_worker_service_create_configured(VMWorkerGroup *const *, size_t, size_t,
    const VMWorkerQueueLimits *, const VMWorkerQueueSchema *, size_t);
bool vm_worker_service_send_value(VMWorkerService *, size_t, size_t, VMOperationId, const Value *);
bool vm_worker_service_receive_value(VMWorkerService *, size_t, size_t, VMOperationId);
bool vm_worker_service_invoke_send_value(VMWorkerService *, VMServiceInvocation,
    VMOperationId, size_t, const Value *);
bool vm_worker_service_invoke_receive_value(VMWorkerService *, VMServiceInvocation,
    VMOperationId, size_t);
/* Borrowed snapshot; retain it or a member before releasing the lease. */
bool vm_worker_service_value(const VMWorkerService *, size_t, VMQueueTicket, Value **);
/* Trusted owner dispatches a received lease into an unstarted registered group.
 * Handler contract checking and slot admission are atomic; the owner still drains
 * the lease and marks expected completion explicitly. No source authority is minted. */
VMTaskId vm_worker_service_dispatch_received(VMWorkerService *, size_t queue,
    VMQueueTicket, size_t group, Function *, uint64_t deadline, const char **error);
VMTaskId vm_worker_service_dispatch_received_typed(VMWorkerService *, size_t queue,
    VMQueueTicket, size_t group, Function *, VMSchemaHandle *const *, size_t,
    uint64_t deadline, const char **error);
/* Registration reserves one bounded outcome slot; false has no transfer effect.
 * These trusted-owner entry points refuse tasks with an active invocation;
 * use invoke_send/invoke_receive for those. Send binds Void; receive binds Result[Bytes,Str]. Read
 * errors are values, not exceptions. A closed queue returns Error("worker queue closed") after
 * draining. */
bool vm_worker_service_send(VMWorkerService *service, size_t group, size_t queue,
                            VMOperationId operation, const uint8_t *data, size_t length);
bool vm_worker_service_receive(VMWorkerService *service, size_t group, size_t queue,
                               VMOperationId operation);
void vm_worker_service_poll(VMWorkerService *service);
bool vm_worker_service_next(VMWorkerService *service, VMServiceOutcome *outcome);
bool vm_worker_service_close(VMWorkerService *service, size_t queue);
bool vm_worker_service_abort(VMWorkerService *service, size_t queue);
bool vm_worker_service_discarded(VMWorkerService *service, size_t queue, VMQueueTicket *message);
/* Data is borrowed until release. Only returned receive/discard leases authorise
 * release; a sender correlation ID is not a lease. No source capability is implied. */
bool vm_worker_service_data(const VMWorkerService *service, size_t queue, VMQueueTicket message,
                            const uint8_t **bytes, size_t *length);
bool vm_worker_service_release(VMWorkerService *service, size_t queue, VMQueueTicket message);
VMQueueUsage vm_worker_service_usage(const VMWorkerService *service, size_t queue);
/* Refuses active invocations, waits, unreported outcomes, buffered messages and
 * unreleased leases. Escaped typed aliases may outlive a drained service. End
 * invocations or stop groups, poll/drain outcomes, abort/drain buffered data, release
 * leases, then destroy. No group or pending effect is silently discarded. */
bool vm_worker_service_destroy(VMWorkerService *service);

#endif
