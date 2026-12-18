# Crawl development package

`crawl/run` runs one typed asynchronous handler with an acknowledged item sink
and explicit sink finalisation. `crawl/report` exposes its opaque report. This
local path dependency is available in the checkout; it is not published or bundled
in native distributions. A pure frontier and multi-page example are
available below, including bounded concurrent page groups, typed routes,
redirects, explicit origin scopes, robots rules, pacing and retries.

```text
import crawl/run as crawl
import crawl/report as reports
import stdlib/console/async as console

record Context { label: Str }
record Item { text: Str }

async extract(context: Context, output: WorkerEndpoint[Item]): Result[Unit,Str] {
  await crawl.emit(output, Item(context.label))
}
async write(item: Item): Result[Unit,Str] {
  await console.write_line(item.text) or problem { return Error(problem.render()) }
  Ok(())
}
async finish(): Result[Unit,Str] { Ok(()) }

async main(): Unit {
  report <- await crawl.run(@extract, Context("hello"), @write, @finish,
    crawl.Limits(65536, 65536, 128, 4096, 2000)) or problem {
      await console.write_error_line(problem) or failure { return () }
      return ()
    }
  if !reports.complete(report) {
    await console.write_error_line("The invocation did not complete successfully") or failure { return () }
  }
  ()
}
```

The handler currently must be a named, non-generic async function. Context is
explicit and snapshotted before execution. Sinks and finalisation callbacks can
capture values. Their retained state and external buffering remain the sink's
responsibility; the item budget does not bound arbitrary callback allocations.
A sink must bound any retained items independently.

`Limits` contains context bytes, in-flight item bytes, snapshot nodes, snapshot
work and timeout milliseconds, in that order. Values must be positive; maximums
are 16 MiB for each byte budget, 65,536 nodes, 1,048,576 work units and 60,000 ms.
The invocation deadline includes handler execution and item delivery. Finalisation
gets a separate interval of the same timeout, allowing cleanup after a deadline.
These limits do not impose a total VM heap limit.

Items reach the sink sequentially. `Ok(())` acknowledges an item under that
sink's stated contract, which need not mean durable storage. `Error`, trap, exit
or cancellation after submission is conservatively counted as an uncertain write.
The framework does not replay it. A sink callback that cannot be started has not
written its item. `finish` runs after the handler and all submitted items settle.
Its failure does not erase prior acknowledgements or the first stop reason.

Finalisation errors retain at most 1,024 UTF-8 bytes. An empty, oversized or
NUL-containing diagnostic is replaced by an explicit diagnostic-limit message.
The caller's terminal cancellation cancels the active sink before releasing its
borrowed item; it cannot promise a returned report or roll back external effects.

Ordinary CLI execution grants the bridge network, filesystem and console access.
An embedded execution needs an explicit crawl grant; its existing service grants
are passed to the sink. The extraction worker receives only the network grant.
Crawl grants are not inherited by callbacks, so nested crawls are unavailable.

`Report` is opaque. Access `handler`, `stop_reason`, `delivery` and `sink`
through `crawl/report`. `HandlerOutcome.Completed` means the handler returned
success; `Failed` retains its returned error. Traps/exits and cancellation are
separate from ordinary returned errors. `complete` requires a successful handler,
no stop reason, successful finalisation and no adverse item outcomes. It concerns
this invocation, not coverage of a whole website or storage durability. An empty
successful invocation can be complete.

`terminal(handler, stop, delivery, sink)` validates that every accepted item has
one terminal disposition. It rejects missing or excess accounting without
inventing an outcome. This pure helper validates arithmetic supplied by its
caller; `run` supplies observations from the native owner. Admission refusals are
not counted as accepted items.

## Bounded multi-page traversal

The local `crawl/frontier` module supplies pure, same-origin FIFO admission for a
single fixed route/context. See the complete [crawl_site example](../../examples/html/crawl_site/README.md).
The example uses the existing owned extraction worker and acknowledged sink for
each page. Concurrent groups and rolling scheduling are described below; retries
and heterogeneous routes remain future work.

