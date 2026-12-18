# HTML and crawler documentation delivery

RM#191 / GI#789, owner requirement, 18 December 2026. The first implementation is
accepted. High-quality repository and website documentation is still a delivery
requirement, with the existing standard-library and HTTP documentation as the
quality benchmark. The delivery batch supplies five canonical references, two
complete playbooks and matching website source. Completion below takes effect on
validated integration; website publication remains held until alpha.17 is released.

## Audit and gap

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
| HTML reference | Dedicated entries for parsing, options, selectors/identifier encoding, all opaque handle methods, navigation, metadata, diagnostics and public types | Written; all 50 callable declarations mapped |
| Crawler reference | Dedicated run/routes/fetch reference, report reference and pure-frontier reference; cover reachable robots/site/scope policy APIs and their public types | Four references; all 46 package-owned callables and HTTP aliases mapped |
| Parser playbook | Install/import, parse saved HTML, select/extract values, handle missing/invalid input, work with nested sections and templates, export records | Complete product source, commands/output and nested-section guidance |
| Crawler playbook | Connect fetch to parsing/extraction, route discoveries, configure concurrency, scope, robots/pacing and retries, deliver records, inspect failures and finalise | Complete catalogue application and diagnostics companion, commands/output and failure guidance |
| Repository navigation | Guides/reference indexes and package READMEs lead to canonical user documentation; remove duplicate API detail and stale delivery prose | Updated; crawler README now a concise entry point |
| Website documentation | Equivalent reference and playbook pages, full API content on-site, shared styling/navigation, local cross-links and version labels | Seven-page snapshot and rendering prepared outside production assembly; publication held until alpha.17 |
| Documentation acceptance | Public-surface inventory, verified signatures/contracts, runnable complete examples, link/anchor and phone/desktop checks, reviewed rendered preview | Evidence below; final website release acceptance remains separate |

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

Owner clarification, 18 December: write finished alpha.17 documentation, without
reader-facing preview or unreleased notices. Repository documentation can be
completed on `next` now. Website source and a non-production review build can be
prepared before release, but publication waits until alpha.17 has been released.
Keep that hold in delivery records and build integration. Installation instructions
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

## Delivery evidence, 18 December 2026

- The [public API inventory](html-crawl-api-inventory.md) maps all facade methods,
  crawler modules, policy namespaces and reachable HTTP aliases against core
  `5d82962adc148881367fad5a4d02b1a160eef418`. Product behaviour is unchanged;
  the extraction example's opening comment is made version-neutral.
- Independent review checked signatures, defaults, errors, lifecycle and public
  coverage. Corrections cover installed API links, submit key bounds, tolerant
  robots parsing, delivery counters, option/context validation and URL fragment
  access. A follow-up review confirms those findings are addressed.
- A focused public-API example passes source execution, compilation, bytecode
  verification and saved execution with matching output. It covers extraction,
  navigation, absent/invalid selectors, templates, fragments, robots, scope,
  frontier, report accounting and acknowledged crawler delivery. Existing complete
  catalogue/handbook behaviour retains PR #911's source/saved acceptance evidence;
  documentation embeds the existing source rather than introducing another app.
- All three embedded application/companion files match their source exactly.
  The documented product command and verified saved-bytecode form produce the
  same expected two product rows. Core documentation/link checks pass. No full
  compiler/runtime suite was run for this documentation batch.
- Website snapshot checks cover hashes, route metadata, rendered code/tables,
  local anchors and the production assembly boundary. The existing stdlib renderer
  checks still pass. All seven pages fit 390px and 1440px browser viewports without
  document overflow. Review builds use their reachable LAN origin in sharing
  metadata, with no reader-facing release warning.
  The production page checker passes before LAN sharing metadata is added; its
  HTTPS-only policy intentionally rejects local HTTP canonical URLs, so the
  served review build uses the focused metadata/link checks instead. No
  production URL policy was changed to accommodate a local review server.

The website delivery remains source preparation, not publication. Release work
must integrate these routes into production assembly/navigation, review release
installation instructions and perform live acceptance. No published article,
release pin, compiler, parser, crawler or runtime behaviour changes in this batch.
