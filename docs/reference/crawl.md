# Crawler reference

This reference describes the alpha.17 crawler API. The commands use a local
checkout dependency. See [setup](../../packages/crawl/README.md) and
the [crawler playbook](../guides/CRAWL_PLAYBOOK.md) for a complete application.

```panack
import crawl/run as crawl
import crawl/report as reports
```

The crawler schedules typed asynchronous handlers and delivers their emitted
items to one serial sink. It does not parse HTML automatically: a handler fetches
bytes, decodes them and calls [html/document](html.md). A sink can write a record
or admit a discovered request. The scheduler replaces completed pages while
other pages are awaiting HTTP or delivery. This is cooperative HTTP concurrency,
not a claim of parallel CPU execution.

Use this page for execution and typed routes, [policies](crawl-policies.md) for
fetch/redirect/robots/retry behaviour, [reports](crawl-report.md) to interpret
results, and [frontier](crawl-frontier.md) for the optional pure FIFO helper.

## emit

```panack
async emit[I](output: WorkerEndpoint[I], item: I): Result[Unit,Str]
```

**Parameters**

- `output`: the endpoint supplied to the handler, for its item type `I`.
- `item`: a transportable value to submit to the serial sink.

**Returns:** `Ok(())` after acknowledged delivery. Each page waits for its own item
acknowledgement; other active pages can continue while it waits.

**Errors:** closed/stopped endpoint, snapshot/budget failure or failed delivery.
An error after submission can mean an uncertain external write; it is not safe to
assume no output occurred. The framework never automatically replays an item.

```panack
await crawl.emit(output, Item(name, price))
```

This fragment belongs in an async handler returning `Result[Unit,Str]`.

## run

```panack
async run[C,I](handler: AsyncFn[C,WorkerEndpoint[I],Result[Unit,Str]], context: C,
  sink: AsyncFn[I,Result[Unit,Str]], finish: AsyncFn[Result[Unit,Str]],
  limits: Limits): Result[Report,Str]
```

**Parameters**

- `handler`: named, non-generic async function receiving context and an output endpoint.
- `context`: immutable transportable input, snapshotted before execution.
- `sink`: serial async item callback; `Ok(())` acknowledges under the sink's contract.
- `finish`: explicit async finaliser, called after admitted work/items settle.
- `limits`: snapshot, in-flight delivery and deadline settings below.

**Returns:** an opaque `Report` for terminal execution. `Ok(report)` can describe a
failed handler or sink. Use `reports.complete(report)` to test success.

**Errors:** setup/admission or bridge/accounting failures return `Error(Str)`.
Caller cancellation and catastrophic runtime traps need not return a report or
run finalisation. External writes cannot be rolled back by the crawler.

```panack
report <- await crawl.run(@extract, Context("hello"), @write, @finish,
  crawl.Limits(65536, 65536, 128, 4096, 2000))
```

Sinks/finalisers may capture values. A handler receives network capability;
ordinary CLI orchestration can use filesystem/console, while embedded hosts must
provide the appropriate grants. Nested crawls from callbacks are unavailable.

## batch

```panack
async batch[C,I](handler: AsyncFn[C,WorkerEndpoint[I],Result[Unit,Str]], contexts: [C],
  sink: AsyncFn[I,Result[Unit,Str]], finish: AsyncFn[Result[Unit,Str]],
  limits: Limits): Result[[Report],Str]
```

**Parameters**

- `handler`: the same named-function contract as `run`.
- `contexts`: 1–16 values, all validated/snapshotted before any page starts.
- `sink`, `finish`: one shared serial sink and one finaliser for the group.
- `limits`: per-page snapshot bounds and one group deadline, including admission.

**Returns:** reports in input-context order. Item output across pages is unordered;
ready pages share the sink round-robin. A failure stops unfinished peers while
retaining completed pages and acknowledged items.

**Errors:** failed setup/admission returns `Error` without running handlers, sink
or finaliser. Once admitted, terminal failures are represented in page reports.
Caller cancellation has the same limitations as `run`.

```panack
pages <- await crawl.batch(@extract, contexts, @write, @finish, limits)
```

Finalisation runs once after the group settles, under a separate `limits.timeout_ms`
interval. Its shared outcome appears in every report; that is not one finaliser
call per report. Snapshot capacity scales with the number of admitted pages.

## schedule

```panack
async schedule[C,I](handler: AsyncFn[C,WorkerEndpoint[I],Result[Unit,Str]],
  next: AsyncFn[Result[Option[C],Str]], sink: AsyncFn[I,Result[Unit,Str]],
  finish: AsyncFn[Result[Unit,Str]], limits: ScheduleLimits): Result[ScheduleReport,Str]
```

