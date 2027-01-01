#include "worker_scope.h"
#include "typed_native.h"
#include <stdlib.h>

/* Execution slots and outcome slots deliberately have separate generations.
 * A terminal outcome retains only its copied payload, never a VM frame. */
typedef enum { RECORD_EMPTY, RECORD_ACTIVE, RECORD_OK, RECORD_ERROR,
               RECORD_CANCELLED, RECORD_FAULT } RecordState;
typedef struct {
    uint64_t generation;
    VMTaskId execution;
    VMScopedTask claimant;
    RecordState state;
    VMSchemaHandle *result;
    Value *payload;
    bool claimed;
} Record;
struct VMWorkerScope {
    VMTasks *tasks;
    Program *program;
    Record *records;
    VMSnapshotBudget *snapshots;
    VMScopedLimits limits;
    VMScopedStats stats;
    VMScopedPolicy policy;
    VMScopedStatus status, stopping;
    uint64_t identity, now;
    VMScopedTask body;
    Value *body_payload;
    bool busy;
};

static VMScopedTask identity(const VMWorkerScope *s, size_t slot)
{
    return (VMScopedTask){s->identity, s->records[slot].generation, slot + 1};
}
static bool same(VMScopedTask a, VMScopedTask b)
{
    return a.owner == b.owner && a.slot == b.slot && a.generation == b.generation;
}
static bool closed(const VMWorkerScope *s) { return !s || s->status >= SCOPE_SUCCEEDED; }
static Record *lookup(VMWorkerScope *s, VMScopedTask id, VMScopedResult *error)
{
    if (closed(s)) { *error = SCOPED_CLOSED; return NULL; }
    if (id.owner != s->identity) { *error = SCOPED_FOREIGN; return NULL; }
    if (!id.slot || id.slot > s->limits.task_records || !id.generation) {
        *error = SCOPED_INVALID; return NULL;
    }
    Record *r = &s->records[id.slot - 1];
    if (id.generation < r->generation ||
        (id.generation == r->generation && r->state == RECORD_EMPTY)) {
        *error = SCOPED_ALREADY_JOINED; return NULL;
    }
    if (id.generation != r->generation) { *error = SCOPED_INVALID; return NULL; }
    *error = SCOPED_OK;
    return r;
}
static void discard(Record *r)
{
    release(r->payload);
    vm_schema_handle_release(r->result);
    *r = (Record){.generation = r->generation};
}

VMWorkerScope *vm_worker_scope_create(const VM *vm, VMScopedLimits limits,
                                      VMScopedPolicy policy, const char **error)
{
    *error = "invalid scoped worker configuration";
    if (!vm || !vm->program || !vm->program->verified_typed ||
        !program_typed_version(vm->program->typed_version) || !vm->program->schema_owner || vm->execution ||
        !limits.active_tasks || limits.task_records < limits.active_tasks ||
        limits.task_records > SIZE_MAX / sizeof(Record) || !limits.snapshot_bytes ||
        !limits.value_nodes || limits.value_nodes > 4096 || !limits.value_work ||
        limits.value_work > 1048576 || (policy != SCOPE_CANCEL_ON_ERROR && policy != SCOPE_ISOLATE)) return NULL;
    VMWorkerScope *s = calloc(1, sizeof(*s));
    if (!s) { *error = "native VM out of memory"; return NULL; }
    s->limits = limits; s->policy = policy; s->program = vm->program;
    s->records = calloc(limits.task_records, sizeof(Record));
    s->snapshots = vm_snapshot_budget_create(limits.snapshot_bytes, limits.value_nodes, limits.value_work);
    s->tasks = vm_tasks_create_reusable(vm, limits.active_tasks, limits.active_tasks, error);
    s->identity = vm_worker_owner_identity();
    if (!s->records || !s->snapshots || !s->tasks || !s->identity) {
        vm_worker_scope_destroy(s);
        *error = "native scoped worker owner unavailable";
        return NULL;
    }
    *error = NULL;
    return s;
}

