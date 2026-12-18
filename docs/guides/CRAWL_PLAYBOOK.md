# Crawler playbook

This guide uses the alpha.17 crawler and HTML APIs through local checkout
dependencies. Use a matching toolchain and the [package setup](../../packages/crawl/README.md).

The crawler coordinates work. The HTML parser extracts structure. Your handler
connects them: fetch a response, decode UTF-8, parse it, select data and emit typed
items. The serial sink writes items or admits discovered work. Nothing invokes
an extraction function merely because a page contains a link.

See the [execution reference](../reference/crawl.md),
[fetch policies](../reference/crawl-policies.md), [report reference](../reference/crawl-report.md)
and [HTML reference](../reference/html.md) while adapting this example.

## Run against a local catalogue

Use the repository's Panackelty HTTP fixture, so the result is reproducible and
does not depend on an external website. From the core checkout, start it in one
terminal and leave it running:

```sh
./bin/panack run --project tests/fixtures/html_live/panack.json 8080
```

In another terminal:

```sh
./bin/panack run --project examples/html/crawl_catalogue/panack.json --jsonl http://127.0.0.1:8080/catalogue
```

The two product records appear on stdout in either order:

```json
{"category":"catalogue","name":"Milk","price":"£2"}
{"category":"catalogue","name":"Tea","price":"£3"}
```

The summary on stderr is:

```text
products=2 duplicates=1 admitted=3 pending=0 skipped=0
```

Choose a different free port in both commands if 8080 is already in use. Stop the
fixture with Ctrl-C when finished. `--csv` selects CSV; without a format flag the
application prints readable records and its summary on stdout. JSON Lines keeps
machine-readable data separate from diagnostics.

## How the pieces connect

The catalogue route emits discoveries; the product route emits extracted records.
They have different context types but share one `Event` type. The serial sink
receives a discovery, resolves it against the final response URL and submits it to
the product route. It receives a product record and writes it. Four active pages
can overlap HTTP waits; completed pages are replaced without waiting for a batch
barrier. This does not promise multicore parsing speedup.

A product handler captures an immutable selector configuration when its route is
registered. Route handles remain with the orchestrator/sink; they are not worker
context. A worker emits data describing a discovery rather than transporting a
route handle or directly mutating the registry.

## Complete application

The following is the runnable `examples/html/crawl_catalogue/src/main.panack`.
Its small `diagnostics.panack` companion formats the report without hiding page,
scheduling or finalisation failures; use the checked-in project and lock with the
command above. No omitted code is needed to run that project.