`create(seed, Limits(requests, bytes, depth))` returns `Result[Frontier, Str]` and
admits the seed at depth zero. `take(frontier)` returns `Option[Dispatch]`, with
both the request and the advanced frontier. Always retain the returned frontier.
`admit(frontier, base, reference, depth)` returns an `Admission` containing the
new frontier and an explicit outcome: `Admitted`, `Duplicate`, `OutOfScope`,
`DepthLimit`, `Invalid`, `CapacityLimit` or `Closed`. Resolution uses `http/url`.
The caller supplies the fetched page's URL and the child's depth. HTML `<base>`
and redirects require explicit policy; there are no network effects here.

Same-origin means equal normalised scheme, host and port. Duplicate identity is
the fragment-free fetch address. All admitted keys remain remembered for the
whole traversal, including dispatched requests. Each request retains its original
reference and resolved URL, including the fragment. This is fetch deduplication
for a fixed route, not the future route/context processing identity.

Limits allow 1–4,096 admitted requests, 1–16,777,216 retained text bytes and
0–1,024 depth. The byte charge includes the scope string, rendered URLs, original
references and fetch keys. Request count bounds collection entries; byte accounting
is logical retained text, not total VM heap usage. Queue records remain retained
after dispatch, so their text remains charged. Resolution has its own 8,192-byte
input/output bound. Caller-retained old snapshots and returned outcomes are outside
these limits. The pure API is a value transformation, not a linear capability or
protection against a caller replaying a snapshot or supplying an incorrect depth.

Capacity exhaustion closes admission and prevents further dispatch; queued work
remains visible through `pending`. Explicit `close` has the same stop behaviour.
Other refusal outcomes leave the frontier unchanged. `admitted`, `pending`,
`retained_bytes` and `closed` expose progress without exposing internal fields.
Scope controls admission of scheduled targets, not arbitrary HTTP calls made by
a handler. A drained frontier does not establish website coverage or completeness
of extraction.

## Concurrent page groups

`crawl.batch(handler, contexts, sink, finish, limits)` runs 1–16 contexts
concurrently and returns `Result[[Report], Str]`. The handler has the same typed
signature and named-function restriction as `run`. Reports retain context order;
output across pages has no global order. Ready pages share one serial sink with
round-robin selection. A slow asynchronous sink does not stop other pages from
making progress, but each page still waits for its own item acknowledgement.
This is cooperative HTTP concurrency, not a claim of parallel CPU execution.

All contexts are validated and snapshotted before any handler runs. If one fails
admission, the group returns an error without running handlers, sinks or finalisation.
The count limit is inclusive. Context/item byte, node and work limits apply per
page, so retained snapshot capacity scales with the admitted count, up to sixteen
times those per-page limits. These bounds do not cover arbitrary handler/sink heap
allocations. All pages share one deadline, including admission time.

A handler failure, trap, deadline or adverse sink outcome stops unfinished peers.
Already completed pages and acknowledged items remain recorded. An in-flight sink
is allowed to settle under the existing deadline; it is never replayed. Caller
cancellation instead quiesces the sink before teardown, as for `run`.

`finish` runs exactly once after every admitted page and item settles, with its own
interval of the configured timeout. Its shared outcome appears in every page report;
that does not represent one finalisation call per report. A finalisation failure
does not erase item acknowledgements. Failed admission or caller cancellation does
not promise finalisation. This is one finite group, not a whole-site report.

## Rolling scheduling

`crawl.schedule(handler, next, sink, finish, limits)` replaces completed pages
without a group barrier. `next: AsyncFn[Result[Option[Context], Str]]` can capture
state shared with the sink. Provider, sink and finaliser calls are serial; active
pages keep progressing while a callback awaits. `None` means empty now. Item
completion or page retirement permits another provider call; empty with no active
pages means drained. External producers are not awaited after drainage.

`ScheduleLimits(page, concurrency, requests, timeout_ms)` accepts concurrency
1–16, requests 1–4096 and a whole-schedule timeout of 1–3,600,000 milliseconds.
Per-page limits retain their existing bounds. Each page deadline is capped by the
whole-schedule deadline. Finalisation has its own interval of `page.timeout_ms`.
Workers and context snapshots are released on retirement, with bounded summaries
retained in admission order. Handler diagnostics are limited to 1,024 bytes.

The opaque `ScheduleReport` has functions `pages`, `offered`, `problem`,
`drained`, `schedule_sink` and `schedule_complete` in `crawl/report`.
Provider errors and later admission failures retain completed work. At the
request limit, one further provider call distinguishes `None` from excess work.
An extra `Some` is consumed but not admitted, making `offered` one greater than
the page count. Retain an application dispatch ledger when that context matters.
A request-limit failure stops unfinished pages; it does not replay the context.

