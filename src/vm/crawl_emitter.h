#ifndef PANACKELTY_CRAWL_EMITTER_H
#define PANACKELTY_CRAWL_EMITTER_H
#include "crawl_delivery.h"
#include "worker_group.h"

/* Internal, single-owner source emission adapter. Borrows a worker group which
 * must outlive it. Each prepared endpoint binds once to one ready worker. Typed
 * send calls snapshot at suspension and complete only after sink acknowledgement.
 * One outstanding emission per worker bounds count; byte pressure returns Error.
 * No source scheduler, public crawl API, sink durability or automatic replay. */
typedef struct VMCrawlEmitter VMCrawlEmitter;
VMCrawlEmitter *vm_crawl_emitter_create(VMWorkerGroup *, VMSchemaHandle *endpoint_type,
    size_t bytes, size_t max_nodes, size_t max_work);
Value *vm_crawl_emitter_prepare(VMCrawlEmitter *);
bool vm_crawl_emitter_bind(VMCrawlEmitter *, const Value *endpoint, VMTaskId);
/* Poll after pumping and before observing backend work. Resolving also polls.
 * Terminal failure stops admission and rejects unsubmitted items, while submitted
 * items retain their ownership until backend quiescence and an explicit outcome. */
void vm_crawl_emitter_poll(VMCrawlEmitter *);
bool vm_crawl_emitter_take(VMCrawlEmitter *, VMQueueTicket *, Value **);
bool vm_crawl_emitter_resolve(VMCrawlEmitter *, VMQueueTicket, VMCrawlItemOutcome);
void vm_crawl_emitter_stop(VMCrawlEmitter *);
VMCrawlDeliveryReport vm_crawl_emitter_report(const VMCrawlEmitter *);
/* Finalise after all workers terminate and all items resolve. Acknowledgement
 * accounting survives cancellation before the source receives its completion. */
bool vm_crawl_emitter_begin_finalise(VMCrawlEmitter *);
bool vm_crawl_emitter_finish(VMCrawlEmitter *, bool);
/* Refuses live workers, unresolved effects or incomplete sink finalisation.
 * Stop/quiesce the backend and resolve unknown writes explicitly before teardown. */
bool vm_crawl_emitter_destroy(VMCrawlEmitter *);
#endif
