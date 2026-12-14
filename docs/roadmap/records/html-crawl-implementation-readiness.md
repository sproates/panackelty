# HTML and crawl: implementation readiness

14 December 2026. This is the current continuation of
[RM#191 / GI#789](html-toolkit-and-crawler-design.md), following acceptance of
the supporting cooperative concurrency programme. It consolidates the proposed
crawler contracts and gives the next implementation a concrete target. It does
not mark those proposals as owner-approved or claim that either package exists.

## What the concurrency work changes

The assessment uses development revision
[`789aeb48`](https://github.com/sproates/panackelty/tree/789aeb4877d81228f2fea69139c5ea16169247b9).
The [current decision record](https://github.com/sproates/panackelty/blob/789aeb4877d81228f2fea69139c5ea16169247b9/docs/NEXT_RELEASE_STATUS.md#current-concurrency-decision-record)
records owner acceptance on 14 December. Older sections of the original HTML
draft describe the investigation before that acceptance; they remain historical
evidence, not a requirement to restart the concurrency programme.

| Available foundation | Crawler work still needed |
| --- | --- |
| Native owner, supervised cooperative workers and bounded typed queues | A crawl owner that connects fetching, handlers, admission and output |
| Invocation-bound authority, revocation and accounted queue commitment | Public `crawl` capabilities, route registration and per-page expiry |
| Typed v10 source compilation and composite transport | Concrete page/context/item schemas and route dispatch integration |
| Worker completion and file-backend acceptance | Real HTTP cancellation, response ownership and sink finalisation in a crawl |
| Accepted cooperative execution costs | Parser/query measurements and representative I/O-heavy crawl measurements |

The [worker service](https://github.com/sproates/panackelty/blob/789aeb4877d81228f2fea69139c5ea16169247b9/src/vm/worker_service.h)
mints endpoints through a native owner. Ordinary source programs cannot create
that owner or start arbitrary workers. Recommending `crawl.run` therefore means
building a domain adapter over the existing runtime, not writing a source
function that calls an already available general task scheduler. Multicore is
not a prerequisite for overlapping HTTP work.

The [async HTTP client](https://github.com/sproates/panackelty/blob/789aeb4877d81228f2fea69139c5ea16169247b9/packages/http/src/client_async.panack)
provides bounded GETs with fixed request headers. It doesn't provide the crawl
policy for redirects, robots, configurable identification, retries or link
resolution. Request headers, effective URL handling and owner/backend grants
need explicit integration work. Source async availability alone doesn't prove
that a worker owner grants that operation. Test the real networking path before
counting it as available to the crawler.

## Component boundaries

```mermaid
flowchart TD
  App[Application handlers and sinks] --> Crawl[crawl: policy and orchestration]
  App --> Html[html: parse, query, extract]
  Crawl --> Html
  Crawl --> URL[URL resolution]
  Crawl --> HTTP[HTTP transport]
  Crawl --> Owner[Native owned execution]
```

`html` accepts decoded text and performs pure document operations. It never
fetches links or starts work. `crawl` owns response decoding and transport policy;
it uses `html` for HTML responses, while other response types remain usable.
Documents retain their backing data independently of HTTP handles. A retained
document confers no authority to schedule more requests.

Prefer `crawl.Context[Input,Item]` for the invocation capability: it can emit items
and follow links, so `Output` describes only half its job. This name remains a
recommendation; the agreed package names stay `html` and `crawl`.

## Recommended crawler contract

These recommendations consolidate the detailed proposals in the original draft.
They are the proposed implementation target for discussion, not new accepted
language semantics.

| Concern | Recommended first contract |
| --- | --- |
| Ordinary queue pressure | Keep the retained frontier separate from fetch dispatch. A full dispatch queue delays dispatch; available frontier capacity can still accept discoveries. Admission cannot depend on descendant handlers finishing. |
| Hard resource limit | Atomically close admission and new fetch attempts. Drain already started work within one absolute deadline, then reconcile interruption. Expose the limit in the report even if a handler catches its error. |
| Item delivery | `emit` succeeds on sink acknowledgement, not internal queue insertion. Bound accepted but unfinalised data. Finalisation is a separate result. No automatic item replay. |
| Fetch retry | Retry configured transient failures before a handler sees the response, within attempts and an absolute time budget. Every retry obeys origin scheduling and stop policy. |
| Handler failure | Keep prior effects and report the failure. Continue other requests by default; configuration may stop the run. Never automatically replay the handler. A worker trap stops the run under the surviving owner. |
| Sink failure | Close emission, fail pending emits and stop page work. Preserve both the initial stop reason and later output failure. An uncertain write stays uncertain. |
| Cooperative stop | Return a partial report after bounded draining and finalisation attempts. Terminal destruction of the owner cannot promise a return value. |
| Request identity | Separate fetch identity, processing identity and discovery edges. Retain processing keys for the run; failed requests do not become new work on rediscovery. |
| Routing | Register typed routes before execution; freeze the registry. Each route has its own context type and the run's common item type. Reject other-run handles and wrong-context calls. |
| Capability lifetime | Authority belongs to a run, invocation and permitted caller. Awaited helpers may use it. Returning or cancelling the handler expires it; worker reuse cannot revive it. |
| Relative links | Simple strings resolve against the final response URL. HTML base handling is explicit through `document.resolve_link`; its resolved value retains provenance and is never re-resolved by `follow`. |

The first implementation can avoid response sharing between different processing
keys. That is a conservative performance choice, not permission to conflate the
keys. Retain enough structure to add bounded sharing later without changing
duplicate or retry semantics. Fragment discovery remains distinct even when its
network URL is the same.

## A complete authoring shape

The following is **proposed API notation**, not runnable Panackelty. Every
`html`/`crawl` operation here still needs implementation. The example intentionally
uses explicit option constructors, error mapping and typed context; it does not
assume omitted record fields acquire defaults. The source/bytecode authoring
probe is an acceptance gate, not something this sketch has passed.

Two catalogues can list the same product. Each should produce its own product
record, while finding the same link twice within one catalogue should not produce
duplicate processing. A component-list key avoids ambiguous string concatenation.

```text
import html as html
import crawl as crawl

record Catalogue { name: Str }
record ProductContext { catalogue: Str, reference: Str }
record Product { catalogue: Str, reference: Str, title: Str, url: Str }

async product(
  page: crawl.Page,
  input: ProductContext,
  context: crawl.Context[ProductContext,Product]
): Result[Unit,crawl.Error] {
  document <- page.html() or problem {
    return Error(crawl.parse_error(problem))
  }
  heading <- document.select_first("h1") or problem {
    return Error(crawl.selector_error(problem))
  }
  Some(title) <- heading {
    await context.emit({
      catalogue: input.catalogue,
      reference: input.reference,
      title: title.text(),
      url: page.url()
    }) or return
  } or {
    return Error(crawl.extraction_error("Product page has no heading"))
  }
  Ok(())
}

async listing(
  page: crawl.Page,
  input: Catalogue,
  context: crawl.Context[Catalogue,Product],
  details: crawl.Route[ProductContext,Product]
): Result[Unit,crawl.Error] {
  document <- page.html() or problem {
    return Error(crawl.parse_error(problem))
  }
  links <- document.select("a.product[href]") or problem {
    return Error(crawl.selector_error(problem))
  }
  for link in links {
    Some(address) <- link.attribute("href") {
      resolved <- document.resolve_link(address, page.url()) or problem {
        return Error(crawl.link_error(problem))
      }
      await context.follow(
        resolved,
        route: details,
        input: { catalogue: input.name, reference: resolved.url() },
        key: crawl.key([input.name, resolved.url()])
      ) or return
    }
  }
  next <- document.select_first("a.next[href]") or problem {
    return Error(crawl.selector_error(problem))
  }
  Some(link) <- next {
    Some(address) <- link.attribute("href") {
      resolved <- document.resolve_link(address, page.url()) or problem {
        return Error(crawl.link_error(problem))
      }
      await context.follow_current(
        resolved, input: input, key: crawl.key([input.name])
      ) or return
    }
  }
  Ok(())
}

async export_catalogue(): Result[crawl.Report,crawl.Error] {
  routes = crawl.routes[Product]()
  details <- routes.register(@product)
  catalogues <- routes.register(
    async (page: crawl.Page, input: Catalogue, context: crawl.Context[Catalogue,Product]) => {
      await listing(page, input, context, details)
    }
  )
  seed <- routes.seed(
    "https://shop.example/catalogue/",
    route: catalogues,
    input: { name: "Summer" },
    key: crawl.key(["Summer"])
  )
  options = crawl.options()
  parser = html.options(mode: html.Permissive())
  sink <- crawl.json_lines[Product]("products.jsonl")
  await crawl.run(
    routes: routes, starts: [seed], sink: sink,
    options: options, parser: parser
  )
}

async main(): Unit {
  report <- await export_catalogue() or problem {
    print(problem.render())
    return ()
  }
  print(report.render())
  if !report.complete() {
    print("Export is incomplete; inspect failures and output status above.")
  }
  ()
}
```

`routes.register` proposes an explicitly stateful registry builder; generic
records and closures alone do not implement it. `Context[Input,Item]` preserves
the current route's input type for `follow_current`, while `follow` checks its
input against the explicit destination route. This is the recommended spelling.
Passing an additional typed self-route is an alternative if the executable
probe exposes a concrete problem with the context representation. Neither
operation may hide a wrong-context call behind dynamic conversion.

`json_lines` proposes a sink descriptor that validates configuration without
opening the file. `run` owns opening, delivery and finalisation, including failure
paths; no file handle is stranded if route validation fails. This example
proposes a non-transactional export: acknowledged lines may remain after failure.
Replacing a destination atomically is a separate sink contract. Filesystem paths
and sink errors need normal domain types in the executable version.

`run` returns `Error` for failure to establish a run. Once established, ordinary
fetch/handler failures, limits and sink failure are represented in a returned
report when the owner survives. `complete()` is true only if intended processing
completed successfully, no work was interrupted or excluded by a limiting budget,
required discovery detail is complete, every submitted item has a conclusive
successful acknowledgement and the sink finalised. Expected duplicate and scope
exclusions do not themselves make a crawl incomplete. Terminal cancellation
still cannot promise a report. A CLI should translate an incomplete report into
its chosen nonzero exit status; the illustrative `main` only displays it.

## Delivery sequence and acceptance gates

Each row is a coherent batch with its own evidence. These are subdivisions of
the original programme areas, not additional weights or release commitments.

| Batch | Deliverable | Required evidence |
| --- | --- | --- |
| 1. Parser profile and authoring decisions | Decide document/fragment model, recovery profile, diagnostics/positions, limits, text and encoding boundary; settle typed self-route and options construction | Pinned standards corpus and explicit unsupported behaviour; source and saved-v10 route/context probe, including wrong-context rejection |
| 2. Useful offline HTML toolkit | Parse, inspect diagnostics, navigate, query and extract from saved pages | Real catalogue and link fixtures; malformed input, strict/permissive parity on clean input, selector errors/order, retained element lifetime and resource limits |
| 3. One-page crawl adapter | Fetch a local fixture, invoke one typed route and acknowledge an item through a bounded sink | Real HTTP completion/cancellation; explicit grants; setup failure, handler error, sink failure and finalisation; all engine-owned resources released |
| 4. Bounded multi-page crawl | Frontier, two routes, pagination, duplicates, per-origin policy, robots, redirects and bounded retries | Successful pressure, hard-limit stop, retry exhaustion, stop during backoff, stale authority, slow sink and disjoint final accounting |
| 5. Useful applications | Catalogue export and local/live link checking, packaging and user documentation | Installed use; referring pages/fragments/base URLs; partial output visible; same extraction over saved HTML |
| 6. Comparative acceptance | Pinned comparison tools/corpus, supported platforms and measured performance | Parser/query throughput and peak memory; controlled crawl latency, memory and cancellation; documented feature coverage and limitations |

The first working feature is offline title/link/product extraction through
`html`, with deterministic fixtures and useful diagnostics. This is useful
independently and doesn't require all crawl policies to be implemented first.
Do not call a partial tag scanner a general HTML parser: batch 1 must choose the
standards profile and dependency/implementation approach before batch 2 begins.

The next design discussion should resolve that parser profile and the typed
current-route shape. Numeric crawl defaults, HTTP status policy, encoding
precedence, robots failure behaviour and package distribution also remain open;
their relevant batches cannot be accepted without them. Browser execution,
JavaScript rendering, XML/XPath, editing, durable resumption and session support
need explicit scope decisions before any promise of parity with mature tools.

## Progress and validation

The original provisional weights remain 10/25/20/25/10/10 for design, parsing,
queries, crawling, applications and comparative acceptance. Accepted HTML/crawl
delivery remains **0/100**; the separately accepted concurrency programme isn't
recounted as crawler implementation. This checkpoint advances design, but its
proposals and executable authoring gates still need resolution.

This is informational documentation. Source inspection establishes the stated
runtime/API boundary; it doesn't validate the proposed example. Documentation
and local links must pass before publication of the draft. No runtime behaviour,
performance or website content changes. Release allocation remains unagreed.