Finalisation runs once even with empty input or provider failure. Its shared
outcome does not erase page acknowledgements. A shared finalisation failure is
also reflected in each page's sink outcome and, unless an earlier stop reason
already applies, its `SinkFailure` stop reason. A handler can therefore be
`Completed` with every item acknowledged while `complete(page)` is false.
Caller cancellation quiesces the
live callback before tearing down workers; it promises neither a report nor a
finaliser call. Setup errors return `Error`; catastrophic runtime failures can
still trap. The pure report constructors record caller-supplied observations,
not authenticated runtime evidence.

The `crawl_site` example uses rolling scheduling with default concurrency four.
A closed frontier prevents new dispatch while active pages settle. Its final
application summary checks frontier closure as well as schedule drainage.
See the [delivery record](../../docs/roadmap/records/crawl-rolling-scheduling.md)
for ownership, fairness and validation details. Typed routes and policies are
described below.

## Typed routes and processing identity

Use `registry[Item](RegistryLimits(...))`, then `route(registry, @handler)` for each
handler. A handler accepts `Request[Context]` and `WorkerEndpoint[Item]`, returning
`Result[Unit, Str]`. Different routes can use different context types while sharing
one item type. `Registry` and `Route` are opaque; registration validates transport
eligibility before accepting contexts. Registered handlers may capture immutable
configuration, including handlers returned by generic factories. Registration
snapshots each capture once; pages retain those snapshots while they execute.
Sinks may capture route handles, but route handles and State are not
transportable worker context. Workers emit discovery messages to the sink.

`submit(route, base, reference, context, key, policy)` resolves the address and
returns `Admission { accepted, request }`. `request` is a stable zero-based ID
within the registry. A duplicate returns the original ID and keeps its original
context. `FetchPolicy(timeout_ms, header_bytes, body_bytes, redirects, scope, retries)` describes the actual
bounded GET used by `fetch(request)`, with explicit redirect and retry policies.
Custom headers/session configuration and response sharing remain outside this API. The request retains its
resolved URL, original reference, typed context and immutable policy.

Processing identity combines the fragment-free fetch address, those GET policy
fields, the registered route ID and the explicit context key. Components are
length-prefixed, so separators and NUL bytes cannot create ambiguous identities.
Reusing a context key promises equivalent processing intent. The ledger is retained
after dispatch and failure; duplicate does not mean successful processing. Different
routes, keys or policies perform separate fetches. Custom handler HTTP calls are
not constrained by this helper's policy or by admission scope.

`run_routes(registry, sink, finish, schedule_limits)` freezes registration and uses
the existing rolling scheduler. Sinks can submit discovered work to that registry;
foreign-registry handles are rejected during callbacks. Admission closes before
stopping or finalisation. The returned `RoutedReport` contains `schedule` and
`registry`, whose status exposes registered, admitted, dispatched, pending and
closed fields. A failed page admission remains pending, not dispatched. Successful
page reports retain request-ID order. On terminal closure, pending payloads and
run storage are released; pending counts describe admitted but unstarted work,
not resumable contexts. `registry_status` remains available within the root
invocation. Handles cannot be reused for another run.

`RegistryLimits(routes, requests, context_bytes, key_bytes, max_nodes, max_work)`
bounds registration to 1–16 routes and 1–4096 requests. Context and key
budgets are each 1–16 MiB; the context budget also includes retained route captures.
Snapshot limits are 1–4096 nodes and 1–1,048,576 work units per captured value or
submitted context. Capture count is bounded by the verified callable arity. Key accounting charges component bytes plus 64 bytes per
retained key allocation. Request/index metadata is bounded separately by request
count. At most sixteen registries may remain open and 4,096 registry identities
may be created within one root invocation. Closed registries retain only their
small identity/status records until root teardown.

