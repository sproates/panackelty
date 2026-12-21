# Bounded linked-page traversal

17 December 2026. RM#191 / GI#789. Delivery takes effect on validated integration
into `next`.

The crawler now has a pure same-origin frontier and a complete source example
which fetches, parses and follows links across multiple pages. It composes the
existing owned extraction worker and acknowledged sink, one page at a time.
This delivers working traversal without presenting a sequential application loop
as the final concurrent crawler API.

## Responsibilities

`http/url` owns the opaque URL and HTTP reference resolution. It normalises
scheme/host case, default ports and literal dot segments while preserving query
order, empty queries, trailing slashes and escape spelling. Fragment-free fetch
addresses support duplicate detection; the full URL retains fragment provenance.
Resolution follows RFC 3986 section 5.2 within the existing client's ASCII DNS/IPv4
profile. Inputs/results are bounded to 8,192 bytes. Unicode hostnames, IPv6,
userinfo, browser repair and HTML base-element policy are deliberately unsupported.

`crawl/frontier` owns pure FIFO admission for one fixed route/context. It retains
dispatched fetch keys, distinguishes invalid, duplicate, scope and depth outcomes,
and bounds admitted requests and retained text. Capacity exhaustion closes
admission and stops dispatch of queued work; pending work stays inspectable.
The caller must use each returned frontier and supply the correct child depth.
This is an immutable value API, not a runtime ownership capability. It does not
constrain HTTP requests authored independently inside a handler.

`examples/html/crawl_site` owns traversal sequencing and discovery policy. The
handler fetches bounded UTF-8 HTML and emits typed title/link events. Its sink
prints titles and handles discoveries with explicit frontier outcomes. An event
acknowledgement is separate from admitting or fetching a discovered URL. Each
page's report is checked before starting another page. A capacity stop reports
pending work and exits with status 3. Fetch/parse/sink failures exit with status 1;
previous output is retained. Redirects are refused rather than implicitly crossing
scope. A drained queue is not an assertion of full website coverage.

## Validation and performance

`tests/crawl_frontier.sh` checks normal and abnormal relative references, URL
identity distinctions, invalid inputs, input/resolved bounds, FIFO dispatch,
duplicate ledger retention, scope/depth refusal, byte/request capacity and closure.
It executes a cyclic three-page site through source and verified saved bytecode,
checks partial output on a later-page failure, refusal of redirects, capacity stop,
and relocated package exports/transitive dependency resolution.

A retained workload admits 512 distinct product URLs, checks 512 duplicate
fragments at full capacity and drains all 513 requests including the seed. The
saved contract fixture, including URL-boundary cases, measured 0.17 seconds elapsed
and 0.16 seconds user CPU on the development Mac. This is a modest regression
workload, not throughput acceptance or a Beautiful Soup/Scrapy comparison.

Independent review found no correctness defect and requested additional tests
for later-page failure, resolved URL overflow, explicit close and duplicates at
full capacity. Those cases are included. Validation is focused on these library
and example behaviours; there are no compiler, native runtime or seed changes.
HTTP consumers' lockfiles are refreshed because the package export manifest changed.
The installed-file inventory includes the new HTTP URL module.

## Remaining work and publication

The next integration remains a general crawl owner with concurrent scheduling,
registered route/context processing identity, explicit redirect/robots/retry
policies and whole-run finalisation/reporting. Practical extraction applications
and comparative acceptance remain open. The crawl package is still local and
unpublished. Website references and release documentation remain tied to the
release programme; this batch publishes neither.

Final focused acceptance passed: source and verified saved-bytecode contracts,
complete cyclic traversal, capacity stop, later-page partial output, redirect
refusal and relocated imports. Documentation/links, fixture inventory and mutation
checks, and the production-source manifest checks also passed. No full local core
suite was run. Exact-head hosted checks remain the integration gate.