```panack
// Two typed routes share one bounded scheduler and one acknowledged item sink.
import crawl/run as crawl
import crawl/report as reports
import html/document as html
import stdlib/encoding/utf8 as utf8
import stdlib/console/async as console
import stdlib/host/async as host
import stdlib/state/async as state
import stdlib/json as json
import "diagnostics.panack" as diagnostics

enum OutputFormat { Text, Csv, JsonLines }

record Catalogue { category: Str }
record Product { category: Str }
record ProductSelectors { name: Str, price: Str }
enum Event { Discover(Str,Str,Str), NextPage(Str,Str,Str), ProductFound(Str,Str,Str), Skipped(Str) }

async catalogue(page: crawl.Request[Catalogue], output: WorkerEndpoint[Event]): Result[Unit,Str] {
  outcome <- await crawl.fetch_outcome(page)
  response = match outcome {
    crawl.FetchOutcome.Fetched(value) => value,
    crawl.FetchOutcome.Skipped(url) => {
      await crawl.emit(output,Skipped(crawl.urls.fetch_address(url))) or return
      return Ok(())
    },
    crawl.FetchOutcome.OutOfScope(url) => {
      await crawl.emit(output,Skipped(crawl.urls.fetch_address(url))) or return
      return Ok(())
    }
  }
  if response.status != 200 { return Error("catalogue HTTP status ${response.status}") }
  source <- utf8.decode(response.body) or problem { return Error("invalid catalogue UTF-8") }
  document <- html.parse(source) or problem { return Error(problem.detail) }
  links <- document.select("a.product[href]") or problem { return Error(problem.render()) }
  for link in links {
    Some(reference) <- link.attribute("href") {
      await crawl.emit(output,Discover(crawl.urls.fetch_address(response.final_url),reference,page.context.category)) or return
    }
  }
  pages <- document.select("a.next[href]") or problem { return Error(problem.render()) }
  for link in pages {
    Some(reference) <- link.attribute("href") {
      await crawl.emit(output,NextPage(crawl.urls.fetch_address(response.final_url),reference,page.context.category)) or return
    }
  }
  Ok(())
}
async product(page: crawl.Request[Product], output: WorkerEndpoint[Event], selectors: ProductSelectors): Result[Unit,Str] {
  outcome <- await crawl.fetch_outcome(page)
  response = match outcome {
    crawl.FetchOutcome.Fetched(value) => value,
    crawl.FetchOutcome.Skipped(url) => {
      await crawl.emit(output,Skipped(crawl.urls.fetch_address(url))) or return
      return Ok(())
    },
    crawl.FetchOutcome.OutOfScope(url) => {
      await crawl.emit(output,Skipped(crawl.urls.fetch_address(url))) or return
      return Ok(())
    }
  }
  if response.status != 200 { return Error("product HTTP status ${response.status}") }
  source <- utf8.decode(response.body) or problem { return Error("invalid product UTF-8") }
  document <- html.parse(source) or problem { return Error(problem.detail) }
  title <- document.select_first(selectors.name) or problem { return Error(problem.render()) }
  price <- document.select_first(selectors.price) or problem { return Error(problem.render()) }
  Some(name) <- title {
    Some(cost) <- price {
      text <- name.text() or problem { return Error(problem.render()) }
      amount <- cost.text() or problem { return Error(problem.render()) }
      return await crawl.emit(output,ProductFound(page.context.category,text,amount))
    }
  }
  Error("product lacks a name or price")
}
async finish(): Result[Unit,Str] { Ok(()) }
async run(addresses: [Str], format: OutputFormat): Result[Unit,Str] {
  base <- crawl.urls.parse(addresses[0])
  mut origins: [crawl.urls.Url] = []
  for address in addresses {
    url <- crawl.urls.parse(address)
    origins = origins.append(url)
  }
  // Reject duplicate/oversized allowlists before any robots control request.
  crawl.scopes.unmanaged(origins) or return
  mut policies: [crawl.sites.Site] = []
  for origin in origins {
    site <- await crawl.sites.load(origin,crawl.sites.Policy("Panackelty",100,10000))
    policies = policies.append(site)
  }
  scope <- crawl.scopes.managed(policies)
  registry <- await crawl.registry[Event](crawl.RegistryLimits(2,128,1048576,1048576,4096,65536))
  catalogue_handler = async (page: crawl.Request[Catalogue], output: WorkerEndpoint[Event]): Result[Unit,Str] => {
    await catalogue(page,output) or problem { return Error("${crawl.urls.fetch_address(page.url)}: ${problem}") }
    Ok(())
  }
  catalogues <- await crawl.route(registry,catalogue_handler)
  selectors = ProductSelectors("h1", ".price")
  product_handler = async (page: crawl.Request[Product], output: WorkerEndpoint[Event]): Result[Unit,Str] => {
    await product(page, output, selectors) or problem { return Error("${crawl.urls.fetch_address(page.url)}: ${problem}") }
    Ok(())
  }
  products <- await crawl.route(registry,product_handler)
  policy = crawl.FetchPolicy(3000,8192,65536,crawl.RedirectPolicy.InScope(8),Some(scope),crawl.RetryPolicy.Transient(2,100,1000))
  seeded <- await crawl.submit(catalogues,base,"",Catalogue("catalogue"),"catalogue",policy)
  duplicates = await state.create[Nat](0)
  written = await state.create[Nat](0)
  skipped = await state.create[Nat](0)
  sink = async (event: Event): Result[Unit,Str] => {
    match event {
      Discover(source,reference,category) => {
        parent <- crawl.urls.parse(source)
        target <- crawl.urls.resolve(parent,reference)
        if !crawl.scopes.contains(scope,target) {
          count = await state.update(skipped,pure (n: Nat): Nat => n+1)
          return Ok(())
        }
        admission <- await crawl.submit(products,parent,reference,Product(category),category,policy)
        if !admission.accepted { count = await state.update(duplicates,pure (n: Nat): Nat => n+1) }
        Ok(())
      },
      NextPage(source,reference,category) => {
        parent <- crawl.urls.parse(source)
        target <- crawl.urls.resolve(parent,reference)
        if !crawl.scopes.contains(scope,target) {
          count = await state.update(skipped,pure (n: Nat): Nat => n+1)
          return Ok(())
        }
        admission <- await crawl.submit(catalogues,parent,reference,Catalogue(category),category,policy)
        if !admission.accepted { count = await state.update(duplicates,pure (n: Nat): Nat => n+1) }
        Ok(())
      },
      Skipped(skipped_address) => {
        count = await state.update(skipped,pure (n: Nat): Nat => n+1)
        Ok(())
      },
      ProductFound(category,name,price) => {
        line <- product_line(category,name,price,format)
        await console.write_line(line) or problem { return Error(problem.render()) }
        count = await state.update(written,pure (n: Nat): Nat => n+1)
        Ok(())
      }
    }
  }
  if format == Csv() { await console.write_line("category,name,price") or problem { return Error(problem.render()) } }
  result <- await crawl.run_routes(registry,sink,@finish,
    crawl.ScheduleLimits(crawl.Limits(65536,65536,4096,65536,5000),4,128,60000))
  count = await state.read(written)
  repeated = await state.read(duplicates)
  skipped_count = await state.read(skipped)
  summary = "products=${count} duplicates=${repeated} admitted=${result.registry.admitted} pending=${result.registry.pending} skipped=${skipped_count}"
  (if format != Text() { await console.write_error_line(summary) } else { await console.write_line(summary) })
    or problem { return Error(problem.render()) }
  if !reports.schedule_complete(result.schedule) {
    for detail in diagnostics.failure_details(result.schedule) {
      await console.write_error_line(detail) or problem { return Error(problem.render()) }
    }
    return Error("crawl incomplete; printed products remain written")
  }
  Ok(())
}
async main(): Unit {
  raw = await host.arguments()
  format = if raw.len() > 0 && raw[0] == "--csv" { Csv() } else if raw.len() > 0 && raw[0] == "--jsonl" { JsonLines() } else { Text() }
  mut arguments: [Str] = []
  for index in 0..raw.len() { if format == Text() || index > 0 { arguments = arguments.append(raw[index]) } }
  if arguments.len() == 0 || arguments.len() > 64 {
    await console.write_error_line("Usage: crawl_catalogue [--csv|--jsonl] URL [ALLOWED_ORIGIN ...]") or problem { await host.exit(2) }
    await host.exit(2)
  }
  await run(arguments,format) or problem {
    await console.write_error_line(problem) or failure { await host.exit(2) }
    await host.exit(1)
  }
  ()
}

// Quote every CSV field; embedded quotes double and newlines remain inside it.
pure csv_field(value: Str): Str {
  mut escaped = "\""
  for index in 0..value.len() {
    character = value[index]
    escaped += if character == "\"" { "\"\"" } else { character }
  }
  escaped + "\""
}

pure product_line(category: Str, name: Str, price: Str, format: OutputFormat): Result[Str,Str] {
  match format {
    Text() => Ok("${category}: ${name} | ${price}"),
    Csv() => Ok(csv_field(category) + "," + csv_field(name) + "," + csv_field(price)),
    JsonLines() => {
      encoded <- json.encode(json.Value.Object([
        json.Member("category",json.Value.String(category)),
        json.Member("name",json.Value.String(name)),
        json.Member("price",json.Value.String(price))
      ])) or problem { return Error(problem.render()) }
      Ok(encoded)
    }
  }
}
```

