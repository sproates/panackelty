# HTML and crawler documentation delivery

RM#191 / GI#789, owner requirement, 18 December 2026. The first implementation is
accepted. Repository references and playbooks are delivered through PR #934, with the standard-library and HTTP documentation as the
quality benchmark. The [surface inventory and acceptance record](../../internals/HTML_CRAWL_DOC_COVERAGE.md)
maps the actual exports to their entries and complete examples. Website
[draft PR #92](https://github.com/sproates/panackelty-website/pull/92) refreshes nine
pages from core cbe0425c, with independent review findings addressed, focused
rendering/link checks and 390px/1440px layout evidence. Owner preview review,
release-specific production integration and publication remain; publication waits
for alpha.17. See the [release-readiness checklist](../../releases/ALPHA17_RELEASE_READINESS.md).

## Original audit

At core `47f1721a932d35da29b78b690acb475eb56bb0c0`:

- [HTML reference](../../reference/html.md) covers useful contracts, but combines
  many functions and methods into signature lists. Most entries lack their own
  parameter, return, error and usage sections. It is missing from the main
  [reference index](../../reference/README.md).
- [Crawler README](../../../packages/crawl/README.md) contains extensive design and
  behavioural detail, but mixes onboarding, API contracts and delivery history in
  one long page. There is no dedicated crawler reference or user playbook in the
  documentation indexes. Some delivery-status prose is stale.
- Complete extraction and crawl applications exist, including nested-section JSON
  Lines and the catalogue crawler. Their tested behaviour is a strong foundation
  for guides; readers should not have to reconstruct a tutorial from work records.
- The website has stdlib and HTTP reference/playbook generation and reviewed core
  snapshots, but no equivalent HTML/crawler pages. This audit inspects the website
  checkout and generation sources, not a new live-site acceptance run.

The [HTTP client reference](../../reference/http-client.md) demonstrates the
required API-entry structure. Website `scripts/http_docs.cjs` and
`docs/stdlib/README.md` demonstrate the existing presentation and snapshot
approach. Reuse that approach rather than creating a disconnected documentation
system or relying on GitHub links for the actual API contract.

## Deliverables

| Work | Required outcome | Current state |
| --- | --- | --- |
| HTML reference | Dedicated entries for parsing, options, selectors/identifier encoding, all opaque handle methods, navigation, metadata, diagnostics and public types | Complete in current repository batch |
| Crawler reference | Dedicated run/routes/fetch reference, report reference and pure-frontier reference; cover reachable robots/site/scope policy APIs and their public types | Complete, with canonical URL/client re-exports |
| Parser playbook | Install/import, parse saved HTML, select/extract values, handle missing/invalid input, work with nested sections and templates, export records | Complete link program and handbook/product walkthroughs |
| Crawler playbook | Connect fetch to parsing/extraction, route discoveries, configure concurrency, scope, robots/pacing and retries, deliver records, inspect failures and finalise | Complete local title crawler and catalogue walkthrough |
| Repository navigation | Guides/reference indexes and package READMEs lead to canonical user documentation; remove duplicate API detail and stale delivery prose | Complete; package READMEs are entry points |
| Website documentation | Equivalent reference and playbook pages, full API content on-site, shared styling/navigation, local cross-links and version labels | Prepared in website draft PR #92; owner review, production integration and release publication pending |
| Documentation acceptance | Public-surface inventory, verified signatures/contracts, runnable complete examples, link/anchor and phone/desktop checks, reviewed rendered preview | Repository evidence in linked record; website preview/review pending |

Suggested repository grouping is `docs/reference/html.md`, `crawl.md`,
`crawl-report.md`, `crawl-frontier.md`, plus HTML and crawler playbooks under
`docs/guides/`. Match website reference/playbook routes to that grouping. Split
long references into meaningful child pages where needed; parent pages should
orient readers rather than repeat the child APIs. Final page boundaries may be
adjusted for readability without dropping public-surface coverage.

## Quality bar

Each public callable needs a stable heading/anchor, import/receiver, exact
signature including generic types and defaults, named parameter descriptions,
return and missing-value behaviour, errors, bounds and a useful usage example.
For infallible operations, state that directly instead of inventing an error
contract. Explain units and defaults for every option, and fields/variants for
public data types. Distinguish asynchronous operations, pure helpers and callback
requirements. Describe effects on state and whether a failed operation can be
retried or reused.

Build a checked inventory from the actual exports: `html/document` and
`crawl/run`, `crawl/report`, `crawl/frontier`, including public re-exports and
reachable policy modules. Do not accidentally present internal file paths as
supported package imports. Opaque types expose their public methods and lifetime
rules, not private record layouts.

Explain the user-facing distinctions with concrete examples: missing selector
results versus query errors; element text versus direct child text; ordinary
children versus template contents; item emission versus acknowledged delivery;
page failure versus overall crawl completion; duplicate admission versus successful
processing; skipped robots/scope requests versus failures. Make cleanup/finalisation
and retained-handle behaviour explicit, without suggesting exceptions or a
`finally` construct.

Examples should solve real extraction/crawl tasks and start from existing checked
applications. Give complete commands, package dependencies, input fixtures,
expected output and meaningful failure cases. Keep illustrative fragments clearly
labelled and link them to a complete runnable program. Readers should be able to
complete the core tasks without inspecting parser internals, test harnesses or
roadmap records.

State supported selector/parser behaviour and deliberate limits prominently.
Include the accepted performance limitation without claiming Beautiful Soup/Scrapy
speed or general compatibility. Explain that configured work/byte limits are not
universal wall-clock or whole-process memory guarantees.

## Repository and website relationship

Core Markdown is the canonical content. The website should consume a reviewed,
revision-pinned snapshot through its existing documentation tooling, render the
full reference using the stdlib/HTTP design, and check snapshot/generated-content
consistency. No independently maintained abbreviated website reference.

Repository documentation is maintained on `next` against matching package sources.
Website source and a non-production preview can be prepared before release, but
publication accompanies the selected release. Labels, installation instructions
and availability must match the release actually offered. In particular, the
crawler is currently a checkout dependency and is not bundled in native archives;
document the real installation path until the release packaging decision changes
it. Do not imply that HTML packaging also includes the crawler.

The website follow-up is owned through
[RM#14: Independent website publishing](independent-website-publishing.md#website-follow-up-register)
and the [website roadmap](https://github.com/sproates/panackelty-website/blob/main/ROADMAP.md),
with core prerequisites tracked under RM#191 / GI#789. No published article change,
release-pin change, deployment or release publication is authorised by this record.

## Completion and validation

1. Inventory every public callable/type against the development revision and map
   it to a reference entry. Review signatures, defaults, errors and lifetime rules
   against source and existing focused tests. Record deliberate re-export grouping.
2. Verify the complete examples through their existing focused source/saved tests,
   adding only checks needed for newly authored or changed executable examples.
   Reuse valid evidence for unchanged programs. Do not run the full compiler suite
   simply because documentation is being completed.
3. Check core links/anchors, package/reference/guide navigation and stale claims.
   Verify website snapshot consistency, rendered entries, internal links, headings,
   code blocks and the existing responsive stdlib/HTTP layout. Provide a readable
   phone/desktop preview before website merge/publication approval.
4. Obtain the established independent HTML/crawl review for the documentation
   delivery and address findings. Documentation is complete only when a reader
   can use the supported APIs from the reference and follow both playbooks.
   A passing Markdown checker alone is insufficient.

Recommended delivery order: one substantial core reference/playbook batch, then
website rendering/navigation and preview using that reviewed content. Release
publication remains a separate step. Do not reopen implementation or performance
work unless writing the docs reveals a concrete contract defect requiring a
separate decision. This requirement expands the remaining documentation delivery,
not the accepted first-version functional scope.
