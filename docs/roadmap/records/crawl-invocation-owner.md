# Typed single-page invocation ownership

17 December 2026. RM#191 / GI#789. Delivery takes effect on validated integration
into `next`.

Follow-up: [native terminal observations](crawl-terminal-observations.md) now
retain stop reasons and sink diagnostics and require `Result[Unit, Str]` handlers.
The account below records the earlier delivery boundary.

A native caller now creates one invocation owner rather than assembling a worker
group, context lifetime and emission adapter separately. The owner admits a
verified asynchronous route with an explicit context and typed output endpoint,
then manages execution, cancellation, output acknowledgement and teardown.
This closes the internal single-page ownership boundary. It does not yet expose
a source-level `crawl.run` or publish a crawl package.

## Admission and lifetime

The handler must be a non-generic, two-argument async function in the supplied
verified v10 program. The first argument defines the exact context schema; the
second must be a typed output endpoint. Context remains inspectable as explicit
data instead of being hidden in a callable capture. Admission snapshots it under
separate byte, node and work bounds before creating a worker. A rejected context
cannot start execution or cause network effects, and the caller's original value
is not retained.

The owner creates one worker and one emission adapter, binds the output capability
to that worker, and marks its expected completion. Start is explicit and can occur
only once. A native network option grants client access before dispatch; it is
not a destination policy. The immutable program must outlive the invocation.
Payload usage and context snapshot workspace are separately inspectable. These
are context admission bounds, not a claim to bound every later VM allocation.

Pumping reconciles source emission after worker progress. Stop cancels the worker
before reconciling unsubmitted output. A submitted write remains owned until its
backend is quiescent and reports acknowledgement, definite failure or uncertainty.
Finalisation cannot begin until the worker terminates and all output resolves.
Destruction refuses live execution, unresolved writes and unfinished finalisation,
then releases the emitter, worker group and context budget in that order.

The declared handler result remains typed and is borrowed until destruction.
Normal task completion can return `Error`, so it is deliberately separate from
successful extraction or sink finalisation. The native caller interprets that
result under its known route contract.

## Acceptance

The local HTTP fixture admits a listing route with `Listing` context and a detail
route with a different `Detail` context. It releases both original values before
execution, then checks the extracted title and context-derived item key through
sink acknowledgement. Wrong contexts, foreign function pointers, wrong arity and
context byte limits fail before start. Other cases cover denied network access,
fetch errors, sink failure, stop before start, deadline cancellation, and stop
with an unresolved submitted item. Descriptor balance is checked after each
invocation teardown.

The earlier emission, bounded delivery, source/saved-v10 and compile-rejection
checks remain. Focused worker/task regressions, address/undefined-behaviour
sanitizers, fixture inventory and documentation checks provide the applicable
local evidence. Independent review and exact-head hosted results are recorded on
the integration pull request. No full local compiler validation is required.

The owner adds one context snapshot per invocation and fixed native ownership
state. It does not change compiler output, dispatch or parser algorithms. The
small invocation uses one worker; multi-page throughput and comparative acceptance
remain outside this gate.

## Next integration

Expose the source package entry point and its typed result/report contract using
this ownership boundary. Then compose frontier admission, URL resolution, crawl
policy, retries and practical application acceptance. The current native gate
uses named non-generic routes and a controlled sink driver; it does not claim
arbitrary captured route admission, general sink implementations or full crawling.
No release or website publication changes are included.

Independent review found no blocking defects. Both observations were addressed:
the wrapper explicitly documents the borrowed item's lifetime through resolution,
and admission tests reject generic routes and two-parameter routes with an
incorrect output type. Existing lower-level cancellation and capability tests
are retained rather than duplicated through every wrapper method.

Focused local acceptance passed: normal real-HTTP invocation checks and the final
address/undefined-behaviour sanitizer fixture, including both review-added
signature negatives; source/saved output and wrong-context compilation; native
worker/task regressions; fixture inventory, documentation links and whitespace.
No whole-project local validation was run.
