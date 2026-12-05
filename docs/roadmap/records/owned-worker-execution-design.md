# Owned worker execution for crawling

Design proposal, 5 December 2026. Supporting work for
[RM#191](../../../ROADMAP.md#rm-191), based on the
[HTML toolkit and crawler probes](html-toolkit-and-crawler-design.md#initial-concurrency-evidence-5-december-2026).
This records a recommended implementation boundary, not an accepted public API
or a claim that the runtime already provides these operations.

## Recommendation

Build a reusable native execution component with explicit ownership, supervision
and bounded communication. Make `crawl.run` its first consumer through a typed
crawler adapter. Keep URL policy, deduplication, parsing, retries and item
semantics in the crawler, rather than embedding them in the scheduler.

The public crawler caller still supplies handlers and configuration. It does not
manage worker tasks or need new spawning syntax. A general source-level task or
channel library remains possible, but should not be promised merely because
the crawler needs internal concurrent execution.

| Approach | Assessment |
| --- | --- |
| Crawler-specific scheduler and queues | Direct path to the first application, but duplicates lifecycle machinery and couples runtime supervision to URL-processing policy. |
| General public task/channel API first | Potentially useful beyond crawling, but requires additional decisions on arbitrary task results, captures, endpoint transfer and scope escape before the crawler can use it. |
| Reusable native execution component with a crawler adapter | Recommended: establish the required lifecycle and communication contracts, reuse them internally, and keep public generalisation separate from proving the crawler. |

Reuse existing VM execution and host-operation support where its contracts fit.
Do not silently change ordinary parent/child failure propagation: it currently
traps the parent when a child fails. The new execution boundary must explicitly
collect worker outcomes while its supervisor remains alive.

## Ownership and outcomes

The execution owner creates a fixed worker set and all communication endpoints
before starting them. A service-owned registry retains callbacks independently
of data queues. Workers and endpoints cannot outlive their owner. The native
component must join or quiesce real producers before releasing their resources;
terminal destruction still cannot promise a returned report.

Worker completion, ordinary job `Error`, unexpected trap, terminal cancellation
and owner-requested shutdown are distinct outcomes. A job error can leave its
worker usable. Proposed initial policy: an unexpected terminal worker failure
stops new work and invokes the crawler's drain/failure policy, without attempting
replacement in the current non-reclaiming task session. A job deadline which
requires terminal cancellation follows that same policy. Shutdown cancellation
is expected interruption, not a new application defect.

The supervisor must progress independently of occupied worker slots and ordinary
queue capacity. Reserve finite resources for outcome delivery, cancellation and
control work. A worker fault cannot be reported solely through a full data queue.
The crawler combines these outcomes with request/item accounting into its report;
the execution component does not reinterpret a task trap as successful work.

## Communication contract

Use typed bounded queues for data transfer. Endpoint operations below describe
semantics, not proposed Panackelty function names or signatures.

| Operation | Required behaviour |
| --- | --- |
| Send | Await capacity, then commit one payload transfer. Success means queue acceptance, not consumer completion or external durability. |
| Receive | Await a payload or closed-and-empty state; atomically transfer ownership/reservation to the consumer. |
| Close sending | Reject uncommitted sends, wake waiters and allow committed buffered payloads to drain. Receivers observe end only after that buffer is empty. |
| Abort | Wake both sides with a reason and release buffered data according to ownership rules. Already transferred payloads remain the consumer/owner's responsibility. |

Bound payload counts and retained bytes, including blocked senders, in-flight
consumer data and transformed buffers. If a waiting-send reservation cannot be
made, return a resource-limit outcome rather than allocating an unbounded waiter.
Reject oversized payloads explicitly. Taking an item from a queue must not erase
accounting while the consumer still retains it. Define supported payload kinds
and a conservative retained-size calculation before claiming a byte bound.

Cancellation is coordinated with transfer commitment. Before commitment it
removes the waiter without transferring its payload. After commitment, ownership
has transferred even if the sender never observes success; do not automatically
resubmit. Receiver cancellation after transfer requires owner-visible cleanup or
reconciliation, not silent requeueing which could repeat effects. Wake-ups need
fairness and generation checks so stale events cannot revive cancelled waits.

Queue acceptance is deliberately separate from the crawler's awaited `emit`:
the crawler must retain an item acknowledgement record and suspend the handler
until the configured sink acknowledges or fails. A bounded outcome path must
remain available even while the item queue is full. Close producer submission
only after all eligible handlers finish or are cancelled, then finish pending
acknowledgements and finalise the sink under the shared drain deadline.

## Capabilities and typed dispatch

Handler authority includes owner/run identity and invocation generation. An alias
from an earlier job stays invalid when its worker begins another job. Check
invocation authority and commitment together, and enforce permitted operation
phases: discovery can close while emission remains available during draining.

Pass scoped endpoints/capabilities as explicit invocation arguments where existing
resource rules allow it. Do not assume closures may capture native endpoint
resources: current capture restrictions explicitly reject native resources.
The adapter must demonstrate typed dispatch with different context records and
a common output type without placing callbacks in State payloads. Generic type
checking, runtime validation of untrusted bytecode and ownership checks are all
required; a typed-looking wrapper alone does not enforce them.

## Implementation gates

1. Specify and exercise supervised ownership using real VM invocations. A failed
   worker must produce an outcome while the owner can finish a result. Cover job
   error, trap, cancellation, deadline and terminal owner destruction separately.
2. Add bounded data transfer with count/byte reservations, cancellable waiters,
   close/abort semantics and stale-generation rejection. Test payload release and
   commitment races; no busy-polling State loop substitutes for queue waiting.
3. Run the catalogue/detail authoring scenario through a typed adapter, including
   invocation expiry, wrong-context rejection, slow sink acknowledgement, producer
   completion and sink finalisation. Start with simulated transport, then verify
   real host-operation cancellation and quiescence.

The first two gates can share an implementation branch and validation cycle when
their boundaries are clear. Do not claim full crawler acceptance from isolated
queue tests. These gates define the supporting work; parser conformance, URL
behaviour and transport capabilities retain their own design and acceptance.

This proposal changes no runtime behaviour, release allocation or website claim.
Performance and retained-memory bounds require measurements of the implementation;
the existing synthetic virtual-tick experiments do not supply those measurements.
