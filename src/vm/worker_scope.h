#ifndef PANACKELTY_WORKER_SCOPE_H
#define PANACKELTY_WORKER_SCOPE_H

#include "tasks.h"
#include "snapshot.h"
#include "worker_channels.h"

/* Internal scoped-task/channel owner, not a public embedding
 * ABI. IDs/claims are trusted adapter records; never decode them from source
 * integers. The verified-value boundary below supplies source authority.
 * Single owning thread; nested native owners share ancestor quotas and root
 * scheduling. Public continuations borrow ancestor endpoints, with caller-owned
 * waits and channel-owner payload charges. Invocation-derived async process grants; no reentrant entry.
 * Public channel operations complete between dispatches through owned tickets.
 * Allocation/VM faults are terminal integration failures, never user Error(E).
 * The verified Program and template invocation snapshots must outlive the tree.
 * Returned immutable data may outlive both. */
typedef struct VMWorkerScope VMWorkerScope;
/* Internal invocation-derived grant; configure a root before its body starts. */
bool vm_worker_scope_enable_process(VMWorkerScope *);
bool vm_worker_scope_enable_io(VMWorkerScope *,unsigned);
bool vm_worker_scope_idle(const VMWorkerScope *);
typedef struct { uint64_t owner, generation; size_t slot; } VMScopedTask;
typedef struct { VMScopedTask target, caller; } VMScopedJoin;
typedef enum { SCOPE_CANCEL_ON_ERROR, SCOPE_ISOLATE } VMScopedPolicy;
typedef enum {
    SCOPE_NEW, SCOPE_RUNNING, SCOPE_DRAINING, SCOPE_SUCCEEDED, SCOPE_BODY_FAILED,
    SCOPE_TASK_FAILED, SCOPE_UNOBSERVED_FAILURE, SCOPE_CANCELLED, SCOPE_DEADLINE,
    SCOPE_FAULT
} VMScopedStatus;
typedef enum {
    SCOPED_OK, SCOPED_WAITING, SCOPED_FAILED, SCOPED_CANCELLED, SCOPED_CLOSED,
    SCOPED_FOREIGN, SCOPED_INVALID, SCOPED_ALREADY_JOINED, SCOPED_SELF_JOIN,
    SCOPED_ACTIVE_LIMIT, SCOPED_RECORD_LIMIT, SCOPED_INVALID_HANDLER,
    SCOPED_TRANSFER, SCOPED_NO_MEMORY, SCOPED_FAULT, SCOPED_SCOPE_LIMIT,
    SCOPED_BYTE_LIMIT=20, SCOPED_NODE_LIMIT, SCOPED_WORK_LIMIT, SCOPED_DEPTH_LIMIT, SCOPED_CAPABILITY,
    SCOPED_CHANNEL_RELEASED=30, SCOPED_CHANNEL_CLOSED, SCOPED_CHANNEL_BUSY,
    SCOPED_CHANNEL_LIMIT, SCOPED_QUEUE_LIMIT, SCOPED_OPERATION_LIMIT, SCOPED_CHANNEL_OPTIONS
} VMScopedResult;
typedef struct {
    size_t active_tasks, task_records, snapshot_bytes, value_nodes, value_work;
    uint64_t deadline; /* Absolute owner clock, UINT64_MAX means none. */
} VMScopedLimits;
typedef enum {
    SCOPED_FAULT_NONE, SCOPED_FAULT_EXECUTION, SCOPED_FAULT_EXIT,
    SCOPED_FAULT_UNSUPPORTED, SCOPED_FAULT_RESULT, SCOPED_FAULT_TRANSFER,
    SCOPED_FAULT_ALLOCATION, SCOPED_FAULT_INTERNAL
} VMScopedFault;
typedef struct {
    size_t active, records, snapshot_bytes, failed, unobserved;
    VMScopedTask first_failure;
    VMScopedFault fault;
    size_t exit_status;
    VMScopedTask fault_task;
} VMScopedStats;

