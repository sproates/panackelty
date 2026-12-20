# Crawler reference

Use `crawl/run` to run asynchronous extraction handlers, deliver their items to a
serial sink and schedule discovered pages. Fetching does not parse HTML for you:
a handler fetches a response, decodes its bytes and calls `html.parse` when needed.
See the [crawler guide](../guides/CRAWLING.md) for the complete catalogue program.

```panack
import crawl/run as crawl
import crawl/report as reports
```

The package exports `run`, `report` and `frontier`. Policy helpers are reached
through `crawl.sites`, `crawl.scopes` and `crawl.robots`, not direct package
imports. The guide explains dependency setup. Use native Panackelty; this bridge
is not a browser playground API.

- [Fetch, redirects, retries, robots and origin policy](crawl-policy.md).
- [Page and schedule reports](crawl-report.md).
- [Pure same-origin frontier](crawl-frontier.md).

All fragments here assume a compatible async `Result`-returning function and
previously declared handlers/types. The guide links complete runnable programs.

## Callbacks and delivery

A handler runs in an owned worker. Context and emitted items are snapshots, not
shared mutable references. The ordinary `run`, `batch` and `schedule` handler
must be a named, non-generic async function. Registered `route` handlers can
capture immutable configuration and can come from generic factories.

The sink and finaliser can capture state. Sink calls are serial, but page output
order is unspecified. `Ok(())` acknowledges an item according to the sink's
contract; it need not mean durable storage. An error, trap, exit or cancellation
after submission can leave an uncertain write. Items are never automatically
replayed. Bound retained sink data independently of in-flight snapshot budgets.

The handler and submitted items settle before `finish` is invoked. Finalisation
has a separate timeout interval. It does not undo earlier writes and is not a
language `finally` block. Failed setup or terminal caller cancellation does not
promise finalisation or a returned report. Caller cancellation quiesces active
callbacks before releasing borrowed items. Catastrophic runtime failures can trap.

Ordinary CLI execution supplies network, filesystem and console grants to the
bridge. Extraction workers receive the network grant; the sink receives the
caller's applicable service grants. Embedded hosts must explicitly grant crawl
execution. Nested crawls are unavailable because callbacks do not inherit the
crawl grant. Custom HTTP calls are outside the fetch helper's scope/robots policy.

## emit

```panack
async emit[I](output: WorkerEndpoint[I], item: I): Result[Unit, Str]
```

**Parameters:** `output` is the endpoint passed to the current handler; `item`
is a transportable value of its item type.
**Returns:** `Ok(())` after the serial sink acknowledges the item.
**Errors:** snapshot/admission, stop, cancellation or sink failures. An error does
not prove that no external write occurred; inspect delivery accounting. Do not
retry an uncertain item automatically.

```panack
await crawl.emit(output, ProductFound(category, name, price)) or return
```

## run

```panack
async run[C,I](handler: AsyncFn[C,WorkerEndpoint[I],Result[Unit,Str]], context: C,
  sink: AsyncFn[I,Result[Unit,Str]], finish: AsyncFn[Result[Unit,Str]],
  limits: Limits): Result[Report,Str]
```

**Parameters:** `handler` extracts from one snapshotted `context`; `sink`
acknowledges each item; `finish` finalises the sink; `limits` bounds this invocation.
**Returns:** one [Report](crawl-report.md), including a handler failure or stopped
invocation. Check `reports.complete(report)` rather than treating `Ok` as success.
**Errors:** invalid setup, unsupported transport types, context snapshot failure
or unavailable runtime grants before normal execution.

```panack
report <- await crawl.run(@extract, context, @write, @finish,
  crawl.Limits(65536, 65536, 128, 4096, 2000))
```

## batch

```panack
async batch[C,I](handler: AsyncFn[C,WorkerEndpoint[I],Result[Unit,Str]], contexts: [C],
  sink: AsyncFn[I,Result[Unit,Str]], finish: AsyncFn[Result[Unit,Str]],
  limits: Limits): Result[[Report],Str]
```

**Parameters:** `contexts` contains 1–16 values for the same handler; the callbacks
and per-page snapshot limits have the same meanings as in `run`.
**Returns:** reports in input-context order. Ready pages share one serial sink;
there is no global output ordering. HTTP work overlaps cooperatively, which is
not a claim of parallel CPU execution.
**Errors:** all contexts are validated/snapshotted before any callback runs;
failed admission runs neither handlers nor finalisation. Once admitted, a page
failure stops unfinished peers, while completed reports and acknowledgements
remain. In-flight writes settle under the shared deadline and are not replayed.

