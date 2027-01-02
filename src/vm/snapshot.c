#include "snapshot.h"
#include "value.h"
#include <stdlib.h>
#include <string.h>

/* Entries are a physical-node memo, not a substitute for schema checking.
 * Existing schema checks visit each expected contract, including aliases. */
typedef struct {
    const Value *source;
    Value *copy;
    size_t children, next, parent, variant, depth, height;
    bool complete;
} Entry;
struct VMSnapshotBudget {
    VMSnapshotBudget *parent, *root;
    size_t budget_depth;
    size_t refs, limit, used, nodes, work, workspace, value_bytes, value_depth;
    bool closed, busy;
    VMSnapshotReason reason;
    Entry *entries;
    size_t *order;
    Value **children;
};
struct VMSnapshotReservation {
    VMSnapshotBudget *budget;
    size_t refs, charge;
};

VMSnapshotBudget *vm_snapshot_budget_create(size_t bytes, size_t nodes, size_t work)
{
    if (!nodes || nodes > 4096 || !work || work > 1048576) return NULL;
    VMSnapshotBudget *budget = calloc(1, sizeof(*budget));
    if (!budget) return NULL;
    budget->entries = calloc(nodes, sizeof(Entry));
    budget->order = calloc(nodes, sizeof(size_t));
    /* At most work edges can be admitted, including repeated children. */
    budget->children = calloc(work, sizeof(Value *));
    if (!budget->entries || !budget->order || !budget->children) {
        free(budget->entries); free(budget->order); free(budget->children); free(budget);
        return NULL;
    }
    budget->refs = 1; budget->limit = bytes; budget->nodes = nodes; budget->work = work;
    budget->root = budget; budget->budget_depth = 1;
    budget->workspace = sizeof(*budget) + nodes * (sizeof(Entry) + sizeof(size_t)) + work * sizeof(Value *);
    return budget;
}
bool vm_snapshot_budget_retain(VMSnapshotBudget *budget)
{
    if(!budget || budget->refs==SIZE_MAX) return false;
    budget->refs++; return true;
}
VMSnapshotStatus vm_snapshot_budget_child_check(const VMSnapshotBudget *root,size_t bytes,
    size_t nodes,size_t work,size_t value_bytes,size_t depth)
{
    if(!root || root->root->busy || !bytes || bytes>root->limit ||
       !nodes || nodes>root->nodes || !work || work>root->work || !value_bytes ||
       value_bytes>bytes || (root->value_bytes && value_bytes>root->value_bytes) ||
       !depth || depth>32 || (root->value_depth && depth>root->value_depth)) return SNAPSHOT_INVALID;
    for(const VMSnapshotBudget *b=root;b;b=b->parent) if(b->closed) return SNAPSHOT_CLOSED;
    return root->refs==SIZE_MAX || root->budget_depth>=VM_SNAPSHOT_MAX_BUDGET_DEPTH?SNAPSHOT_LIMIT:SNAPSHOT_OK;
}
VMSnapshotBudget *vm_snapshot_budget_child(VMSnapshotBudget *root,size_t bytes,
    size_t nodes,size_t work,size_t value_bytes,size_t depth)
{
    if(vm_snapshot_budget_child_check(root,bytes,nodes,work,value_bytes,depth)!=SNAPSHOT_OK) return NULL;
    VMSnapshotBudget *child=calloc(1,sizeof(*child));
    if(!child || !vm_snapshot_budget_retain(root)) { free(child); return NULL; }
    *child=(VMSnapshotBudget){.parent=root,.root=root->root,.budget_depth=root->budget_depth+1,
        .refs=1,.limit=bytes,.nodes=nodes,.work=work,
        .workspace=sizeof(*child),.value_bytes=value_bytes,.value_depth=depth,
        .entries=root->entries,.order=root->order,.children=root->children};
    return child;
}
bool vm_snapshot_budget_value_limits(VMSnapshotBudget *b,size_t bytes,size_t depth)
{
    if(!b || b->root->busy || b->used || !bytes || bytes>b->limit || !depth || depth>32) return false;
    if(b->refs>1) return false; /* Descendants rely on immutable ancestor ceilings. */
    for(VMSnapshotBudget *p=b;p;p=p->parent) if(p->closed) return false;
    if(b->parent && (
        (b->parent->value_bytes && bytes>b->parent->value_bytes) ||
        (b->parent->value_depth && depth>b->parent->value_depth))) return false;
    b->value_bytes=bytes; b->value_depth=depth; return true;
}
VMSnapshotReason vm_snapshot_reason(const VMSnapshotBudget *b) { return b?b->reason:SNAPSHOT_REASON_SCHEMA; }
void vm_snapshot_budget_close(VMSnapshotBudget *budget) { if (budget) budget->closed = true; }
void vm_snapshot_budget_release(VMSnapshotBudget *budget)
{
    if (!budget || --budget->refs) return;
    VMSnapshotBudget *parent=budget->parent;
    if(!parent) { free(budget->entries); free(budget->order); free(budget->children); }
    free(budget); vm_snapshot_budget_release(parent);
}
size_t vm_snapshot_budget_used(const VMSnapshotBudget *budget) { return budget ? budget->used : 0; }
size_t vm_snapshot_budget_workspace(const VMSnapshotBudget *budget) { return budget ? budget->workspace : 0; }
void vm_snapshot_value_release(VMSnapshotReservation *reservation)
{
    if (!reservation || --reservation->refs) return;
    VMSnapshotBudget *budget = reservation->budget;
    for(VMSnapshotBudget *b=budget;b;b=b->parent) b->used -= reservation->charge;
    free(reservation);
    vm_snapshot_budget_release(budget);
}
static bool charge(size_t *total, size_t count, size_t size, size_t limit)
{
    if (*total > limit || (size && count > (limit - *total) / size)) return false;
    *total += count * size;
    return true;
}
static bool text_charge(size_t *total, const char *text, size_t limit)
{
    if (!text || *total >= limit) return false;
    size_t available = limit - *total, length = 0;
    while (length < available && length <= VM_SCHEMA_MAX_NAME && text[length]) length++;
    return length < available && length <= VM_SCHEMA_MAX_NAME && charge(total, length + 1, 1, limit);
}
static bool bigint_charge(size_t *total, const PnBigInt *number, size_t limit)
{
    return (!number->len || number->limbs) && charge(total, number->len, sizeof(uint32_t), limit);
}
static VMSnapshotStatus schema_status(VMSchemaStatus status)
{
    return status == SCHEMA_OK ? SNAPSHOT_OK : status == SCHEMA_NO_MEMORY ? SNAPSHOT_NO_MEMORY :
           status == SCHEMA_LIMIT ? SNAPSHOT_LIMIT : status == SCHEMA_CLOSED ? SNAPSHOT_CLOSED : SNAPSHOT_INVALID;
}
static const Value *child_at(const Entry *entry, size_t index)
{
    const Value *value = entry->source;
    return value->kind == V_RECORD || value->kind == V_VARIANT || value->kind == V_CLOSURE ?
        value->as.named.values[index] : value->as.sequence.items[index];
}
static VMSnapshotStatus layout(Entry *entry, size_t *total, size_t limit, size_t work, uint64_t owner, VMSnapshotAuthority authority, VMSnapshotCallable callable, void *context, VMSnapshotReason *reason)
{
    const Value *value = entry->source;
    if (!value || (!owner && (value->worker_endpoint_contained || value->key_forbidden))) return SNAPSHOT_INVALID;
    if (!charge(total, 1, sizeof(ExtendedValue), limit)) return SNAPSHOT_LIMIT;
    switch (value->kind) {
case V_CLOSURE: {
    uint32_t function=0;
    if(!callable || !value_schema(value) ||
       !value->as.named.name || value->as.named.count>VM_SCHEMA_MAX_ARITY ||
       (value->as.named.count && !value->as.named.values) || !callable(value,context,&function)) return SNAPSHOT_INVALID;
    VMSchemaCall *call=value->as.named.schema_call;
    if(call ? !vm_schema_closure_contract(value_schema(value),call,value->as.named.count) :
       (value->as.named.count || !vm_schema_callable_contract(value_schema(value),function))) return SNAPSHOT_INVALID;
    entry->children=value->as.named.count; entry->variant=function;
    for(size_t i=0;i<entry->children;i++) {
        VMSchemaHandle *capture=vm_schema_call_parameter(call,i);
        if(!capture || (vm_schema_handle_kind(capture)!=SCHEMA_CALLABLE &&
           !vm_schema_scoped_snapshot_eligible(capture))) return SNAPSHOT_INVALID;
    }
    if(entry->children>work) { *reason=SNAPSHOT_REASON_WORK; return SNAPSHOT_LIMIT; }
    return text_charge(total,value->as.named.name,limit) &&
        charge(total,entry->children,sizeof(Value *),limit)?SNAPSHOT_OK:SNAPSHOT_LIMIT;
}
    case V_SCOPED: {
        bool permitted=owner && (authority?authority(value,context):value->as.scoped.owner==owner);
        if(owner && !permitted) *reason=SNAPSHOT_REASON_CAPABILITY;
        return permitted && value_schema(value) &&
            vm_schema_handle_kind(value_schema(value)) == SCHEMA_SCOPED ? SNAPSHOT_OK : SNAPSHOT_INVALID;
    }
    case V_UNIT: case V_BOOL: return SNAPSHOT_OK;
    case V_NAT: case V_INT: case V_DURATION: case V_INSTANT:
        return bigint_charge(total, &value->as.integer, limit) ? SNAPSHOT_OK : SNAPSHOT_LIMIT;
    case V_DEC:
        return bigint_charge(total, &value->as.decimal.coefficient, limit) ? SNAPSHOT_OK : SNAPSHOT_LIMIT;
    case V_RAT:
        return bigint_charge(total, &value->as.rational.numerator, limit) &&
               bigint_charge(total, &value->as.rational.denominator, limit) ? SNAPSHOT_OK : SNAPSHOT_LIMIT;
    case V_RANGE:
        return bigint_charge(total, &value->as.range.start, limit) &&
               bigint_charge(total, &value->as.range.end, limit) ? SNAPSHOT_OK : SNAPSHOT_LIMIT;
    case V_STR: case V_BYTES: case V_PATH:
        if (value->as.bytes.length && !value->as.bytes.data) return SNAPSHOT_INVALID;
        return charge(total, value->as.bytes.length, 1, limit) && charge(total, 1, 1, limit) ? SNAPSHOT_OK : SNAPSHOT_LIMIT;
    case V_ARRAY: case V_MAP: case V_SET:
        entry->children = value->as.sequence.count;
        if ((entry->children && !value->as.sequence.items) ||
            (value->kind == V_MAP && entry->children % 2)) return SNAPSHOT_INVALID;
        if(entry->children>work) { *reason=SNAPSHOT_REASON_WORK; return SNAPSHOT_LIMIT; }
        if(!charge(total,entry->children,sizeof(Value *),limit)) return SNAPSHOT_LIMIT;
        return SNAPSHOT_OK;
    case V_RECORD: case V_VARIANT: {
        if (!value_schema(value) || !value->as.named.name ||
            (value->as.named.count && !value->as.named.values)) return SNAPSHOT_INVALID;
        VMSchemaOwner *owner = vm_schema_handle_owner(value_schema(value));
        uint32_t target = vm_schema_handle_target(value_schema(value));
        if (vm_schema_handle_kind(value_schema(value)) != SCHEMA_NOMINAL) return SNAPSHOT_INVALID;
        const VMSchemaRecord *record = vm_schema_record(owner, target);
        const VMSchemaEnum *group = vm_schema_enum(owner, target);
        if (!record || (value->kind == V_VARIANT) != (group != NULL)) return SNAPSHOT_INVALID;
        entry->children = value->as.named.count;
        if (entry->children > VM_SCHEMA_MAX_ARITY) return SNAPSHOT_LIMIT;
        if (entry->children > work) { *reason=SNAPSHOT_REASON_WORK; return SNAPSHOT_LIMIT; }
        if (!text_charge(total, value->as.named.name, limit) ||
            !charge(total, entry->children, sizeof(Value *), limit)) return SNAPSHOT_LIMIT;
        if (value->kind == V_RECORD) {
            if (strcmp(value->as.named.name, record->name) || entry->children != record->field_count ||
                (entry->children && !value->as.named.names)) return SNAPSHOT_INVALID;
            if (!charge(total, entry->children, sizeof(char *), limit)) return SNAPSHOT_LIMIT;
            for (size_t i = 0; i < entry->children; i++) {
                const VMSchemaField *field = vm_schema_field(owner, record->field_start + i);
                if (!text_charge(total, value->as.named.names[i], limit)) return SNAPSHOT_LIMIT;
                if (!field || strcmp(value->as.named.names[i], field->name)) return SNAPSHOT_INVALID;
            }
        } else {
            bool found = false;
            for (size_t i = 0; i < group->variant_count; i++) {
                const VMSchemaVariant *variant = vm_schema_variant(owner, group->variant_start + i);
                if (!strcmp(value->as.named.name, variant->name)) {
                    if (entry->children != variant->payload_count) return SNAPSHOT_INVALID;
                    entry->variant = i; found = true; break;
                }
            }
            if (!found || value->as.named.names) return SNAPSHOT_INVALID;
        }
        return SNAPSHOT_OK;
    }
    default: return SNAPSHOT_INVALID;
    }
}
static VMSnapshotStatus copy_entry(VMSnapshotBudget *budget, Entry *entry, size_t *schema_work)
{
    const Value *source = entry->source;
    Value *copy = NULL;
if (source->kind == V_CLOSURE) {
    VMSchemaStatus status=source->as.named.schema_call?
        vm_schema_closure_create(value_schema(source),source->as.named.schema_call,
            source->as.named.name,budget->children,entry->children,&copy):
        vm_schema_callable_create(value_schema(source),(uint32_t)entry->variant,source->as.named.name,&copy);
    if(status!=SCHEMA_OK) return schema_status(status);
    } else if (source->kind == V_SCOPED) {
        VMSchemaStatus status = vm_schema_scoped_create(value_schema(source), source->as.scoped.owner,
            source->as.scoped.slot, source->as.scoped.generation, &copy);
        if (status != SCHEMA_OK) return schema_status(status);
    } else if (source->kind == V_RECORD || source->kind == V_VARIANT) {
        VMSchemaStatus status = vm_schema_snapshot_copy_work(value_schema(source), source->kind == V_VARIANT,
            entry->variant, budget->children, entry->children, &copy, schema_work);
        if (status != SCHEMA_OK) return schema_status(status);
    } else {
        copy = value_new_extended(source->kind);
        if (!copy) return SNAPSHOT_NO_MEMORY;
        bool ok = true;
        switch (source->kind) {
        case V_UNIT: break;
        case V_BOOL: copy->as.boolean = source->as.boolean; break;
        case V_NAT: case V_INT: case V_DURATION: case V_INSTANT:
            ok = pn_big_copy(&copy->as.integer, &source->as.integer); break;
        case V_DEC:
            copy->as.decimal.exponent = source->as.decimal.exponent;
            copy->as.decimal.negative_zero = source->as.decimal.negative_zero;
            ok = pn_big_copy(&copy->as.decimal.coefficient, &source->as.decimal.coefficient); break;
        case V_RAT:
            ok = pn_big_copy(&copy->as.rational.numerator, &source->as.rational.numerator) &&
                 pn_big_copy(&copy->as.rational.denominator, &source->as.rational.denominator); break;
        case V_RANGE:
            ok = pn_big_copy(&copy->as.range.start, &source->as.range.start) &&
                 pn_big_copy(&copy->as.range.end, &source->as.range.end); break;
        case V_STR: case V_BYTES: case V_PATH:
            copy->as.bytes = source->as.bytes;
            copy->as.bytes.data = malloc(source->as.bytes.length + 1);
            ok = copy->as.bytes.data != NULL;
            if (ok) {
                if (source->as.bytes.length) memcpy(copy->as.bytes.data, source->as.bytes.data, source->as.bytes.length);
                copy->as.bytes.data[source->as.bytes.length] = 0;
            }
            break;
        case V_ARRAY: case V_MAP: case V_SET:
            copy->as.sequence.count = entry->children;
            copy->as.sequence.items = entry->children ? calloc(entry->children, sizeof(Value *)) : NULL;
            ok = !entry->children || copy->as.sequence.items;
            if (ok) {
                for (size_t i = 0; i < entry->children; i++) {
                    copy->as.sequence.items[i] = retain(budget->children[i]);
                    copy->key_forbidden |= budget->children[i]->key_forbidden;
                    copy->worker_endpoint_contained |= budget->children[i]->worker_endpoint_contained;
                }
                /* The copy preserves every child's kind and retained nominal
                 * stamp, so the complete logical-prefix proof remains valid. */
                copy->as.sequence.uniform_nominal = source->as.sequence.uniform_nominal;
            }
            else copy->as.sequence.count = 0;
            break;
        default: ok = false; break;
        }
        if (!ok) { release(copy); return SNAPSHOT_NO_MEMORY; }
    }
    entry->copy = copy;
    return SNAPSHOT_OK;
}

