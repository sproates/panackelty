#ifndef PANACKELTY_SNAPSHOT_H
#define PANACKELTY_SNAPSHOT_H
#include "schema.h"

/* Internal single-owner data snapshot boundary. Queue/source authority is
 * handled outside this primitive. Inputs are borrowed for this synchronous call only. Native
 * callers supply valid scalar representations and readable pointer storage.
 * Graph/container layouts are checked; arbitrary C memory is not validated. */
typedef struct VMSnapshotBudget VMSnapshotBudget;
typedef struct VMSnapshotReservation VMSnapshotReservation;
typedef enum { SNAPSHOT_OK, SNAPSHOT_INVALID, SNAPSHOT_LIMIT, SNAPSHOT_CLOSED,
               SNAPSHOT_NO_MEMORY } VMSnapshotStatus;
/* Limits apply independently to retained payload allocations, distinct physical
 * nodes and traversal work (edges and memo lookups). Workspace is allocated once
 * and reported separately; max_nodes is bounded to 4096. */
VMSnapshotBudget *vm_snapshot_budget_create(size_t bytes, size_t max_nodes, size_t max_work);
/* Nested quotas share one serial traversal workspace and charge every ancestor.
 * At most 64 scope levels plus one channel quota; retained values keep the whole
 * chain alive after retirement. Closing a child never closes its siblings. */
#define VM_SNAPSHOT_MAX_BUDGET_DEPTH 65
VMSnapshotBudget *vm_snapshot_budget_child(VMSnapshotBudget *root, size_t bytes,
    size_t max_nodes, size_t max_work, size_t value_bytes, size_t value_depth);
VMSnapshotStatus vm_snapshot_budget_child_check(const VMSnapshotBudget *root,size_t bytes,
    size_t max_nodes,size_t max_work,size_t value_bytes,size_t value_depth);
bool vm_snapshot_budget_retain(VMSnapshotBudget *budget);
typedef enum { SNAPSHOT_REASON_SCHEMA, SNAPSHOT_REASON_BYTES, SNAPSHOT_REASON_NODES,
    SNAPSHOT_REASON_WORK, SNAPSHOT_REASON_DEPTH, SNAPSHOT_REASON_CAPABILITY } VMSnapshotReason;
VMSnapshotReason vm_snapshot_reason(const VMSnapshotBudget *);
/* Optional per-value ceilings for public scoped transfers; configure before use. */
bool vm_snapshot_budget_value_limits(VMSnapshotBudget *, size_t bytes, size_t depth);
void vm_snapshot_budget_close(VMSnapshotBudget *budget);
void vm_snapshot_budget_release(VMSnapshotBudget *budget);
size_t vm_snapshot_budget_used(const VMSnapshotBudget *budget);
size_t vm_snapshot_budget_workspace(const VMSnapshotBudget *budget);
VMSnapshotStatus vm_snapshot_create(VMSnapshotBudget *budget, VMSchemaHandle *type,
                                    const Value *source, Value **out);
/* Internal scope-context boundary. Only the owning adapter supplies owner;
 * source integers never select it. Ordinary snapshots still reject capabilities. */
VMSnapshotStatus vm_snapshot_create_scoped(VMSnapshotBudget *, VMSchemaHandle *,
                                         const Value *, uint64_t owner, Value **out);
/* Trusted synchronous authority predicate, supplied by the owning adapter.
 * It may permit ancestor endpoints, never arbitrary source-selected owners. */
typedef bool (*VMSnapshotAuthority)(const Value *,void *);
VMSnapshotStatus vm_snapshot_create_authorized(VMSnapshotBudget *,VMSchemaHandle *,
    const Value *,uint64_t,VMSnapshotAuthority,void *,Value **);
/* Callable captures only: the adapter verifies each callable against its live
 * program. Ordinary contexts/messages keep their existing eligibility rules. */
typedef bool (*VMSnapshotCallable)(const Value *,void *,uint32_t *);
VMSnapshotStatus vm_snapshot_create_capture(VMSnapshotBudget *,VMSchemaHandle *,
    const Value *,uint64_t,VMSnapshotAuthority,VMSnapshotCallable,void *,Value **);
/* Called only by Value destruction. Each copied node retains its reservation,
 * including independently owned copies of normally immortal Bool/Unit values. */
void vm_snapshot_value_release(VMSnapshotReservation *reservation);
#endif
