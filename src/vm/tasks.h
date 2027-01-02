#ifndef PANACKELTY_TASKS_H
#define PANACKELTY_TASKS_H

#include "vm.h"
#include "scoped_control.h"

/* Experimental, single-thread native task owner. No stable ABI, source spawning
 * or OS callback API. Network service requires an explicit native grant. Async
 * functions use typed read completions or owner-enabled worker operations;
 * ordinary functions retain fake print waits. The template VM's verified program
 * and snapshots must outlive the session. */
typedef struct VMTasks VMTasks;

typedef struct {
    uint64_t session;
    size_t slot;
    uint64_t incarnation;
} VMTaskId;

static inline bool vm_task_id_equal(VMTaskId a, VMTaskId b)
{
    return a.session == b.session && a.slot == b.slot && a.incarnation == b.incarnation;
}

typedef struct {
    VMTaskId task;
    uint64_t generation;
} VMOperationId;

typedef enum {
    TASK_INVALID,
    TASK_READY,
    TASK_WAITING,
    TASK_JOINING,
    TASK_COMPLETED,
    TASK_TRAPPED,
    TASK_EXITED,
    TASK_CANCELLED
} VMTaskStatus;

typedef struct {
    size_t registered, released, queued;
} VMTaskStats;

/* Fixed total admissions per session (slots are not reused), bounded event ring.
 * Zero/overflowing limits and an active template VM are rejected. */
VMTasks *vm_tasks_create(const VM *template_vm, size_t task_limit, size_t event_limit,
                         const char **error);
/* Reusable root-only execution arena for structured public owners. Admissions and
 * retirement occur only between pumps. Public scope/outcome ownership belongs to
 * the adapter, not scheduler parent links. Existing create() stays fixed-capacity. */
VMTasks *vm_tasks_create_reusable(const VM *, size_t, size_t, const char **);
/* Retire a terminal root after the adapter has reconciled real backend producers.
 * Borrowed results/errors cease to be valid; retain/copy an outcome first. Queued
 * completions still carry the old incarnation and can only be discarded. */
bool vm_tasks_retire(VMTasks *, VMTaskId);
/* {0,0,0} creates a root. A child requires a READY or WAITING parent. Earlier
 * ancestor deadlines are inherited. UINT64_MAX means no deadline; units are
 * arbitrary virtual monotonic ticks. Returns {0,0,0} on failure with no admission.
 */
VMTaskId vm_tasks_spawn(VMTasks *tasks, VMTaskId parent, Function *function, Value **arguments,
                        uint64_t deadline, const char **error);
/* Explicit native-owner permission for this task's TCP/HTTP client operations.
 * Grant before the session's first pump (including a zero-budget pump). Never
 * inherited by children; grants neither listeners nor other host services. */
bool vm_tasks_enable_network(VMTasks *, VMTaskId);
/* Configure before admissions. Each task lazily creates its producer ledger. */
bool vm_tasks_enable_process(VMTasks *);
bool vm_tasks_enable_io(VMTasks *,unsigned);
bool vm_tasks_host_wait(const VMTasks *, VMTaskId);
/* Native synchronous typed entry with a closed generic environment. */
VMTaskId vm_tasks_spawn_typed(VMTasks *, VMTaskId, Function *, Value **,
    VMSchemaHandle *const *, size_t, uint64_t, const char **);
/* Named async root with closed generic arguments; distinct from sync entry. */
VMTaskId vm_tasks_spawn_typed_async(VMTasks *, Function *, Value **,
    VMSchemaHandle *const *, size_t, uint64_t, const char **);
/* Admit a named/closure async callable from this verified program. Explicit arity
 * excludes captures. Successful admission retains captures/arguments in the frame;
 * the caller may release the callable immediately. No capture/State rules change. */
VMTaskId vm_tasks_spawn_callable(VMTasks *tasks, VMTaskId parent, Value *callable,
                                 Value **arguments, size_t arity, uint64_t deadline,
                                 const char **error);
/* FIFO completions, expired deadlines and nonblocking service polls, then
 * round-robin bytecode dispatch.
 * Zero budget still processes events/deadlines. Time may not move backwards.
 * Cancellation after enqueue but before delivery wins; deadlines cancel a task
 * even if its operation was just delivered. Budget counts dispatched VM steps,
 * not cleanup/event work or wall-clock time. Returns false on invalid/re-entry.
 */
