# Source emission waits for sink acknowledgement

17 December 2026. RM#191 / GI#789. Delivery takes effect on validated integration
into `next`.

The previous delivery owner retained typed items until a sink resolved them.
This batch connects that ownership to source execution: a handler's internal
emission call remains suspended until acknowledgement or an explicit failure.
Queue acceptance alone cannot return success to the handler.

## Internal adapter

`VMCrawlEmitter` owns one bounded delivery component and borrows one worker
group. Each prepared typed endpoint binds once to one ready worker. A send
must carry that worker's endpoint, from the same adapter and schema. Stale,
foreign and another worker's capabilities cannot authorise an emission. The
worker service and crawl adapter share a monotonically allocated native owner
identity namespace; allocation fails closed at exhaustion.

The typed worker protocol already supports `Result[Unit, Str]` completion.
The adapter snapshots the item synchronously before the source borrow ends and
retains only bounded native state. A worker can have one outstanding emission,
so slow acknowledgement prevents its next sequential emission. The configured
byte limit can reject admission explicitly. No language syntax, bytecode format
or general task scheduler changes are needed.

A sink obtains a borrowed item through `take`, then resolves it as acknowledged,
definitely failed without a write, or externally uncertain. The adapter preserves
the outcome and retries completion enqueue under event-ring pressure without
submitting the item again. A rotating cursor prevents a repeatedly emitting
worker from monopolising the completion ring.

Before exposing more backend work, polling reconciles worker cancellation.
Stopping rejects unsubmitted items; submitted items remain owned until the
backend is quiescent and supplies an outcome. Acknowledgements observed before
caller cancellation remain acknowledged even if the caller never receives its
queued success. Finalisation requires all workers to terminate and all items to
resolve. Destruction refuses live workers, unresolved effects and unfinished
sink finalisation. The group must outlive the adapter.

## Evidence and limits

The real local HTTP fixture runs source-authored handlers which fetch and parse
a title, then emit two typed records sequentially. Two workers share a one-entry
completion ring. Both initial resolutions occur without pumping; one completion
is retained until ring capacity becomes available. Tests hold acknowledgement while pumping the group and verify
that source execution cannot finish, then acknowledge progressively and check
both handlers' results. The cases also cover explicit sink failure, uncertain
writes, byte rejection, expired and wrong-worker endpoints, duplicate resolution,
cancellation before submission, cancellation after submission, and cancellation
after acknowledgement but before source resumption.

The original HTTP permission, source/saved-bytecode, route-context rejection and
delivery ownership tests remain. Focused task and worker-service regressions
cover the shared identity change. Native ownership paths also run under address
and undefined-behaviour sanitizers. Hosted checks and review evidence belong to
the integration pull request; no full local compiler suite is required.

This is an internal adapter and controlled sink driver, not a published crawl
package or an arbitrary asynchronous sink implementation. The fixture uses the
experimental internal typed worker operation behind the emission helper. The
ordinary worker queue API still acknowledges queue commitment. The crawl owner
adds the stronger sink-acknowledgement contract only for its own capabilities.

The small bounded adapter inherits linear slot scans and the delivery owner's
capacity-dependent batch cost. No new throughput acceptance is claimed. A full
one-page crawl still needs route/context admission and the public invocation
lifetime composed around these operations. Frontier admission, relative URL
handling, crawl policy, retries and comparative acceptance remain ahead. No
release allocation or website publication changes.

Independent review found no blocking defects. Follow-up review confirmed that
both coverage observations were addressed: cancellation is reconciled by `take`
without a separate caller poll, and two resolutions deterministically contend for
one event slot while the retained peer completion progresses ahead of a repeat
emission. Admission diagnostics also distinguish capacity, invalid data and
allocation failure. The source-authority test includes another endpoint from the
same owner as well as an expired endpoint from a destroyed owner.

Focused local acceptance passed: normal and sanitizer real-HTTP emission/delivery
fixtures, source and saved-v10 output, wrong-context compile rejection, native
worker-service and task-core regressions, fixture inventory, documentation links
and whitespace. This is focused adapter acceptance, not whole-crawler acceptance.
