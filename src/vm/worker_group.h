#ifndef PANACKELTY_WORKER_GROUP_H
#define PANACKELTY_WORKER_GROUP_H

#include "tasks.h"
#include "worker_queue.h"

/* Internal, single-owner native service boundary. Not a source task API or stable
 * embedding ABI. Uses the experimental task host protocol; real backends must be
 * quiesced by the service before destruction. Ordinary task trees are unchanged. */
typedef struct VMWorkerGroup VMWorkerGroup;

typedef enum {
    WORKER_EXPECTED,
    WORKER_PREMATURE_RETURN,
    WORKER_FAILED,
    WORKER_STOPPED
} VMWorkerReason;

typedef struct {
    VMTaskId task;
    VMTaskStatus status;
    VMWorkerReason reason;
    size_t exit_status; /* Meaningful only for TASK_EXITED. */
} VMWorkerOutcome;

VMWorkerGroup *vm_worker_group_create(const VM *vm, size_t workers, size_t events,
                                      const char **error);
/* Registration is frozen by start. Workers are independent roots owned by the
 * group, never children of the caller's task. No replacement slots are admitted. */
VMTaskId vm_worker_group_add(VMWorkerGroup *group, Function *function, Value **arguments,
                             uint64_t deadline, const char **error);
VMTaskId vm_worker_group_add_callable(VMWorkerGroup *group, Value *callable, Value **arguments,
                                      size_t arity, uint64_t deadline, const char **error);
/* Native admission from a typed received lease into a verified, one-argument,
 * non-generic handler in this group's Program. Requires exact declared schema;
 * execution still checks the actual argument and result. No implicit conversion.
 * Success retains the payload through its frame, but never releases the lease or
 * acknowledges a sink. Failure consumes no worker slot. Program outlives group. */
VMTaskId vm_worker_group_add_received(VMWorkerGroup *, VMWorkerQueue *, VMQueueTicket,
    Function *, uint64_t deadline, const char **error);
/* Explicit hidden generic arguments must be closed handles in the handler's
 * artifact universe. They are not ordinary source arguments or inferred from data. */
VMTaskId vm_worker_group_add_received_typed(VMWorkerGroup *, VMWorkerQueue *, VMQueueTicket,
    Function *, VMSchemaHandle *const *, size_t, uint64_t, const char **);
bool vm_worker_group_start(VMWorkerGroup *group);
/* Native-owner opt-in for one registered worker's TCP/HTTP clients. Only before
 * start; no source grant, listener permission, child inheritance or URL policy. */
bool vm_worker_group_enable_network(VMWorkerGroup *, VMTaskId);
/* Mark before pumping an operation that may normally terminate this worker.
 * Only normal completion is expected; a trap/exit/deadline remains a failure. */
bool vm_worker_group_expect_completion(VMWorkerGroup *group, VMTaskId task);
bool vm_worker_group_pump(VMWorkerGroup *group, uint64_t now, size_t budget);
/* Stop is terminal and idempotent. Graceful draining belongs to the adapter and
 * must happen before this call. Outcomes remain available after stopping. */
void vm_worker_group_stop(VMWorkerGroup *group);
bool vm_worker_group_failed(const VMWorkerGroup *group);
bool vm_worker_group_done(const VMWorkerGroup *group);
VMTaskStatus vm_worker_group_status(const VMWorkerGroup *group, VMTaskId task);
/* Each terminal outcome is returned once, without allocation or a data queue.
 * Result/error values are borrowed until group destruction. */
bool vm_worker_group_next(VMWorkerGroup *group, VMWorkerOutcome *outcome);
Value *vm_worker_group_result(const VMWorkerGroup *group, VMTaskId task);
const char *vm_worker_group_error(const VMWorkerGroup *group, VMTaskId task);
bool vm_worker_group_pending(const VMWorkerGroup *group, VMTaskId task, VMOperationId *operation,
                             Value **input);
bool vm_worker_group_complete(VMWorkerGroup *group, VMOperationId operation, const char *error);
VMTaskWait vm_worker_group_wait(const VMWorkerGroup *group, VMOperationId operation);
bool vm_worker_group_complete_read(VMWorkerGroup *group, VMOperationId operation, Value *result);
void vm_worker_group_destroy(VMWorkerGroup *group);
size_t vm_worker_group_capacity(const VMWorkerGroup *);
VMTaskId vm_worker_group_at(const VMWorkerGroup *, size_t);
bool vm_worker_group_request(const VMWorkerGroup *, VMTaskId, VMOperationId *, Value **, Value **);
bool vm_worker_group_complete_worker(VMWorkerGroup *, VMOperationId, VMWorkerOperation, Value *);
bool vm_worker_group_source_admission(VMWorkerGroup *, uint64_t, VMWorkerAdmission, void *);
bool vm_worker_group_source_owner(VMWorkerGroup *, uint64_t, bool);

#endif
