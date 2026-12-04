# HTML toolkit and crawling framework: design draft

<a id="rm-191"></a>

**RM#191: HTML toolkit and crawling framework. In progress, design phase.**
Started by owner direction on 4 December 2026. Tracked by
[GI#789: HTML toolkit and crawling framework](https://github.com/sproates/panackelty/issues/789).
The [roadmap](../../../ROADMAP.md#rm-191) owns current status; this document owns
the working design, open decisions and acceptance outline. This is active work,
not an unselected idea. Implementation has not started. Release allocation is
unagreed; starting design does not add it to alpha.17.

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
| Separate pure document operations from fetching and crawl orchestration | Working design from discussion |
| Immutable parsed documents; pure searches | Working design from discussion |
| Tag searches, CSS selectors, Option/Result outcomes and text extraction | Working API sketch; exact signatures remain reviewable |
| Exact recovery rules, strictness, diagnostics and limits | Open |
| Crawler API, lifecycle, scheduling and extension model | Open; required part of the overall design |
| Package names, delivery sequence and release allocation | Open |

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

Keep these responsibilities composable. Reading a local file must not require
a crawler, and a crawler should be able to use the same extraction code as a
saved-page test. The design must consider standalone packages versus standard
library placement; neither location is settled.

## Parsing and configuration

The default call is concise:

```text
document <- html.parse(source)
```

The owner proposed a configuration object for stricter behaviour:

```text
document <- html.parse(source, options: {
  mode: html.Strict()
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

The node model remains open: text, comments, document type, elements and fragment
roots; parent/child/sibling traversal; identity and equality; document lifetime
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

## Crawling and structured extraction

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
| Design and capability probes | 10 | In progress; this first draft records the discussion | 0% | 0 |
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

Next design decisions: first settle the parsing/recovery profile and diagnostic
access; then the tree/encoding model and options construction; then selector and
crawler contracts with complete sample programs. Design acceptance requires these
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