## Choose boundaries deliberately

The example prepares robots rules as `Panackelty`, sets 100 ms between transport
starts for each origin and makes an explicit managed scope. Every managed origin
must have its own prepared site; there is no automatic unmanaged fallback.
Preparation is outside the page scheduler and policies expire after 24 hours.

The initial origin is allowed. Additional command-line origins extend the
allowlist explicitly, for example the fixture's cross-origin case:

```sh
./bin/panack run --project examples/html/crawl_catalogue/panack.json --jsonl http://127.0.0.1:8080/catalogue-cross http://localhost:8080
```

Without the additional origin, excluded discoveries are counted as skips. The
allowlist compares scheme, host and port; `localhost` and `127.0.0.1` are different
origins even when they reach the same machine. There are no implicit subdomains.

`InScope(8)` follows at most eight redirects inside that allowlist. Extracted
relative links resolve against the final URL, not the original address. HTML
`<base>` needs its own application policy. `Transient(2, 100, 1000)` allows two
extra GET attempts with bounded backoff inside the original fetch deadline.
It does not replay handlers or sink writes. See [policy rules](../reference/crawl-policies.md)
for retryable statuses, Retry-After handling and limits.

## Identity is a processing decision

Repeated links, including fragment variations, are deduplicated when their fetch
address, route, context key and GET policy agree. The category is the explicit
context key here. A different category can legitimately process the same URL
again. A duplicate keeps the original context and request ID; it is not evidence
that earlier processing succeeded.

