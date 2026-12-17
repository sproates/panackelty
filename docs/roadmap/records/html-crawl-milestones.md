# HTML and crawl delivery milestones

RM#191 / GI#789, updated 17 December 2026. This is the current milestone view
for the HTML toolkit and crawler programme. It replaces the repeated provisional
percentage as the progress report. Historical weighted estimates remain in earlier
delivery records; they are not a current estimate of completion.

Progress is a usable capability with evidence, not elapsed effort or a PR count.
A validated internal capability can be delivered while public packaging and
comparative acceptance remain unfinished.

| Area | Delivered capability | Remaining work |
| --- | --- | --- |
| Architecture and foundations | Separate parser/crawler design; accepted general concurrency foundation; bounded internal node arena and ordered tree repair | Public representation and packaging decisions; validate the design through complete applications |
| Document parsing | Named/numeric references, attributes, text/script modes, doctypes/document modes, implied wrappers, scoped end recovery, formatting/adoption, tables/fostering, forms, selects, ruby, noscript, inert processing instructions, frameset documents, context-aware fragments and input-character recovery | Broader corpus/conformance acceptance |
| Template contents | Separately owned fragments, nested/table recovery, form/formatting isolation and extraction exclusion; delivery takes effect on validated merge of [PR #864](https://github.com/sproates/panackelty/pull/864), with [evidence](html-template-content.md) | DOM patching and public representation; no shadow-root instantiation |
| Embedded SVG and MathML | Namespaces, integration points, foreign end/start recovery, adjusted names/attributes and CDATA; delivered on validated merge of [PR #863](https://github.com/sproates/panackelty/pull/863) | General conformance and comparative acceptance; no release claim until published |
| Queries and extraction | Saved-file title/link extraction; internal navigation, bounded selectors, scoped text and explicit template access, on validated integration of [this batch](html-navigation-selectors.md) | Public handles and packaging; broader selector features and extraction ergonomics |
| Crawling | General concurrency primitives are available | Fetching/frontier policy, typed extraction callbacks, scheduling, backpressure, cancellation, retries and result delivery as a working crawler |
| Applications and acceptance | Saved-page examples and pinned reference corpora exercise parser subsets | Complete practical scraping applications; comparison with Beautiful Soup/Scrapy on correctness, ergonomics and performance; public package/release acceptance |

The current functional milestone is internal navigation and selector queries.
Public handles still depend on module-private representation. The
[public-value design](html-public-value-design.md) records the approved
`pub opaque record` direction, with detailed representation, retention/equality
and runtime metadata design still subject to implementation review. The language
feature is not implemented. Crawling remains undelivered; internal queries
do not imply public-package or crawler acceptance.

The [navigation/query record](html-navigation-selectors.md) records the current
batch and evidence. Earlier implemented behaviour is documented in the
[component contract](../../../src/html/README.md), including links to its delivery
records. [GI#789](https://github.com/sproates/panackelty/issues/789) remains open.
The existing large-foster work-budget breach and comparative performance
acceptance also remain open; functional progress does not waive either.