static void stop(VMWorkerScope *, VMScopedStatus);
static void collect(VMWorkerScope *);
static void finish(VMWorkerScope *);
static VMScopedResult allocation_failure(VMWorkerScope *s)
{
    s->stats.fault = SCOPED_FAULT_ALLOCATION;
    stop(s, SCOPE_FAULT); collect(s);
    s->stopping = SCOPE_FAULT;
    if (s->status == SCOPE_NEW) s->status = SCOPE_FAULT;
    finish(s);
    return SCOPED_NO_MEMORY;
}

/* Only the owner turns execution identities into source capabilities. Task
 * payload arguments must match its retained canonical Result contract. */
VMScopedResult vm_worker_scope_capability(VMWorkerScope *s, VMSchemaHandle *type, Value **out)
{
    if (!out) return SCOPED_INVALID;
    *out = NULL;
    if (closed(s)) return SCOPED_CLOSED;
    if (!type || vm_schema_handle_owner(type) != s->program->schema_owner || vm_schema_handle_kind(type) != SCHEMA_SCOPED ||
        vm_schema_handle_target(type) != SCHEMA_SCOPE) return SCOPED_INVALID;
    VMSchemaStatus status = vm_schema_scoped_create(type, s->identity, 0, 1, out);
    return status == SCHEMA_OK ? SCOPED_OK : status == SCHEMA_NO_MEMORY ? allocation_failure(s) : SCOPED_INVALID;
}
VMScopedResult vm_worker_scope_task_capability(VMWorkerScope *s, VMScopedTask id,
                                              VMSchemaHandle *type, Value **out)
{
    if (!out) return SCOPED_INVALID;
    *out = NULL;
    VMScopedResult status;
    Record *r = lookup(s, id, &status);
    if (!r) return status;
    if (!type || vm_schema_handle_owner(type) != s->program->schema_owner || vm_schema_handle_kind(type) != SCHEMA_SCOPED ||
        vm_schema_handle_target(type) != SCHEMA_TASK || !r->result || same(id, s->body)) return SCOPED_INVALID;
    for (size_t i = 0; i < 2; i++) {
        bool equal = false;
        VMSchemaStatus checked = vm_schema_handle_equal(vm_schema_handle_argument(type, i),
            vm_schema_handle_argument(r->result, i), &equal);
        if (checked != SCHEMA_OK || !equal) return SCOPED_INVALID;
    }
    VMSchemaStatus checked = vm_schema_scoped_create(type, id.owner, id.slot, id.generation, out);
    return checked == SCHEMA_OK ? SCOPED_OK : checked == SCHEMA_NO_MEMORY ? allocation_failure(s) : SCOPED_INVALID;
}
static bool checked_capability(const Value *value, VMSchemaScoped family)
{
    bool matches = false;
    return value && value->kind == V_SCOPED && value->as.scoped.family == (uint32_t)family &&
        value_schema(value) && vm_schema_handle_kind(value_schema(value)) == SCHEMA_SCOPED &&
        vm_schema_runtime_check(value_schema(value), value, &matches) == SCHEMA_OK && matches;
}
VMScopedResult vm_worker_scope_check_capability(VMWorkerScope *s, const Value *value)
{
    if (closed(s)) return SCOPED_CLOSED;
    if (!checked_capability(value, SCHEMA_SCOPE) || vm_schema_handle_owner(value_schema(value)) != s->program->schema_owner) return SCOPED_INVALID;
    return value->as.scoped.owner == s->identity && value->as.scoped.generation == 1 ? SCOPED_OK : SCOPED_FOREIGN;
}
VMScopedResult vm_worker_scope_task_identity(VMWorkerScope *s, const Value *value, VMScopedTask *out)
{
    if (!out) return SCOPED_INVALID;
    *out = (VMScopedTask){0};
    if (closed(s)) return SCOPED_CLOSED;
    if (!checked_capability(value, SCHEMA_TASK) || vm_schema_handle_owner(value_schema(value)) != s->program->schema_owner) return SCOPED_INVALID;
    VMScopedTask id = {value->as.scoped.owner, value->as.scoped.generation, value->as.scoped.slot};
    VMScopedResult status;
    if (!lookup(s, id, &status)) return status;
    if (same(id, s->body)) return SCOPED_INVALID;
    *out = id;
    return SCOPED_OK;
}