Use the [pure frontier](../reference/crawl-frontier.md) for a simpler same-origin
FIFO walk with one fixed route/context. It has no HTTP effects. Keep every returned
frontier value, and distinguish a drained queue from one closed by capacity limits.
Use `schedule` when your own provider controls discovery; use `run_routes` when
heterogeneous typed contexts and processing identity are useful.

## Success, partial output and cleanup

`Ok(RoutedReport)` means execution returned observations. The application checks
`reports.schedule_complete(result.schedule)`, then reports scheduling, page and
finalisation details if incomplete. A completed handler alone is insufficient.
Robots and scope exclusions are expected outcomes; network/policy/decoding/query
failures are errors. The example requires final HTTP 200, although the fetch API
can return other valid statuses successfully.

An acknowledged item means the sink returned success, not necessarily durable
storage. Console output is not transactional: records written before a later
failure remain written, and the application exits nonzero. A sink failure after
starting a write can leave an uncertain external effect; the framework does not
replay it. For a durable store, define acknowledgement and idempotency in that
sink's own contract.

`finish` is an explicit callback after admitted pages/items settle. The console
sink has nothing buffered to flush, so it returns `Ok(())`. A file/database sink
can flush or close there. It receives a separate bounded finalisation interval;
caller cancellation still cannot promise a finaliser call or rollback. There is
no exception mechanism or `finally` block hidden in this API.

## Adapt without losing bounds

Keep per-page context/item snapshot limits, total requests, concurrency and the
whole-run deadline explicit. A sink that retains records needs its own storage
limit. Workers have network capability; orchestration/sinks can use the caller's
other granted capabilities. Avoid retaining HTML handles in emitted records when
plain strings suffice, because handles keep the entire tree alive and snapshots
can copy it.

This application is covered by source/saved-bytecode fixtures, redirect/scope
cases, JSON Lines/CSV and failure checks. The [comparative acceptance record](../roadmap/records/html-comparative-acceptance.md)
records matched application outcomes and differences from Scrapy. It does not
claim production-soak coverage or competitive parsing speed. The accepted first
version's performance limitation remains documented in the HTML reference.

## Report-formatting companion

Save this beside the application's `main.panack` as `diagnostics.panack` when
copying the complete project. The checked-in project already contains it.

```panack
pub import crawl/report as reports

pub pure failure_details(schedule: reports.ScheduleReport): [Str] {
  mut details: [Str] = []
  Some(problem) <- reports.problem(schedule) { details = details.append("scheduler: ${problem}") }
  if !reports.drained(schedule) { details = details.append("scheduler: frontier not drained") }
  details = match reports.schedule_sink(schedule) {
    reports.SinkOutcome.Finalised() => details,
    reports.SinkOutcome.FinalisationFailed(problem) => details.append("sink finalisation: ${problem}"),
    reports.SinkOutcome.Unfinished() => details.append("sink finalisation: unfinished")
  }
  pages = reports.pages(schedule)
  for index in 0..pages.len() {
    page = pages[index]
    if !reports.complete(page) {
      label = "page ${index + 1}"
      details = match reports.handler(page) {
        reports.HandlerOutcome.Completed() => details,
        reports.HandlerOutcome.Failed(problem) => details.append("${label} failed: ${problem}"),
        reports.HandlerOutcome.Trapped(problem) => details.append("${label} trapped: ${problem}"),
        reports.HandlerOutcome.Cancelled() => details.append("${label} cancelled")
      }
      stopped = match reports.stop_reason(page) {
        reports.StopReason.NoneRequested() => "",
        reports.StopReason.Requested() => "requested",
        reports.StopReason.Deadline() => "deadline",
        reports.StopReason.LimitReached() => "limit reached",
        reports.StopReason.HandlerFailure() => "handler failure",
        reports.StopReason.SinkFailure() => "sink failure"
      }
      if stopped != "" { details = details.append("${label} stop: ${stopped}") }
      details = match reports.sink(page) {
        reports.SinkOutcome.Finalised() => details,
        reports.SinkOutcome.FinalisationFailed(problem) => details.append("${label} sink finalisation: ${problem}"),
        reports.SinkOutcome.Unfinished() => details.append("${label} sink finalisation: unfinished")
      }
      items = reports.delivery(page)
      if items.rejected > 0 || items.failed > 0 || items.unknown > 0 {
        details = details.append("${label} delivery: acknowledged=${items.acknowledged} rejected=${items.rejected} failed=${items.failed} unknown=${items.unknown}")
      }
    }
  }
  details
}
```
