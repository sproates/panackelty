# Async work, concurrency and ownership

Panackelty can keep several operations in progress while network or filesystem
work is waiting. Its native HTTP server and crawler use this to handle useful
work with explicit limits and lifetimes. Alpha.17's worker execution is
cooperative; it does not promise parallel Panackelty execution across CPU cores.

Start with the [typed HTTP services](TYPED_HTTP.md) for independent processes,
the [HTTP State examples](CALLABLES_AND_STATE.md) for concurrent request handlers,
or the [complete crawler](CRAWLING.md) for bounded groups of owned workers.
Those are supported application APIs. Internal worker modules are implementation
interfaces, not a general public task scheduler.

The development branch now provides [public scoped workers](WORKERS.md), including
spawn/join, typed channels and map. The released alpha.17 behaviour described below
remains distinct; public workers require the matching post-alpha.20 toolchain.

## Await a result, rather than launch a detached task

An `async` function can call pure helpers and await supported async operations.
`await` obtains the operation's result and may suspend the current work until
it is ready. It does not automatically start another copy of the surrounding
function. These two calls, inside a suitable async function, are sequential:

```panack
first <- await client.get(first_url)
second <- await client.get(second_url)
```

The second starts after the first completes. Writing two async calls does not
create a parallel group. Use an API that owns such a group when you need overlap:
the HTTP server admits multiple handlers, and `crawl.batch` or `crawl.run_routes`
owns multiple page invocations.

From async code, use the documented `/async` service modules and explicit
`await`. A normal effectful helper does not become async because its caller is
async: mark the helper `async` and await it. Non-Unit await results must be bound,
matched, returned or explicitly handled. For fallible operations whose successful
value is unused, `await operation() or return` preserves failure handling.
Pure data transformations need neither an async import nor an await.