static VMScopedResult admit(VMWorkerScope *s, Function *fn, Value *context,
    VMSchemaHandle *const *types, size_t count, VMScopedTask *out, bool body)
{
    if (!out) return SCOPED_INVALID;
    *out = (VMScopedTask){0};
    if (closed(s) || s->busy || s->stopping || (body ? s->status != SCOPE_NEW : s->status == SCOPE_NEW))
        return SCOPED_CLOSED;
    if (s->stats.active == s->limits.active_tasks) return SCOPED_ACTIVE_LIMIT;
    size_t slot = 0;
    while (slot < s->limits.task_records &&
        (s->records[slot].state != RECORD_EMPTY || s->records[slot].generation == UINT64_MAX)) slot++;
    if (slot == s->limits.task_records) return SCOPED_RECORD_LIMIT;
    size_t index = 0;
    while (index < s->program->count && &s->program->functions[index] != fn) index++;
    if (index == s->program->count || index > UINT32_MAX || !fn->is_async || fn->pure ||
        fn->param_count != 1 || (count && !types)) return SCOPED_INVALID_HANDLER;
    VMSchemaCall *call = NULL;
    VMSchemaStatus checked = vm_schema_call_create(s->program->schema_owner, (uint32_t)index, types, count, &call);
    if (checked != SCHEMA_OK) return checked == SCHEMA_NO_MEMORY ? allocation_failure(s) : SCOPED_INVALID_HANDLER;
    VMSchemaHandle *input = vm_schema_call_parameter(call, 0), *result = vm_schema_call_result(call);
    VMScopedResult status = SCOPED_INVALID_HANDLER;
    Value *copy = NULL;
    if (!typed_result_contract(result) || !vm_schema_snapshot_eligible(result) ||
        !vm_schema_snapshot_eligible(input)) goto done;
    VMSnapshotStatus transfer = vm_snapshot_create(s->snapshots, input, context, &copy);
    if (transfer != SNAPSHOT_OK) {
        status = transfer == SNAPSHOT_NO_MEMORY ? SCOPED_NO_MEMORY : SCOPED_TRANSFER;
        goto done;
    }
    if (!vm_schema_handle_retain(result)) { status = SCOPED_NO_MEMORY; goto done; }
    const char *error = NULL;
    VMTaskId execution = vm_tasks_spawn_typed_async(s->tasks, fn, &copy, types, count,
                                                    s->limits.deadline, &error);
    if (!execution.slot) {
        vm_schema_handle_release(result);
        status = SCOPED_NO_MEMORY; /* Preflight already checked the typed entry. */
        goto done;
    }
    Record *r = &s->records[slot];
    *r = (Record){.generation = r->generation + 1, .execution = execution,
                  .state = RECORD_ACTIVE, .result = result};
    s->stats.active++; s->stats.records++;
    *out = identity(s, slot);
    if (body) { s->body = *out; s->status = SCOPE_RUNNING; }
    status = SCOPED_OK;
done:
    release(copy);
    vm_schema_call_release(call);
    return status == SCOPED_NO_MEMORY ? allocation_failure(s) : status;
}
VMScopedResult vm_worker_scope_start(VMWorkerScope *s, Function *f, Value *v,
    VMSchemaHandle *const *types, size_t n, VMScopedTask *out)
{ return admit(s, f, v, types, n, out, true); }
VMScopedResult vm_worker_scope_spawn(VMWorkerScope *s, Function *f, Value *v,
    VMSchemaHandle *const *types, size_t n, VMScopedTask *out)
{ return admit(s, f, v, types, n, out, false); }