All pages share one deadline including admission. Snapshot capacity scales with
the number of pages; arbitrary handler/sink heap allocations are not covered.
`finish` runs once, not once per report; its outcome appears in every report.

```panack
pages <- await crawl.batch(@extract, contexts, @write, @finish, limits)
```

## schedule

```panack
async schedule[C,I](handler: AsyncFn[C,WorkerEndpoint[I],Result[Unit,Str]],
  next: AsyncFn[Result[Option[C],Str]], sink: AsyncFn[I,Result[Unit,Str]],
  finish: AsyncFn[Result[Unit,Str]], limits: ScheduleLimits): Result[ScheduleReport,Str]
```

**Parameters:** `next` supplies another context; `handler` processes it; `sink`
and `finish` consume/finalise output; `limits` sets page and whole-run bounds.
Provider, sink and finaliser calls are serial. Active pages can progress while
one callback awaits.
**Returns:** an admission-ordered [ScheduleReport](crawl-report.md). Completed
pages are replaced without waiting for a batch barrier. `None()` means empty
now: item completion or page retirement permits another provider call. Empty
with no active pages means drained; later external producers are not awaited.
**Errors:** setup errors return `Error`; provider failures and later admission
failures are recorded in the report while retaining completed work.

At the request limit, one extra provider call distinguishes drainage from excess
work. An extra `Some` is consumed but not admitted; `offered` then exceeds the
page count by one. Retain a dispatch ledger if that context matters. Finalisation
runs once even for empty input or provider failure, subject to the cancellation
boundary above. Page failure stops unfinished peers; the first stop reason is
preserved. Page workers/snapshots are released on retirement.

```panack
summary <- await crawl.schedule(@extract, next, sink, @finish,
  crawl.ScheduleLimits(page_limits, 4, 128, 60000))
```

## registry

```panack
async registry[I](limits: RegistryLimits): Result[Registry[I],Str]
```

**Parameters:** `limits` bounds route slots, request count and retained snapshots/
identity keys; `I` is the common item type.
**Returns:** an opaque registry owned by the current root invocation.
**Errors:** invalid limits, unavailable crawl grant or exhausted registry capacity.
At most 16 registries may remain open and 4,096 registry instances may be created
over the root invocation's lifetime. Request identities have a separate
per-registry bound. Root teardown also releases registries that were never run.

```panack
registry <- await crawl.registry[Event](crawl.RegistryLimits(2,128,1048576,1048576,4096,65536))
```

## route

```panack
async route[C,I](registry: Registry[I],
  handler: AsyncFn[Request[C],WorkerEndpoint[I],Result[Unit,Str]]): Result[Route[C,I],Str]
```

**Parameters:** `registry` owns the route; `handler` accepts a typed request and
emits the registry's item type. Different routes can have different context types.
**Returns:** an opaque route. Immutable captures are snapshotted once at
registration and retained safely while pages execute, without copying per page.
**Errors:** closed/frozen registry, route or snapshot capacity, or unsupported
context/item/capture schemas. State, callables and route handles cannot be worker
context, even nested in empty collections. Failure consumes no route slot.

```panack
products <- await crawl.route(registry, product_handler)
```

## submit

```panack
async submit[C,I](route: Route[C,I], base: urls.Url, reference: Str, context: C,
  key: Str, policy: FetchPolicy): Result[Admission,Str]
```

**Parameters:** `route` chooses processing; `base` resolves `reference`; `context`
is snapshotted; `key` identifies equivalent processing intent; `policy` configures
bounded GET requests. Use the fetched response's final URL as the base for links.
An empty `key` is allowed. Each identity component, including the caller's key,
is capped at 8,192 UTF-8 bytes independently of the total `key_bytes` budget.
**Returns:** `Admission { accepted: Bool, request: Nat }`. New work has
`accepted=true`; a duplicate has `false` and the original zero-based request ID.
The original context is retained. Duplicate does not mean previously successful.
**Errors:** invalid URL/policy, excluded origin, closed/foreign registry,
unsupported context or capacity. Failed admission commits neither snapshot nor key.

Identity combines fragment-free fetch address, all fetch policy fields, route ID
and context key using unambiguous component boundaries. A different route, key or
policy performs separate processing/fetching. The ledger survives dispatch and
failure; original and redirect-final addresses are not aliased automatically.

```panack
admission <- await crawl.submit(products, response.final_url, href,
  Product(category), category, policy)
```

## run_routes

```panack
async run_routes[I](registry: Registry[I], sink: AsyncFn[I,Result[Unit,Str]],
  finish: AsyncFn[Result[Unit,Str]], limits: ScheduleLimits): Result[RoutedReport,Str]
```

