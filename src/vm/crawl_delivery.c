#include "crawl_delivery.h"

#include <stdlib.h>

typedef struct {
    VMQueueTicket ticket;
    bool live, submitted;
} DeliverySlot;
struct VMCrawlDelivery {
    VMWorkerQueue *queue;
    DeliverySlot *slots;
    size_t capacity;
    VMCrawlDeliveryReport report;
};

VMCrawlDelivery *vm_crawl_delivery_create(size_t capacity, size_t bytes,
    VMSchemaHandle *type, size_t max_nodes, size_t max_work)
{
    if (!capacity || capacity > SIZE_MAX / sizeof(DeliverySlot) || !type) return NULL;
    VMCrawlDelivery *delivery = calloc(1, sizeof(*delivery));
    if (!delivery) return NULL;
    delivery->slots = calloc(capacity, sizeof(*delivery->slots));
    delivery->queue = vm_worker_queue_create_typed(capacity, capacity, 1, bytes,
        type, max_nodes, max_work);
    if (!delivery->slots || !delivery->queue) {
        vm_crawl_delivery_destroy(delivery);
        return NULL;
    }
    delivery->capacity = capacity;
    return delivery;
}

static DeliverySlot *find_slot(VMCrawlDelivery *delivery, VMQueueTicket ticket)
{
    for (size_t i = 0; i < delivery->capacity; i++) {
        DeliverySlot *slot = &delivery->slots[i];
        if (slot->live && slot->ticket.owner == ticket.owner && slot->ticket.id == ticket.id)
            return slot;
    }
    return NULL;
}

VMQueueStatus vm_crawl_delivery_admit(VMCrawlDelivery *delivery, const Value *item,
    VMQueueTicket *ticket)
{
    if (!delivery || !ticket) return QUEUE_INVALID;
    if (delivery->report.sink != CRAWL_SINK_OPEN) return QUEUE_CLOSED;
    if (delivery->report.accepted == SIZE_MAX) return QUEUE_LIMIT;
    DeliverySlot *slot = NULL;
    for (size_t i = 0; i < delivery->capacity; i++) {
        if (!delivery->slots[i].live) { slot = &delivery->slots[i]; break; }
    }
    if (!slot) return QUEUE_LIMIT;
    VMQueueTicket admitted = {0};
    VMQueueStatus status = vm_worker_queue_send_value(delivery->queue, item, &admitted);
    if (status != QUEUE_COMMITTED) return status;
    *slot = (DeliverySlot){.ticket = admitted, .live = true};
    delivery->report.accepted++;
    delivery->report.pending++;
    *ticket = admitted;
    return status;
}

bool vm_crawl_delivery_take(VMCrawlDelivery *delivery, VMQueueTicket *ticket, Value **item)
{
    if (!delivery || !ticket || !item || !delivery->report.pending) return false;
    VMQueueTicket receiver = {0}, message = {0};
    if (vm_worker_queue_receive(delivery->queue, &receiver) != QUEUE_RECEIVED) return false;
    if (vm_worker_queue_receive_status(delivery->queue, receiver, &message) != QUEUE_RECEIVED)
        return false;
    DeliverySlot *slot = find_slot(delivery, message);
    if (!slot || slot->submitted || !vm_worker_queue_value(delivery->queue, message, item))
        return false;
    vm_worker_queue_finish_receive(delivery->queue, receiver);
    slot->submitted = true;
    delivery->report.pending--;
    delivery->report.submitted++;
    *ticket = message;
    return true;
}

static void release_slot(VMCrawlDelivery *delivery, DeliverySlot *slot)
{
    vm_worker_queue_finish_send(delivery->queue, slot->ticket);
    vm_worker_queue_release(delivery->queue, slot->ticket);
    *slot = (DeliverySlot){0};
    delivery->report.submitted--;
}

bool vm_crawl_delivery_resolve(VMCrawlDelivery *delivery, VMQueueTicket ticket,
    VMCrawlItemOutcome outcome)
{
    if (!delivery || (outcome != CRAWL_ITEM_ACKNOWLEDGED && outcome != CRAWL_ITEM_FAILED &&
                     outcome != CRAWL_ITEM_UNKNOWN)) return false;
    DeliverySlot *slot = find_slot(delivery, ticket);
    if (!slot || !slot->submitted) return false;
    if (outcome == CRAWL_ITEM_ACKNOWLEDGED) delivery->report.acknowledged++;
    else if (outcome == CRAWL_ITEM_FAILED) delivery->report.failed++;
    else delivery->report.unknown++;
    release_slot(delivery, slot);
    return true;
}

void vm_crawl_delivery_close(VMCrawlDelivery *delivery)
{
    if (delivery && delivery->report.sink == CRAWL_SINK_OPEN) {
        delivery->report.sink = CRAWL_SINK_DRAINING;
        vm_worker_queue_close(delivery->queue);
    }
}

void vm_crawl_delivery_stop(VMCrawlDelivery *delivery)
{
    if (!delivery) return;
    vm_crawl_delivery_close(delivery);
    VMQueueTicket ticket;
    Value *item;
    while (vm_crawl_delivery_take(delivery, &ticket, &item)) {
        delivery->report.rejected++;
        release_slot(delivery, find_slot(delivery, ticket));
    }
}

bool vm_crawl_delivery_begin_finalise(VMCrawlDelivery *delivery)
{
    if (!delivery || delivery->report.sink != CRAWL_SINK_DRAINING ||
        delivery->report.pending || delivery->report.submitted) return false;
    delivery->report.sink = CRAWL_SINK_FINALISING;
    return true;
}

bool vm_crawl_delivery_finish(VMCrawlDelivery *delivery, bool success)
{
    if (!delivery || delivery->report.sink != CRAWL_SINK_FINALISING) return false;
    delivery->report.sink = success ? CRAWL_SINK_FINISHED : CRAWL_SINK_FAILED;
    return true;
}

VMCrawlDeliveryReport vm_crawl_delivery_report(const VMCrawlDelivery *delivery)
{
    return delivery ? delivery->report : (VMCrawlDeliveryReport){0};
}
VMQueueUsage vm_crawl_delivery_usage(const VMCrawlDelivery *delivery)
{
    return vm_worker_queue_usage(delivery ? delivery->queue : NULL);
}
void vm_crawl_delivery_destroy(VMCrawlDelivery *delivery)
{
    if (!delivery) return;
    vm_worker_queue_destroy(delivery->queue);
    free(delivery->slots);
    free(delivery);
}
