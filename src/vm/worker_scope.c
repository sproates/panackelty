#include "worker_scope.h"
#include "typed_native.h"
#include "scoped_control.h"
#include "scoped_run.h"
#include <stdlib.h>
#include <string.h>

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
    Value *payload, *label;
    bool claimed, joining;
    VMScopedJoin join;
    VMWorkerQueue *waiting_queue;
    VMQueueTicket waiting_ticket;
    bool receiving;
    VMScopedRun *nested;
    VMWorkerScope *waiting_owner, *waiting_caller;
} Record;
struct VMWorkerScope {
    VMTasks *tasks;
    VM template;
    VMWorkerScope *parent, *root, *next, *cursor;
    VMScopedTask parent_task;
    size_t scope_limit, value_bytes, value_depth, pending_joins;
    size_t borrowed_operations, lent_operations;
    bool pumping, process_enabled;
    unsigned io_grants;
    Program *program;
    Record *records;
    VMSnapshotBudget *snapshots;
    VMWorkerChannels *channels;
    size_t channel_limit,channel_capacity,channel_operations;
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
static void channel_wait_clear(Record *r)
{
    VMWorkerQueue *q=r->waiting_queue;
    if(!q) return;
    if(r->receiving) {
        VMQueueTicket message={0};
        vm_worker_queue_cancel_receive(q,r->waiting_ticket);
        VMQueueStatus status=vm_worker_queue_receive_status(q,r->waiting_ticket,&message);
        vm_worker_queue_finish_receive(q,r->waiting_ticket);
        if(status==QUEUE_RECEIVED) vm_worker_queue_release(q,message);
    } else {
        vm_worker_queue_cancel_send(q,r->waiting_ticket);
        vm_worker_queue_finish_send(q,r->waiting_ticket);
    }
    r->waiting_queue=NULL; r->waiting_ticket=(VMQueueTicket){0}; r->receiving=false;
    if(r->waiting_owner) {
        r->waiting_owner->lent_operations--; r->waiting_caller->borrowed_operations--;
        r->waiting_owner=NULL; r->waiting_caller=NULL;
    }
}
static void discard(Record *r)
{
    channel_wait_clear(r);
    vm_scoped_run_destroy(r->nested);
    release(r->payload); release(r->label);
    vm_schema_handle_release(r->result);
    *r = (Record){.generation = r->generation};
}

static VMWorkerScope *create(const VM *vm, VMScopedLimits limits, VMWorkerScope *parent,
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
    s->template=*vm; s->root=s; s->cursor=s; s->scope_limit=8;
    s->value_bytes=limits.snapshot_bytes; s->value_depth=32;
    s->channel_limit=32; s->channel_capacity=256; s->channel_operations=limits.active_tasks;
    s->records = calloc(limits.task_records, sizeof(Record));
    if(parent) {
        s->value_bytes=parent->value_bytes<limits.snapshot_bytes?parent->value_bytes:limits.snapshot_bytes;
        s->value_depth=parent->value_depth;
        s->snapshots=vm_snapshot_budget_child(parent->snapshots,limits.snapshot_bytes,limits.value_nodes,
            limits.value_work,s->value_bytes,s->value_depth);
    } else s->snapshots = vm_snapshot_budget_create(limits.snapshot_bytes, limits.value_nodes, limits.value_work);
    s->tasks = vm_tasks_create_reusable(vm, limits.active_tasks, limits.active_tasks, error);
    s->identity = vm_worker_owner_identity();
    if (!s->records || !s->snapshots || !s->tasks || !s->identity) {
        const char *failure = !s->records || !s->snapshots ? "native VM out of memory" :
            !s->tasks ? *error : "native scoped worker identity exhausted";
        vm_worker_scope_destroy(s);
        *error = failure;
        return NULL;
    }
    if(parent && parent->process_enabled) {
        vm_tasks_enable_process(s->tasks); s->process_enabled=true;
    }
    if(parent && parent->io_grants) { vm_tasks_enable_io(s->tasks,parent->io_grants); s->io_grants=parent->io_grants; }
    *error = NULL;
    return s;
}

VMWorkerScope *vm_worker_scope_create(const VM *vm,VMScopedLimits limits,VMScopedPolicy policy,const char **error)
{ return create(vm,limits,NULL,policy,error); }
bool vm_worker_scope_enable_process(VMWorkerScope *s)
{
    if(!s || s->parent || s->status!=SCOPE_NEW || !vm_tasks_enable_process(s->tasks)) return false;
    s->process_enabled=true; return true;
}
bool vm_worker_scope_enable_io(VMWorkerScope *s,unsigned grants)
{
    if(!s || s->parent || s->status!=SCOPE_NEW || !vm_tasks_enable_io(s->tasks,grants)) return false;
    s->io_grants=grants; return true;
}
bool vm_worker_scope_idle(const VMWorkerScope *s)
{
    if(!s) return false;
    for(const VMWorkerScope *n=s->root;n;n=n->next)
        if(!vm_tasks_idle(n->tasks)) return false;
    return true;
}
static bool within(const VMWorkerScope *node,const VMWorkerScope *ancestor)
{
    for(;node;node=node->parent) if(node==ancestor) return true;
    return false;
}
VMScopedTreeStats vm_worker_scope_tree_stats(const VMWorkerScope *s)
{
    VMScopedTreeStats stats={0};
    if(!s) return stats;
    for(const VMWorkerScope *n=s->root;n;n=n->next) if(within(n,s)) {
        stats.scopes++; stats.active+=n->stats.active; stats.records+=n->stats.records;
        stats.channels+=vm_worker_channels_count(n->channels);
        stats.capacity+=vm_worker_channels_capacity(n->channels);
        stats.operations+=vm_worker_channels_operations(n->channels)-n->lent_operations+n->borrowed_operations;
        if(n!=s && n->parent && !closed(n)) stats.operations++;
        stats.operations+=n->pending_joins;
    }
    return stats;
}
bool vm_worker_scope_scope_limit(VMWorkerScope *s,size_t limit)
{
    if(!s || s->status!=SCOPE_NEW || !limit || limit>64) return false;
    s->scope_limit=limit; return true;
}
static VMScopedResult task_capacity(VMWorkerScope *s)
{
    if(!s->root->next) return s->stats.active>=s->limits.active_tasks?SCOPED_ACTIVE_LIMIT:
        s->stats.records>=s->limits.task_records?SCOPED_RECORD_LIMIT:SCOPED_OK;
    for(VMWorkerScope *n=s;n;n=n->parent) {
        VMScopedTreeStats used=vm_worker_scope_tree_stats(n);
        if(used.active>=n->limits.active_tasks) return SCOPED_ACTIVE_LIMIT;
        if(used.records>=n->limits.task_records) return SCOPED_RECORD_LIMIT;
    }
    return SCOPED_OK;
}
static bool operation_capacity(VMWorkerScope *s)
{
    for(VMWorkerScope *n=s;n;n=n->parent)
        if(vm_worker_scope_tree_stats(n).operations>=n->channel_operations) return false;
    return true;
}
VMScopedResult vm_worker_scope_child(VMWorkerScope *parent,VMScopedTask owner,
    VMScopedLimits limits,VMScopedPolicy policy,VMWorkerScope **out,const char **error)
{
    if(!out || !error) return SCOPED_INVALID;
    *out=NULL; *error=NULL;
    VMScopedResult status; Record *record=lookup(parent,owner,&status);
    if(!record) return status;
    if(parent->busy || parent->stopping || record->state!=RECORD_ACTIVE) return SCOPED_CLOSED;
    for(VMWorkerScope *n=parent;n;n=n->parent)
        if(vm_worker_scope_tree_stats(n).scopes>=n->scope_limit) return SCOPED_SCOPE_LIMIT;
    status=task_capacity(parent); if(status!=SCOPED_OK) return status;
    if(!operation_capacity(parent)) return SCOPED_OPERATION_LIMIT;
    if(!limits.active_tasks || limits.task_records<limits.active_tasks || limits.task_records>SIZE_MAX/sizeof(Record) || !limits.snapshot_bytes ||
       !limits.value_nodes || limits.value_nodes>4096 || !limits.value_work || limits.value_work>1048576 ||
       (policy!=SCOPE_ISOLATE && policy!=SCOPE_CANCEL_ON_ERROR)) return SCOPED_INVALID;
    if(limits.deadline>parent->limits.deadline) limits.deadline=parent->limits.deadline;
    if(limits.snapshot_bytes>parent->limits.snapshot_bytes) limits.snapshot_bytes=parent->limits.snapshot_bytes;
    if(limits.value_nodes>parent->limits.value_nodes) limits.value_nodes=parent->limits.value_nodes;
    if(limits.value_work>parent->limits.value_work) limits.value_work=parent->limits.value_work;
    VMWorkerScope *child=create(&parent->template,limits,parent,policy,error);
    if(!child) return SCOPED_NO_MEMORY;
    child->parent=parent; child->root=parent->root; child->parent_task=owner; child->now=parent->now;
    VMWorkerScope *tail=parent->root; while(tail->next) tail=tail->next;
    tail->next=child; *out=child; return SCOPED_OK;
}

static void stop(VMWorkerScope *, VMScopedStatus);
static void collect_tree(VMWorkerScope *);
static VMScopedResult allocation_failure(VMWorkerScope *);

bool vm_worker_scope_channel_limits(VMWorkerScope *s,size_t count,size_t capacity,size_t operations)
{
    if(!s || s->status!=SCOPE_NEW || s->channels || !count || count>4096 || !capacity ||
       capacity>65536 || !operations || operations>4096) return false;
    s->channel_limit=count; s->channel_capacity=capacity; s->channel_operations=operations; return true;
}
VMWorkerChannels *vm_worker_scope_channels(VMWorkerScope *s) { return s?s->channels:NULL; }
static bool transfer_authority(const Value *value,void *context)
{
    VMWorkerScope *s=context;
    if(value->as.scoped.owner==s->identity) return true;
    if(value->as.scoped.family!=SCHEMA_SENDER && value->as.scoped.family!=SCHEMA_RECEIVER) return false;
    for(VMWorkerScope *n=s->parent;n;n=n->parent)
        if(value->as.scoped.owner==n->identity) return !closed(n);
    return false;
}
VMChannelStatus vm_worker_scope_channel_open(VMWorkerScope *s,VMSchemaHandle *type,size_t capacity,
    VMChannelOptions options,VMChannelId *out)
{
    if(out) *out=(VMChannelId){0};
    if(!s || !out || s->busy || s->status==SCOPE_NEW) return CHANNEL_INVALID;
    if(closed(s) || s->stopping) return CHANNEL_SCOPE_CLOSED;
    for(VMWorkerScope *n=s;n;n=n->parent) {
        VMScopedTreeStats used=vm_worker_scope_tree_stats(n);
        if(used.channels>=n->channel_limit || capacity>n->channel_capacity-used.capacity) return CHANNEL_CAPACITY;
    }
    if(!s->channels) {
        s->channels=vm_worker_channels_create(s->identity,s->snapshots,s->channel_limit,
            s->channel_capacity,s->channel_operations);
        if(!s->channels) { allocation_failure(s); return CHANNEL_NO_MEMORY; }
    }
    VMChannelStatus result=vm_worker_channels_open(s->channels,type,capacity,options,out);
    if(result==CHANNEL_OK) {
        VMWorkerQueue *queue=NULL;
        if(vm_worker_channels_resolve(s->channels,*out,&queue)!=CHANNEL_OK ||
           !vm_worker_queue_authority(queue,transfer_authority,s)) return CHANNEL_INVALID;
    }
    if(result==CHANNEL_NO_MEMORY) allocation_failure(s);
    return result;
}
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

static VMScopedResult transfer_reason(VMWorkerScope *s)
{
    switch(vm_snapshot_reason(s->snapshots)) {
    case SNAPSHOT_REASON_BYTES:return SCOPED_BYTE_LIMIT;
    case SNAPSHOT_REASON_NODES:return SCOPED_NODE_LIMIT;
    case SNAPSHOT_REASON_WORK:return SCOPED_WORK_LIMIT;
    case SNAPSHOT_REASON_DEPTH:return SCOPED_DEPTH_LIMIT;
    case SNAPSHOT_REASON_CAPABILITY:return SCOPED_CAPABILITY;
    default:return SCOPED_TRANSFER;
    }
}
static bool capture_callable(const Value *value,void *context,uint32_t *index)
{
    VMWorkerScope *s=context;
    if(!value || value->kind!=V_CLOSURE || !value_schema(value) ||
       vm_schema_handle_owner(value_schema(value))!=s->program->schema_owner ||
       vm_schema_handle_kind(value_schema(value))!=SCHEMA_CALLABLE) return false;
    size_t count=vm_schema_handle_arity(value_schema(value));
    if(!count) return false;
    VM vm={.program=s->program};
    VMCallable resolved=vm_resolve_callable(&vm,(Value *)value,count-1);
    if(!resolved.function || resolved.closure!=value) return false;
    for(size_t i=0;i<s->program->count;i++) if(&s->program->functions[i]==resolved.function) {
        if(i>UINT32_MAX) return false;
        *index=(uint32_t)i; return true;
    }
    return false;
}
static VMScopedResult admit(VMWorkerScope *s, Function *fn, Value *context,
    VMSchemaHandle *const *types, size_t count, VMScopedTask *out, bool body, Value *callable)
{
    if (!out) return SCOPED_INVALID;
    *out = (VMScopedTask){0};
    if (closed(s) || s->busy || s->stopping || (body ? s->status != SCOPE_NEW : s->status == SCOPE_NEW))
        return SCOPED_CLOSED;
    VMScopedResult capacity=task_capacity(s);
    if(capacity!=SCOPED_OK) return capacity;
    size_t slot = 0;
    while (slot < s->limits.task_records &&
        (s->records[slot].state != RECORD_EMPTY || s->records[slot].generation == UINT64_MAX)) slot++;
    if (slot == s->limits.task_records) return SCOPED_RECORD_LIMIT;
    size_t index = 0;
    while (index < s->program->count && &s->program->functions[index] != fn) index++;
    if (index == s->program->count || index > UINT32_MAX || !fn->is_async || fn->pure ||
        fn->param_count != 1 + (callable ? callable->as.named.count : 0) || (count && !types)) return SCOPED_INVALID_HANDLER;
    VMSchemaCall *call = NULL;
    VMSchemaStatus checked;
    if (callable && callable->as.named.schema_call) {
        call=callable->as.named.schema_call;
        checked=vm_schema_call_retain(call)?SCHEMA_OK:SCHEMA_LIMIT;
        if(checked!=SCHEMA_OK) call=NULL;
    } else checked=vm_schema_call_create(s->program->schema_owner,(uint32_t)index,types,count,&call);
    if (checked != SCHEMA_OK) return checked == SCHEMA_NO_MEMORY ? allocation_failure(s) : SCOPED_INVALID_HANDLER;
    VMSchemaHandle *input = vm_schema_call_parameter(call, callable ? callable->as.named.count : 0), *result = vm_schema_call_result(call);
    VMScopedResult status = SCOPED_INVALID_HANDLER;
    Value *copy = NULL, *entry = NULL;
    if (!typed_result_contract(result) || !vm_schema_snapshot_eligible(result) ||
        !(callable ? vm_schema_scoped_snapshot_eligible(input) : vm_schema_snapshot_eligible(input))) goto done;
    VMSnapshotStatus transfer = callable ? vm_snapshot_create_authorized(s->snapshots,input,context,s->identity,transfer_authority,s,&copy) : vm_snapshot_create(s->snapshots, input, context, &copy);
    if (transfer != SNAPSHOT_OK) {
        status = transfer == SNAPSHOT_NO_MEMORY ? SCOPED_NO_MEMORY : callable?transfer_reason(s):SCOPED_TRANSFER;
        goto done;
    }
if(callable) {
    Value *captures[VM_SCHEMA_MAX_ARITY]={0};
    size_t captures_count=callable->as.named.count;
    VMSchemaStatus captured=SCHEMA_OK;
    for(size_t i=0;i<captures_count;i++) {
        VMSnapshotStatus transferred=vm_snapshot_create_capture(s->snapshots,vm_schema_call_parameter(call,i),callable->as.named.values[i],s->identity,transfer_authority,capture_callable,s,&captures[i]);
        if(transferred!=SNAPSHOT_OK) { captured=transferred==SNAPSHOT_NO_MEMORY?SCHEMA_NO_MEMORY:SCHEMA_INVALID; break; }
    }
    if(captured==SCHEMA_OK) captured=vm_schema_closure_create(value_schema(callable),call,fn->name,captures,captures_count,&entry);
    for(size_t i=0;i<captures_count;i++) release(captures[i]);
    if(captured!=SCHEMA_OK) { status=captured==SCHEMA_NO_MEMORY?SCOPED_NO_MEMORY:transfer_reason(s); goto done; }
}
    if (!vm_schema_handle_retain(result)) { status = SCOPED_NO_MEMORY; goto done; }
    const char *error = NULL;
    VMTaskId execution = callable ? vm_tasks_spawn_callable(s->tasks,(VMTaskId){0},entry,&copy,1,s->limits.deadline,&error) : vm_tasks_spawn_typed_async(s->tasks, fn, &copy, types, count,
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
    release(entry); release(copy);
    vm_schema_call_release(call);
    return status == SCOPED_NO_MEMORY ? allocation_failure(s) : status;
}
VMScopedResult vm_worker_scope_start(VMWorkerScope *s, Function *f, Value *v,
    VMSchemaHandle *const *types, size_t n, VMScopedTask *out)
{ return admit(s, f, v, types, n, out, true, NULL); }
VMScopedResult vm_worker_scope_spawn(VMWorkerScope *s, Function *f, Value *v,
    VMSchemaHandle *const *types, size_t n, VMScopedTask *out)
{ return admit(s, f, v, types, n, out, false, NULL); }

VMScopedResult vm_worker_scope_admit_callable(VMWorkerScope *s, Value *handler, Value *context, bool body, VMScopedTask *out)
{
    VM vm={.program=s?s->program:NULL};
    VMCallable callable=vm_resolve_callable(&vm,handler,1);
    if(!callable.function || !callable.closure || callable.closure->as.named.count>VM_SCHEMA_MAX_ARITY) return SCOPED_INVALID_HANDLER;
    return admit(s,callable.function,context,NULL,0,out,body,handler);
}

static void stop(VMWorkerScope *s, VMScopedStatus reason)
{
    for(VMWorkerScope *n=s->root;n;n=n->next) if(within(n,s) && !closed(n)) {
        if(reason==SCOPE_FAULT) n->stopping=SCOPE_FAULT;
        if(!n->stopping) n->stopping=n==s?reason:reason==SCOPE_DEADLINE?SCOPE_DEADLINE:SCOPE_CANCELLED;
        vm_worker_channels_abort(n->channels);
        if(n->records) for(size_t i=0;i<n->limits.task_records;i++)
            if(n->records[i].state==RECORD_ACTIVE) vm_tasks_cancel(n->tasks,n->records[i].execution);
        if(n->status==SCOPE_NEW) n->status=n->stopping;
    }
}
static bool stop_owned(VMWorkerScope *s,VMScopedTask task)
{
    if(!s->root->next) return false;
    bool waiting=false;
    for(VMWorkerScope *n=s->root;n;n=n->next) if(n->parent==s && same(n->parent_task,task)) {
        stop(n,SCOPE_CANCELLED);
        if(n->stats.fault==SCOPED_FAULT_INTERNAL || n->stats.fault==SCOPED_FAULT_ALLOCATION) {
            s->stats.fault=n->stats.fault; s->stats.fault_task=task; stop(s,SCOPE_FAULT);
        }
        if(vm_worker_scope_tree_stats(n).active) waiting=true;
    }
    return waiting;
}
static void collect(VMWorkerScope *s)
{
    VMScopedStatus reason = SCOPE_NEW;
    for (size_t i = 0; i < s->limits.task_records; i++) {
        Record *r = &s->records[i];
        if (r->state != RECORD_ACTIVE) continue;
        VMTaskStatus status = vm_tasks_status(s->tasks, r->execution);
        if (status < TASK_COMPLETED) continue;
        if(stop_owned(s,identity(s,i))) continue; /* Join cannot observe completion before child quiescence. */
        vm_scoped_run_destroy(r->nested); r->nested=NULL;
        channel_wait_clear(r);
        VMScopedTask finished=identity(s,i);
        for(size_t j=0;j<s->limits.task_records;j++) {
            Record *target=&s->records[j];
            if(target->claimed && same(target->claimant,finished)) { s->pending_joins--; target->claimed=false; target->claimant=(VMScopedTask){0}; }
        }
        r->state = status == TASK_CANCELLED ? RECORD_CANCELLED : RECORD_FAULT;
        VMScopedFault fault = status == TASK_EXITED ? SCOPED_FAULT_EXIT : vm_tasks_unsupported_service(s->tasks,r->execution) ? SCOPED_FAULT_UNSUPPORTED : SCOPED_FAULT_EXECUTION;
        const char *task_error=vm_tasks_error(s->tasks,r->execution);
        if(status==TASK_TRAPPED && task_error && !strcmp(task_error,"native VM out of memory")) fault=SCOPED_FAULT_ALLOCATION;
        if(status==TASK_TRAPPED && task_error && !strcmp(task_error,"VM trap: worker I/O cleanup failed")) fault=SCOPED_FAULT_INTERNAL;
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
        /* Task terminal status includes acknowledgement from its process producers. */
        if (!vm_tasks_retire(s->tasks, r->execution)) { r->state = RECORD_FAULT; fault = SCOPED_FAULT_INTERNAL; }
        r->execution = (VMTaskId){0};
        s->stats.active--;
        VMScopedTask task = identity(s, i);
        if (r->state == RECORD_FAULT) {
            reason = SCOPE_FAULT;
            if (!s->stats.fault) { s->stats.fault = fault; s->stats.fault_task=task; }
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
    if(s->root->next) for(VMWorkerScope *n=s->root;n;n=n->next)
        if(n!=s && n->stats.active && within(n,s)) return;
    s->stats.unobserved = 0;
    for (size_t i = 0; i < s->limits.task_records; i++)
        if (s->records[i].state == RECORD_ERROR && !same(identity(s, i), s->body)) s->stats.unobserved++;
    s->status = s->stopping ? s->stopping : s->stats.unobserved ? SCOPE_UNOBSERVED_FAILURE : SCOPE_SUCCEEDED;
    vm_worker_channels_abort(s->channels);
    vm_snapshot_budget_close(s->snapshots);
}
static void collect_tree(VMWorkerScope *s)
{
    VMWorkerScope *nodes[64]; size_t count=0;
    for(VMWorkerScope *n=s->root;n;n=n->next) if(within(n,s)) nodes[count++]=n;
    /* Children were appended after parents. Retire their waits first. */
    while(count) { VMWorkerScope *n=nodes[--count]; if(!closed(n)) { collect(n); finish(n); } }
}
static Value *control_result(VMSchemaHandle *type, VMScopedResult status, Value *payload, bool joining)
{
    Value *inner=NULL,*out=NULL;
    if(joining && (status==SCOPED_OK || status==SCOPED_FAILED)) {
        if(vm_schema_variant_create(vm_schema_handle_argument(type,0),status==SCOPED_FAILED?1:0,&payload,1,&inner)!=SCHEMA_OK) return NULL;
        payload=inner; status=SCOPED_OK;
    }
    Value *code=status==SCOPED_OK?retain(payload):value_size(status);
    if(code) vm_schema_variant_create(type,status==SCOPED_OK?0:1,&code,1,&out);
    release(code); release(inner); return out;
}
static VMScopedResult channel_status(VMChannelStatus status)
{
    switch(status) {
    case CHANNEL_OK: return SCOPED_OK;
    case CHANNEL_FOREIGN: return SCOPED_FOREIGN;
    case CHANNEL_RELEASED: return SCOPED_CHANNEL_RELEASED;
    case CHANNEL_SCOPE_CLOSED: return SCOPED_CLOSED;
    case CHANNEL_BUSY: return SCOPED_CHANNEL_BUSY;
    case CHANNEL_NO_MEMORY: return SCOPED_NO_MEMORY;
    case CHANNEL_CAPACITY: return SCOPED_OPERATION_LIMIT;
    case CHANNEL_INVALID: return SCOPED_CAPABILITY;
    }
    return SCOPED_INVALID;
}
static VMScopedResult channel_identity(VMWorkerScope *s,const Value *value,unsigned family,
    VMChannelId *id,VMWorkerQueue **queue,VMWorkerScope **owner)
{
    *queue=NULL;
    if(!checked_capability(value,family) || vm_schema_handle_owner(value_schema(value))!=s->program->schema_owner)
        return SCOPED_CAPABILITY;
    *owner=s;
    if(family==SCHEMA_SENDER || family==SCHEMA_RECEIVER)
        while(*owner && (*owner)->identity!=value->as.scoped.owner) *owner=(*owner)->parent;
    if(!*owner || value->as.scoped.owner!=(*owner)->identity) return SCOPED_FOREIGN;
    *id=(VMChannelId){value->as.scoped.owner,value->as.scoped.generation,value->as.scoped.slot};
    VMScopedResult status=channel_status(vm_worker_channels_resolve((*owner)->channels,*id,queue));
    if(status!=SCOPED_OK) return status;
    bool same=false;
    VMSchemaStatus checked=vm_schema_handle_equal(vm_schema_handle_argument(value_schema(value),0),vm_worker_queue_type(*queue),&same);
    return checked==SCHEMA_NO_MEMORY?SCOPED_NO_MEMORY:checked==SCHEMA_OK && same?SCOPED_OK:SCOPED_CAPABILITY;
}
static VMScopedResult channel_create(VMWorkerScope *s,const VMScopedRequest *request,Value **out)
{
    VMScopedResult status=vm_worker_scope_check_capability(s,request->arguments[0]);
    if(status!=SCOPED_OK) return status;
    size_t capacity=0,n[5]={0};
    if(!value_index(request->arguments[1],&capacity) || !capacity) return SCOPED_CHANNEL_OPTIONS;
    for(size_t i=0;i<5;i++) if(!value_index(request->arguments[2]->as.named.values[i],&n[i]) || !n[i]) return SCOPED_CHANNEL_OPTIONS;
    VMChannelOptions options={n[0],n[1],n[2],n[3],n[4]};
    if(vm_snapshot_budget_child_check(s->snapshots,n[0],n[2],n[3],n[1],n[4])!=SNAPSHOT_OK) return SCOPED_CHANNEL_OPTIONS;
    VMSchemaHandle *type=vm_schema_handle_argument(request->result,0);
    VMSchemaHandle *payload=vm_schema_handle_argument(type,0);
    if(!vm_schema_channel_snapshot_eligible(payload)) return SCOPED_CAPABILITY;
    for(VMWorkerScope *n=s;n;n=n->parent) {
        VMScopedTreeStats used=vm_worker_scope_tree_stats(n);
        if(used.channels>=n->channel_limit) return SCOPED_CHANNEL_LIMIT;
        if(capacity>n->channel_capacity-used.capacity) return SCOPED_QUEUE_LIMIT;
    }
    VMChannelId id; VMChannelStatus opened=vm_worker_scope_channel_open(s,payload,capacity,options,&id);
    if(opened!=CHANNEL_OK) return channel_status(opened);
    Value *fields[3]={0}; VMSchemaStatus made=SCHEMA_OK;
    for(size_t i=0;i<3 && made==SCHEMA_OK;i++) {
        VMSchemaHandle *field=NULL; made=vm_schema_record_field(type,i,&field);
        if(made==SCHEMA_OK) made=vm_schema_scoped_create(field,id.owner,id.slot,id.generation,&fields[i]);
        vm_schema_handle_release(field);
    }
    if(made==SCHEMA_OK) made=vm_schema_record_create(type,fields,3,out);
    for(size_t i=0;i<3;i++) release(fields[i]);
    return made==SCHEMA_OK?SCOPED_OK:SCOPED_NO_MEMORY;
}
static VMScopedResult channel_control(VMWorkerScope *s,Record *r,const VMScopedRequest *request,Value **out)
{
    if(request->operation==SCOPED_CHANNEL) return channel_create(s,request,out);
    const Value *handle=request->arguments[0];
    if(request->operation==SCOPED_RELEASE) handle=handle->as.named.values[0];
    VMChannelId id; VMWorkerQueue *q=NULL; VMWorkerScope *owner=NULL;
    VMScopedResult status=channel_identity(s,handle,request->operation==SCOPED_RELEASE?SCHEMA_CHANNEL_CONTROL:
        request->operation==SCOPED_RECEIVE?SCHEMA_RECEIVER:SCHEMA_SENDER,&id,&q,&owner);
    if(status!=SCOPED_OK) return status;
    if(request->operation==SCOPED_CLOSE || request->operation==SCOPED_RELEASE) {
        status=channel_status(request->operation==SCOPED_CLOSE?vm_worker_channels_close(owner->channels,id):vm_worker_channels_release(owner->channels,id));
        if(status==SCOPED_OK) *out=retain(value_unit());
        return status;
    }
    bool receiving=request->operation==SCOPED_RECEIVE;
    VMQueueStatus queued=QUEUE_INVALID; VMQueueTicket message={0};
    if(!r->waiting_queue) {
        if(!operation_capacity(s)) return SCOPED_OPERATION_LIMIT;
        VMQueueTicket ticket={0};
        VMChannelStatus admitted=receiving?vm_worker_channels_receive(owner->channels,id,&queued,&ticket):
            vm_worker_channels_send(owner->channels,id,request->arguments[1],&queued,&ticket);
        if(admitted!=CHANNEL_OK) return channel_status(admitted);
        if(ticket.id) { r->waiting_queue=q; r->waiting_ticket=ticket; r->receiving=receiving; }
        if(ticket.id && owner!=s) {
            r->waiting_owner=owner; r->waiting_caller=s;
            owner->lent_operations++; s->borrowed_operations++;
        }
    } else queued=receiving?vm_worker_queue_receive_status(q,r->waiting_ticket,&message):vm_worker_queue_send_status(q,r->waiting_ticket);
    if(queued==QUEUE_PENDING) return SCOPED_WAITING;
    if(queued==QUEUE_NO_MEMORY) return SCOPED_NO_MEMORY;
    if(receiving && (queued==QUEUE_RECEIVED || queued==QUEUE_CLOSED)) {
        Value *value=NULL; VMSchemaStatus made;
        if(queued==QUEUE_RECEIVED) {
            if(vm_worker_queue_receive_status(q,r->waiting_ticket,&message)!=QUEUE_RECEIVED || !vm_worker_queue_value(q,message,&value)) return SCOPED_FAULT;
            made=vm_schema_variant_create(vm_schema_handle_argument(request->result,0),1,&value,1,out);
        } else made=vm_schema_variant_create(vm_schema_handle_argument(request->result,0),0,NULL,0,out);
        status=made==SCHEMA_OK?SCOPED_OK:SCOPED_NO_MEMORY;
    } else if(!receiving && queued==QUEUE_COMMITTED) { *out=retain(value_unit()); status=SCOPED_OK; }
    else if(queued==QUEUE_CLOSED) status=SCOPED_CHANNEL_CLOSED;
    else if(queued==QUEUE_ABORTED || queued==QUEUE_CANCELLED) status=SCOPED_CLOSED;
    else if(queued==QUEUE_LIMIT || queued==QUEUE_INVALID) {
        VMSnapshotReason reason=vm_worker_queue_transfer_reason(q);
        status=reason==SNAPSHOT_REASON_BYTES?SCOPED_BYTE_LIMIT:reason==SNAPSHOT_REASON_NODES?SCOPED_NODE_LIMIT:
            reason==SNAPSHOT_REASON_WORK?SCOPED_WORK_LIMIT:reason==SNAPSHOT_REASON_DEPTH?SCOPED_DEPTH_LIMIT:
            reason==SNAPSHOT_REASON_CAPABILITY?SCOPED_CAPABILITY:SCOPED_TRANSFER;
    } else status=SCOPED_FAULT;
    channel_wait_clear(r);
    return status;
}

static bool control(VMWorkerScope *s,size_t slot)
{
    Record *r=&s->records[slot];
    const VMScopedRequest *request=vm_tasks_scoped_request(s->tasks,r->execution);
    if(!request) return false;
    VMScopedTask caller=identity(s,slot), target={0};
    VMScopedResult status=SCOPED_INVALID; Value *payload=NULL,*reply=NULL;
    if(request->operation==SCOPED_RUN) {
        const char *error=NULL;
        if(!r->nested) r->nested=vm_scoped_run_child(s,caller,request,&error);
        if(!r->nested) { allocation_failure(s); return true; }
        if(!vm_scoped_run_ready(r->nested)) return true;
        reply=vm_scoped_run_result(r->nested,&error);
        vm_scoped_run_destroy(r->nested); r->nested=NULL;
        if(!reply) { allocation_failure(s); return true; }
        bool delivered=vm_tasks_complete_scoped(s->tasks,r->execution,reply,NULL); release(reply);
        if(!delivered) { s->stats.fault=SCOPED_FAULT_INTERNAL; stop(s,SCOPE_FAULT); }
        return true;
    }
    if(request->operation>=SCOPED_CHANNEL) {
        status=channel_control(s,r,request,&payload);
        if(status==SCOPED_WAITING) return true;
        if(status==SCOPED_NO_MEMORY) { release(payload); allocation_failure(s); return true; }
        if(status==SCOPED_FAULT) { release(payload); s->stats.fault=SCOPED_FAULT_INTERNAL; stop(s,SCOPE_FAULT); return true; }
    } else if(request->operation==SCOPED_SPAWN) {
        status=vm_worker_scope_check_capability(s,request->arguments[0]);
        Value *label=request->arguments[3];
        if(label->as.named.variant_index && label->as.named.values[0]->as.bytes.length>256) status=SCOPED_INVALID;
        if(status==SCOPED_OK) status=vm_worker_scope_admit_callable(s,request->arguments[1],request->arguments[2],false,&target);
        if(status==SCOPED_OK) {
            s->records[target.slot-1].label=retain(label);
            status=vm_worker_scope_task_capability(s,target,vm_schema_handle_argument(request->result,0),&payload);
        }
    } else if(request->operation==SCOPED_STOP) {
        status=vm_worker_scope_check_capability(s,request->arguments[0]);
        if(status==SCOPED_OK) { vm_worker_scope_cancel(s); return true; }
    } else {
        status=vm_worker_scope_task_identity(s,request->arguments[0],&target);
        if(status==SCOPED_OK && request->operation==SCOPED_CANCEL) {
            status=vm_worker_scope_cancel_task(s,target);
            if(status==SCOPED_OK) payload=retain(value_unit());
        } else if(status==SCOPED_OK && request->operation==SCOPED_JOIN) {
            if(!r->joining) {
                status=vm_worker_scope_join_begin(s,caller,target,&r->join);
                r->joining=status==SCOPED_OK || status==SCOPED_WAITING;
            }
            if(r->joining) status=vm_worker_scope_join_take(s,r->join,&payload);
            if(status==SCOPED_WAITING) return true;
            r->joining=false;
        }
    }
    /* Cancellation can have destroyed the caller and its request. */
    if(r->state!=RECORD_ACTIVE || s->stopping) { release(payload); return true; }
    reply=control_result(request->result,status,payload,request->operation==SCOPED_JOIN);
    release(payload);
    if(!reply) { allocation_failure(s); return true; }
    bool delivered=vm_tasks_complete_scoped(s->tasks,r->execution,reply,NULL); release(reply);
    if(!delivered) { s->stats.fault=SCOPED_FAULT_INTERNAL; stop(s,SCOPE_FAULT); }
    return true;
}

static bool pump_single(VMWorkerScope *s, uint64_t now, size_t steps)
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
                s->busy=false;
                bool handled=control(s,i);
                s->busy=true;
                if(handled || vm_tasks_host_wait(s->tasks,s->records[i].execution)) continue;
                if (!s->stats.fault) { s->stats.fault = SCOPED_FAULT_UNSUPPORTED; s->stats.fault_task=identity(s,i); }
                stop(s, SCOPE_FAULT);
            }
        collect(s);
        finish(s);
        if (closed(s) || !steps || s->next || vm_worker_scope_idle(s)) break;
    } while (--steps);
    s->busy = false;
    return true;
}
bool vm_worker_scope_pump(VMWorkerScope *s,uint64_t now,size_t steps)
{
    if(!s || s->parent || s->pumping) return false;
    if(!s->next) return pump_single(s,now,steps);
    if(s->busy || now<s->now || s->status==SCOPE_NEW) return false;
    if(closed(s)) return true;
    s->pumping=true;
    for(VMWorkerScope *n=s;n;n=n->next) {
        n->now=now;
        if(!closed(n) && n->limits.deadline!=UINT64_MAX && now>=n->limits.deadline) stop(n,SCOPE_DEADLINE);
    }
    do {
        collect_tree(s);
        if(closed(s)) break;
        VMWorkerScope *n=s->cursor?s->cursor:s, *first=n;
        while(closed(n) || n->status==SCOPE_NEW || !n->stats.active) {
            n=n->next?n->next:s; if(n==first) break;
        }
        if(closed(n) || n->status==SCOPE_NEW || !n->stats.active) break;
        s->cursor=n->next?n->next:s;
        n->busy=true;
        bool advanced=vm_tasks_pump(n->tasks,now,steps?1:0); n->busy=false;
        if(!advanced) { s->pumping=false; return false; }
        collect_tree(s);
        /* Collection may retire the owner of a cancelled nested invocation. */
        bool retained=false;
        for(VMWorkerScope *live=s;live;live=live->next) if(live==n) retained=true;
        if(!retained) { if(!steps) break; continue; }
        for(size_t i=0;!closed(n) && i<n->limits.task_records;i++)
            if(n->records[i].state==RECORD_ACTIVE && vm_tasks_status(n->tasks,n->records[i].execution)==TASK_WAITING) {
                if(!control(n,i) && !vm_tasks_host_wait(n->tasks,n->records[i].execution)) {
                    if(!n->stats.fault) { n->stats.fault=SCOPED_FAULT_UNSUPPORTED; n->stats.fault_task=identity(n,i); }
                    stop(n,SCOPE_FAULT);
                }
            }
        collect_tree(s);
        if(closed(s) || !steps || vm_worker_scope_idle(s)) break;
    } while(--steps);
    s->pumping=false; return true;
}
VMScopedResult vm_worker_scope_cancel_task(VMWorkerScope *s, VMScopedTask id)
{
    VMScopedResult status;
    Record *r = lookup(s, id, &status);
    if (!r) return status;
    if (s->busy) return SCOPED_INVALID;
    if (r->state == RECORD_ACTIVE) { vm_tasks_cancel(s->tasks, r->execution); stop_owned(s,id); }
    collect_tree(s);
    return SCOPED_OK;
}
void vm_worker_scope_cancel(VMWorkerScope *s)
{
    if (!s || s->busy || closed(s)) return;
    stop(s, SCOPE_CANCELLED); collect_tree(s);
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
    if(!operation_capacity(s)) return SCOPED_OPERATION_LIMIT;
    r->claimed = true; r->claimant = caller; s->pending_joins++;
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
    discard(r); s->stats.records--; s->pending_joins--;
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
    if(s->records) for(size_t i=0;i<s->limits.task_records;i++) {
        vm_scoped_run_destroy(s->records[i].nested); s->records[i].nested=NULL;
    }
    /* Dispose descendants before their ancestor channel/snapshot owners. */
    while(s->root && s->root->next) {
        VMWorkerScope *child=NULL;
        for(VMWorkerScope *n=s->root->next;n;n=n->next) if(n!=s && within(n,s)) child=n;
        if(!child) break;
        vm_worker_scope_destroy(child);
    }
    if(s->parent) {
        VMWorkerScope *previous=s->root;
        while(previous && previous->next!=s) previous=previous->next;
        if(previous) previous->next=s->next;
        if(s->root->cursor==s) s->root->cursor=s->root;
    }
    vm_tasks_destroy(s->tasks);
    if (s->records) for (size_t i = 0; i < s->limits.task_records; i++) discard(&s->records[i]);
    release(s->body_payload);
    vm_worker_channels_destroy(s->channels);
    vm_snapshot_budget_close(s->snapshots); vm_snapshot_budget_release(s->snapshots);
    free(s->records); free(s);
}

bool vm_worker_scope_value_limits(VMWorkerScope *s,size_t bytes,size_t depth)
{
    if(s && s->parent) {
        if(bytes>s->value_bytes) bytes=s->value_bytes;
        if(depth>s->value_depth) depth=s->value_depth;
    }
    if(!s || s->status!=SCOPE_NEW || !vm_snapshot_budget_value_limits(s->snapshots,bytes,depth)) return false;
    s->value_bytes=bytes; s->value_depth=depth; return true;
}
bool vm_worker_scope_diagnostic(const VMWorkerScope *s,size_t slot,VMScopedTask *task,Value **label,Value **payload)
{
    if(!s || slot>=s->limits.task_records || s->records[slot].state!=RECORD_ERROR || same(identity(s,slot),s->body)) return false;
    *task=identity(s,slot); *label=s->records[slot].label; *payload=s->records[slot].payload; return true;
}