Registration rejects State, callables and other nontransportable context/item
schemas or captures, even when nested in empty collections. Failed capture
snapshotting consumes no route slot and releases every partial reservation.
Registered capture snapshots share the context byte budget with pending requests;
active pages retain them safely after registry closure, without copying them per page.
The named, non-generic handler restriction still applies to `run`, `batch` and
ordinary `schedule`; this extension applies to `route` and `run_routes`.
Submission snapshots context
before committing its key; failed admission reserves neither. Pending snapshots
share the registry budget. Dispatch makes a separate per-page snapshot under
`ScheduleLimits.page`, then releases the pending snapshot. Active-page storage
therefore has its own bounded budget. Schedule request capacity must cover the
registry's configured request limit. Invalid setup before claiming a registry
leaves it available; claimed registries close on completion, failure or cancellation.
A root invocation also releases registries that were never run.

The complete [catalogue example](../../examples/html/crawl_catalogue/README.md)
shows listing-to-detail discovery and extraction with two context types. Direct
route captures, persistent resume and comparative application acceptance remain
outside this delivery.

### Redirect handling

Set `redirects` to `RedirectPolicy.Refuse()` to receive the original response,
including any 3xx status, without following it. `RedirectPolicy.SameOrigin(hops)`
follows 301, 302, 303, 307 and 308 responses, with a limit of 1–16 hops.
`InScope(hops)` follows those statuses across explicitly allowed origins and
requires a scope. Every request remains a GET. Other statuses are returned after
applying the configured retry policy.

`fetch(request)` returns `FetchResponse { status, headers, body, requested_url,
final_url, redirects, retries }`. Each `RedirectHop { from, to, status, location }` preserves
the response's Location value and its resolved destination. Resolve extracted
links against `final_url`; the request's original reference remains discovery
provenance. HTML `<base>` is a separate, explicit application choice.

Each followed response must contain exactly one valid Location header. Relative
references use the current response URL. Under `SameOrigin`, targets must retain the original
normalised scheme, host and port. Credentials, unsupported schemes, malformed
URLs, cycles and hop exhaustion return an error before another request is sent.
Fragment-only redirects count as cycles because fragments do not change the
fetch address. HTTP-to-HTTPS changes are cross-origin; `InScope` requires both
origins to be listed.

`timeout_ms` is one monotonic deadline for the entire chain, including response
processing, with the remaining whole milliseconds passed to each transport.
Header/body limits apply separately to each response, including intermediate
ones. At most `hops + 1 + max_retries` transport attempts are made; intermediate bodies are discarded
and the bounded hop history is retained. The HTTP client's existing 16 MiB raw
response ceiling still applies before parsing. Cancellation uses the existing
worker-owned HTTP teardown. Failures currently return diagnostic `Str` values,
not a partial response or structured partial redirect history.

Redirect policy and hop limit participate in processing identity. An original
URL and its final URL are never permanently aliased: a separately submitted final
URL still runs. The helper neither shares responses nor bypasses the scheduler's
stop/cancellation boundary to follow another hop.

### Robots rules and per-site pacing

Prepare one immutable policy per origin before the crawl:

```panack
site <- await crawl.sites.load(base, crawl.sites.Policy("Panackelty", 100, 10000))
policy = crawl.FetchPolicy(3000, 8192, 65536,
  crawl.RedirectPolicy.SameOrigin(8), Some(crawl.scopes.single(site)), crawl.RetryPolicy.Never())
```

The product token is sent as User-Agent for both robots and page requests.
Preparation follows at most five robots redirects, including across authorities,
while retaining the initial origin's rules. A 404 or 410 permits access; other
unsuccessful responses and network/parse failures fail preparation. Its timeout
includes requests, parsing and spacing. Prepare each origin once and reuse the
site; policies expire after 24 hours with no automatic refresh or stale fallback.

`fetch_outcome(request)` returns `Result[FetchOutcome,Str]`, where the outcome is
`Fetched(response)`, `Skipped(url)` for robots denial, or `OutOfScope(url)` for
scope exclusion. A robots denial performs no request and is
an expected skip; network, policy-limit and timeout failures remain errors. The
response-only `fetch` convenience converts a skip into an error. The catalogue
example counts skipped pages separately while retaining normal item accounting.

Workers in the same run share a pacing gate per scheme/host/port. Each page and
redirect checks robots, waits for the configured interval and rechecks the gate
before opening HTTP. Waiting is cancellable and consumes the fetch deadline.
The interval is 0–60,000 ms; distinct origins are independent, and conflicting
intervals for one origin are errors. At most 64 origins can be paced per run.
The gate closes on stop and before finalisation.
This spaces transport admission, not remote receipt timestamps. Separate runs,
preparation calls and custom HTTP calls do not share that run's gate.