**Parameters**

- `handler`: named, non-generic async function for each context.
- `next`: serial provider returning a new context, `None` when empty now, or an error.
- `sink`: serial item callback; it can update state shared with the provider.
- `finish`: shared explicit finaliser.
- `limits`: active-page, total-request, per-page and whole-schedule bounds.

**Returns:** a `ScheduleReport`, including admission-ordered pages, offered count,
provider/scheduling failure, drainage and finalisation. Use `schedule_complete`.
`None` while pages remain active is temporary emptiness; item completion/page
retirement permits another provider call. Empty with no active pages means drained.
External producers are not awaited after that point.

**Errors:** setup failures return `Error`; provider errors and later admission
failures retain completed work in the report. Cancellation/traps may prevent return.

```panack
report <- await crawl.schedule(@extract, next, sink, @finish,
  crawl.ScheduleLimits(page_limits, 4, 128, 60000))
```

Provider, sink and finaliser callbacks are serial. At the request limit, one extra
provider call distinguishes drainage from excess work. An extra `Some` is consumed
but not admitted, so offered count can exceed page count by one. Keep a dispatch
ledger if the rejected context matters. Finalisation runs once even with empty
input or a provider failure, after a valid schedule has started.

## registry

```panack
async registry[I](limits: RegistryLimits): Result[Registry[I],Str]
```

**Parameters:** `limits` bounds route count, admitted requests and retained snapshots/keys.

**Returns:** an open registry for one shared item type `I`. Register routes and
seed requests, then call `run_routes`. The opaque registry belongs to its root
invocation and is not a transportable worker value.

**Errors:** invalid bounds, unsupported item schema, identity/capacity exhaustion
or missing runtime capability. There may be at most 16 open registries and 4,096
registry identities per root invocation.

```panack
registry <- await crawl.registry[Event](
  crawl.RegistryLimits(4, 128, 1048576, 1048576, 4096, 65536))
```

## route

```panack
async route[C,I](registry: Registry[I],
  handler: AsyncFn[Request[C],WorkerEndpoint[I],Result[Unit,Str]]): Result[Route[C,I],Str]
```

**Parameters**

- `registry`: the open destination registry for item type `I`.
- `handler`: a non-generic async handler for one context type `C`. Named functions
  and supported direct async closures with immutable transportable captures are allowed.

**Returns:** an opaque route handle. Different routes can have different context
types while sharing the registry's item type. Captures are snapshotted once during
registration and retained by active pages as needed.

**Errors:** frozen/closed/foreign registry, route limit, unsupported schema/capture
or snapshot budget failure. Failed capture snapshotting consumes no route slot.
Nested State/callable captures are rejected even in empty collections.

```panack
products <- await crawl.route[ProductContext,Event](registry, product_handler)
```

This closure support belongs to `route`/`run_routes`; it does not remove the
named-handler restriction of `run`, `batch` or `schedule`.

## submit

```panack
async submit[C,I](route: Route[C,I], base: urls.Url, reference: Str, context: C,
  key: Str, policy: FetchPolicy): Result[Admission,Str]
```

**Parameters**

- `route`: the registered processing route; retained by the orchestrator/sink.
- `base`: URL used to resolve a relative discovery, normally the final response URL.
- `reference`: original discovered address, retained as provenance.
- `context`: transportable application data for this processing request.
- `key`: explicit context identity, at most 8,192 UTF-8 bytes; equal keys promise
  equivalent processing intent. The registry's aggregate key budget does not
  increase this independent per-key cap.
- `policy`: immutable bounded GET policy, described in [fetch policies](crawl-policies.md).

**Returns:** `Admission { accepted: Bool, request: Nat }`. Accepted requests receive
a stable zero-based ID. A duplicate returns the original ID and keeps its original
context. The ledger retains dispatched and failed identities: duplicate does not
mean successfully processed.

**Errors:** invalid URL/policy, excluded origin, closed/foreign registry,
unsupported context or exhausted snapshot/key/request bounds. A failed admission
reserves neither its context nor its key.

```panack
admission <- await crawl.submit(products, response.final_url, href,
  ProductContext(category), category, policy)
```

Identity combines the fragment-free fetch address, GET policy, route ID and context
key. Another route/key/policy is a separate processing request. Original and final
redirect URLs are not permanently aliased. Custom HTTP requests inside a handler
are not constrained by the submit/fetch helper's policy.

## run_routes

```panack
async run_routes[I](registry: Registry[I], sink: AsyncFn[I,Result[Unit,Str]],
  finish: AsyncFn[Result[Unit,Str]], limits: ScheduleLimits): Result[RoutedReport,Str]
```

**Parameters**

