# Real-site extraction and crawl acceptance

RM#191 / GI#789, 18 December 2026. This batch extends the controlled catalogue
application evidence to unchanged responses from three production origins. It
adds a bounded opt-in live capture utility and deterministic offline regression
checks. Delivery takes effect on validated integration into `next`.

## Live evidence

The final native Panackelty run fetched four pages: Python's tutorial introduction
and its discovered next page, W3C's URI design article, and RFC 2606 from the RFC
Editor. The [fixture record](../../../tests/fixtures/html_real_sites/README.md)
contains original URLs, byte hashes, licences, selected field expectations and
reproduction instructions. The registered-route scheduler admitted four requests
and drained its frontier. All four final responses were HTTP 200, with no page
redirects or retries in this run. This supplies live HTTPS, robots preparation,
managed pacing, typed route/sink delivery and one actual discovered-link traversal
evidence. Redirect/retry recovery remains covered by the controlled catalogue
fixture; it is not inferred from these successful responses.

Three slots were configured, with a one-second per-origin start interval,
20-second HTTP chain deadlines, 256-KiB body caps, same-origin redirects only,
no retries and a four-request/60-second bound for page scheduling. Robots
preparation is separate: one policy load per origin, each with a 20-second
deadline, 512-KiB body cap and up to five redirects. Its control requests and time
are additional to the page-schedule limits. The fixed URL set and
exact next-page guard prevent an open-ended crawl. Network failures or a missing/unexpected Python next-page target fail an explicit
capture. Refreshed content requires manual oracle review; normal CI makes no
external requests.

The pages cover modern Sphinx HTML, older HTML4, and minimal preformatted HTML
without an explicit title. Python's heading contains nested text and a permalink
character; its title contains an encoded em dash. W3C supplies older named anchors
and relative links. RFC headings are classed spans inside preformatted content.
The preserved W3C bytes are ASCII despite their ISO-8859-1 declaration; this is
not evidence of non-UTF-8 transcoding support. No JavaScript is executed.

## Independent expectations and comparisons

Expected titles, headings and raw links were written by inspecting their original
markup. Tests also compare resolved absolute URLs and require rejection when the
input-byte cap is one below each actual response length. SHA-256 pins detect any
change to the preserved inputs. Source and verified saved-v10 runs use identical
expectations; a deliberately wrong expected record must be rejected.

The optional [comparison transcript](html-real-site-comparison.txt) records exact
agreement for the four selected records across Beautiful Soup/html.parser,
Beautiful Soup/lxml, Beautiful Soup/html5lib and Parsel/lxml. This compares saved
response extraction, not live Scrapy traversal, complete DOM equivalence or a
performance ranking. The same hand-written TSV remains the oracle for every
implementation. External Python dependencies are optional and isolated from the
normal test suite.

## Findings and limits

No parser or crawler-library implementation fix was required for these selected
pages. Utility authoring exposed two existing API requirements: managed pacing
needs an active crawl invocation, and attribute-equality selectors require quoted
values. The utility now uses registered routes and the documented selector form.
Failed exploratory attempts are not counted as accepted captures; the final
capture's completion record is retained.

This is a concrete four-page production-site acceptance milestone. It does not
close wider parser conformance, JavaScript-driven scraping, legacy encodings,
larger-workload memory/throughput comparison or public release acceptance. No
runtime performance improvement is claimed. Default public parser budgets are
unchanged; capture and transport bounds are explicit.

Validation is scoped to the new source/saved offline gate and its negative
control, the completed live run, optional saved-response comparisons, fixture and
source-coverage registration, documentation and independent review. No compiler,
VM, parser or crawler-library code changes, so existing implementation regressions
are reused instead of repeating a whole-project run.

Independent review verified the preserved hashes and hand-written fields, found no
blocking correctness issue, and requested the explicit distinction between robots
preparation and page-schedule bounds above.