static VMSnapshotStatus snapshot_create(VMSnapshotBudget *budget, VMSchemaHandle *type,
                                    const Value *source, uint64_t owner, VMSnapshotAuthority authority, VMSnapshotCallable callable, void *context, Value **out)
{
    if (!out) return SNAPSHOT_INVALID;
    *out = NULL;
    if (!budget || !type || !source || budget->root->busy) return SNAPSHOT_INVALID;
    budget->reason=SNAPSHOT_REASON_SCHEMA;
    for(VMSnapshotBudget *b=budget;b;b=b->parent) if(b->closed) return SNAPSHOT_CLOSED;
    if (!(callable && vm_schema_handle_kind(type)==SCHEMA_CALLABLE) && !(owner ? vm_schema_scoped_snapshot_eligible(type) : vm_schema_snapshot_eligible(type))) return SNAPSHOT_INVALID;
    budget->root->busy = true; budget->reason=SNAPSHOT_REASON_BYTES;
    size_t count = 1, ordered = 0, current = 0, work = 0, copy_work = 0;
    size_t total = sizeof(VMSnapshotReservation), limit = budget->limit - budget->used;
    for(VMSnapshotBudget *b=budget->parent;b;b=b->parent)
        if(limit>b->limit-b->used) limit=b->limit-b->used;
    if(budget->value_bytes && limit>budget->value_bytes) limit=budget->value_bytes;
    Entry *entries = budget->entries;
    entries[0] = (Entry){.source = source, .parent = SIZE_MAX, .height = 1};
    VMSnapshotStatus status = layout(&entries[0], &total, limit, budget->work, owner, authority, callable, context, &budget->reason);
    /* Iterative depth-first planning detects active-path cycles, then records
     * child-before-parent copy order. Each memo comparison consumes work. */
    while (status == SNAPSHOT_OK) {
        Entry *entry = &entries[current];
        if (entry->next == entry->children) {
            entry->complete = true; budget->order[ordered++] = current;
            if (entry->parent == SIZE_MAX) break;
            Entry *parent = &entries[entry->parent];
            if (parent->height < entry->height + 1) parent->height = entry->height + 1;
            current = entry->parent; continue;
        }
        if (work++ >= budget->work) { budget->reason=SNAPSHOT_REASON_WORK; status = SNAPSHOT_LIMIT; break; }
        const Value *child = child_at(entry, entry->next++);
        size_t found = 0;
        for (; found < count; found++) {
            if (work++ >= budget->work) { budget->reason=SNAPSHOT_REASON_WORK; status = SNAPSHOT_LIMIT; break; }
            if (entries[found].source == child) break;
        }
        if (status != SNAPSHOT_OK) break;
        if (found + 1 > budget->work - copy_work) { budget->reason=SNAPSHOT_REASON_WORK; status = SNAPSHOT_LIMIT; break; }
        copy_work += found + 1;
        if (copy_work > budget->work - work) { budget->reason=SNAPSHOT_REASON_WORK; status = SNAPSHOT_LIMIT; break; }
        if (found < count) {
            if (!entries[found].complete) status = SNAPSHOT_INVALID;
            else if (budget->value_depth && entry->depth + entries[found].height >= budget->value_depth) {
                budget->reason=SNAPSHOT_REASON_DEPTH; status=SNAPSHOT_LIMIT;
            }
            if (entry->height < entries[found].height + 1) entry->height = entries[found].height + 1;
            continue;
        }
        if (count == budget->nodes) { budget->reason=SNAPSHOT_REASON_NODES; status = SNAPSHOT_LIMIT; break; }
        if(budget->value_depth && entry->depth+1>=budget->value_depth) { budget->reason=SNAPSHOT_REASON_DEPTH; status=SNAPSHOT_LIMIT; break; }
        entries[count] = (Entry){.source = child, .parent = current, .depth=entry->depth+1, .height=1};
        current = count++;
        status = layout(&entries[current], &total, limit, budget->work, owner, authority, callable, context, &budget->reason);
    }
    if(status==SNAPSHOT_INVALID && budget->reason!=SNAPSHOT_REASON_CAPABILITY) budget->reason=SNAPSHOT_REASON_SCHEMA;
    bool matches = false;
    size_t schema_work = 0;
    if (status == SNAPSHOT_OK) {
        status = schema_status(vm_schema_runtime_check_work(type, source, &matches, &schema_work));
        if (status == SNAPSHOT_OK && !matches) status = SNAPSHOT_INVALID;
    }
    /* Validate each nominal's stored members as well as its own stamp. Physical
     * memoisation does not skip distinct member/collection schema obligations. */
    for (size_t i = 0; status == SNAPSHOT_OK && i < count; i++) {
        const Value *value = entries[i].source;
        if(value->kind==V_CLOSURE && value->as.named.schema_call) {
            for(size_t j=0;status==SNAPSHOT_OK && j<value->as.named.count;j++) {
                status=schema_status(vm_schema_runtime_check_work(
                    vm_schema_call_parameter(value->as.named.schema_call,j),
                    value->as.named.values[j],&matches,&schema_work));
                if(status==SNAPSHOT_OK && !matches) status=SNAPSHOT_INVALID;
            }
        }
        if (value->kind != V_RECORD && value->kind != V_VARIANT) continue;
        VMSchemaStatus checked = vm_schema_nominal_members_check_work(value_schema(value), value,
            entries[i].variant, &matches, &schema_work);
        status = schema_status(checked);
        if (status == SNAPSHOT_OK && !matches) status = SNAPSHOT_INVALID;
    }
    if(status==SNAPSHOT_OK && budget->value_bytes && schema_work>budget->work-work-copy_work) {
        budget->reason=SNAPSHOT_REASON_WORK; status=SNAPSHOT_LIMIT;
    }
    VMSnapshotReservation *reservation = NULL;
    if (status == SNAPSHOT_OK) {
        if (budget->refs == SIZE_MAX) status = SNAPSHOT_LIMIT;
        else if (!(reservation = calloc(1, sizeof(*reservation)))) status = SNAPSHOT_NO_MEMORY;
        else {
            budget->refs++;
            for(VMSnapshotBudget *b=budget;b;b=b->parent) b->used += total;
            *reservation = (VMSnapshotReservation){budget, 1, total};
        }
    }
    for (size_t i = 0; status == SNAPSHOT_OK && i < ordered; i++) {
        Entry *entry = &entries[budget->order[i]];
        for (size_t child = 0; child < entry->children; child++) {
            size_t found = 0;
            while (found < count && entries[found].source != child_at(entry, child)) found++;
            /* Planning proved every child was visited. */
            if (found == count || !entries[found].copy) { status = SNAPSHOT_INVALID; break; }
            budget->children[child] = entries[found].copy;
        }
        if (status != SNAPSHOT_OK) break;
        status = copy_entry(budget, entry, &schema_work);
        if (status == SNAPSHOT_OK) { value_extended(entry->copy)->snapshot = reservation; reservation->refs++; }
        if(status==SNAPSHOT_OK && budget->value_bytes && schema_work>budget->work-work-copy_work) {
            budget->reason=SNAPSHOT_REASON_WORK; status=SNAPSHOT_LIMIT;
        }
    }
    if (status == SNAPSHOT_OK) *out = retain(entries[0].copy);
    for (size_t i = 0; i < count; i++) { release(entries[i].copy); entries[i] = (Entry){0}; }
    vm_snapshot_value_release(reservation);
    if(status==SNAPSHOT_INVALID && budget->reason!=SNAPSHOT_REASON_CAPABILITY) budget->reason=SNAPSHOT_REASON_SCHEMA;
    budget->root->busy = false;
    return status;
}

