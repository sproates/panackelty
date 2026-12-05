#ifndef PANACKELTY_WORKER_SERVICE_H
#define PANACKELTY_WORKER_SERVICE_H

#include "worker_wait.h"

/* Internal single-thread service: exclusively owns queues and their bridges,
 * borrowing independent worker groups that must outlive it. No queue pointers
 * escape. Every queue mutation first reconciles ALL groups, even if callers
 * pumped or stopped them directly. Do not externally complete bound operations.
 * Group indices identify failure domains; one failing group does not stop another.
 * This is experimental byte transport, not crawler invocation authority. */
typedef struct VMWorkerService VMWorkerService;

typedef struct {
    size_t messages, buffered, receivers, bytes;
} VMWorkerQueueLimits;

typedef struct {
    size_t group, queue;
    VMOperationId operation;
    VMQueueStatus status;
    VMQueueTicket message;
    bool receive, wake_enqueued;
} VMServiceOutcome;

VMWorkerService *vm_worker_service_create(VMWorkerGroup *const *groups, size_t group_count,
                                          size_t waits_per_group, const VMWorkerQueueLimits *queues,
                                          size_t queue_count);
/* Registration reserves one bounded outcome slot; false has no transfer effect.
 * Send binds Void; receive binds Result[Bytes,Str]. Read errors are values, not
 * exceptions. A closed queue returns Error("worker queue closed") after draining. */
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
/* Refuses active waits, unreported outcomes, buffered messages and unreleased
 * leases. Stop groups, poll/drain outcomes, abort/drain buffered data, release
 * leases, then destroy. No group or pending effect is silently discarded. */
bool vm_worker_service_destroy(VMWorkerService *service);

#endif