**Parameters:** the registry supplies typed requests; `sink` may submit discovered
work to its registered routes; `finish` finalises output; `limits` controls rolling
scheduling. Schedule request capacity must cover the registry's configured limit.
**Returns:** `RoutedReport { schedule: ScheduleReport, registry: RegistryStatus }`.
Inspect both schedule success and pending work. Page reports preserve admitted
request order; output remains unordered across pages.
**Errors:** setup rejected before the claim step leaves the registry available.
The claim step itself closes a registry with no registered routes or insufficient
schedule request capacity, even though `run_routes` returns `Error`. Do not assume
every setup error is retryable on the same handle. A successfully claimed registry
also closes on completion, failure or cancellation and cannot run again.
Foreign-registry handles are refused inside callbacks.

Registration freezes when the run starts. Pending contexts get a separate
per-page snapshot at dispatch, then release the pending snapshot. Admission closes
before stopping/finalisation. Terminal closure releases pending payloads and run
storage; pending counts describe unstarted work, not resumable contexts.

```panack
result <- await crawl.run_routes(registry, sink, @finish, schedule_limits)
if !reports.schedule_complete(result.schedule) { return Error("Crawl incomplete") }
```

## registry_status

```panack
async registry_status[I](registry: Registry[I]): Result[RegistryStatus,Str]
```

**Parameters:** the registry handle from this root invocation.
**Returns:** its status, including after closure while the root remains alive.
**Errors:** invalid ownership or unavailable runtime access. This does not reopen
the registry or restore released contexts.

```panack
status <- await crawl.registry_status(registry)
print(status.pending)
```

## Limits

`Limits { context_bytes: Nat, item_bytes: Nat, max_nodes: Nat, max_work: Nat,
timeout_ms: Nat }` has no defaults; all values must be positive.

| Field | Maximum | Meaning |
| --- | --- | --- |
| `context_bytes` | 16,777,216 | One context snapshot's byte budget |
| `item_bytes` | 16,777,216 | In-flight item snapshot byte budget |
| `max_nodes` | 4,096 | Effective supported snapshot node budget |
| `max_work` | 1,048,576 | Snapshot work units |
| `timeout_ms` | 60,000 | Handler/item delivery deadline in milliseconds |

Finalisation gets a separate interval of `timeout_ms`. Finalisation diagnostics
retain at most 1,024 UTF-8 bytes; empty, oversized or NUL-containing messages are
replaced with a diagnostic-limit message. These budgets do not bound total heap,
retained sink data or total program output.

## ScheduleLimits

`ScheduleLimits { page: Limits, concurrency: Nat, requests: Nat, timeout_ms: Nat }`
has no defaults. `page` sets per-page/snapshot limits; `concurrency` is 1–16;
`requests` is 1–4,096; whole-schedule `timeout_ms` is 1–3,600,000 ms. Each page's
deadline is capped by the whole-run deadline. Finalisation gets its own interval
of `page.timeout_ms`. Retained page diagnostics are bounded to 1,024 bytes.

## RegistryLimits

`RegistryLimits { routes: Nat, requests: Nat, context_bytes: Nat, key_bytes: Nat,
max_nodes: Nat, max_work: Nat }` has no defaults.

- `routes`: 1–16 registered handlers.
- `requests`: 1–4,096 admitted identities.
- `context_bytes`: 1–16,777,216 bytes shared by retained captures and pending contexts.
- `key_bytes`: 1–16,777,216 logical identity bytes, including 64 bytes per key allocation.
- `max_nodes`: 1–4,096 nodes per capture/context snapshot.
- `max_work`: 1–1,048,576 work units per capture/context snapshot.

Capture count follows verified callable arity. Request/index metadata is separately
bounded by request count. Dispatched page snapshots use `ScheduleLimits.page`;
closed registries keep only small identity/status records until root teardown.

## Request, handles and status

`Request[C] { url: urls.Url, original: Str, context: C, policy: FetchPolicy }`
contains resolved address, original reference, typed context and immutable policy.
It is supplied to a registered handler. `Registry[I]` and `Route[C,I]` are opaque
ownership handles; retain them in the orchestrator/sink, not worker contexts.

`RegistryStatus { registered: Nat, admitted: Nat, dispatched: Nat, pending: Nat,
closed: Bool }` counts routes, accepted identities, dispatched requests and
unstarted work. A failed page admission remains pending rather than dispatched.
`Admission` is described under [submit](#submit); it differs from the pure
frontier's `Admission` type. `Report` and `ScheduleReport` are re-exported from
[crawl/report](crawl-report.md), which owns their accessors and outcome types.