VMSnapshotStatus vm_snapshot_create(VMSnapshotBudget *budget, VMSchemaHandle *type,
                                    const Value *source, Value **out)
{ return snapshot_create(budget, type, source, 0, NULL, NULL, NULL, out); }
VMSnapshotStatus vm_snapshot_create_scoped(VMSnapshotBudget *budget, VMSchemaHandle *type,
                                    const Value *source, uint64_t owner, Value **out)
{
    if (!owner) { if (out) *out = NULL; return SNAPSHOT_INVALID; }
    return snapshot_create(budget, type, source, owner, NULL, NULL, NULL, out);
}

VMSnapshotStatus vm_snapshot_create_authorized(VMSnapshotBudget *budget,VMSchemaHandle *type,
    const Value *source,uint64_t owner,VMSnapshotAuthority authority,void *context,Value **out)
{
    if(!owner || !authority) { if(out) *out=NULL; return SNAPSHOT_INVALID; }
    return snapshot_create(budget,type,source,owner,authority,NULL,context,out);
}

VMSnapshotStatus vm_snapshot_create_capture(VMSnapshotBudget *budget,VMSchemaHandle *type,
    const Value *source,uint64_t owner,VMSnapshotAuthority authority,VMSnapshotCallable callable,void *context,Value **out)
{
    if(!owner || !authority || !callable) { if(out) *out=NULL; return SNAPSHOT_INVALID; }
    return snapshot_create(budget,type,source,owner,authority,callable,context,out);
}