The pure `crawl.robots.parse(bytes, agent)` and `crawl.robots.decide(rules, path)`
helpers support merged exact agent groups, wildcard fallback, Allow/Disallow,
longest normalised-octet matching, `*`, terminal `$`, comments and UTF-8/percent
paths. Unknown records are ignored, including Crawl-delay and Sitemap. Limits
are 512 KiB input, 4,096 retained rules, 8,192-byte relevant fields/paths and
8,388,608 matching steps. Limit exhaustion fails closed. Packed opaque rules
cross ordinary worker snapshots; configured snapshot byte/work limits still apply.

The fifth `FetchPolicy` field is `Option[scopes.Scope]`. `None()` explicitly retains
unrestricted initial destinations and unmanaged fetching. Wrap a single prepared
site with `scopes.single(site)`. Its identity participates in deduplication,
including the crawler identity, pacing interval and rules digest. See the
[delivery record](../../docs/roadmap/records/crawl-robots-pacing.md) for the supported
profile and focused evidence.

### Retry handling

Set the sixth `FetchPolicy` field to `crawl.RetryPolicy.Never()` or
`crawl.RetryPolicy.Transient(max_retries, initial_delay_ms, max_delay_ms)`.
The latter permits 1–8 additional GET attempts across the whole redirect chain,
with exponential backoff bounded by ordered delays of 1–60,000 ms. The catalogue
example uses `Transient(2, 100, 1000)`. All retry settings participate in request
deduplication identity.

HTTP 408, 429, 500, 502, 503 and 504 and DNS/connection/transport failures are
retryable. TLS, protocol and byte-limit failures are not. A timeout consumes the
remaining fetch budget; it is not renewed. Every attempt checks robots and pacing,
and all attempts, redirects and waits share the original fetch deadline.

A single `Retry-After` field in decimal seconds raises the wait to at least the
server's delay. A delay above the configured cap or remaining deadline preserves
the response without retrying early. Duplicate, malformed and HTTP-date values
also preserve the response; HTTP-date parsing is not yet supported. Backoff is
per fetch, not an origin-wide cooldown. Configured pacing still applies across
workers in the run.

Exhaustion returns the last HTTP response or transport error. `FetchResponse.retries`
counts additional attempts, separately from `redirects`. Handler calls, discoveries
and sink writes are never replayed. Backoff suspends the current page and is
cancellable; other pages can progress. Robots skips are never retried, and robots
preparation retains its existing separate failure policy. See the
[delivery record](../../docs/roadmap/records/crawl-retry-handling.md) for bounds,
evidence and limitations.

### Broader origin scope

`crawl.scopes.unmanaged([url, ...])` and `crawl.scopes.managed([site, ...])` return
`Result[Scope, Str]` for 1–64 distinct origins. The managed constructor requires
prepared robots/pacing policies for every listed origin; it never falls back to
unmanaged access. `scopes.single(site)` returns the equivalent one-origin scope.
Origins compare canonical scheme, host and port, ignoring URL path/query/fragment.
There are no wildcard domains, implicit subdomains or implicit scheme/port changes.

Attach `Some(scope)` as the fifth `FetchPolicy` field. `submit` rejects excluded
URLs before admission. Use `scopes.contains(scope, resolved_url)` to filter expected
excluded discoveries without treating them as failures. `fetch_outcome` independently
checks each initial/redirected request and returns `OutOfScope(url)` without
contacting the destination. Robots exclusions remain `Skipped(url)`.

`RedirectPolicy.InScope(hops)` permits cross-origin following only within that
allowlist. `SameOrigin(hops)` keeps its original restriction. Every attempt uses
the destination's robots, User-Agent and pacing policy, preserving the fetch-wide
deadline, retry count and redirect history. Equivalent scope orderings deduplicate;
different scopes and redirect modes remain separate processing requests.

Scope identity is a bounded digest of the canonical configuration. The actual
scope still consumes configured snapshot budgets. All managed sites are prepared
explicitly before the crawl; robots control requests retain their separate
cross-authority redirect policy. Custom HTTP calls are not constrained by this
helper. The pure frontier convenience remains same-origin.

The catalogue example accepts additional allowed-origin arguments. See the
[scope record](../../docs/roadmap/records/crawl-scope-policy.md) for complete
contracts, examples and acceptance evidence.
