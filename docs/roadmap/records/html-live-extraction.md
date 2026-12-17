# Fetch, parse and extract from a live page

17 December 2026. RM#191 / GI#789. Delivery takes effect on validated integration
into `next`.

`examples/html/extract_url` connects the existing asynchronous HTTP client to the
public HTML package. Given a URL and CSS selector, it fetches once, decodes UTF-8,
parses HTML and extracts matching text in document order. This is the first live
application alongside the saved-page examples. Neither library gains a dependency
on the other; the application composes them explicitly.

## Deliberate application policy

Only successful 2xx responses are parsed. Redirects and error statuses are
reported without extracting their bodies. HTTP transport errors retain their
existing diagnostics and TLS verification. The command bounds network waiting,
accepted headers/body, result count and aggregate extracted text. The HTTP
client receives under its existing 16 MiB transport ceiling before applying the
smaller acceptance limits; those are not download or peak-memory caps. Extraction completes
before stdout is written; I/O failures can still leave partial output. The exact
output-boundary test exposed the console's separate 16-KiB message limit. The
application now writes at most 4,096 Unicode scalars per chunk and propagates
write failures, preserving long non-ASCII text without splitting encoded values.

The body is explicitly interpreted as UTF-8 HTML, without media-type or charset
negotiation. This application is for known UTF-8 pages. Automatic encoding,
compression, redirects, URL/base resolution, robots policy, retries, scheduling
and typed crawler callbacks are not implemented by this example.

## Acceptance

The focused local HTTP fixture is itself Panackelty. One complete source workflow is compared with verified saved-v10 output.
Fourteen saved-v10 scenarios cover: recovered markup and Unicode, no matches,
redirect, HTTP error, invalid UTF-8, result limit, response-body limit, aggregate
text limit, invalid selector, invalid URL and usage, plus a successful 256-match result and
newline-inclusive UTF-8 output at exactly 65,536 bytes and one byte over. Each
scenario checks exit status and stdout/stderr against its oracle. The failure
matrix reuses one compiled artifact instead of recompiling identical source for
every argument. The test is registered in
the existing asynchronous example harness.

The source workflow and all fourteen saved-v10 scenarios passed. Fixture
inventory regressions, shell syntax and documentation/link checks passed.
Self-review and independent review are complete. Review findings on transport
limit wording, exact boundaries and fixture assembly were addressed; the
chunked-output fix received a follow-up review with no remaining findings.

Compiler, VM, HTTP/HTML library implementations and installed layout are
unchanged. Validation covers the new complete application, fixture and
registration, plus documentation checks. Existing library and TLS evidence is
reused; this is not a new whole-project acceptance claim.

The application adds no concurrency or parser algorithm. Its 256-result and
64-KiB input/output bounds limit retained extraction data; practical crawler
throughput and comparison with Beautiful Soup/Scrapy remain open. No release or
website publication is included. Release documentation should include this
example when the HTML package is published.
