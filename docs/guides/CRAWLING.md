# Crawl pages and extract records

A crawler decides which pages to visit and how to deliver results. The HTML parser
turns each response into queryable data. A handler connects them explicitly:
fetch, check the status, decode bytes, parse HTML, then emit records or discoveries.

This guide starts with a complete small crawler and then explains the
[catalogue program](../../examples/html/crawl_catalogue/src/main.panack), which
uses separate listing/product routes and exports JSON Lines or CSV.
For the execution model behind its handlers, see
[concurrency and ownership](CONCURRENCY.md). More active pages overlap waiting;
they do not imply parallel Panackelty execution across CPU cores.

## Create the project

The commands below follow the development `next` packages and need a matching
development toolchain. For the installed alpha.20 baseline used by the
[HTML guide](HTML_EXTRACTION.md#setup), use `v0.1.0-alpha.20` instead of `next` in
both dependency commands. Do not mix development packages with an older runtime.
Create a project and add explicit Git sources; initial acquisition needs Git and
network access. The lock records exact commits, which normal runs preserve.

```sh
panack init site-titles
cd site-titles
panack deps add html --git https://github.com/sproates/panackelty.git --ref next --subdir packages/html
panack deps add crawl --git https://github.com/sproates/panackelty.git --ref next --subdir packages/crawl
```

The crawler's HTTP dependency is declared by its package. Use one reviewed commit
instead of `next` when distributing a reproducible source recipe. If you already
have package sources, `--path` is the local alternative. `crawl` is not currently
bundled with native distributions; adding it explicitly does not require finding
a directory inside the toolchain installation.

## A complete crawler

Replace `src/main.panack` with this program. It follows links within one prepared
origin, prints page headings and refuses to present an incomplete run as success.

<!-- example:site-titles -->
```panack
import crawl/run as crawl
import crawl/report as reports
import html/document as html
import stdlib/encoding/utf8 as utf8
import stdlib/console/async as console
import stdlib/host/async as host

enum Item { Title(Str,Str), Link(Str,Str) }

async extract(page: crawl.Request[Unit], output: WorkerEndpoint[Item]): Result[Unit,Str] {
  outcome <- await crawl.fetch_outcome(page)
  response = match outcome {
    crawl.FetchOutcome.Fetched(value) => value,
    crawl.FetchOutcome.Skipped(url) => { return Ok(()) },
    crawl.FetchOutcome.OutOfScope(url) => { return Ok(()) }
  }
  if response.status != 200 { return Error("HTTP ${response.status}") }
  source <- utf8.decode(response.body) or problem { return Error("Page must be UTF-8") }
  document <- html.parse(source) or problem { return Error(problem.detail) }
  heading <- document.select_first("h1") or problem { return Error(problem.render()) }
  address = crawl.urls.fetch_address(response.final_url)
  Some(element) <- heading {
    title <- element.text() or problem { return Error(problem.render()) }
    await crawl.emit(output,Title(address,title)) or return
  }
  links <- document.select("a[href]") or problem { return Error(problem.render()) }
  for link in links {
    Some(reference) <- link.attribute("href") {
      await crawl.emit(output,Link(address,reference)) or return
    }
  }
  Ok(())
}
async finish(): Result[Unit,Str] { Ok(()) }

async crawl_site(address: Str): Result[Unit,Str] {
  base <- crawl.urls.parse(address)
  site <- await crawl.sites.load(base,crawl.sites.Policy("Panackelty",100,10000))
  scope = crawl.scopes.single(site)
  registry <- await crawl.registry[Item](crawl.RegistryLimits(1,16,1048576,1048576,4096,65536))
  pages <- await crawl.route(registry,@extract)
  policy = crawl.FetchPolicy(3000,8192,65536,crawl.RedirectPolicy.SameOrigin(8),
    Some(scope),crawl.RetryPolicy.Transient(2,100,1000))
  seeded <- await crawl.submit(pages,base,"",(),"page",policy)
  sink = async (item: Item): Result[Unit,Str] => {
    match item {
      Title(url,title) => {
        await console.write_line("${url}: ${title}") or problem { return Error(problem.render()) }
      },
      Link(source,reference) => {
        parent <- crawl.urls.parse(source)
        target <- crawl.urls.resolve(parent,reference)
        if crawl.scopes.contains(scope,target) {
          admission <- await crawl.submit(pages,parent,reference,(),"page",policy)
        }
      }
    }
    Ok(())
  }
  result <- await crawl.run_routes(registry,sink,@finish,
    crawl.ScheduleLimits(crawl.Limits(65536,65536,4096,65536,5000),2,16,60000))
  if !reports.schedule_complete(result.schedule) { return Error("Crawl incomplete; earlier output remains written") }
  Ok(())
}
async main(): Unit {
  arguments = await host.arguments()
  if arguments.len() != 1 {
    await console.write_error_line("Usage: site-titles URL") or problem { await host.exit(2) }
    await host.exit(2)
  }
  await crawl_site(arguments[0]) or problem {
    await console.write_error_line(problem) or failure { await host.exit(1) }
    await host.exit(1)
  }
  ()
}
```
<!-- end-example -->

The worker emits values; the sink owns route handles and admits discoveries.
Those handles are not transported to workers. The constant key `"page"` promises
that processing the same URL under this route/policy has the same intent.
Fragments do not distinguish fetches, so repeated links do not run the page again.
The limit of 16 requests is deliberate: a larger site fails explicitly instead
of silently truncating a successful export.

## Try two local pages

Create a directory called `pages` with these three files.

`pages/index.html`:

```html
<!doctype html><h1>Home</h1><a href="/about.html">About</a>
```

`pages/about.html`:

```html
<!doctype html><h1>About</h1><a href="/index.html">Home</a>
```

`pages/robots.txt`:

```text
User-agent: *
Allow: /
```

In one terminal, from the project directory:

```sh
panack http-server --root pages --port 8082
```

In another terminal, from the same project:

```sh
panack run -- http://127.0.0.1:8082/index.html
```

The output contains these two lines, once each. Do not depend on ordering when
adapting the program to pages that can finish concurrently.

```text
http://127.0.0.1:8082/index.html: Home
http://127.0.0.1:8082/about.html: About
```

The back-link is a duplicate. The robots control request precedes page fetching;
the per-origin gate spaces page starts by at least 100 ms. There can be two active
page handlers, but one sink callback at a time. Stop the HTTP server with Ctrl-C
when finished.

Change `Allow: /` to `Disallow: /about.html` and run again: only Home is printed,
and the skipped page is not a transport failure. This small program treats skips
as successful no-output pages. The catalogue example counts them separately.
A bad URL or unsupported link scheme is an error, not an automatic skip. Choose
an explicit filtering policy for arbitrary websites.

## From page titles to catalogue records

The [complete catalogue](../../examples/html/crawl_catalogue/src/main.panack)
registers two typed routes. The listing handler selects `a.product[href]` and
`a.next[href]`; the product handler selects `h1` and `.price`. Both emit a common
`Event` type. The sink submits listing discoveries to the right route, then writes
product records. No HTML selection happens inside the scheduler itself.

The product handler captures immutable selector configuration. The registry takes
one snapshot when registering it; each page receives its own typed context.
Mutable counters live with the serial sink, not in worker contexts.

From a source checkout, point it at a catalogue you control:

```sh
./bin/panack run --project examples/html/crawl_catalogue/panack.json --jsonl http://localhost:8080/catalogue
```

This command expects a real catalogue server on port 8080. For a reproducible
fixture without an external site, run `sh tests/crawl_acceptance.sh` from the
checkout: it starts a local Panackelty catalogue, runs source and saved bytecode,
and checks exact products, overlap, pagination, redirects, retries and failures.
The simple `pages` site above is a title-crawler fixture, not a product catalogue.

JSON Lines records contain `category`, `name` and `price`; prices remain extracted
text, including currency symbols. `--csv` instead emits a header and quoted
fields, preserving embedded newlines and doubling quotes. It is raw CSV export,
not spreadsheet formula sanitisation. Summary and diagnostics go to stderr.

## Scope, robots, pacing and retries

The catalogue prepares one robots policy per allowed origin before crawling.
Extra origin arguments explicitly add scheme, host and port. No wildcard hosts,
implicit subdomains or automatic HTTP-to-HTTPS permission are added. Each managed
origin has its own User-Agent, rules and pacing policy; excluded discoveries are
counted as skips rather than fatal submission errors.

`fetch_outcome` checks policy at every attempt and redirect. Links resolve against
the response's final URL. `InScope(8)` allows up to eight redirects within the
allowlist; `SameOrigin(8)` stays on the original origin. HTML `<base>` is not
implicitly applied by either helper.

Transient retries apply to GET requests only, never a handler or sink write.
Redirects, backoff and pacing share the original fetch deadline. The example's
`Transient(2,100,1000)` permits two retries with bounded exponential backoff.
Robots preparation failures stop before page fetching; rules expire after 24 hours.
The [policy reference](../reference/crawl-policy.md) documents status lists,
Retry-After limits and robots matching behaviour.

## Failures and partial output

A returned `Ok(report)` is not a successful crawl. Check
`reports.schedule_complete(report.schedule)`, then inspect
`reports.problem`, each page's `handler`, `stop_reason` and `delivery`, and
`schedule_sink` for finalisation failures. The catalogue's
[diagnostic module](../../examples/html/crawl_catalogue/src/diagnostics.panack)
shows all of these with request labels.

A page can have a completed handler and acknowledged items while finalisation
fails. A sink error can mean an uncertain external write; the framework does not
replay the item. Previously printed records remain present on failure, so callers
must check the process exit status before treating an export as complete.

The simple sink writes immediately and its `finish` callback has nothing buffered.
For a buffered sink, implement explicit flushing in that callback and return an
error if it fails. Finalisation runs after admitted work settles, with its own
timeout. Terminal caller cancellation does not guarantee it runs and does not
roll back external effects. There is no hidden exception or `finally` mechanism.

## Choose the scheduling level you need

Use `run` for one handler invocation, `batch` for a finite group, `schedule` for
a context provider that replaces completed pages, and `run_routes` when URL,
policy, handler and context-key identity matter. The pure [frontier](../reference/crawl-frontier.md)
is useful for a single fixed route; its closed/pending state must be checked
alongside the schedule report. Drainage alone does not prove whole-site coverage.

Bound both request count and retained sink output. Worker snapshots, parser/query
budgets and fetch byte limits cover different allocations; none is a global heap
or wall-clock guarantee. Supported extraction works, but general HTML5/browser
compatibility and Beautiful Soup/Scrapy speed parity are not promised.

Once the tool fits your task, [pack it for named installation](SHARE_A_TOOL.md).
The publisher supplies the manifest and lock; recipients invoke the installed
command through `panack` without finding source directories.
