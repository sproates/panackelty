# HTML toolkit and crawling framework: design draft

<!-- reconciliation-note:start -->
> **Historical design/evidence, preserved 20 December 2026 from PR #790 at
> `7daba5eef0f976699e53cdc9c4b6c23929de0c11`.** The original checkpoint below is retained, including
> proposed APIs, old measurements and unfinished-work statements. It is not the
> current public contract, a new execution result or an active implementation plan.
> See the [reconciliation and decision map](alpha17-planning-reconciliation.md),
> [accepted first version](html-functional-completion.md#first-version-acceptance),
> [HTML reference](../../reference/html.md), [crawl reference](../../reference/crawl.md)
> and [current conformance evidence](html-supported-conformance.md).
<!-- reconciliation-note:end -->


<a id="rm-191"></a>

**RM#191: HTML toolkit and crawling framework. In progress, design phase.**
Started by owner direction on 4 December 2026. Tracked by
[GI#789: HTML toolkit and crawling framework](https://github.com/sproates/panackelty/issues/789).
The [roadmap](../../../ROADMAP.md#rm-191) owns current status; this document owns
the working design, open decisions and acceptance outline. This is active work,
not an unselected idea. Implementation has not started. Release allocation is
unagreed; starting design does not add it to alpha.17.

**Current continuation, 14 December 2026:** the
[implementation-readiness checkpoint](html-crawl-implementation-readiness.md)
reconciles this draft with the accepted cooperative concurrency foundation,
consolidates the recommended crawler contracts, supplies a complete proposed
two-handler authoring example and defines the delivery sequence. The dated
investigations below retain their original evidence and proposal status.
Concurrency acceptance does not establish HTML/crawl implementation or approve
the remaining public API proposals.

## Purpose and ambition

Build a beautiful, useful Panackelty-native way to work with HTML and to crawl
websites for structured information. Favourable comparison with Beautiful Soup
and Scrapy is an explicit quality objective. The result should earn that
comparison through pleasant authoring, dependable behaviour, useful diagnostics,
documentation and measured performance. A link checker is a first application,
not the upper bound of the functionality.

The two reference projects cover different responsibilities. Beautiful Soup
offers document navigation, searching and modification over supported parsers;
Scrapy provides crawling and extraction orchestration, including asynchronous
requests and output pipelines. We want a coherent Panackelty experience across
document work and crawling, rather than a syntax translation of either project.
Their official documentation is linked under References.

Use real programs to expose language and standard-library gaps. Address a genuine
gap rather than forcing an awkward public API around today's limitations. A
library addition, a compiler/language change and an implementation optimisation
are different remedies; record evidence before selecting one. No specific new
syntax is authorised just because it would shorten an example.

## Decision state

| Topic | State |
| --- | --- |
| This is a real, active item of work in design | Owner direction, 4 December 2026 |
| Favourable comparison with Beautiful Soup and Scrapy | Owner quality objective; not a present capability or parity claim |
| Permissive parsing by default; stricter parsing through configuration | Owner direction |
| Improve Panackelty when real implementation exposes gaps | Owner direction |
| Supporting scheduler/queue work if needed | Owner explicitly permits a supporting workstream; establish concrete requirements before selecting its implementation |
| Separate pure document operations from fetching and crawl orchestration | Working design from discussion |
| Immutable parsed documents; pure searches | Working design from discussion |
| Tag searches, CSS selectors, Option/Result outcomes and text extraction | Working API sketch; exact signatures remain reviewable |
| Exact recovery rules, strictness, diagnostics and limits | Open |
| Crawler API, lifecycle, scheduling and extension model | Open; required part of the overall design |
| Package names `html` and `crawl` | Accepted by the owner, 4 December 2026 |
| One page handler with typed item emission and follow-up scheduling | Proposed direction recorded 4 December; review pending |
| Delivery sequence and release allocation | Open |

All code below is **proposed API notation**, not executable examples of an
existing HTML package. Imports and type names are provisional. The concise
collection example also depends on an unimplemented library operation.

## Architecture under discussion

1. **Document toolkit:** decode/parse HTML into a document, inspect diagnostics,
   navigate the tree, query elements and extract attributes/text. Parsing an
   already decoded `Str` is pure and does not fetch anything.
2. **Crawling framework:** fetch pages using Panackelty's HTTP capabilities,
   resolve and schedule links, apply crawl policy, invoke extraction code and
   deliver typed items and diagnostics. Network and output effects remain explicit.
3. **Applications:** a local/live link checker and a paginated structured-data
   extractor demonstrate the shared toolkit. They should be useful programs a
   user can install, configure and run, not just language-feature demonstrations.

The package names **`html`** and **`crawl`** are agreed. The parser is a component
inside `html`, alongside its document model, navigation and query engine.
`crawl` uses `html`; `html` has no dependency on `crawl`, HTTP fetching or
scheduling. The crawler also uses HTTP transport and URL handling, and must be
usable for non-HTML responses without forcing those responses through a parser.

Keep these responsibilities composable. Reading a local file must not require
a crawler, and a crawler should be able to use the same extraction code as a
saved-page test. Parsed documents must remain usable independently of the HTTP
response lifecycle. Package placement and distribution remain open; agreeing
names does not yet select standalone packages versus standard-library placement.

Finding an HTML link never fetches it. The toolkit returns an attribute value;
URL handling resolves it against the final response URL and applicable document
base information. The crawler then applies scope, duplicate detection and fetch
policy. Whether a resolved request is admitted, skipped or rejected needs an
observable contract.

## Parsing and configuration

The [14 December parser profile](html-parser-profile.md) develops this section
into concrete recommendations for standards coverage, strictness, diagnostics,
document/fragment ownership and pinned acceptance corpora. It is the current
parser proposal; the questions below preserve the earlier discussion.

The default call is concise:

```text
document <- html.parse(source)
```

The owner proposed a configuration object for stricter behaviour:

```text
document <- html.parse(source, options: {
  mode: html.Mode.Strict()
})
```

Only changing the desired setting should be comfortable. The exact construction
mechanism is open: contextual record literals do not by themselves establish
support for omitted record fields with defaults. Function parameter defaults
are a different capability. Assess record-field defaults against an explicit
options constructor/default-value approach using real code before choosing.

Proposed mode contract:

- **Permissive:** apply documented recovery rules and return a document, with
  bounded, inspectable diagnostics for recovered input.
- **Strict:** return an error for the agreed class of parse errors that permissive
  mode recovers from. It is still HTML, not an XML parser or a complete HTML
  authoring-conformance validator. Valid optional-tag syntax is not an error
  merely because the source omits an explicit closing tag.
- Both modes share parsing rules. A clean input should produce the same tree;
  strictness changes the response to parse errors, not an unrelated grammar.
- Resource exhaustion, invalid configuration and unsupported required behaviour
  must not silently become successful partial documents. Agree their errors and
  limits independently of permissiveness.

The WHATWG HTML parsing model is the proposed standards reference, not a claim
that a small hand-written tag scanner implements it. Define the targeted
conformance profile and corpus before implementation: tokenisation, tree
construction, raw-text elements, character references, malformed nesting,
tables, foreign content and fragments all need explicit treatment. Decide
whether strict mode stops at the first error or returns a bounded set, how
positions are measured, and how callers inspect permissive diagnostics without
making the normal call cumbersome.

## Document and extraction API

| Proposed operation | Proposed result |
| --- | --- |
| `html.parse(source)` | `Result[Document, ParseError]` |
| `document.find("title")` | `Option[Element]` |
| `document.find_all("a")` | `[Element]` |
| `element.attribute("href")` | `Option[Str]` |
| `element.text()` | `Str` |
| `document.select("article a[href]")` | `Result[[Element], SelectorError]` |
| `document.select_first("article > h1")` | `Result[Option[Element], SelectorError]` |

Elements support scoped searches too. Proposed scope is descendants, excluding
the receiver itself; root matching and document-fragment context need explicit
examples before this becomes a contract. Results use document order. A missing
attribute differs from an attribute present with an empty value.

```text
Some(title) <- document.find("title") {
  print(title.text())
} or {
  print("Untitled page")
}

for article in document.find_all("article") {
  for link in article.find_all("a") {
    Some(address) <- link.attribute("href") {
      print(address)
    }
  }
}
```

An element's `text()` concatenates descendant text in document order, with
character references already decoded. Preserve whitespace remaining after
defined parsing normalisation; do not insert separators or pretend to reproduce
browser layout. Decide treatment of script/style text and offer explicitly named
cleaned-text operations if useful. Attribute extraction does not resolve a
relative URL; URL resolution belongs to a separate operation with a base URL.

The node model remains open: text, comments, processing instructions, document
type, elements and fragment roots; parent/child/sibling traversal; identity and equality; document lifetime
when an element is retained; source locations; and whether element handles can
be forged or confused across documents. Immutable public values must not force
an entire tree copy per traversal. Benchmark representation choices.

## Selectors

Initial proposal: tag (`a`), ID (`#main`), class (`.notice`), attribute presence
(`a[href]`), attribute equality (`a[rel="help"]`), descendant (`article a`), child
(`nav > a`) and selector groups (`h1, h2`). This is a proposed first subset, not
the final ceiling of a toolkit intended to compare favourably with mature tools.
Assess escapes, namespaces, case rules, pseudo-classes and broader CSS support
against real extraction examples. Unsupported syntax must be reported, not
silently treated as no matches.

```text
links <- document.select("article a[href]")
for link in links {
  Some(address) <- link.attribute("href") {
    print(address)
  }
}
```

Valid selectors with no matches return `Ok([])` or `Ok(None())`. Invalid or
unsupported selectors return a positioned `SelectorError`. Selector groups
return each matching element once, in document order. Selection does not refine
an element's static attribute type: `attribute` still returns `Option[Str]`.
String selectors are the convenient entry point; assess reusable compiled
selectors for repeated queries. Unifying or explicitly mapping parse and selector
errors in larger programs is still a design question, not an implicit coercion.

The [current selector-limit proposal](html-parser-profile.md#selector-limits-and-pure-query-outcomes)
adds independent input, complexity, compilation, matching and storage budgets.
Limit exhaustion is a distinguishable `SelectorError`, never an empty or partial
successful result. Each pure query receives fresh deterministic budgets; parser
limits alone don't constrain arbitrary selector input. These contracts and their
failure cases are required parts of the offline query implementation.

## Collections and Panackelty gaps

Existing arrays support pure `append`, `concat`, `map` and `reduce`.
Accumulation uses `addresses = addresses.append(address)`, not a mutating
`addresses.push(address)`. This establishes expressibility, not its performance
on a large document. Measure accumulation and retained-tree costs.

A proposed general collection addition could make extraction concise:

```text
pure links(source: Str): Result[[Str],html.ParseError] {
  document <- html.parse(source)
  Ok(document.find_all("a").filter_map(
    (link) => link.attribute("href")
  ))
}
```

`filter_map` would apply a pure function in input order, retain payloads of
`Some` and omit `None`. It is not currently implemented or selected for delivery.
An ordinary loop already expresses the operation. Consider eager arrays versus
lazy/bounded traversal, reusable iterators, recursive representations, collection
builders and string-processing needs through concrete implementation probes.

For each discovered gap, record the task, minimal example, current behaviour,
proposed remedy, alternatives, compatibility implications and acceptance test.
Distinguish standard-library additions, language/compiler changes and internal
optimisations. Give each selected independent follow-up its own tracked identity;
do not silently expand a language contract in the HTML implementation.

The owner explicitly confirmed willingness to pursue supporting scheduler or
queue work if crawling needs it. Treat this as a legitimate design prerequisite,
not a reason to weaken the public crawler API. First establish the required
concurrency, supervision, admission, cancellation and backpressure contracts with
small probes. Then select and track the necessary supporting work; a general
task runtime, particular queue API or new syntax is not chosen merely by naming
the gap.

## Crawling and structured extraction

### Connecting application code to the crawler

Proposal recorded on 4 December 2026: use **one page handler that can produce both
typed items and requests to follow**, passed explicitly to `crawl.run`. This keeps
related decisions together, such as extracting article titles and finding the
next pagination link. It does not require a spider class, dynamic lookup by a
function name, a new `yield` construct or separate callbacks for extraction and
navigation. Smaller pure extraction functions remain encouraged and can be
tested against saved documents without a running crawler.

Proposed API sketch, not executable code or settled signatures:

```text
record Article { title: Str }

async articles(
  page: crawl.Page,
  output: crawl.Output[Article]
): Result[Unit,crawl.Error] {
  document <- page.html()
  entries <- document.select("article")

  for entry in entries {
    Some(heading) <- entry.find("h2") {
      await output.emit({ title: heading.text() }) or return
    }
  }

  next <- document.select_first("a.next")
  Some(link) <- next {
    Some(address) <- link.attribute("href") {
      resolved <- document.resolve_link(address, page.url())
      await output.follow(resolved) or return
    }
  }

  Ok(())
}

await crawl.run(
  starts: ["https://example.com/articles/"],
  handle: @articles
)
```

The run expression illustrates callback registration inside an async caller;
its result still needs explicit handling in a complete program. Item destination,
run configuration and error conversion are omitted design work, not hidden
defaults. In particular, `html.ParseError` and `html.SelectorError` cannot
automatically propagate as `crawl.Error` under current language rules. Decide
on explicit mapping, crawler adapters or an appropriate typed error contract
without making the pure `html` package depend on `crawl`.

`document.resolve_link(address, page.url())` is also proposed API spelling. It
uses the final response URL as the fallback base, applies the document's HTML
base rules, and retains link provenance for `follow`. Its resolution errors need
explicit conversion into the handler's error type in the complete example.
Neither this resolver nor the resolved-link overload of `follow` is implemented
by this sketch.

| Operation | Intended responsibility | Still to specify |
| --- | --- | --- |
| `crawl.run(starts: ..., handle: @articles)` | Start the engine with an explicit page handler | Configuration, output destination, item-type inference, return/report type and failure policy |
| `page.html()` | Access a parsed document for this response through the `html` toolkit | Bytes/decoding ownership, parser options, eager/lazy parsing, caching, effects and diagnostics |
| `output.emit(item)` | Deliver an item of the declared type to configured output | Acceptance versus durable delivery, backpressure, ordering, sink failures and cancellation |
| `output.follow(address)` | Submit a page-relative link for scheduling with the current handler by default | URL/base handling, admission outcome, deduplication and scheduling completion |
| Follow with an explicit handler | Route another kind of page to different application code | Exact spelling, compatible item/error types, per-request state and callback lifetime |

`follow` schedules work; it does not recursively fetch the target within the
current callback. The engine owns network concurrency, duplicate detection,
scope/robots policy, retries and crawl limits. Emitting an item and scheduling a
request are different operations even though they share the proposed output
interface. Review whether `Output` is the right name and abstraction for both.

Awaited operations are intended to support backpressure. **Await alone does not
prove boundedness or deadlock freedom.** Before freezing the interface, define
the lifetime and ownership of `Page` and `Output`, whether handlers may retain
or share them, what may suspend, and what the scheduler can drain independently
of occupied handler slots. Define completion when handlers are suspended,
requests remain queued, outputs are pending or cancellation starts.

Required design probes and failure cases:

- Every active handler discovers more links than a bounded request queue can
  accept. Demonstrate progress without requiring one of those same handlers to
  finish before the queue can drain; otherwise select a different admission model.
- A slow or failing sink cannot cause unlimited item buffering. Specify what
  a completed `emit` guarantees, and how cancellation unblocks pending emits.
- A handler emits items or follow-up requests and then fails. Decide whether
  retries concern transport only, the handler too, or distinct policies; specify
  duplicate/partial-output semantics rather than promising exactly-once effects.
- A follow-up has a different handler, or the same URL is discovered with
  different handler/context data. Define request identity and explain any skip.
- Crawl budgets, scope or robots rules reject a link. Distinguish expected skips
  from errors and from successful admission, and preserve useful diagnostics.
- User cancellation or sink failure stops a crawl with pending handlers, HTTP
  resources, queued requests and items. Define the observable partial result.

These are review obligations. No deadlock solution, streaming/generator feature,
transactional output guarantee or arbitrary callback-type conversion has been
selected by recording the sketch.

### Admission and backpressure proposal, 4 December 2026

This is the next concrete proposal following architectural review, not an
owner-approved contract or a verified scheduler implementation. Distinguish
**discovering more work** from **delivering already produced output**.

#### Request admission: decide without waiting for descendants

`follow` submits a request to the crawl owner. Its acknowledgement concerns
admission, not completion of descendant processing. An admission wait must not
form a dependency cycle through occupied handler slots, response buffers, the
sink or control work. The owner's admission and stop services must continue
while handlers are suspended.

Immediate admission, independently progressing storage and a bounded hand-off
that releases execution capacity are mechanisms to investigate. A safe mechanism
may suspend a caller, provided retained continuations/payloads are accounted for,
the resources needed for progress remain available, and failure/stopping has a
defined outcome. Do not substitute an unmeasurable promise to suspend only
"briefly" or create unlimited suspended handlers. Select the mechanism through
successful-pressure probes as well as hard-limit probes.

Proposed result: `Result[FollowOutcome, crawl.Error]`, where a successful outcome
distinguishes queued work from an expected skip such as a duplicate or a known
scope/policy exclusion. The existing statement form with `or return` may discard
that outcome; callers interested in it can bind and inspect it. Successful
admission does not promise a successful fetch or handler invocation. A queued
request may still be rejected by later policy checks, fail or be cancelled;
those outcomes remain visible in the crawl report.

The owner serialises or atomically coordinates deduplication and resource
reservation. Do not mark a new processing request as queued before reserving
its capacity, and do not mark a failed admission as successfully visited.
Define one admission commitment point, coordinated with the point at which
stopping closes admission. A committed request remains accounted for even if
its caller is cancelled before receiving acknowledgement. Deliver at most one
admission result to a surviving caller; do not promise that a terminally cancelled
caller can observe a result. Admission commitment and eventual fetch/processing
outcome are separate facts. Decide how bounded reports expose these facts;
durable per-request history is not assumed.
Duplicate requests can avoid allocating another fetch while still recording
the referring link within the report's own limits. Fetch and processing identity
remain separate design decisions.

Distinguish a ready/work queue, an in-memory storage threshold, and the total
configured admission/retained-work budget. A full working queue or temporarily
busy spool writer is ordinary pressure and must use the chosen flow-control
mechanism, not automatically terminate the run. Memory-only configurations are
valid, but must distinguish their working-queue limits from their total budget.

If admitting new work would exceed the total hard frontier budget, return an explicit
limit failure instead of waiting for downstream capacity. Proposed default:
close further admission and end with an inspectable, incomplete/limited report;
do not present a successful complete crawl even if application code catches the
local error. Precisely which already-admitted work drains versus stops belongs
to the cooperative stopping contract. Intentional page/depth budgets and
unexpected frontier exhaustion should have distinct reasons in that report.
This default remains awaiting agreement. A bounded cooperative drain is the
recommended next policy to examine; closing discovery must not implicitly abort
the sink or discard prior output. Specify separately whether active handlers
may still emit, whether admitted pages continue fetching, what happens to queued
requests, and how final output acknowledgement/flush finishes under each stop
reason. Persistent resumption or best-effort continuation after rejecting work
are optional policies, not prerequisites for correctness.

A configurable disk-backed frontier could absorb bursts beyond an in-memory
threshold. It still needs bounded storage, bounded pending writes and an explicit
hard-limit outcome; it is not an unlimited escape hatch. Storage latency must
not reintroduce a dependency on occupied handler slots. Whether spilling is
part of the initial implementation remains open. Any finite design must expose
what happens when discovered work exceeds available capacity.

Unknown policy decisions, such as a robots policy not yet fetched, become bounded
pending work owned by the engine rather than blocking a handler on a future fetch.
Admission must not bypass that policy. Define and bound the control requests
needed to resolve policy without starving them behind ordinary page requests.
Reserve finite control capacity for admission, stopping, policy requests and
error reporting that ordinary page work cannot consume completely. Control
capacity is itself bounded; an unlimited high-priority queue is not a solution.

#### Item delivery: wait for an independently progressing sink

`emit` may wait for bounded item capacity and sink acknowledgement. The sink runs
independently of page-handler slots, so freeing an item buffer must not require a
handler to finish. When output is slow, backpressure propagates through bounded
response buffers to new fetch dispatch. Already completed or in-flight responses
still need reserved byte capacity; stopping new dispatch alone is not a bound.

Proposed success means acknowledgement under the configured sink's delivery
contract, not universal durability or exactly-once processing. Define how item
size is accounted for, rejection of oversized items, maximum pending item count
and bytes, acknowledgement timeout policy, and how failure/stop unblocks waiting
handlers. A sink that itself waits for the crawl to complete can create a cycle;
sink extensions must obey an explicit progress contract.

These bounds concern framework-owned resources. They are not a total process
memory guarantee for arbitrary allocations made or retained by application
handlers. Account conservatively for retained documents, request context, generic
item backing data, decompressed bodies and other transformed data; distinguish
input/serialized size from retained memory. Document exclusions and any stronger
runtime-level bounds separately.

#### Concrete progress case and capability probe

Use two distinct cases. First, a finite crawl that fits the configured total
budget repeatedly fills a small working queue. It must complete without lost
requests using the chosen flow-control mechanism. Stopping merely because the
working queue fills does not pass this case. Repeat with slow output, constrained
response capacity, high fan-out from one page and concurrent discoveries of the
same destination, checking that duplicates do not consume duplicate reservations.

Second, deliberately exhaust the total configured admission budget while handler
slots are occupied. The proposed hard-limit policy must produce an inspectable
limited outcome without hidden buffering or indefinite waits. Add a stop request
while submissions, sink acknowledgements and robots/control requests are pending,
and exercise a blocked or failing transport. This tests the proposed contract;
no implementation has yet demonstrated it.

The implementation must also demonstrate:

1. Fair progress for admission/stop supervision independently of handler slots.
2. Concurrent, independently progressing fetch and sink operations.
3. Count/byte reservations across requests, responses, items and diagnostic state,
   including work currently in flight and suspended submitters.
4. One admission commitment decision per submission, at most one acknowledgement
   to a surviving caller, accounting for interrupted acknowledgements, and
   predictable rejection after admission closes.
5. Unblocking and completion rules for cooperative stopping, distinct from
   terminal cancellation of the owner task.

These are requirements for the supporting concurrency investigation. General
task spawning, cancellation scopes, queues/channels, a specialised engine or
reuse of existing runtime machinery are implementation options to compare;
none is selected by this proposal. The next discussion should agree the
admission/limit policy, then the delivery/retry and stopping contracts, before
selecting the supporting scheduler work.

#### Admission review disposition, 4 December 2026

Review of checkpoint `f53a3d0e` supports separating request admission from item
backpressure, but does not approve the overload/default-stop policy yet. The
review was read-only, with no implementation tests. Its necessary refinements
are incorporated above: separate capacity classes, an acyclic-wait invariant
rather than a blanket ban on safe waiting, successful-pressure probes, precise
commitment/cancellation accounting, scoped resource guarantees and reserved
control capacity. It also requires stop/drain semantics before acceptance.

Stopping at a genuine hard limit remains a proposed policy, not an agreed
response to normal queue pressure. Disk spilling, persistent resumption and
best-effort continuation are optional design choices. The goal is successful
bounded operation through normal bursts, with truthful outcomes when configured
hard limits are reached. Supporting scheduler/queue work remains available where
the required progress and resource contracts establish a need.

#### Proposed default for pressure and cooperative stopping

The following makes the next decision concrete; it remains a proposal for owner
discussion, not an implemented or approved contract.

Use a bounded retained-work frontier separately from the small queue used to
dispatch fetches. Filling the dispatch queue delays dispatch, not admission into
available frontier capacity. Admission must still coordinate with the owner
without relying on descendants completing. This is a capacity model, not a choice
of in-memory versus disk storage or a scheduler API. A memory-only frontier is a
valid first implementation if its retained-work and control bounds can be met.

For genuine frontier exhaustion, the recommended default is to close admission
and stop starting page fetches, while allowing already running operations to
finish within a configured drain deadline.

The owner atomically closes admission and page-fetch dispatch at one stop
boundary. A request waiting in either the frontier or dispatch queue is unstarted;
moving it between internal queues does not make it eligible to drain. Only
network attempts already dispatched may finish. Do not start retries, delayed
attempts or redirect-target fetches after the boundary; report any unfinished
chain as stopped. Necessary control/cleanup operations and sink writes are
separate from page-fetch dispatch. This guarantee covers engine-managed fetches,
not arbitrary I/O initiated by application code.

| Work at the stop boundary | Proposed treatment |
| --- | --- |
| New discoveries | Reject further admission with the latched stop reason; catching that error cannot clear the run's limited status. |
| Admitted requests whose fetch has not started | Account for them as not processed because the run stopped. Do not silently drop them or imply that they will resume later. |
| In-flight fetches and completed responses | Allow their handlers to run within already reserved capacity and the drain deadline. Continue enforcing policy and response-size limits. |
| Active handlers | Allow item emission, but reject further discovery. Ordinary handler control flow decides whether it continues after a rejected `follow`. |
| Pending item delivery | Continue acknowledgement; finalise the sink only after all eligible producers finish or are cancelled and item submission is closed. Preserve earlier acknowledgements under the sink's contract. |
| Deadline expiry | Stop remaining work using the selected cancellation mechanism and report unfinished work and uncertain writes. Do not claim successful delivery for unacknowledged output. |

This finishes work already in motion without fetching the entire admitted
frontier. Draining all admitted pages could substantially delay stopping and
produce many more rejected discoveries. It may be an optional policy later;
it is not the proposed default. An explicit cooperative user stop can use the
same drain mechanics with a distinct report reason. Intentional page/depth limits
remain separate scope/budget policies, not automatically this failure path.

Use one absolute drain deadline measured from the stop boundary. Starting a
handler or beginning sink finalisation does not restart it; earlier operation
deadlines still apply. Finish or cancel every eligible output producer, close
item submission, complete pending acknowledgements and finalise the sink, then
return the report. An empty item queue alone does not establish that producers
have finished. At deadline expiry, revoke further submissions so late producers
cannot reopen output, and report any unfinished finalisation or uncertain writes.
A reserved flush interval is an optional future policy, not assumed here.

A sink failure requires different treatment: stop producing further items,
unblock pending emissions with failure, and stop page work cooperatively. A failed
sink cannot be assumed to drain successfully. This failure path takes precedence
even when draining has already begun for another reason. Keep the initial stop
reason, drain completion/timeout and output acknowledgement/finalisation outcome
as separate report facts. A latched frontier limit must not hide a later sink
failure. Earlier acknowledgements are not proof of durability if final flush
fails; their meaning remains the sink's stated contract.

Terminal cancellation of the owner
still cannot promise a returned report. The drain deadline requires actual
runtime cancellation and supervision capabilities; arbitrary non-cooperating
handler code cannot be promised a bounded shutdown without that support.
The capability probe must show that the surviving owner can stop child work,
unblock emissions, revoke late submissions and reconcile accounting without
requiring children to return normally. Document operations or cleanup that cannot
be interrupted promptly; the deadline is not an unconditional wall-clock promise.
Logical cancellation cannot resolve an uncertain external write.

Every committed processing request needs one disjoint final status: successfully
processed, fetch failed, application failure, excluded by later policy, or
interrupted by stopping. Fetch failure includes distinct reasons for transport
failure and exhausted HTTP-status retries; neither requires a handler to have
run. Interruption by stopping remains distinct from retry exhaustion. Keep
network-attempt counts separate from processing requests and item
delivery: retries and shared fetches prevent those counts being interchangeable.
A handler propagating the admission-closed error is interrupted by stopping,
not counted as an extraction defect. Bounded aggregate accounting is required;
per-request details may be truncated explicitly rather than retained without limit.

Allowing a handler to finish does not force it to continue. For example,
`await output.follow(address) or return` exits on closed admission, so extraction
after that statement does not run. A handler wishing to finish the current page
can explicitly recover from that outcome:

```text
match await output.follow(address) {
  Ok(outcome) => (),
  Error(AdmissionClosed(reason)) => (),
  Error(problem) => return Error(problem)
}

await output.emit({ title: heading.text() }) or return
```

This is an API design sketch, not executable library code: `AdmissionClosed` is
a proposed distinguishable error variant, with spelling and qualification still
to settle. It covers the submission that initiates closure as well as later
submissions rejected because admission is closed. Other errors still propagate,
and emission can still fail or be interrupted by the drain deadline. Recovering
locally does not clear the run's stop reason or make an incomplete crawl complete.

Before acceptance, demonstrate both a successful crawl through a repeatedly full
dispatch queue and a hard-limit stop with active fetches, handlers and a slow sink.
Reconcile all admitted requests and acknowledged items in the final accounting,
including races at the stop boundary. Define report fields, timeout defaults and
cancellation capabilities when these behavioural choices are settled.

Review of checkpoint `6c2a2119` recommends this default subject to the
clarifications incorporated here: atomic dispatch cut-off, producer completion
before sink finalisation, one drain deadline, subsequent failure reporting,
separate accounting, explicit handler recovery and verified cancellation limits.
The review found no architectural contradiction. It is design evidence only;
runtime acceptance probes remain outstanding. Storage choice, full-frontier
draining, resumption and a reserved flush interval remain optional policies.

### Proposed delivery and retry contract

This proposal develops the earlier review recommendation. It is not an approved
API or an implemented guarantee. The aim is to recover from eligible fetch
failures without silently repeating extraction or external writes.

#### Item acknowledgement and finalisation

`await output.emit(item)` succeeds when the configured sink acknowledges that
item under its documented contract. Merely placing the item in the crawler's
internal queue is not sufficient. A buffered sink may acknowledge acceptance
before durable storage; its documentation must say so and explain what successful
finalisation adds. Keep item acknowledgement and run-level sink finalisation
separate in the report. A successful handler does not imply successful output
finalisation, and successful finalisation does not make a limited crawl complete.

Buffered sinks must declare and enforce count/byte capacity, propagating pressure
when full. Acknowledgement cannot release all resource accounting while accepted
items accumulate without limit: either framework reservations remain until the
buffered resources are released, or the sink independently enforces its declared
bound. Include accepted-but-unfinalised data in the resource model. A sink must
also acknowledge items progressively before run-level finalisation; deferring
all acknowledgements until finalisation would deadlock handlers awaiting `emit`
against finalisation waiting for those handlers to finish.

For sequential emissions in one handler, preserve submission order to the sink.
Do not promise a global order across concurrent handlers or external commit order
from a sink that processes items concurrently. Any stronger ordering guarantee
belongs to the sink contract. The framework owns pending delivery until its
outcome is known or recorded as uncertain; cancellation of the emitting caller
must not erase that accounting.

Coordinate cancellation against the sink-submission boundary. Cancellation that
prevents submission establishes that no sink submission occurred. An
acknowledgement observed by the owner remains acknowledged even if the caller
never receives success. Submission without a conclusive acknowledgement can have
an uncertain external effect. Caller cancellation alone establishes neither
uncertainty nor absence of a write; use the owner's delivery evidence. Keep this
acknowledgement status separate from durability and finalisation status.

Distinguish items rejected before sink submission, acknowledged items, definite
sink failures with no write, and submissions whose external effect is unknown.
A timeout or lost acknowledgement can mean the write succeeded but its response
was lost. Do not automatically replay such items or classify them as unwritten.
The default framework performs no automatic item replay. A sink may offer an
explicit idempotent retry contract, using stable application keys where needed;
that is additional sink behaviour, not an exactly-once crawler guarantee.

#### Retry boundaries

| Operation | Proposed default |
| --- | --- |
| Fetch before handler invocation | Permit bounded retries of eligible transient failures for supported safe request methods. Apply explicit attempt/time budgets, backoff and per-origin scheduling on every attempt. |
| HTTP response | Retry only statuses selected by the configured policy, respecting applicable server retry delays within the remaining budget. Exhaustion produces a fetch failure by default; other responses proceed through the response/error contract. |
| Parsing, selection or application handler | Do not automatically retry. Report the failure and retain already acknowledged items and admitted discoveries. |
| Item submission | Do not replay automatically, including after uncertain acknowledgement. A configured sink can provide a stronger, explicit contract. |
| Cooperative stop | Start no further fetch attempts, including retries or redirect targets. Account for delayed retry work as interrupted. |

The first fetch counts towards the attempt budget. Bound elapsed retry time as
well as attempt count, including waiting/backoff; do not create an unbounded retry
queue. The exact retryable conditions, status set and numeric defaults remain
configuration decisions. Do not silently extend this policy to mutating HTTP
methods. Redirect limits are separate from retry counts, but both consume the
fetch job's overall time/resource budget and obey the stop boundary.

A fetch job owns its attempt budget and absolute deadline. Processing requests
may join an existing job only under compatible fetch policies; joining does not
reset or extend that job's budget. Requests with incompatible policies remain
separate unless a documented compatibility rule is introduced. Exact sharing
keys and compatibility checks remain part of request-identity design. Any
stricter per-processing-request deadline applies to that consumer without
extending the shared job or cancelling it for surviving consumers. Once a
response is published to a handler, the job must not automatically restart and
replace that response because another consumer subsequently fails.

Proposed exhaustion default: if the last response still meets the configured
retry condition and no further attempt is permitted, record a fetch failure and
do not invoke the normal page handler. Retain bounded diagnostic metadata about
the last status and exhaustion reason, with explicit truncation of any retained
response detail. This makes exhaustion visible without treating a retryable
error page as successful extraction input. A caller wanting to process that
status can explicitly exclude it from the retry policy; a future deliver-last-
response override would need an explicit contract. If the server's requested
retry delay exceeds the remaining budget, end the sequence with that reason;
do not shorten the delay to squeeze in another attempt.

For this default, invoke a processing handler only after its bounded response is
available, and at most once per committed processing request within a run.
Requests with deliberately distinct processing identities may still share a
fetch or invoke the same handler separately. Streaming response processing, if
introduced later, needs its own retry boundary once application-visible data has
been consumed. Persistence/resumption must not be assumed to preserve this
invocation guarantee without a separate recovery contract.

For example, a handler emits article A and schedules page B, then fails while
extracting article C. Article A retains its acknowledged status, page B remains
admitted under the run's normal policies, and the handler failure is reported.
The engine does not rerun that handler and risk emitting A twice. Whether an
ordinary handler failure stops the entire run is a separate error-policy decision;
it does not roll back those prior effects.

Acceptance probes must cover a transient fetch failure followed by success with
one handler invocation, retry exhaustion, stop during backoff, partial handler
effects, an external write followed by a lost acknowledgement, caller cancellation
during emission, and finalisation failure after item acknowledgement. Check both
reported outcomes and actual attempts/writes. No implementation evidence is
claimed by this proposal.

Extend these probes with bounded buffered sinks under sustained emission,
acknowledgements that progress before finalisation, cancellation on both sides
of submission and owner acknowledgement, shared-fetch joins without budget reset,
incompatible retry policies, exhausted HTTP responses with no handler invocation,
and a server retry delay exceeding the remaining budget. Reconcile fetch-failed
processing requests separately from network attempts and application failures.

The [14 December first-delivery boundary](html-crawl-implementation-readiness.md#recommended-crawler-contract)
allows separate fetches for distinct processing keys. Shared-fetch joins and
shared-budget tests apply when sharing is introduced; until then, test bounded
independent fetch budgets and retained processing-key deduplication. Other retry
and delivery cases above remain first-delivery requirements.

Review of checkpoint `b346f6ce` supports the delivery/retry direction. Its required
clarifications are incorporated above: fetch-failure accounting, bounded buffered
acknowledgement, shared-fetch budget ownership, evidence-based cancellation
accounting and an explicit final-response policy. Fetch failure on exhausted
HTTP-status retries is the proposed default, pending design acceptance. Stronger
ordering, idempotent sink retries and persistence/resumption remain optional.
This review supplies no runtime evidence; the acceptance probes remain required.

### Proposed request identity and routing

This proposal separates three things which a single seen-URL set cannot express:

| Identity | Purpose |
| --- | --- |
| Fetch key | Identify compatible network work that may share a bounded response. |
| Processing key | Identify one requested application of a handler to a resource. |
| Discovery edge | Record where a link was found, including its original address and fragment, even when fetching or processing is skipped as a duplicate. |

For the initial GET-oriented design, a fetch key includes the resolved URL without
its fragment and all request properties that can change the response, including
headers and session/credential scope. Sharing also requires compatible transport,
redirect and retry policies. Do not share merely because two URLs are equal.
Prefer conservative missed sharing to reusing a response across incompatible
requests. Sensitive key material must not appear in diagnostics.
Where sessions are supported, key the effective request state or a defined
immutable session version; a mutable session name alone cannot establish that
two requests will send equivalent state.

Use the URL library's explicitly defined normalisation rules, with tests for
equivalence and distinction. Do not sort query parameters, remove trailing
slashes or conflate differently escaped paths as an incidental optimisation.
Redirects record the relationship between the requested and final addresses;
they do not automatically establish a permanent deduplication alias. Response
reuse is bounded run-local behaviour, not an implicit HTTP cache. Define its
lifetime and eviction separately from the run's processing-deduplication ledger.

A processing key combines fetch identity, a stable fetch-policy profile, a
registered handler route and an explicit application context key. The profile
identifies immutable transport/redirect/retry settings, not a particular job ID,
remaining attempts or absolute deadline. Proposed default: incompatible policies
produce distinct processing keys and separate fetch jobs, even when route and
context match. Policy compatibility and profile equivalence must be explicit;
the first submission cannot silently choose the policy of another. Rediscovery
under the same profile cannot create a fresh identity merely because a response
was evicted or a job's budget changed.

The simple `follow(address)` form keeps the
current route and context. Empty context is the default for the simple
single-handler crawl. Applications that deliberately process the same resource
for different purposes supply different context keys; repeated discovery with
the same key produces a visible duplicate outcome.

Context is typed immutable application data, not a closure identity or a hidden
mutable object. The application supplies its context key when context is present;
do not infer equality by serialising arbitrary records or comparing callbacks.
Reusing a key promises equivalent processing intent. A duplicate does not replace
the context already committed to that processing request. Context payloads and
keys count towards admission bounds. Exact generic signatures and support for
routes with different context types need an authoring/capability probe.

Immutability is not sufficient for transport. The
[payload eligibility contract](html-crawl-implementation-readiness.md#transport-eligibility-and-rejection)
defines the permitted context/item families, registration-time schema rejection,
per-value limits and separate owner-managed handling of route captures. Its
source/saved-bytecode rejection probes are required before crawler integration.

Routes are explicit registered references to handlers. The public API should let
the application pass a typed route handle, while an internal registry can map
stable run-local route IDs to callbacks. This is explicit registration, not
invoking functions by their string names. A two-handler example should show a
listing route following links through a detail route, with typed detail context
and a compatible item type. The exact registration spelling remains open.

Proposed ownership rule: register routes before execution begins, then freeze
the registry for that run. Handles belong to that registry/run and expire when
it ends; reject unregistered, expired or other-run handles before admission.
The authoring probe must demonstrate two routes with different context types and
a common item type, passing the detail route into the listing workflow, and
rejection of a wrong-context call. It must also exercise invalid handle lifetime
and ownership. These are acceptance requirements, not evidence that current
callable support already implements a heterogeneous typed registry. Select any
library/runtime or language support only after that probe exposes a concrete gap.

Relative-address resolution must not depend on whether `page.html()` happened
to run first. Proposed simple default: `follow(address)` resolves against the
final response URL. Document-derived HTML base handling is explicit through a
document link-resolution operation, whose result can then be followed. That
operation must specify HTML base selection and invalid-base fallback; it does
not silently change the crawl context. Its resolved-link value preserves the
original attribute address, resolved target and fragment, together with the
source/base information needed to explain resolution. `follow` accepts that
value without re-resolving it against a different base. Keep requested and final
redirect addresses separate from this discovery provenance. The pagination
sketch above uses this path so ordinary HTML navigation can honour `<base>`.
Scope and policy checks apply to the
resolved target, including redirect targets. The original link and fragment
remain available for link-checking even though fragments do not identify distinct
network fetches. Fragment-specific application processing requires a distinct
context key when desired.

Bound processing keys and discovery details as well as fetch storage. Reserve
the processing key atomically with admission and retain its state for the run,
including fetch failure, application failure and interruption before invocation.
A duplicate identifies an existing processing request; it does not imply that
processing succeeded. Do not silently evict keys and re-admit them on rediscovery,
which could bypass retry budgets. Deliberate reprocessing requires an explicit
new processing identity or a separately designed reprocessing policy.

Ledger exhaustion rejects new keys through the resource-limit contract;
duplicates need no additional processing reservation. Discovery
details may be truncated with counters and a visible truncation flag, without
changing request admission or pretending the report contains every link.
Truncating discovery details cannot erase deduplication state. Report fetch
coverage and discovery-detail completeness separately: all intended pages may
have been fetched while a link-check report lacks some individual edges.

Acceptance cases include one URL routed to two handlers, two context keys sharing
a compatible fetch, duplicate discovery under one processing key, incompatible
headers/session or retry policies, redirect aliases, fragments, explicit HTML
base resolution before and after parsing, response eviction with retained
processing identity, and bounded ledger/report exhaustion. These are design
requirements, not implemented capabilities or agreed API spellings.

For the first delivery without response sharing, two context keys must both
process successfully through separate bounded fetches, while rediscovery of one
processing key must deduplicate. Shared-response and eviction tests become
mandatory when bounded response sharing is introduced. They are conditional
acceptance, not a prerequisite for the initial non-sharing crawler; the
[current readiness plan](html-crawl-implementation-readiness.md#delivery-sequence-and-acceptance-gates)
owns that delivery boundary.

Review of checkpoint `3ddd9584` supports this separation. Its required refinements
are incorporated here: policy-sensitive processing identity, retention of failed
and interrupted keys, preserved HTML-link provenance and typed-route ownership
probes. Add explicit acceptance cases for rediscovery after retry exhaustion,
incompatible policies under otherwise identical keys, immutable session-version
changes, and provenance through HTML base resolution. Route type/lifetime checks
remain outstanding capability evidence; no implementation proof is claimed.

### Proposed page and handler-capability lifetimes

Keep response data separate from authority to change a running crawl. A `Page`
is an immutable bounded response snapshot. A handler capability authorises item
emission and request admission for one invocation. Retaining data must not keep
that authority alive after its handler has finished.

Proposed default: documents and elements retain their backing data and remain
valid while referenced. `page.html()` uses the response's declared parsing
configuration; repeated access must not silently change parsing mode or URL-base
behaviour. Whether parsed results are cached is an implementation choice, with
retained bytes counted while the engine owns them. Application-retained snapshots
fall under the already stated distinction between framework bounds and arbitrary
application allocations. The implementation must establish ownership and release
behaviour rather than assuming current resource types permit this representation.

The handler capability is valid only during its invocation and the run's permitted
phase. Passing it to awaited helpers does not extend that lifetime. Proposed
initial contract: no detached use or transfer to independently running tasks.
On handler return or cancellation, revoke new operations from any retained alias.
If aliases cannot be excluded statically, reject their use explicitly at runtime.
Identify authority by run and handler invocation/generation, not only worker
task identity. When a worker starts page B, a capability retained from page A
must remain expired. Coordinate revocation with operation commitment so races
produce either an accounted committed operation or a rejection. Enforce the
no-transfer rule during an active invocation too; merely checking that its task
is alive does not establish that the caller may use its capability.
Run-level stopping can close discovery earlier while still permitting emission
during draining; sink failure can close emission earlier too. An operation already
committed to admission or delivery remains owned and accounted for by the engine,
even after the originating capability expires.

An immutable page does not itself permit more network work. Route handles can be
retained for their owning run but cannot schedule without a live handler capability
or the run's separately defined seed-submission path. Keep route-registration
ownership distinct from handler-invocation ownership. The public capability name
(`Output` versus `Context`) remains open; these rules do not depend on the name.

Acceptance probes must cover awaited helper use, retained page/element access
after handler completion, late capability use, cancellation during committed
operations, cross-run routes and discovery closing before output closes. Verify
release of engine-owned backing data and bounded parsing caches. Detached task
support would require a separate structured ownership contract, not an incidental
extension of callback lifetime.

### Two-handler walkthrough: catalogue to product records

Use this concrete authoring scenario to test the design before freezing
signatures. It is a walkthrough, not a runnable example or a claim that the
proposed route types exist.

The application emits `Product` records containing a catalogue name, product
title and source URL. It registers a detail route accepting `ProductContext`
(catalogue name and product reference), then a listing route accepting
`CatalogueContext` (catalogue name). Both routes emit the same `Product` type.
The listing handler receives the typed detail-route handle through an explicit
closure capture at registration; that capability must be tested against current
callable/resource rules. Route registration finishes before the crawl starts.

| Step | Application behaviour | Engine responsibility |
| --- | --- | --- |
| Configure | Choose permissive HTML parsing, crawl bounds and a bounded output sink. Register both routes and submit the catalogue seed with its context/key. | Check route ownership and context types; establish the frozen registry and resource reservations. |
| Read listing | Parse the page, select product anchors and resolve each through the document resolver using the final response URL. Explicitly map parse, selector and resolution errors into the handler's error type. | Provide bounded response data; preserve original link/base provenance. |
| Schedule detail | Follow each resolved link through the detail route with `ProductContext` and an explicit context key distinguishing catalogue/product intent. | Deduplicate processing keys and share only compatible fetches. |
| Read detail | Parse the detail page and select its title. Construct a `Product` using the supplied context and final source URL, then await emission. | Run the selected handler once per processing request; apply sink acknowledgement and backpressure contracts. |
| Finish | Inspect crawl coverage, processing failures, stop reason, discovery truncation and sink finalisation before treating the export as complete. | Return the reconciled report after producers and sink finish, subject to stopping/cancellation rules. |

If two catalogues reference the same product page, distinct context keys preserve
both catalogue-specific records while compatible requests may share a fetch.
Finding the same product twice within one catalogue yields a processing duplicate.
The context-key encoding must distinguish its component values unambiguously;
naively concatenating catalogue and product strings is not a sufficient contract.

If discovery closes while a listing handler schedules details, it can propagate
the stop error. Already running detail handlers can still emit during draining.
If a detail handler fails, earlier acknowledged products remain recorded and the
handler is not replayed automatically. Sink failure follows the shared stop path,
not per-handler retry. No rollback or implicit exception handling is introduced.

The next executable authoring probe must make registration/capture, distinct
context types, explicit error conversion, sink configuration and final report
handling concrete. Include a wrong-context call rejected before admission and
the same scenario with slow output and stopped discovery. Do not count this
walkthrough as satisfying that probe or as selecting new language primitives.

### Initial typed-route capability evidence, 5 December 2026

A focused executable probe against source revision `8c9839e4` used the checkout's
`bin/panack`, reporting `0.1.0-alpha.16`. The bootstrap compiler SHA-256 was
`987b93428bd3bb92becfa011c376d9379ebe97dc03ba9037b822cfbecd78331e`;
the local VM SHA-256 was
`1a172c666bb7a63b49710fc268fc847924a2d9af84b4422fedcea1f94c49f59d`.
These identify the tested tools; the version label alone does not establish
equivalence to a published release binary.

The probe used `Route[C]` containing `AsyncFn[C,Str]`, with distinct
`CatalogueContext` and `ProductContext` records. A listing async closure captured
a typed detail route and invoked it with product context. A generic helper
returned a zero-argument async closure capturing the route and its correctly
typed context; an array of `AsyncFn[Str]` then held pending calls originating
from both context types. Source execution and saved-bytecode execution both
produced `food:milk` followed by `drinks:tea`.

Changing the product submission to pass `CatalogueContext` was rejected before
execution: the compiler reported incompatible context types and identified
argument 2 as expecting `ProductContext`. The successful probe required an
explicit final `()` after its main loop to satisfy `async main(): Unit`.

This establishes a useful existing-language foundation: generic typed callback
records, capture of one such route in another handler, and a common pending-call
representation without dynamically matching arbitrary context records. It does
not prove a heterogeneous ID registry, opaque/unforgeable route handles, run
ownership or expiry enforcement. The common array is local sequential work;
it is not a shared State queue, scheduler, bounded concurrent frontier or evidence
that callbacks can be stored in State. No source-level task API is inferred.

Next, compare this closure-backed representation with a data-request/route-ID
registry using actual storage, ownership and cancellation requirements. Keep
context data inspectable for admission accounting; hiding it in a callable does
not remove the need to bound retained data. The complete crawler authoring probe
still needs item/error types, sink integration, registration freezing and runtime
lifetime checks. No compiler or runtime change was made for this probe.

### Initial concurrency evidence, 5 December 2026

The published alpha.16 toolchain ran a source and saved-bytecode probe containing
two queued async closures. Each printed a start marker, awaited a 10 ms sleep,
then printed an end marker. Both runs produced `fetch:start`, `fetch:end`,
`sink:start`, `sink:end`. This confirms that awaiting closures in a loop is
sequential execution in the current task. Retaining callable work does not supply
independently progressing fetch and sink workers.

At source revision `1e4b926e`, rebuilding `build/vm/test_modules` and executing
the native module contracts passed, including the existing
[task lifecycle contracts](../../../tests/unit/vm/tasks.c). Those contracts
exercise successful progress after a bounded completion queue fills, stale and
duplicate completion rejection, parent/child joining, cancellation at multiple
transitions, deadlines and fairness against a CPU loop. This is useful runtime
evidence, not a crawler acceptance result: the task harness uses synthetic host
operations and virtual time. The source API still has no general task spawning.

The [experimental task interface](../../../src/vm/tasks.h) bounds total task
admissions per session and does not reuse slots; terminal results remain retained
until session destruction. Consequently, a task-per-page implementation would
consume lifetime capacity even when active concurrency stays small. Reuse must
not be assumed merely because a task has completed. The State payload restriction
on callbacks also rules out directly placing the earlier closure queue in State.

The next bounded experiment should compare a fixed set of long-lived workers
with a task-slot reclamation design, preferring fixed workers if they meet the
required lifecycle and fairness contracts. Separate the work queue from the task
count: process many more jobs than there are workers, with bounded request,
response and output storage. A queue needs cancellable waiting and wake-up
semantics; a State-backed array with busy polling is not sufficient evidence.
Keep admission/control progress independent of workers waiting on output.

Required experiment cases are successful repeated queue saturation, a slow sink,
genuine retained-work exhaustion, stop while each queue operation is pending,
late completions after cancellation, and sink finalisation after producers stop.
Check retained results/payloads as well as counts and reconcile completed,
failed and interrupted work. Use simulated fetches first, then real host-operation
integration before claiming the production contract. Existing scheduler tests
do not establish those combined properties.

Supporting work is now justified for an owned concurrent execution boundary and
bounded cancellable communication, but its public form remains a design choice:
a reusable structured task/queue library versus a native service owned by `crawl`.
Do not introduce unscoped spawn or promise a general scheduler merely to expose
the experiment. Keep the surviving run owner able to supervise workers, close
admission, drain output and return its report without cancelling itself.

### Fixed-worker native-host experiment, 5 December 2026

A standalone deterministic host experiment linked against the selected checkout's
native VM objects at `58723f24`. Three long-lived VM tasks repeatedly suspended
on synthetic host operations; the host coordinated fetch, processing and sink
roles using fixed-capacity queues. The session admitted exactly three tasks,
with a one-slot completion ring, one-slot response queue and one-slot output
queue. The workload was a finite binary discovery tree of 63 integer page IDs.
Synthetic fetching took three virtual ticks and the slow sink acknowledged only
on every eleventh tick. These are adversarial test settings, not product defaults
or performance measurements.

| Scenario | Observed result |
| --- | --- |
| Normal crawl with slow sink | All 63 requests processed and all 63 items acknowledged. Output pressure blocked processing on 368 ticks; frontier high-water count was 32 within its capacity of 64. |
| Frontier capacity of two | Four requests admitted, two processed, two interrupted by stopping; both emitted items acknowledged. No further fetch started after the stop boundary. |
| Cooperative stop at tick 20 | Five requests admitted, three processed, two interrupted; three items acknowledged and draining finished at tick 33. |
| Stalled sink and 40-tick drain deadline | Three requests admitted, one processed, two interrupted; one buffered item abandoned without acknowledgement at tick 60. |

In this first experiment, the counter labelled `processed` means simulated
transformation and output enqueueing, not successful completion of a handler
awaiting `emit`. The host discovers children immediately after enqueueing. In
particular, the stalled-sink result does not establish one successfully completed
application handler. Keep these historical counters distinct from production
processing-request outcomes; the follow-up below tests acknowledgement-dependent
continuation separately.

Assertions reconciled admitted requests against processed/interrupted requests
and emitted items against acknowledged/abandoned items. Queue operations asserted
their capacities, and output IDs were checked against duplicate acknowledgement.
After worker cancellation, stale completion was rejected, every registered
synthetic operation was released, no completion remained queued, and retained
role-value references returned to their expected count. Successful normal
completion processed substantially more jobs than the fixed task-admission limit.

This supports fixed long-lived workers as a viable direction without task-slot
reuse. It does not implement source-level workers or a reusable channel. Queue
storage, admission, simulated processing and stop policy live in the test host;
the tasks exercise suspension/resumption and cancellation under that protocol.
The host is the surviving supervisor, not a proved source-level owner scope.
No real HTTP, arbitrary context payloads, byte accounting, sink external writes,
sink failure or finalisation protocol was exercised. The abandoned item was known
to remain in the host buffer, so this case supplies no evidence about uncertain
external writes. Virtual deadlines do not prove wall-clock cancellation bounds.

Next supporting contract: owned fixed workers with bounded, cancellable queue
operations and independently progressing supervision. Compare a reusable
structured execution/queue interface with a crawler-owned native service against
the same scenarios, extending them to producer completion, sink finalisation and
real host operations. The experiment favours fixed workers; it does not settle
public API spelling or eliminate those implementation acceptance gates.

### Review corrections and supervision probe, 5 December 2026

Review of `753e7879` reproduced the four original outcomes and identified the
acknowledgement distinction above, parent-failure propagation, terminal worker
lifetime, invocation-specific authority and the limits of count-only synthetic
testing. Those findings refine the next contract; they do not establish a working
crawler or select a general task API.

The existing task scheduler propagates a child's cancellation/trap into its
parent and cancels siblings. A crawl owner therefore cannot simply parent its
workers and expect to survive their cancellation. A focused control probe
confirmed that child cancellation traps the parent and that exhausted session
task admissions cannot be replaced. Define an owned execution boundary that
reports worker outcomes to a surviving supervisor. A crawler-owned service can
own independent task roots; a reusable supervised task group would need an
explicitly different failure contract. Neither is already supplied as a public
source interface by the existing parent/child machinery.

The follow-up synthetic-host probe held a handler operation pending for 20 virtual
ticks while the sink was delayed. It asserted unchanged handler operation
generation and no continuation during that interval. Three cases then passed:

| Case | Observed result |
| --- | --- |
| Sink acknowledgement | The sink resumed first; only explicit delivery of acknowledgement to the handler allowed its next operation. One acknowledgement and one handler continuation were counted. |
| Handler cancellation before acknowledgement | No handler continuation or acknowledgement; its late completion was rejected. |
| Sink failure before acknowledgement | The sink trapped, the host cancelled the handler, and no handler continuation or acknowledgement was counted. |

In each case, workers and an owner task were independent roots. The test host
cancelled remaining workers, then completed the owner's pending operation; that
owner reached `TASK_COMPLETED`. Registered synthetic operations were released,
completion queues emptied and the retained payload reference returned to its
expected count. This proves the narrow native mechanism for isolating owner
completion from worker termination, with host-controlled joining. It does not
implement ownership enforcement, return a typed crawl report or show a source
supervisor observing worker results. The handler's next operation models
post-`emit` continuation, not a complete real extraction function.

Proposed initial worker policy: ordinary handler `Error` results and transport
timeouts returned as data follow the job/run error policy without destroying a
worker. An unexpected task trap or terminal cancellation, including a handler
deadline that can only be enforced by terminating its task, closes admission and
stops the run under the surviving supervisor. Expected cancellation during
shutdown is recorded as interruption, not a new worker defect. Do not promise
continued service through replacement workers when task slots cannot be reclaimed.
Per-job interruption with worker reuse or bounded replacement is further runtime
work, needed only if that stronger recovery policy is selected.

Fixed workers remain the preferred experiment candidate, conditional on this
failure policy and explicit supervision. Next acceptance must combine actual
handler payloads, byte reservations, invocation-token checks, cancellation races,
producer completion and sink finalisation with the bounded queues. The new probe
still uses synthetic operations and host-side control; real backend quiescence,
external-write uncertainty and wall-clock shutdown bounds remain unverified.

### Supporting execution interface proposal

The [owned worker execution proposal](owned-worker-execution-design.md) recommends
a reusable native execution component with a typed crawler adapter as its first
consumer. It separates supervision and bounded communication from crawl policy,
and keeps queue acceptance distinct from sink acknowledgement. It specifies
worker failure, commitment/cancellation, endpoint ownership and implementation
gates without prematurely committing to a general public task/channel API.
This describes the proposal at the original checkpoint. The supporting native
implementation has since been accepted; see the
[14 December assessment](html-crawl-implementation-readiness.md#what-the-concurrency-work-changes).
A general source task API and the crawler adapter have not been delivered.

### Wider crawler requirements

The framework must support useful crawling, not only fetching an isolated page.
The following requirements need concrete APIs and acceptance cases during design:

- Seed URLs, follow-up requests and explicit scope rules; resolve relative links
  using the final response URL and applicable document base information.
- URL identity, deduplication, redirects and cycles. Preserve discovered fragment
  references for validation even when one document fetch serves several fragments.
- Bounded concurrency, per-origin scheduling/rate policy, robots policy, user-agent
  identification, timeouts, retries/backoff and clear treatment of HTTP failures.
- A typed page-to-items extraction API, pagination and output delivery with
  backpressure. Do not assume every extracted item must remain in memory.
- Encoding/content-type handling, compressed-body limits and streaming boundaries
  between transport, decoding, parsing and extraction.
- Cancellation and orderly resource release, bounded queues/budgets, progress,
  diagnostics and an inspectable crawl summary. Define partial-success policy.
- Testable extension points and decisions on cookies/sessions, authentication,
  caching, persistence/resumption, exports and extraction hooks.

These are design obligations, not implemented capabilities or final defaults.
Agree boundaries for browser-rendered content/JavaScript execution, XML, XPath,
document editing/serialization and advanced integrations. Do not silently promise
them, but do not exclude useful capabilities solely because the first example
does not need them. The parser alone never executes scripts or initiates requests.

## Comparative acceptance and demonstrations

Build a reproducible comparison corpus and pin the reference tools, parser
backends, versions and settings. Beautiful Soup can use different parsers, so
its name alone does not identify one expected tree. Use standards fixtures and
document the expected result where parser behaviours differ. Use deterministic
local HTTP fixtures for correctness and failure testing; uncontrolled public
sites can supplement usability review, not define reproducible acceptance.

| Dimension | Evidence required before a favourable-comparison claim |
| --- | --- |
| Everyday authoring | Side-by-side title/link extraction, scoped searches, attribute handling, structured items and paginated crawling; assess clarity and required boilerplate, not just line count |
| Real HTML | Defined parsing profile, malformed-input corpus, encodings, character references, fragments and consistent permissive/strict behaviour |
| Query behaviour | Agreed selector coverage, ordering, deduplication, scope, positioned errors and traversal/text semantics |
| Crawl reliability | Redirects/cycles, duplicate requests, HTTP failures, timeouts, retry exhaustion, rate limits, cancellation and bounded output under load |
| Performance | Comparable parser/query workloads and controlled crawls; record throughput, latency, peak memory and scaling rather than inventing speed targets |
| Developer experience | Useful errors, inspectable recovery, approachable configuration, installed-package examples and complete documentation |

Three demonstration scenarios anchor the design: extract records across a
paginated catalogue and export them; crawl a website and report broken links and
fragment targets with referring pages; run the same extraction/link inspection
over saved or generated HTML without network access. The link checker should
support local-directory and live-site use through shared document operations.

Acceptance must include both source and saved-bytecode execution, supported
native platforms and realistic installed use. Investigate browser suitability
for the pure toolkit separately from native crawling. Measure adverse inputs,
deep trees, large attribute/text values and broad/expensive queries. Record
unsupported features honestly and distinguish bounded milestones from overall
completion. Matching every feature of both reference projects is not assumed;
the comparison criteria and accepted scope must be explicit.

## Work state and provisional baseline

The following are accounting areas within RM#191, not independently scheduled
child initiatives. Weights are coarse provisional scope estimates, including
testing, integration and documentation; revise them visibly when the design
establishes the delivery boundaries. Parser and crawler work carry the largest
weights because of standards, malformed input and lifecycle behaviour.

| Area | Weight | State | Accepted completion | Earned |
| --- | ---: | --- | ---: | ---: |
| Design and capability probes | 10 | In progress; 14 December readiness checkpoint, proposed contracts and executable authoring gates outstanding | 0% | 0 |
| Parsing, document model and diagnostics | 25 | Design scope; implementation not started | 0% | 0 |
| Navigation, selectors and extraction | 20 | Design scope; implementation not started | 0% | 0 |
| Crawl orchestration and item delivery | 25 | Design scope; implementation not started | 0% | 0 |
| Applications, packaging and documentation | 10 | Design scope; implementation not started | 0% | 0 |
| Comparative and integrated acceptance | 10 | Design scope; implementation not started | 0% | 0 |
| **Total** | **100** | **Active design; no accepted delivery yet** | | **0/100** |

Zero accepted points does not mean work has not started. It means no design or
implementation outcome has yet met its acceptance criteria. This draft is an
initial deliverable for iteration, not a completed specification. Scope and
effort remain uncertain; no delivery date or release slot is inferred.

The 4 December handler proposal has received architectural/API review. The
overall separation and combined handler are supported; the findings below
remain decisions and capability probes, not accepted implementation contracts.

## Architectural review checkpoint, 4 December 2026

Review basis: this working draft and source inspection of development revision
[`d5bbd969`](https://github.com/sproates/panackelty/tree/d5bbd969a344b42727a921492a9ed6766fd80709).
No implementation or execution tests were performed for this review. The review
found no unacknowledged contradiction invalidating the proposed architecture.
The main risks were already listed as open questions; this checkpoint makes
their consequences and proposed resolutions more concrete.

| Finding | Recommended design direction | Disposition |
| --- | --- | --- |
| Request admission can deadlock behind occupied handlers | Separate frontier admission from sink backpressure. `follow` must not wait for descendant processing; define finite-capacity outcomes rather than silently dropping work or waiting indefinitely. A separately progressing fetcher is insufficient if its completed-response queue can also fill. | P1 decision gate; contract and adversarial progress probe required |
| Concurrency is not available merely by calling async helpers | Current `await` runs a helper within the existing task; general source-level spawning is not exposed. Probe concurrent fetches, independently progressing sinks, admission suspension and stopping, then select supporting scheduler/queue work where needed. | P1 capability investigation; supporting work explicitly permitted by the owner |
| Retrying a handler can duplicate already emitted items and scheduled requests | Proposed default: retry eligible transport failures before handler invocation, not whole handlers automatically. Define `emit` acknowledgement, sink completion/flush, partial effects and uncertain external writes. Do not promise exactly-once output. | P1 decision gate; recommendation not yet agreed |
| Terminal cancellation cannot promise a returned partial report | Separate cooperative stopping under a surviving owner from terminal cancellation/destruction. Specify progress observability, handle expiry and cleanup independently. | P1 lifecycle decision and capability probe |
| One seen-URL set loses routing and discovery information | Distinguish fetch fingerprints, processing keys and discovered-link edges. Use explicit route/context identity rather than closure equality; define base resolution independently of whether `page.html()` was called. | P2 request-model decision and link-checker acceptance cases |
| The sketch omits important authoring boundaries | Complete a two-handler example with a sink, parser options, explicit error conversion, request context and final report. Consider `Context[Item]` instead of `Output[Item]` for a capability that both emits and follows. | P2 usability review; package names remain `html` and `crawl`, capability name remains proposed |

### Capability evidence and supporting work

The development specification describes native-service-owned concurrent handlers,
but no general source task-spawning interface. `State` payloads also cannot
contain callbacks, so a shared request frontier cannot simply store arbitrary
request-plus-handler closures in `State`. This is not proof that routing needs a
language extension: data requests with stable route IDs and a separate callable
registry are an alternative to assess. Do not introduce callback equality as
request identity.

The current async HTTP client provides bounded GET operations, does not follow
redirects, and uses fixed diagnostic-request headers. Inventory the requirements
for redirects, configurable user-agent/headers, URL resolution and encoding as
library/transport work rather than treating every missing feature as a language
defect. The review used the
[development specification](https://github.com/sproates/panackelty/blob/d5bbd969a344b42727a921492a9ed6766fd80709/docs/reference/SPEC.md)
and [async HTTP client](https://github.com/sproates/panackelty/blob/d5bbd969a344b42727a921492a9ed6766fd80709/packages/http/src/client_async.panack).

Conversely, current callable types, explicit function references, async closures,
captured State and generic inference provide useful foundations. Keep these
existing capabilities in the feasibility assessment. A supporting workstream
should supply demonstrated missing operations without forcing a worse public
crawler API; its exact primitives and independent tracking follow the probes.

### Proposed behavioural resolutions for discussion

- Bound pending requests, completed responses, active handlers, retries,
  deduplication state, diagnostics and item buffering, with byte as well as count
  considerations. On frontier exhaustion, consider an explicit limit/admission
  outcome and inspectable partial report. A bounded disk-backed frontier still
  requires a defined full-capacity outcome.
- Let successful `emit` mean acknowledgement by the configured sink under its
  documented contract, with durability a separate sink-specific guarantee.
  Retain prior acknowledged items and admitted requests after a later handler
  failure. Define final sink flushing and per-handler order; concurrent pages
  need not have a default global output order. Determine timeout behaviour for
  stalled sinks and how pending operations unblock on stop.
- Prefer an immutable page snapshot that may outlive the callback, with parsed
  documents/elements safely retaining backing data. Give emission/scheduling
  capabilities a defined invocation or run lifetime, with predictable failure
  for expired aliases. Current closure/resource rules must be checked against
  the chosen representation; they do not automatically allow a new capability
  to be captured or shared.
- Keep a simple `follow(address)` convenience operation alongside a structured
  request route for explicit handler and context. Specify when two processing
  requests may share a fetch and when request properties prevent reuse. Require
  compatible item types within a run; a user-defined enum can represent different
  item kinds without dynamic output typing.
- Establish the effective HTML base consistently or make document-derived base
  resolution explicit. Fetching the same link must not change merely because
  application code happened to call `page.html()` first.

These resolutions are recommendations to discuss and test, not silently accepted
changes to the proposed API. The owner authorised necessary supporting work,
not a particular scheduler, queue, expanded State payload contract or delivery
guarantee.

Next crawler decisions: settle admission/progress and delivery/retry contracts,
then ownership/stopping and request identity, followed by a complete two-handler
example and capability probes. Parsing/recovery, diagnostic access, tree/encoding
and options design can proceed alongside those decisions. Design acceptance requires these
contracts, comparative scenarios, evidence-backed capability gaps and a reviewable
implementation sequence, with unresolved matters explicitly dispositioned.

## Website, performance and publication

This documentation-only checkpoint changes no product behaviour and has no
runtime performance impact. Future parser and crawl performance claims require
measurements under the existing project policy. Public references, runnable
tutorials, installation guidance and comparison claims follow supported releases;
this design record does not publish a library or change website release pins.

## References

Reviewed on 4 December 2026:

- [Beautiful Soup documentation](https://www.crummy.com/software/BeautifulSoup/bs4/doc/): reference for document navigation, searching and parser-backed behaviour.
- [Scrapy at a glance](https://docs.scrapy.org/en/latest/intro/overview.html): reference for crawling, extraction and framework responsibilities.
- [WHATWG HTML parsing](https://html.spec.whatwg.org/multipage/parsing.html): proposed standards baseline to scope and test.
- [Panackelty collection semantics](../../reference/SPEC.md#persistent-collections-and-bytes): existing collection operations; development implementation must be checked on `next` when making capability decisions.
