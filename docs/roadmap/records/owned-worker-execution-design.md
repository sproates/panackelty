# Owned worker execution for crawling

<!-- reconciliation-note:start -->
> **Historical design/evidence, preserved 20 December 2026 from PR #790 at
> `7daba5eef0f976699e53cdc9c4b6c23929de0c11`.** The original checkpoint below is retained, including
> proposed APIs, old measurements and unfinished-work statements. It is not the
> current public contract, a new execution result or an active implementation plan.
> See the [reconciliation and decision map](alpha17-planning-reconciliation.md),
> [accepted first version](html-functional-completion.md#first-version-acceptance),
> [HTML reference](../../reference/html.md), [crawl reference](../../reference/crawl.md)
> and [current conformance evidence](html-supported-conformance.md).
<!-- reconciliation-note:end -->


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

A successful task return is expected only when the worker protocol permits it,
for example after its input has closed and assigned work is reconciled. An early
normal return which removes required processing capacity triggers supervised
stopping too; otherwise queued work could remain stranded without a task error.
Record premature completion separately from a trap and from expected shutdown.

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
| Send | Await capacity, then commit transfer of the message's retained reference and accounting responsibility. Success means queue acceptance, not consumer completion or external durability. |
| Receive | Await a payload or closed-and-empty state; atomically transfer the message reference and its accounting responsibility to the consumer. |
| Close sending | Reject uncommitted sends, wake waiters and allow committed buffered payloads to drain. Receivers observe end only after that buffer is empty. |
| Abort | Wake both sides with a reason; record owner-visible dispositions for committed buffered messages before releasing their references. Already received messages remain the consumer/owner's responsibility. |

This is not a language-level move operation: immutable values can remain aliased
by the sender or elsewhere. Keep reservations charged or transfer them explicitly
while framework-owned aliases retain data. Conservative double-counting is
acceptable initially; retained framework data must never disappear from the
resource accounting merely because one queue reference was released.

Give each committed message sufficient bounded identity/disposition information
for the adapter to reconcile discarded requests and pending item acknowledgements
on abort. Reserve that accounting when admitting the message; abort must not
depend on an unbounded allocation or publishing discard events into the same
full data queue. The execution component reports transfer/discard facts without
interpreting crawl or sink semantics. Repeated abort must not report or release
the same committed message twice.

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

Correct queues alone do not establish progress for the composed system. The
crawler adapter must document its resource/wait dependencies and preserve
independent admission, sink and control progress. In particular, `follow` cannot
wait on a full queue whose consumers need the same occupied handler slots. Shared
byte budgets must also avoid a cycle where every worker retains input while
waiting for output reservations that only those workers can release. Reserve
progress capacity, release accounted input when safe, or report genuine hard
exhaustion through the agreed limit policy; do not hide the cycle behind a larger
queue. Normal dispatch-queue pressure must still complete within the total budget.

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
Validate caller/invocation ownership while the capability is active as well as
after expiry. An otherwise valid run/generation token passed to another task
does not authorise that task to use it. Passing capabilities as function arguments
does not by itself enforce this no-transfer rule.

Proposed initial data-queue eligibility is immutable data composed of approved
primitive and recursively checked record/variant/collection values. Reject
callbacks, State handles, endpoints, handler capabilities, tasks and other native
resources even when nested inside an otherwise immutable container. Shared
State used by a worker must be supplied through a separately checked setup or
invocation path, not smuggled through a data message. Registry callbacks and scoped
invocation capabilities belong to explicit control interfaces with their own
ownership rules. This is a proposed queue payload restriction, not a claim that
all existing language values already satisfy it. Define the exact whitelist and
enforce it in both source checking and runtime validation before implementation
acceptance; do not weaken current State or capture rules incidentally.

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
   error, trap, cancellation, deadline, premature normal return, expected worker
   completion and terminal owner destruction separately.
2. Add bounded data transfer with count/byte reservations, cancellable waiters,
   close/abort semantics and stale-generation rejection. Test payload release and
   commitment races, retained aliases, nested ineligible payloads and exactly one
   abort disposition per committed message. No busy-polling State loop substitutes
   for queue waiting.
3. Run the catalogue/detail authoring scenario through a typed adapter, including
   invocation expiry, wrong-context rejection, slow sink acknowledgement, producer
   completion and sink finalisation. Start with simulated transport, then verify
   real host-operation cancellation and quiescence. Exercise simultaneous request,
   response and output pressure, including retained-input/transformed-output byte
   reservations and control delivery. Reject cross-task capability use both during
   an active invocation and after worker reuse.

The first two gates can share an implementation branch and validation cycle when
their boundaries are clear. Do not claim full crawler acceptance from isolated
queue tests. These gates define the supporting work; parser conformance, URL
behaviour and transport capabilities retain their own design and acceptance.

## Review disposition, 5 December 2026

Review of `ed25d346` recommends this component/adapter boundary. The required
refinements are incorporated above: composed progress rules, reference/reservation
ownership, owner-visible abort dispositions, premature worker completion, and
payload eligibility independent of invocation authority. The review ran no new
tests. Its recommendation does not establish implementation or approve a public
task/channel API; the expanded gates remain outstanding.

This proposal changes no runtime behaviour, release allocation or website claim.
Performance and retained-memory bounds require measurements of the implementation;
the existing synthetic virtual-tick experiments do not supply those measurements.