- `registry`: a seeded registry, claimed for this single run.
- `sink`: serial callback which may submit discoveries using this registry's routes.
- `finish`: shared finaliser; admission is closed before it runs.
- `limits`: rolling-schedule settings; request capacity must cover the registry's
  configured request limit.

**Returns:** `RoutedReport { schedule: ScheduleReport, registry: RegistryStatus }`.
The scheduler freezes registration, dispatches pending requests and replaces
finished pages. Reports retain request-ID order. Failed page admission remains
pending rather than becoming dispatched.

**Errors:** invalid setup before claiming leaves the registry available; claimed
registries close on completion, failure or cancellation. Runtime/cancellation
limits are the same as `schedule`.

```panack
result <- await crawl.run_routes(registry, sink, @finish,
  crawl.ScheduleLimits(page_limits, 4, 128, 60000))
```

Closure releases pending payloads and run storage. Retained pending counts describe
unstarted work, not resumable contexts. A registry cannot be reused for another run.

## registry_status

```panack
async registry_status[I](registry: Registry[I]): Result[RegistryStatus,Str]
```

**Parameters:** `registry` is a handle from the current root invocation.

**Returns:** `registered`, `admitted`, `dispatched`, `pending` counts and `closed`.
Available after closure within that root invocation; no payload recovery is implied.

**Errors:** expired/foreign handle or missing runtime capability.
Example: `status <- await crawl.registry_status(registry)`.

## Resource settings and public types

All limit records have explicit fields; there is no implicit default constructor.
The examples choose application budgets rather than turning limits off.

| `Limits` field | Inclusive allowed range | Meaning |
| --- | --- | --- |
| `context_bytes: Nat` | 1–16,777,216 | Per-page retained context snapshot bytes |
| `item_bytes: Nat` | 1–16,777,216 | Per-page in-flight item snapshot bytes |
| `max_nodes: Nat` | 1–65,536 | Snapshot nodes |
| `max_work: Nat` | 1–1,048,576 | Snapshot work units |
| `timeout_ms: Nat` | 1–60,000 | Handler/delivery interval; also a separate finalisation interval |

| `ScheduleLimits` field | Meaning |
| --- | --- |
| `page: Limits` | Bounds for each active page |
| `concurrency: Nat` | 1–16 active pages |
| `requests: Nat` | 1–4,096 admitted requests |
| `timeout_ms: Nat` | 1–3,600,000 for the whole schedule; page deadlines are capped by it |

| `RegistryLimits` field | Inclusive allowed range | Meaning |
| --- | --- | --- |
| `routes: Nat` | 1–16 | Registered route slots |
| `requests: Nat` | 1–4,096 | Admitted processing identities |
| `context_bytes: Nat` | 1–16,777,216 | Pending contexts and retained route captures |
| `key_bytes: Nat` | 1–16,777,216 | Retained identity component bytes, plus 64 bytes per key allocation |
| `max_nodes: Nat` | 1–4,096 | Nodes per captured value/submitted context snapshot |
| `max_work: Nat` | 1–1,048,576 | Work per captured value/submitted context snapshot |

Dispatch creates a separate per-page snapshot under `ScheduleLimits.page`, then
releases the pending snapshot. Active pages and captures can therefore consume
separate bounded storage. These limits do not bound arbitrary handler/sink heap
allocations or caller-retained results; a sink must bound its own buffers.

`Registry[I]` and `Route[C,I]` are opaque, invocation-owned handles. `Admission`
has `accepted: Bool` and `request: Nat`. `RegistryStatus` has `registered: Nat`,
`admitted: Nat`, `dispatched: Nat`, `pending: Nat`, `closed: Bool`. `RoutedReport`
has `schedule: ScheduleReport` and `registry: RegistryStatus`. `Report` and
`ScheduleReport` are re-exported from [crawl/report](crawl-report.md).
`Request[C]`, fetch responses and policies are described on the [policy page](crawl-policies.md).

## Delivery, failures and finalisation

An acknowledged item means the sink returned `Ok(())`; durability depends on the
sink. An error/trap/exit/cancellation after a write starts is conservatively
uncertain. A callback that cannot start has not written the item. Finalisation
failure does not erase earlier acknowledgements or the first stop reason.
Handler/finalisation diagnostics are bounded; empty, oversized or NUL-containing
finaliser errors are replaced by an explicit diagnostic-limit message. Do not
parse diagnostic prose as a stable error code.

Cancellation quiesces active callbacks before releasing borrowed items and worker
storage, but promises neither a report nor a finaliser call. Do not rely on
finalisation for rollback of an external write. Report constructors validate or
store supplied observations; they do not authenticate evidence from external systems.
See the [report reference](crawl-report.md) for every outcome and counter.
