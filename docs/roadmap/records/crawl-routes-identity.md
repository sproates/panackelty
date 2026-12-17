# Typed crawl routes and processing identity

17 December 2026. RM#191 / GI#789. Delivery takes effect on validated integration
into `next`.

The crawler now registers named handlers with distinct context types and one common
item type. A catalogue handler can emit discoveries which the serial sink submits
to a typed product route. The new [catalogue example](../../../examples/html/crawl_catalogue/README.md)
fetches a listing, selects product links and extracts product names and prices.
This builds on rolling scheduling without erasing context into `Any` or inspecting
compiler-generated closure captures.

## Source API and identity

`registry[Item](RegistryLimits(...))` creates an opaque owner. `route(registry,
@handler)` registers a handler accepting `Request[Context]` and an item endpoint,
returning `Route[Context, Item]`. A wrong context is a compile error. Registration
also rejects nontransportable context/item schemas, including State and callable
members hidden inside empty collections.

`submit(route, base, reference, context, key, policy)` resolves the reference and
returns an admission outcome with a stable request ID. The request carries its URL,
original reference, context and immutable bounded GET policy. `fetch(request)` uses
that policy's timeout, header and body limits. It performs no automatic redirect,
retry, credential/header configuration or response reuse. Custom HTTP calls in a
handler remain outside this helper's policy guarantees.

Processing identity combines the canonical fragment-free address, immutable GET
policy fields, native registered-route ID and explicit application context key.
Length prefixes preserve separators and NUL bytes without ambiguity. The registry
uses an exact-comparison hash index, bounded to at most half occupancy. It retains
processing keys after dispatch and failure until closure. A duplicate returns the
original request ID and never replaces its context; it does not imply success.
Different routes, contexts or policies perform separate bounded fetches.

## Ownership and resource bounds

A unique native-owned State anchor backs each opaque registry. Native lookup checks
both anchor ownership and the item schema, including the phantom generic argument.
Route slots are issued by that owner and cannot select a different context schema.
Registration freezes when scheduling begins. During callbacks, admission must use
a route from the active registry. Admission closes on stopping and before the
finaliser starts, preventing accepted work from being discarded after drainage.

Submission snapshots context and constructs its outcome before committing the key
and queue entry. Failure reserves neither. Pending snapshots share the registry
byte budget. Dispatch constructs a separate invocation snapshot under the page
budget, then commits the dispatch counter and releases the pending snapshot. A
per-page admission failure therefore remains visible as pending. This extra copy
keeps the existing invocation contract unchanged; it is an explicit cost, not a
claim that contexts are copied only once.

Registry limits bound routes to sixteen and requests to 4,096; pending-context and
key allocations each have a maximum of 16 MiB. Snapshot node/work limits remain
explicit. Key charging includes the complete allocation, with 64 bytes of overhead
per key. Request/index metadata is bounded by request count. Root executions allow
sixteen concurrently open registries and 4,096 total registry identities. Closing
releases queued snapshots, keys, route references, index/request storage and
snapshot workspace. Only the small expired-owner identity and counters survive
until root teardown. Unrun registries are released on root teardown too.

`RoutedReport` contains the existing `ScheduleReport` and `RegistryStatus`:
registered, admitted, dispatched, pending and closed. Page reports retain FIFO
request-ID order. Pending means admitted but unstarted work; contexts are released
on closure, so this is accounting rather than a resumable queue. Registry status
can still be read within its root invocation, but expired handles cannot submit,
register or start another run. Cancellation quiesces callbacks and releases active
and pending work through the existing owned teardown path.

## Current boundary

Registered handlers remain named, non-generic functions. Route handles stay with
the orchestrator and sink; workers receive immutable context and emit discovery
messages. Capturing or transporting a detail route directly into a listing worker
is not delivered. These constraints avoid weakening the snapshot boundary.

The example applies same-origin admission explicitly. The registry itself does not
replace the pure same-origin frontier or impose a network sandbox on arbitrary
handler code. Broader redirect/robots/retry policy, direct route captures,
persistent resume, general conformance and comparative application acceptance
remain programme work. Packages remain local and unpublished. No bytecode version
change is needed: the operations use existing v10 typed-native-await instructions.

## Review and focused validation

Independent review found three substantive issues: admission remained open during
finalisation, failed page admission advanced dispatch accounting, and closed
owners retained unnecessary run storage. These were corrected and covered by
regressions. Owner/item schema checking, complete key-allocation charging and the
owned take/commit contract were strengthened. Follow-up review accepted the
corrected lifetime and hash-index paths without remaining blocking findings.

The focused fixture covers distinct context types/common items, same URL under
different routes/context keys/policies, fragment duplicates preserving first
context, registration freeze and expiry, foreign-registry submission, State and
callable rejection, pending-context rollback, duplicate admission at capacity,
per-page rejection accounting, stopping/finalisation admission refusal, sequential
registry lifetimes and identity separators/NUL bytes. A 1,024-request workload
checks indexed deduplication and drainage. Native probes mutate every new intrinsic
and cancel with queued contexts or an awaiting sink; source/saved execution also
runs the complete catalogue example. Final test evidence accompanies integration;
no whole-project local validation is claimed.

Final focused acceptance passed source and verified saved bytecode, the catalogue
example, normal and address/undefined-behaviour sanitizer native execution,
including forged owner/item-schema rejection and queued/sink-wait cancellation.
All 794 native-contract assertions, existing single-page and frontier regressions,
worker/task checks, native registry, manifest, inventory and documentation checks
passed. Seed refresh passed compiler fixed points and standard-library parity.
The existing two-request idle control remained near its half-second network
latency: 0.520 seconds elapsed / 0.005 seconds CPU normally, 0.524 / 0.011 with
sanitizers in the combined acceptance run. These are supporting observations,
not a crawler throughput comparison or final performance acceptance.
