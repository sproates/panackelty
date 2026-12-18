# Bounded crawler item delivery

17 December 2026. RM#191 / GI#789. Delivery takes effect on validated integration
into `next`.

The owned HTTP-worker gate can fetch and parse a page, but a returned item is not
proof that an output consumer accepted it. This batch adds the internal delivery
owner needed between extraction and a sink. It does not expose `crawl.run` or
`output.emit` yet.

## Ownership and outcomes

Admission copies an item under one exact closed schema into a count- and
byte-bounded snapshot queue. The owner submits admitted items in FIFO order and
retains each snapshot until the sink supplies an outcome. Queue acceptance does
not increment the acknowledgement count. Tickets are scoped to their owner and
are never reused; duplicate, stale and cross-owner resolutions fail.

The sink distinguishes acknowledgement under its own contract, definite failure
with no write, and an unknown external effect. There is no automatic replay.
Cancellation before submission rejects queued items. Already submitted items
remain owned until the backend supplies evidence, including an explicit unknown
outcome after quiescence. Stopping does not erase earlier acknowledgements.

Graceful close drains admitted items. Sink finalisation can begin only after
admission closes and every item has an outcome, and can itself succeed or fail.
Successful finalisation does not imply that every item succeeded, that the crawl
covered all pages, or that a buffered sink made its writes durable. A backend must
stop using borrowed records before resolving them. Retained snapshot aliases
remain charged to the snapshot budget; independently buffered data needs the
sink's own declared bound.

## Verification boundary

The real-HTTP fixture extracts two typed records through different route context
types. Delivery snapshots survive destruction of both HTTP workers, then reach
the consumer in order. Success is counted only after explicit acknowledgement.
Existing transport-denial, HTTP-error, cancellation and deadline cases remain.

Focused delivery checks cover schema rejection, count and byte pressure,
progressive acknowledgement and capacity reuse, retained-alias accounting,
wrong-owner/stale/duplicate tickets, rejected queued items, unresolved submitted
items after stop, unknown writes, definite failure, empty delivery, and failed
finalisation after a prior acknowledgement. A tight-budget case proves that a
retained alias blocks admission even after acknowledgement frees its message
slot, then permits admission once released. Tests check final accounting and
zero retained queue messages/bytes once aliases and deliveries are released.

This adds bounded native bookkeeping without changing compiler output, VM
instruction dispatch or parser behaviour. Slot lookup is linear in configured
item capacity, on top of the existing queue scans. Filling and draining a full
capacity-sized batch is therefore quadratic in that capacity. This is suitable
for the small bounded adapter gate, not evidence of high-capacity throughput
acceptance. Snapshots use the existing bounded transport implementation.
Focused native and real-HTTP checks apply, together with independent review and
hosted merge gates. No whole-project local validation is needed for this slice.

## Remaining crawler work

This is a delivery component and integration fixture, not a complete one-page
adapter. Source-level emission must still wait for this acknowledgement rather
than merely queue commitment. Invocation-scoped route authority, payload
admission, real sink callbacks and cancellation/quiescence must be composed into
the public adapter. Frontier admission, relative URLs, crawl policy, retries and
comparative acceptance remain separate unfinished work. No release or website
publication is included.

Independent review found no blocking defects. Its two observations were addressed
with the tight-budget retained-alias regression and the explicit capacity-scaling
limit above. Native worker-execution regressions, real HTTP/source/saved-v10
checks, fixture inventory and documentation/link checks passed locally. Sanitizer
and exact-head hosted results are recorded on the integration pull request.