VMWorkerScope *vm_worker_scope_create(const VM *, VMScopedLimits, VMScopedPolicy,
                                      const char **error);
/* Child owners belong to an active task, reserve an owner record, and inherit
 * tighter snapshot ceilings/deadlines. Admission of their body is separate and
 * may fail promptly. Only the root may pump. Destroying an ancestor invalidates
 * all borrowed child pointers; a child may be destroyed independently first. */
typedef struct { size_t scopes,active,records,channels,capacity,operations; } VMScopedTreeStats;
VMScopedTreeStats vm_worker_scope_tree_stats(const VMWorkerScope *);
bool vm_worker_scope_scope_limit(VMWorkerScope *,size_t);
VMScopedResult vm_worker_scope_child(VMWorkerScope *,VMScopedTask,VMScopedLimits,
    VMScopedPolicy,VMWorkerScope **,const char **);
/* Internal verified-value boundary. These do not run source code. */
VMScopedResult vm_worker_scope_capability(VMWorkerScope *, VMSchemaHandle *, Value **);
VMScopedResult vm_worker_scope_task_capability(VMWorkerScope *, VMScopedTask, VMSchemaHandle *, Value **);
VMScopedResult vm_worker_scope_check_capability(VMWorkerScope *, const Value *);
VMScopedResult vm_worker_scope_task_identity(VMWorkerScope *, const Value *, VMScopedTask *);
bool vm_worker_scope_value_limits(VMWorkerScope *, size_t, size_t);
bool vm_worker_scope_channel_limits(VMWorkerScope *,size_t channels,size_t capacity,size_t operations);
VMChannelStatus vm_worker_scope_channel_open(VMWorkerScope *,VMSchemaHandle *,size_t,VMChannelOptions,VMChannelId *);
/* Borrowed, possibly NULL until first channel admission. Native owner adapters only. */
VMWorkerChannels *vm_worker_scope_channels(VMWorkerScope *);
bool vm_worker_scope_diagnostic(const VMWorkerScope *, size_t, VMScopedTask *, Value **, Value **);
/* Named async entry with one data context and canonical Result[R,E]. Closed
 * generic arguments are retained by execution. No user code runs on admission.
 * Start admits the coordinator; spawn admits independent same-scope peers. */
VMScopedResult vm_worker_scope_start(VMWorkerScope *, Function *, Value *,
    VMSchemaHandle *const *, size_t, VMScopedTask *);
VMScopedResult vm_worker_scope_spawn(VMWorkerScope *, Function *, Value *,
    VMSchemaHandle *const *, size_t, VMScopedTask *);
VMScopedResult vm_worker_scope_admit_callable(VMWorkerScope *, Value *, Value *, bool, VMScopedTask *);
bool vm_worker_scope_pump(VMWorkerScope *, uint64_t now, size_t steps);
VMScopedResult vm_worker_scope_cancel_task(VMWorkerScope *, VMScopedTask);
void vm_worker_scope_cancel(VMWorkerScope *);
/* Begin claims a target once, even while pending. Take transfers the immutable
 * payload and retires its outcome. Cancelling/finishing a claimant never observes
 * its target's failure. Claims are native owner records, not source tokens. */
VMScopedResult vm_worker_scope_join_begin(VMWorkerScope *, VMScopedTask caller,
                                         VMScopedTask target, VMScopedJoin *);
VMScopedResult vm_worker_scope_join_take(VMWorkerScope *, VMScopedJoin, Value **);
VMScopedStatus vm_worker_scope_status(const VMWorkerScope *);
VMScopedStats vm_worker_scope_stats(const VMWorkerScope *);
/* Borrowed coordinator success/error payload, available after quiescence. */
Value *vm_worker_scope_result(const VMWorkerScope *);
void vm_worker_scope_destroy(VMWorkerScope *);
#endif
