#ifndef PANACKELTY_WORKER_WAIT_H
#define PANACKELTY_WORKER_WAIT_H

#include "worker_group.h"
#include "worker_queue.h"

/* Bounded native bridge for experimental Void/Result[Bytes,Str] host waits and
 * distinct source Result[Unit,Str] sends / Result[Bytes,Str] receives.
 * Void wakes report readiness; reads deliver copied bytes. Neither acknowledges
 * an application sink or decodes application records.
 * One service thread owns this bridge and exclusively completes bound operations.
 * The group and all queues must outlive it. No callback runs from queue mutation.
 * Mandatory service barrier: after pumping or stopping groups, poll EVERY affected
 * bridge before any further mutation of their shared queues, including submission
 * through another bridge. Task termination alone does not remove queue waiters;
 * without this barrier a later queue operation can commit an ended task's transfer. */
typedef struct VMWorkerWaits VMWorkerWaits;

typedef struct {
    VMOperationId operation;
    VMWorkerQueue *queue;
    VMQueueStatus status;
    /* Send correlation identity, or a received lease transferred by next.
     * A send identity alone grants no release/receive ownership. */
    VMQueueTicket message;
    bool receive, wake_enqueued;
} VMWorkerWaitOutcome;

VMWorkerWaits *vm_worker_waits_create(VMWorkerGroup *group, size_t capacity);
/* Reserve an outcome slot before touching the queue. False means no transfer or
 * reservation occurred. True includes queue limit/closed/allocation errors, which
 * remain inspectable through next. Source allocation failures wake with a fatal
 * typed completion; ordinary queue errors remain recoverable.
 * Duplicate/stale/queued/read operations are refused without queue mutation. */
bool vm_worker_waits_send(VMWorkerWaits *waits, VMOperationId operation, VMWorkerQueue *queue,
                          const uint8_t *data, size_t length);
/* Native typed sends use Void readiness; the owner inspects terminal outcomes.
 * No typed language completion or source endpoint is implied. */
bool vm_worker_waits_send_value(VMWorkerWaits *, VMOperationId, VMWorkerQueue *, const Value *);
bool vm_worker_waits_receive(VMWorkerWaits *waits, VMOperationId operation, VMWorkerQueue *queue);
/* Typed read completion: Ok(copied bytes), or Error for terminal queue states.
 * Prepared once even under event-ring pressure. The queue lease remains charged
 * until next hands it to the owner for release. The VM's decoded copy has its own
 * lifetime; queue-byte limits are not a bound on application-owned values. */
bool vm_worker_waits_receive_read(VMWorkerWaits *waits, VMOperationId operation,
                                  VMWorkerQueue *queue);
bool vm_worker_waits_source(VMWorkerWaits *, VMOperationId, VMWorkerQueue *, bool, const uint8_t *,
                            size_t);
bool vm_worker_waits_source_value(VMWorkerWaits *, VMOperationId, VMWorkerQueue *, bool, const Value *);
/* Call after relevant queue transitions, and at the mandatory service barrier
 * above after group pumping/stopping. Do not call in a busy loop.
 * Bounded reconciliation and rotating delivery scans, no VM dispatch. A full
 * event ring retains readiness for retry.
 * Poll removes ended operations' still-uncommitted transfers. Committed messages
 * never requeue. Cancellation precedence depends on the service barrier.
 * Returns the number of records whose state advanced. */
size_t vm_worker_waits_poll(VMWorkerWaits *waits);
/* Service-owned arbitration separates the cancellation barrier from wake delivery.
 * Reconcile every shared bridge before complete_task or further queue mutation.
 * complete_task attempts at most one ready wake for that task, without VM dispatch. */
size_t vm_worker_waits_reconcile(VMWorkerWaits *waits);
bool vm_worker_waits_complete_task(VMWorkerWaits *waits, VMTaskId task);
/* Native owner revocation: cancel matching transfers only before commitment.
 * Terminal outcomes still wake/report through the usual path; never retract
 * an already committed transfer or requeue a received lease. */
void vm_worker_waits_revoke(VMWorkerWaits *waits, VMTaskId task, VMWorkerQueue *queue, bool sends,
                            bool receives);
bool vm_worker_waits_has_task(const VMWorkerWaits *waits, VMTaskId task);
/* Only after the operation ends. wake_enqueued does not mean observed: cancellation
 * can win after enqueue. Status records the transfer fact independently. Received
 * leases remain charged until the caller releases them, even on cancellation. */
bool vm_worker_waits_next(VMWorkerWaits *waits, VMWorkerWaitOutcome *outcome);
/* Refuses destruction while active waits or unreported outcomes remain. Stop the
 * group, poll, and drain outcomes/leases first; never destroy borrowed owners first. */
bool vm_worker_waits_destroy(VMWorkerWaits *waits);

#endif