static void stop(VMWorkerScope *s, VMScopedStatus reason)
{
    if (!s->stopping) s->stopping = reason;
    for (size_t i = 0; i < s->limits.task_records; i++)
        if (s->records[i].state == RECORD_ACTIVE) vm_tasks_cancel(s->tasks, s->records[i].execution);
}
static void collect(VMWorkerScope *s)
{
    VMScopedStatus reason = SCOPE_NEW;
    for (size_t i = 0; i < s->limits.task_records; i++) {
        Record *r = &s->records[i];
        if (r->state != RECORD_ACTIVE) continue;
        VMTaskStatus status = vm_tasks_status(s->tasks, r->execution);
        if (status < TASK_COMPLETED) continue;
        r->state = status == TASK_CANCELLED ? RECORD_CANCELLED : RECORD_FAULT;
        VMScopedFault fault = status == TASK_EXITED ? SCOPED_FAULT_EXIT : SCOPED_FAULT_EXECUTION;
        if (status == TASK_EXITED) s->stats.exit_status = vm_tasks_exit_status(s->tasks, r->execution);

        if (status == TASK_COMPLETED) {
            Value *result = vm_tasks_result(s->tasks, r->execution);
            fault = SCOPED_FAULT_RESULT;
            bool matches = false;
            if (vm_schema_runtime_check(r->result, result, &matches) == SCHEMA_OK && matches &&
                result->kind == V_VARIANT && result->as.named.count == 1 && result->as.named.variant_index < 2) {
                size_t variant = result->as.named.variant_index;
                VMSnapshotStatus copied = vm_snapshot_create(s->snapshots,
                    vm_schema_handle_argument(r->result, variant), result->as.named.values[0], &r->payload);
                if (copied == SNAPSHOT_OK) r->state = variant ? RECORD_ERROR : RECORD_OK;
                else fault = copied == SNAPSHOT_NO_MEMORY ? SCOPED_FAULT_ALLOCATION : SCOPED_FAULT_TRANSFER;
            }
        }
        vm_schema_handle_release(r->result); r->result = NULL;
        /* This owner never grants real backends; terminal execution is quiescent. */
        if (!vm_tasks_retire(s->tasks, r->execution)) { r->state = RECORD_FAULT; fault = SCOPED_FAULT_INTERNAL; }
        r->execution = (VMTaskId){0};
        s->stats.active--;
        VMScopedTask task = identity(s, i);
        if (r->state == RECORD_FAULT) {
            reason = SCOPE_FAULT;
            if (!s->stats.fault) s->stats.fault = fault;
        }
        if (same(task, s->body)) {
            s->body_payload = r->payload; r->payload = NULL;
            if (r->state == RECORD_ERROR && reason != SCOPE_FAULT) reason = SCOPE_BODY_FAILED;
            else if (r->state == RECORD_CANCELLED && !reason) reason = SCOPE_CANCELLED;
            else if (r->state == RECORD_OK) s->status = SCOPE_DRAINING;
        } else if (r->state == RECORD_ERROR) {
            if (s->stats.failed == SIZE_MAX) {
                reason = SCOPE_FAULT;
                s->stats.fault = SCOPED_FAULT_INTERNAL;
            } else s->stats.failed++;
            if (!s->stats.first_failure.slot) s->stats.first_failure = task;
            if (s->policy == SCOPE_CANCEL_ON_ERROR && !reason) reason = SCOPE_TASK_FAILED;
        }
    }
    if (reason) stop(s, reason);
}
static void finish(VMWorkerScope *s)
{
    if (s->stats.active || s->status == SCOPE_NEW) return;
    s->stats.unobserved = 0;
    for (size_t i = 0; i < s->limits.task_records; i++)
        if (s->records[i].state == RECORD_ERROR && !same(identity(s, i), s->body)) s->stats.unobserved++;
    s->status = s->stopping ? s->stopping : s->stats.unobserved ? SCOPE_UNOBSERVED_FAILURE : SCOPE_SUCCEEDED;
    vm_snapshot_budget_close(s->snapshots);
}
bool vm_worker_scope_pump(VMWorkerScope *s, uint64_t now, size_t steps)
{
    if (!s || s->busy || now < s->now || s->status == SCOPE_NEW) return false;
    if (closed(s)) return true;
    s->busy = true; s->now = now;
    if (now >= s->limits.deadline && s->limits.deadline != UINT64_MAX) stop(s, SCOPE_DEADLINE);
    /* Inspect terminal notices between bytecode steps. No sibling executes after
     * a fail-fast return. Control progress never depends on a data queue slot. */
    do {
        if (!vm_tasks_pump(s->tasks, now, steps ? 1 : 0)) { s->busy = false; return false; }
        collect(s);
        for (size_t i = 0; i < s->limits.task_records; i++)
            if (s->records[i].state == RECORD_ACTIVE &&
                vm_tasks_status(s->tasks, s->records[i].execution) == TASK_WAITING) {
                if (!s->stats.fault) s->stats.fault = SCOPED_FAULT_UNSUPPORTED;
                stop(s, SCOPE_FAULT);
            }
        collect(s);
        finish(s);
        if (closed(s) || !steps) break;
    } while (--steps);
    s->busy = false;
    return true;
}
VMScopedResult vm_worker_scope_cancel_task(VMWorkerScope *s, VMScopedTask id)
{
    VMScopedResult status;
    Record *r = lookup(s, id, &status);
    if (!r) return status;
    if (s->busy) return SCOPED_INVALID;
    if (r->state == RECORD_ACTIVE) vm_tasks_cancel(s->tasks, r->execution);
    collect(s); finish(s);
    return SCOPED_OK;
}
void vm_worker_scope_cancel(VMWorkerScope *s)
{
    if (!s || s->busy || closed(s)) return;
    stop(s, SCOPE_CANCELLED); collect(s);
    if (s->status == SCOPE_NEW) s->status = SCOPE_CANCELLED;
    finish(s);
}
VMScopedResult vm_worker_scope_join_begin(VMWorkerScope *s, VMScopedTask caller,
                                         VMScopedTask target, VMScopedJoin *claim)
{
    if (!claim) return SCOPED_INVALID;
    *claim = (VMScopedJoin){0};
    VMScopedResult status;
    Record *r = lookup(s, target, &status);
    if (!r) return status;
    Record *from = lookup(s, caller, &status);
    if (!from) return status;
    if (s->busy || from->state != RECORD_ACTIVE) return SCOPED_INVALID;
    if (same(caller, target)) return SCOPED_SELF_JOIN;
    if (same(target, s->body)) return SCOPED_INVALID;
    if (r->claimed) return SCOPED_ALREADY_JOINED;
    r->claimed = true; r->claimant = caller;
    *claim = (VMScopedJoin){target, caller};
    return r->state == RECORD_ACTIVE ? SCOPED_WAITING : SCOPED_OK;
}
VMScopedResult vm_worker_scope_join_take(VMWorkerScope *s, VMScopedJoin claim, Value **out)
{
    if (!out) return SCOPED_INVALID;
    *out = NULL;
    VMScopedResult status;
    Record *r = lookup(s, claim.target, &status);
    if (!r) return status;
    Record *from = lookup(s, claim.caller, &status);
    if (!from) return status;
    if (s->busy || !r->claimed || !same(r->claimant, claim.caller) || from->state != RECORD_ACTIVE)
        return SCOPED_INVALID;
    if (r->state == RECORD_ACTIVE) return SCOPED_WAITING;
    status = r->state == RECORD_OK ? SCOPED_OK : r->state == RECORD_ERROR ? SCOPED_FAILED :
             r->state == RECORD_CANCELLED ? SCOPED_CANCELLED : SCOPED_FAULT;
    *out = r->payload; r->payload = NULL;
    discard(r); s->stats.records--;
    return status;
}
VMScopedStatus vm_worker_scope_status(const VMWorkerScope *s) { return s ? s->status : SCOPE_FAULT; }
VMScopedStats vm_worker_scope_stats(const VMWorkerScope *s)
{
    VMScopedStats stats = s ? s->stats : (VMScopedStats){0};
    if (s) stats.snapshot_bytes = vm_snapshot_budget_used(s->snapshots);
    return stats;
}
Value *vm_worker_scope_result(const VMWorkerScope *s) { return closed(s) && s ? s->body_payload : NULL; }
void vm_worker_scope_destroy(VMWorkerScope *s)
{
    if (!s) return;
    vm_tasks_destroy(s->tasks);
    if (s->records) for (size_t i = 0; i < s->limits.task_records; i++) discard(&s->records[i]);
    release(s->body_payload);
    vm_snapshot_budget_close(s->snapshots); vm_snapshot_budget_release(s->snapshots);
    free(s->records); free(s);
}
