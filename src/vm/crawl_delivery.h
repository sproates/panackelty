#ifndef PANACKELTY_CRAWL_DELIVERY_H
#define PANACKELTY_CRAWL_DELIVERY_H

#include "worker_queue.h"

/* Internal single-owner crawl adapter component, not a source API. Admission
 * snapshots one exact item schema. Queue commitment is NOT sink acknowledgement.
 * The backend must stop using a borrowed item before resolving its ticket. A
 * backend retaining aliases must independently bound them until finalisation.
 * Destroy only after backend quiescence; destruction does not acknowledge work. */
typedef struct VMCrawlDelivery VMCrawlDelivery;
typedef enum {
    CRAWL_ITEM_ACKNOWLEDGED,
    CRAWL_ITEM_FAILED, /* Backend establishes that no write occurred. */
    CRAWL_ITEM_UNKNOWN /* Submitted, external effect cannot be established. */
} VMCrawlItemOutcome;
typedef enum {
    CRAWL_SINK_OPEN, CRAWL_SINK_DRAINING, CRAWL_SINK_FINALISING,
    CRAWL_SINK_FINISHED, CRAWL_SINK_FAILED
} VMCrawlSinkState;
typedef struct {
    size_t accepted, acknowledged, failed, unknown, rejected;
    size_t pending, submitted;
    VMCrawlSinkState sink;
} VMCrawlDeliveryReport;

VMCrawlDelivery *vm_crawl_delivery_create(size_t capacity, size_t bytes,
    VMSchemaHandle *type, size_t max_nodes, size_t max_work);
/* Limit/rejection consumes no ticket and changes no report. No automatic replay. */
VMQueueStatus vm_crawl_delivery_admit(VMCrawlDelivery *, const Value *, VMQueueTicket *);
/* FIFO submission; returned item is borrowed until resolve/destruction. */
bool vm_crawl_delivery_take(VMCrawlDelivery *, VMQueueTicket *, Value **);
/* Only a live submitted ticket can resolve, once, including after close/stop.
 * Caller cancellation alone must not be translated into a sink outcome. */
bool vm_crawl_delivery_resolve(VMCrawlDelivery *, VMQueueTicket, VMCrawlItemOutcome);
void vm_crawl_delivery_close(VMCrawlDelivery *);
/* Close admission and reject items not yet submitted. Submitted items remain
 * owned until backend evidence resolves them; prior acknowledgements survive. */
void vm_crawl_delivery_stop(VMCrawlDelivery *);
/* Finalisation is separate from item outcomes and requires all items resolved.
 * It does not claim durable storage, complete coverage, or item success. */
bool vm_crawl_delivery_begin_finalise(VMCrawlDelivery *);
bool vm_crawl_delivery_finish(VMCrawlDelivery *, bool success);
VMCrawlDeliveryReport vm_crawl_delivery_report(const VMCrawlDelivery *);
VMQueueUsage vm_crawl_delivery_usage(const VMCrawlDelivery *);
void vm_crawl_delivery_destroy(VMCrawlDelivery *);
#endif