const VMScopedRequest *vm_tasks_scoped_request(const VMTasks *, VMTaskId);
bool vm_tasks_complete_scoped(VMTasks *, VMTaskId, Value *, const char *);
bool vm_tasks_pump(VMTasks *tasks, uint64_t now, size_t budget);
bool vm_tasks_cancel(VMTasks *tasks, VMTaskId task);
/* READY roots only; descendants do not contribute to this count. */
size_t vm_tasks_ready_roots(const VMTasks *tasks);
/* Reusable root arena: ready dispatch or queued completions prevent an idle pause. */
bool vm_tasks_idle(const VMTasks *);
/* Retained terminal records; monotonic in fixed mode, decremented on retirement. */
size_t vm_tasks_terminal_count(const VMTasks *tasks);
VMTaskStatus vm_tasks_status(const VMTasks *tasks, VMTaskId task);
/* Borrowed task result/error, valid until retirement or session destruction. Results exist
 * only for TASK_COMPLETED. Errors are static strings. Exit status is meaningful
 * only for TASK_EXITED. Records remain inspectable in task-creation order. */
Value *vm_tasks_result(const VMTasks *tasks, VMTaskId task);
bool vm_tasks_unsupported_service(const VMTasks *, VMTaskId);
const char *vm_tasks_error(const VMTasks *tasks, VMTaskId task);
size_t vm_tasks_exit_status(const VMTasks *tasks, VMTaskId task);
/* Exposes the pending fake print or read and its retained input. Complete is a typed
 * Void acknowledgement or a static error, never arbitrary VM data. Enqueue
 * rejects stale/wrong-session/duplicate operations and a full queue without
 * changing the wait; retry after pumping. No VM execution occurs inline. */
bool vm_tasks_pending(const VMTasks *tasks, VMTaskId task, VMOperationId *operation, Value **input);
/* Inspect the exact generation without submitting an event. A queued completion
 * is still pending but cannot be claimed by another native adapter. */
typedef enum {
    TASK_WAIT_NONE,
    TASK_WAIT_VOID,
    TASK_WAIT_READ,
    TASK_WAIT_QUEUED,
    TASK_WAIT_WORKER_SEND,
    TASK_WAIT_WORKER_RECEIVE
} VMTaskWait;

bool vm_tasks_worker_request(const VMTasks *, VMTaskId, VMOperationId *, Value **, Value **);
bool vm_tasks_complete_worker(VMTasks *, VMOperationId, VMWorkerOperation, Value *);
/* One native source adapter per task session. Nonzero owners cannot replace
 * another live owner. Clear only the matching owner's grant on teardown. */
/* Called synchronously during registration with borrowed input, before suspension.
 * The owner must decide admission without retaining the original input. */
typedef bool (*VMWorkerAdmission)(void *, VMOperationId, VMWorkerOperation, Value *, Value *);
bool vm_tasks_worker_admission(VMTasks *, uint64_t, VMWorkerAdmission, void *);
/* Shared native adapter identity namespace; owning-thread only, zero on exhaustion. */
uint64_t vm_worker_owner_identity(void);
bool vm_tasks_worker_owner(VMTasks *, uint64_t, bool);
VMTaskWait vm_tasks_wait(const VMTasks *tasks, VMOperationId operation);
bool vm_tasks_complete(VMTasks *tasks, VMOperationId operation, const char *error);
/* Typed async completion is retained only if enqueued, including invalid data
 * whose delivery must trap. Cancellation discards queued results safely. */
bool vm_tasks_complete_read(VMTasks *tasks, VMOperationId operation, Value *result);
uint64_t vm_tasks_next_deadline(const VMTasks *tasks);
VMTaskStats vm_tasks_stats(const VMTasks *tasks);
/* Cancels all remaining work and releases each fake request once. Fake requests
 * have no external producers. Real backends must quiesce before freeing a session;
 * calling any API with a destroyed session pointer is invalid. */
bool vm_tasks_destroy(VMTasks *tasks);

#endif