See the [async API overview](ASYNC_AND_HTTP.md) and
[Result handling](LANGUAGE_ERGONOMICS.md#follow-the-successful-path).

## Overlap waiting without assuming more CPU cores

While one request waits for a response, another runnable handler can make
progress. The VM schedules runnable work in bounded turns; an await whose result
is already ready need not suspend. This is concurrency within an invocation,
not a promise of one OS thread or CPU core per worker.

CPU-heavy parsing and transformations still consume the available execution
time. More workers can add snapshot, scheduling and delivery costs without
speeding up computation. Large indivisible operations can delay other work;
deadlines are not hard real-time guarantees. Choose concurrency to overlap the
workload's waits, then measure the complete application.

Two separately launched services, as in the typed HTTP guide, are independent
OS processes. Their scheduling by the operating system is a separate matter from
the cooperative workers inside one Panackelty invocation.

## Give the operation an owner

An owned operation has a component responsible for admission, progress, limits,
termination and releasing its resources. The application uses that component's
public lifecycle rather than constructing worker handles itself.

| Public API | Owner and completion boundary |
| --- | --- |
| HTTP server | The listener owns admitted handlers; close/destroy controls its lifetime |
| `crawl.run` | One page handler, acknowledged delivery and a sink finaliser |
| `crawl.batch` | A bounded group admitted together, one serial sink and finalisation |
| `crawl.run_routes` | A registry and rolling scheduler that admit discovered pages under explicit limits |

Successful `server.listen()` means the listener is bound, not that all future
requests have finished. The native runtime keeps an active service alive after
its main function returns. `close()` starts bounded draining; `destroy()` cancels
remaining work. SIGINT/SIGTERM use the server's bounded shutdown. See the
[server lifecycle reference](../reference/http-server.md) for exact outcomes.

In alpha.17, worker endpoints are supplied to crawler handlers by their owner. There is no
public constructor, `spawn`, `join`, detached task or general worker-queue API.
An endpoint is authority for the current invocation, not an integer identifying
a queue you can reopen later. Pass it only through the supported handler flow.

## Separate shared state from transported data

Ordinary closure capture retains immutable values. It does not capture a mutable
local for later modification. `State[T]` makes shared mutation explicit within
APIs that permit it, such as HTTP handlers:

```panack
total = await state.update(requests, (current) => current + 1)
```

Here `requests` is a `State[Nat]`, and `state` is `stdlib/state/async`. The pure
callback reads and updates the cell atomically and runs once. Keep the whole
read-modify-write step inside that callback: a separate read followed later by
an update can lose someone else's change. The callback cannot do I/O, await,
or access another cell. See [shared State](CALLABLES_AND_STATE.md).

Crawler worker boundaries use snapshots instead. Context and emitted items are
transported as validated immutable values; a receiver does not acquire mutable
access to the sender's storage. Records, variants and collections must contain
transportable values throughout. A State handle, native resource or callable
cannot be smuggled inside a context or item. Registry and route handles remain
with the orchestrator or sink.

Registered route handlers can capture immutable configuration. Captures are
validated and retained at registration; this does not make State or native
resources transportable. The simpler `run`, `batch` and `schedule` interfaces
require a named, non-generic handler. The sink can retain permitted caller-side
state, and its calls are serial. These are distinct contracts; ordinary HTTP
closure permissions do not automatically carry over to worker contexts.

Snapshot budgets describe retained payloads and traversal work, not the complete
heap of a handler or sink. If a sink accumulates all records in an array, the
application must bound that array too.

## Apply limits to the whole crawl

In the complete crawler, choose `ScheduleLimits` before calling `run_routes`.
This value is a complete configuration fragment; `crawl` is the `crawl/run`
import used by that program:

<!-- example:concurrency-limits -->
```panack
limits: crawl.ScheduleLimits = {
  page: {
    context_bytes: 65536,
    item_bytes: 65536,
    max_nodes: 4096,
    max_work: 65536,
    timeout_ms: 5000
  },
  concurrency: 4,
  requests: 16,
  timeout_ms: 60000
}
```
<!-- end-example -->

This permits up to four active page handlers and sixteen scheduled page invocations, with
a five-second page deadline capped by a sixty-second whole-run deadline.
The page fields also bound each context/item snapshot and its traversal. Registry
budgets separately bound retained configuration, pending contexts and processing
identities. Fetch response sizes, redirects, retries, robots rules and per-site
pacing are separate policy choices. The invocation limit is not a count of every
HTTP exchange, including redirects and retries; raising worker concurrency bypasses none of
them. See [crawler limits](../reference/crawl.md#limits) and
[fetch policy](../reference/crawl-policy.md).

The scheduler fills a free slot while other pages are still running; it need not
wait for an entire wave to finish. The sink can submit discoveries through its
retained route handles. Emitted item order across pages is unspecified. Sort or
key results explicitly when deterministic output is required; do not derive
identity from arrival order.

## Acknowledge effects and inspect completion

`await crawl.emit(output, item)` waits for the serial sink's acknowledgement.
That is stronger than placing bytes in an internal queue, but it means only what
the sink promises. A sink that buffers a record in memory has not necessarily
made it durable. The runtime does not automatically replay an item.

If the sink writes and then fails before acknowledging, the write may already
exist. Inspect the report's acknowledged, failed and unknown delivery accounting
before deciding how to recover. Retrying all items can duplicate effects. Give
externally visible writes an application-level identity when retrying is needed.

An `Ok(report)` from a crawler operation means that it returned a report, not
that all work succeeded. The complete crawler checks
`reports.schedule_complete(result.schedule)`; single-page callers use
`reports.complete(report)`. Treat incomplete output explicitly and retain useful
diagnostics. The [report reference](../reference/crawl-report.md) defines these
predicates and the outcome accessors.

## Cancellation is not rollback

A page failure stops unfinished peers according to the group contract. Earlier
completed pages and acknowledged writes remain completed. Caller cancellation
quiesces active callbacks before releasing borrowed items, but does not undo an
HTTP request, file write or committed State update.

The crawler's `finish` callback runs after normal handler/delivery settlement and
has a separate timeout interval. It is an API lifecycle callback, not a language
finally block. Failed setup or terminal caller cancellation does not promise
finalisation or a returned report. Traps and process exit do not acquire a new
language cleanup guarantee either.

For ordinary fallible work, save its Result, perform cleanup explicitly, then
combine the outcomes. The [temporary-note example](LANGUAGE_ERGONOMICS.md#cleanup-stays-visible)
shows the distinction between saving with `=` and propagating with `<-`.
The [resource guide](ASYNC_RESOURCES.md) covers explicit close/destroy operations.

## Know the host boundary

These networking and owned-worker services require the native runtime and a
matching compiler, standard library and package sources. A browser playground
running the language does not thereby provide native sockets, filesystem access
or crawler workers. Pure transformations can be portable; host operations need
their documented capabilities.

The ordinary CLI grants the crawler the supported services. Embedded hosts must
grant crawl execution explicitly. Extraction workers receive network authority;
the sink receives applicable caller-side service grants. Nested crawls are not
available through these callbacks. An unrelated direct HTTP call is outside the
crawler helper's robots, scope and pacing policy. Keep fetches inside the helper
when relying on those guarantees.

The supported building blocks are useful beyond scraping: async services,
explicit state and bounded subprocess/file operations already support practical
tools. Public worker construction is now implemented on `next`; multicore Panackelty
execution remains separate work. Neither is an implied feature of alpha.17.
