# HTML and crawl delivery milestones

RM#191 / GI#789, updated 16 December 2026. This is the current milestone view
for the HTML toolkit and crawler programme. It replaces the repeated provisional
percentage as the progress report. Historical weighted estimates remain in earlier
delivery records; they are not a current estimate of completion.

Progress is a usable capability with evidence, not elapsed effort or a PR count.
A validated internal capability can be delivered while public packaging and
comparative acceptance remain unfinished.

| Area | Delivered capability | Remaining work |
| --- | --- | --- |
| Architecture and foundations | Separate parser/crawler design; accepted general concurrency foundation; bounded internal node arena and ordered tree repair | Public representation and packaging decisions; validate the design through complete applications |
| Document parsing | Named/numeric references, attributes, text/script modes, doctypes/document modes, implied wrappers, scoped end recovery, formatting/adoption, tables/fostering, forms, selects, ruby, noscript, inert processing instructions and frameset documents | Fragments and remaining input-character recovery; broader corpus/conformance acceptance |
| Template contents | Separately owned fragments, nested/table recovery, form/formatting isolation and extraction exclusion; delivery takes effect on validated merge of [PR #864](https://github.com/sproates/panackelty/pull/864), with [evidence](html-template-content.md) | Fragment API, DOM patching and public representation; no shadow-root instantiation |
| Embedded SVG and MathML | Namespaces, integration points, foreign end/start recovery, adjusted names/attributes and CDATA; delivered on validated merge of [PR #863](https://github.com/sproates/panackelty/pull/863) | General conformance and comparative acceptance; no release claim until published |
| Queries and extraction | Runnable saved-file title/link extraction with ordered nested text and namespace discrimination | Public navigation, selector/query API and extraction ergonomics |
| Crawling | General concurrency primitives are available | Fetching/frontier policy, typed extraction callbacks, scheduling, backpressure, cancellation, retries and result delivery as a working crawler |
| Applications and acceptance | Saved-page examples and pinned reference corpora exercise parser subsets | Complete practical scraping applications; comparison with Beautiful Soup/Scrapy on correctness, ergonomics and performance; public package/release acceptance |

The current functional parser milestone is frameset documents. Fragment parsing
and remaining input-character recovery follow its validated integration. Public queries and crawling
are still substantial undelivered capabilities. They must remain visible rather
than being implied complete by parser progress.

The [frameset delivery record](html-frameset-documents.md) records the current
batch and evidence. Earlier implemented behaviour is documented in the
[component contract](../../../src/html/README.md), including links to its delivery
records. [GI#789](https://github.com/sproates/panackelty/issues/789) remains open.
The existing large-foster work-budget breach and comparative performance
acceptance also remain open; functional progress does not waive either.
