#include "crawl_emitter.h"
#include <stdlib.h>
#include <string.h>

enum { ACK, FAILED, UNKNOWN, CLOSED, LIMIT, INVALID, INVALID_ITEM, NO_MEMORY, RESULT_COUNT };

typedef struct {
    bool prepared, submitted;
    VMTaskId task;
    VMOperationId operation;
    VMWorkerOperation kind;
    VMQueueTicket ticket;
    Value *completion; /* Borrows one preallocated result until enqueued. */
} Emission;
struct VMCrawlEmitter {
    VMWorkerGroup *group;
    VMCrawlDelivery *delivery;
    VMSchemaHandle *endpoint_type;
    Emission *slots;
    size_t capacity, completion_next;
    uint64_t identity;
    bool attached, stopped;
    Value *results[RESULT_COUNT];
};
static bool same_task(VMTaskId a, VMTaskId b) { return a.session == b.session && a.slot == b.slot; }
static bool terminal(VMTaskStatus s) { return s == TASK_INVALID || s == TASK_COMPLETED || s == TASK_TRAPPED ||
    s == TASK_EXITED || s == TASK_CANCELLED; }
static Emission *endpoint_slot(VMCrawlEmitter *owner, const Value *endpoint)
{
    if (!endpoint || endpoint->kind != V_WORKER_ENDPOINT ||
        endpoint->as.worker_endpoint.service != owner->identity || endpoint->as.worker_endpoint.queue ||
        !endpoint->as.worker_endpoint.generation || endpoint->as.worker_endpoint.generation > owner->capacity)
        return NULL;
    bool equal = false;
    if (vm_schema_handle_equal(value_schema(endpoint), owner->endpoint_type, &equal) != SCHEMA_OK || !equal)
        return NULL;
    Emission *slot = &owner->slots[endpoint->as.worker_endpoint.generation - 1];
    return slot->prepared ? slot : NULL;
}
static bool admit(void *context, VMOperationId operation, VMWorkerOperation kind,
    Value *endpoint, Value *input)
{
    VMCrawlEmitter *owner = context;
    Emission *slot = NULL;
    for (size_t i = 0; i < owner->capacity; i++) {
        if (same_task(owner->slots[i].task, operation.task)) { slot = &owner->slots[i]; break; }
    }
    if (!slot || slot->ticket.id || slot->completion) return false;
    slot->operation = operation;
    slot->kind = kind;
    if (kind != VM_WORKER_SEND || endpoint_slot(owner, endpoint) != slot) {
        slot->completion = owner->results[INVALID];
    } else if (owner->stopped) {
        slot->completion = owner->results[CLOSED];
    } else {
        VMQueueStatus status = vm_crawl_delivery_admit(owner->delivery, input, &slot->ticket);
        if (status != QUEUE_COMMITTED)
            slot->completion = owner->results[status == QUEUE_CLOSED ? CLOSED : status == QUEUE_INVALID ? INVALID_ITEM :
                status == QUEUE_NO_MEMORY ? NO_MEMORY : LIMIT];
    }
    return true;
}
static void free_owner(VMCrawlEmitter *owner)
{
    if (!owner) return;
    if (owner->attached) vm_worker_group_source_owner(owner->group, owner->identity, false);
    for (size_t i = 0; i < RESULT_COUNT; i++) release(owner->results[i]);
    vm_schema_handle_release(owner->endpoint_type);
    vm_crawl_delivery_destroy(owner->delivery);
    free(owner->slots);
    free(owner);
}
VMCrawlEmitter *vm_crawl_emitter_create(VMWorkerGroup *group, VMSchemaHandle *type,
    size_t bytes, size_t nodes, size_t work)
{
    size_t capacity = vm_worker_group_capacity(group);
    if (!capacity || capacity > SIZE_MAX / sizeof(Emission) ||
        vm_schema_handle_kind(type) != SCHEMA_ENDPOINT || vm_schema_handle_arity(type) != 1) return NULL;
    VMCrawlEmitter *owner = calloc(1, sizeof(*owner));
    if (!owner) return NULL;
    owner->group = group;
    owner->capacity = capacity;
    owner->identity = vm_worker_owner_identity();
    owner->slots = calloc(capacity, sizeof(*owner->slots));
    owner->delivery = vm_crawl_delivery_create(capacity, bytes,
        vm_schema_handle_argument(type, 0), nodes, work);
    if (!owner->identity || !owner->slots || !owner->delivery || !vm_schema_handle_retain(type)) goto fail;
    owner->endpoint_type = type;
    const char *messages[] = {NULL, "sink rejected item", "sink outcome unknown",
        "crawl output closed", "crawl item limit", "invalid crawl output authority",
        "invalid crawl item", "crawl item allocation failed"};
    for (size_t i = 0; i < RESULT_COUNT; i++) {
        Value *payload = i ? value_data(V_STR, (const uint8_t *)messages[i], strlen(messages[i])) : value_unit();
        if (!payload) goto fail;
        owner->results[i] = named_value(V_VARIANT, i ? "Error" : "Ok", NULL, &payload, 1);
        release(payload);
        if (!owner->results[i]) goto fail;
    }
    if (!vm_worker_group_source_owner(group, owner->identity, true)) goto fail;
    owner->attached = true;
    if (!vm_worker_group_source_admission(group, owner->identity, admit, owner)) goto fail;
    return owner;
fail:
    free_owner(owner);
    return NULL;
}
Value *vm_crawl_emitter_prepare(VMCrawlEmitter *owner)
{
    if (!owner || owner->stopped) return NULL;
    for (size_t i = 0; i < owner->capacity; i++) {
        if (owner->slots[i].prepared) continue;
        Value *endpoint = NULL;
        if (vm_schema_endpoint_create(owner->endpoint_type, owner->identity, i + 1, 0, &endpoint) != SCHEMA_OK)
            return NULL;
        owner->slots[i].prepared = true;
        return endpoint;
    }
    return NULL;
}
bool vm_crawl_emitter_bind(VMCrawlEmitter *owner, const Value *endpoint, VMTaskId task)
{
    if (!owner || owner->stopped || vm_worker_group_status(owner->group, task) != TASK_READY) return false;
    Emission *slot = endpoint_slot(owner, endpoint);
    if (!slot || slot->task.slot) return false;
    for (size_t i = 0; i < owner->capacity; i++) if (same_task(owner->slots[i].task, task)) return false;
    slot->task = task;
    return true;
}
void vm_crawl_emitter_stop(VMCrawlEmitter *owner)
{
    if (!owner) return;
    owner->stopped = true;
    vm_crawl_delivery_stop(owner->delivery);
    for (size_t i = 0; i < owner->capacity; i++) {
        Emission *slot = &owner->slots[i];
        if (slot->ticket.id && !slot->submitted) {
            slot->ticket = (VMQueueTicket){0};
            slot->completion = owner->results[CLOSED];
        }
    }
}
void vm_crawl_emitter_poll(VMCrawlEmitter *owner)
{
    if (!owner) return;
    for (size_t i = 0; i < owner->capacity; i++) {
        VMTaskId task = owner->slots[i].task;
        if (!task.slot) continue;
        VMTaskStatus status = vm_worker_group_status(owner->group, task);
        if (terminal(status) && status != TASK_COMPLETED) vm_crawl_emitter_stop(owner);
    }
    size_t start = owner->completion_next;
    for (size_t offset = 0; offset < owner->capacity; offset++) {
        size_t i = offset < owner->capacity - start ? start + offset : offset - (owner->capacity - start);
        Emission *slot = &owner->slots[i];
        if (!slot->completion) continue;
        if (terminal(vm_worker_group_status(owner->group, slot->task))) slot->completion = NULL;
        else if (vm_worker_group_complete_worker(owner->group, slot->operation, slot->kind, slot->completion)) {
            slot->completion = NULL;
            owner->completion_next = i + 1 == owner->capacity ? 0 : i + 1;
        }
    }
}
bool vm_crawl_emitter_take(VMCrawlEmitter *owner, VMQueueTicket *ticket, Value **item)
{
    if (!owner) return false;
    vm_crawl_emitter_poll(owner);
    if (!vm_crawl_delivery_take(owner->delivery, ticket, item)) return false;
    for (size_t i = 0; i < owner->capacity; i++) {
        Emission *slot = &owner->slots[i];
        if (slot->ticket.owner == ticket->owner && slot->ticket.id == ticket->id) {
            slot->submitted = true;
            return true;
        }
    }
    return false;
}
bool vm_crawl_emitter_resolve(VMCrawlEmitter *owner, VMQueueTicket ticket, VMCrawlItemOutcome outcome)
{
    if (!owner) return false;
    vm_crawl_emitter_poll(owner);
    if (!vm_crawl_delivery_resolve(owner->delivery, ticket, outcome)) return false;
    for (size_t i = 0; i < owner->capacity; i++) {
        Emission *slot = &owner->slots[i];
        if (slot->ticket.owner != ticket.owner || slot->ticket.id != ticket.id) continue;
        slot->ticket = (VMQueueTicket){0};
        slot->submitted = false;
        slot->completion = owner->results[outcome == CRAWL_ITEM_ACKNOWLEDGED ? ACK :
            outcome == CRAWL_ITEM_FAILED ? FAILED : UNKNOWN];
        vm_crawl_emitter_poll(owner);
        return true;
    }
    return false;
}
VMCrawlDeliveryReport vm_crawl_emitter_report(const VMCrawlEmitter *owner)
{
    return vm_crawl_delivery_report(owner ? owner->delivery : NULL);
}
bool vm_crawl_emitter_begin_finalise(VMCrawlEmitter *owner)
{
    if (!owner || !vm_worker_group_done(owner->group)) return false;
    vm_crawl_emitter_poll(owner);
    vm_crawl_delivery_close(owner->delivery);
    return vm_crawl_delivery_begin_finalise(owner->delivery);
}
bool vm_crawl_emitter_finish(VMCrawlEmitter *owner, bool success)
{
    return owner && vm_crawl_delivery_finish(owner->delivery, success);
}
bool vm_crawl_emitter_destroy(VMCrawlEmitter *owner)
{
    if (!owner) return true;
    VMCrawlDeliveryReport report = vm_crawl_emitter_report(owner);
    if (!vm_worker_group_done(owner->group) || report.pending || report.submitted ||
        (report.sink != CRAWL_SINK_FINISHED && report.sink != CRAWL_SINK_FAILED)) return false;
    free_owner(owner);
    return true;
}
