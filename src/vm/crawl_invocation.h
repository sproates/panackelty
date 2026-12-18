#ifndef PANACKELTY_CRAWL_INVOCATION_H
#define PANACKELTY_CRAWL_INVOCATION_H
#include "crawl_emitter.h"

/* Internal single-page invocation owner. A verified async handler
 * takes (Context, WorkerEndpoint[Item]) and returns the standard Result[Unit, Str].
 * The Program outlives the invocation. Context is synchronously snapshotted,
 * never borrowed from the admitting caller. Registered immutable captures use
 * the callable entry point and retain their registry-owned snapshot reservations. */
typedef struct VMCrawlInvocation VMCrawlInvocation;
typedef enum {
    CRAWL_STOP_NONE, CRAWL_STOP_REQUESTED, CRAWL_STOP_DEADLINE,
    CRAWL_STOP_LIMIT, CRAWL_STOP_HANDLER, CRAWL_STOP_SINK
} VMCrawlStopReason;
enum { VM_CRAWL_DIAGNOSTIC_BYTES = 1024 };
typedef struct {
    size_t context_bytes, item_bytes, max_nodes, max_work;
    uint64_t deadline;
    bool network; /* Native all-destination client grant, not a URL policy. */
} VMCrawlInvocationLimits;
VMCrawlInvocation *vm_crawl_invocation_create(const VM *, Function *, const Value *,
    VMCrawlInvocationLimits, const char **error);
/* Callable captures must already be snapshotted by the registry. Explicit page
 * context is separately copied under this invocation's budget. */
VMCrawlInvocation *vm_crawl_invocation_create_callable(const VM *, Value *, const Value *,
    VMCrawlInvocationLimits, const char **error);
bool vm_crawl_invocation_start(VMCrawlInvocation *);
bool vm_crawl_invocation_pump(VMCrawlInvocation *, uint64_t now, size_t budget);
bool vm_crawl_invocation_done(const VMCrawlInvocation *);
VMTaskStatus vm_crawl_invocation_status(const VMCrawlInvocation *);
/* Borrowed until destruction. Normal completion can itself return Error; the
 * native caller interprets the declared result contract, not just task status. */
Value *vm_crawl_invocation_result(const VMCrawlInvocation *);
const char *vm_crawl_invocation_error(const VMCrawlInvocation *);
/* take returns a borrowed item valid until resolve or destruction. The backend
 * must stop using that borrow before resolving; retained aliases need their own
 * bounded lifetime and continue to hold the snapshot reservation. */
bool vm_crawl_invocation_take(VMCrawlInvocation *, VMQueueTicket *, Value **);
bool vm_crawl_invocation_resolve(VMCrawlInvocation *, VMQueueTicket, VMCrawlItemOutcome);
/* Stop workers first, then reject unsubmitted output. Submitted writes require
 * backend quiescence and explicit resolution; no automatic replay or unknown. */
/* Explicit stops accept REQUESTED or LIMIT only, until sink finalisation ends.
 * The first observed reason wins; invalid calls never change it. Deadline and
 * handler failures are observed by pump; accepted adverse item resolutions and
 * failed finalisation record SINK. These are owner observation order, not clocks. */
bool vm_crawl_invocation_stop(VMCrawlInvocation *, VMCrawlStopReason);
VMCrawlStopReason vm_crawl_invocation_stop_reason(const VMCrawlInvocation *);
bool vm_crawl_invocation_begin_finalise(VMCrawlInvocation *);
/* NULL error means success. Failure requires 1..1024 UTF-8 bytes, copied into
 * fixed owner storage. Invalid diagnostics or lifecycle calls have no effect.
 * Borrowed diagnostic remains available until destruction. */
bool vm_crawl_invocation_finish(VMCrawlInvocation *, const char *error);
const char *vm_crawl_invocation_sink_error(const VMCrawlInvocation *);
VMCrawlDeliveryReport vm_crawl_invocation_report(const VMCrawlInvocation *);
size_t vm_crawl_invocation_context_bytes(const VMCrawlInvocation *);
size_t vm_crawl_invocation_context_workspace(const VMCrawlInvocation *);
/* Refuses live execution, unresolved output or unfinished sink finalisation. */
bool vm_crawl_invocation_destroy(VMCrawlInvocation *);
#endif
