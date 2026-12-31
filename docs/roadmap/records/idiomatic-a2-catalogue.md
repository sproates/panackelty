# A2: catalogue collection

GI#310. Command, product and report contracts recorded before implementation.
Delivery takes effect on validated integration into `next`.

## Command and collection scope

`panack catalogue-collect CATEGORY URL --unit UNIT [--category CATEGORY URL ...]
[--concurrency 1..4] [--json]`

Default output is CSV; `--json` produces one version-1 report. There are at most
eight distinct category labels, each 1–32 ASCII letters/digits/underscore/hyphen.
The required unit is a caller-supplied 1–12 character label with the same alphabet.
It describes all prices; the tool does not infer currency or convert currencies.
All seeds must have the same scheme/host/port. No authentication, arbitrary-site
adapter or additional-origin option is part of this first application.

Listing pages discover `a.product[href]` and `a.next[href]`. Product pages require
exactly one `h1` and one `.price`. HTML text extraction decodes entities; trim only
ASCII surrounding whitespace. Names must be nonblank, at most 512 UTF-8 bytes,
and contain no controls except tab/newline/carriage return. Prices accept only
unsigned decimal notation: 1–9 integer digits, optionally a decimal point and
1–6 fractional digits. Leading zeroes are allowed. Currency symbols, signs,
exponents, grouping separators and nonfinite values are errors. Values remain
exact Rat numbers; output is canonical decimal without rounding.

Requested canonical URL plus category plus route determines processing identity.
Repeated links/fragments and pagination cycles are deduplicated within a category;
the same product in two categories yields two records. Redirect aliases are not
silently merged. Relative links resolve against the final response URL.

## Product and report contracts

A product has `category`, `url` (requested canonical URL), `final_url`, `name` and
exact numeric `price`. The report carries the common `unit`. Products sort by
category then requested URL, independent of completion order.

CSV has `category,url,final_url,name,unit,price` columns, every field quoted and
embedded quotes doubled; embedded newlines remain inside fields. It is raw data,
not spreadsheet-formula sanitisation. CSV stdout contains only the header/records.
A version-1 JSON summary goes to stderr, with `unit`, `complete`, product count,
`admitted`, `pending`, `duplicates`, `issues` and `scheduler_errors`.

JSON mode puts that summary and the full `products` array in one stdout object;
stderr is empty on a successfully rendered report. Each issue has `category`,
`url`, stable `code`, bounded `detail` and `incomplete`. Issues sort by category,
URL, code and detail; scheduler diagnostics sort as text. Normal completed runs
are deterministic. Admission numbers inside exceptional scheduler diagnostics
can reflect completion order and are not a stable product identity.

Malformed product records are omitted and reported, without cancelling unrelated
pages. Missing/invalid fields set findings but not incomplete coverage. Fetch,
HTTP, decode, parse, invalid-link and resource-limit failures make `complete=false`.
Robots denial and out-of-scope links are explicit policy skips, with findings.
Completion requires a successful drained scheduler, no pending registry work and
no incomplete issue. Valid records remain available in an incomplete report.

Exit 0: complete collection with no issues; 1: complete collection with findings;
2: command error; 3: incomplete collection or preparation failure; 4: report or
console output failure. All collection/rendering completes before the first output
byte. Console failure may leave partial output; it cannot be made transactional.

## Bounds and ownership

One managed origin, robots user agent Panackelty, 100 ms admission pacing, five
in-scope redirects, no automatic retries. Registry limit: 128 processing requests
including listings; up to 256 links per listing; 64 KiB response bodies, 8 KiB
headers, 1 MiB aggregate in-flight item budget; five-second fetch deadlines and 60-second scheduling deadline. Default
concurrency four, selectable 1–4. URLs/references are capped at 2048 UTF-8 bytes.
At most 1024 issues and 128 products; reaching an output bound fails delivery and
makes the scheduler incomplete. JSON/CSV report output is capped at 2 MiB.

Workers receive typed immutable page/context data and emit discoveries/products/
issues. Route handles stay with the serial orchestrator/sink. The sink owns
bounded collected state; the scheduler owns worker shutdown. No public worker API
or compiler/library change is needed for this application.

## Acceptance

Use an entirely local Panackelty HTTP fixture: multiple categories, shared products,
pagination cycles, duplicates, exact prices, missing/invalid fields, redirected
relative links, recovered markup, Unicode/quotes/newlines, robots and scope skips,
HTTP/UTF-8 failures, request/link/output limits and actual overlapping requests.
Compare source/saved and serial/concurrent reports with independent expectations.
Check CLI rejection before requests, complete/partial exit status, installed use
after distribution relocation, and the retained shared distribution preparation.
Focused application, workflow, inventory and documentation checks only. No full
verification, release assignment or website publication.

## GAP-009: per-origin pacing fairness

Observed during the maximum-capacity fixture at default concurrency four: 128
requests were admitted, none remained pending, 126 products were returned, three
new discoveries were correctly refused, and `/p/51` reported `crawl site deadline
expired`. Source inspection of `packages/crawl/src/site.panack:permit` confirms
that waiting retries admission without reserving a future slot. Later workers can
win while an earlier waiter reaches its unchanged five-second deadline. This is
observed pacing fairness risk, not evidence of lost records or incorrect export.
The underlying library is unchanged from the accepted `2396ee50` baseline.

Reproduction: run the local fixture from `tests/catalogue_collector.sh`, then
`catalogue-collect books BASE/capacity --unit GBP --json`. A particular timed-out
URL is scheduling-dependent; do not assert one fixed request always fails.
The same capacity acceptance runs serially and requires all 127 admitted product
records plus three capacity findings. Concurrent acceptance separately requires
exact serial parity, actual request overlap and all 24 products in the larger
workload. The failing concurrent-capacity observation remains credited evidence;
no deadline increase, hidden retry or claim of a pacing fix is made.

Classification: **Unclassified** for the first non-alpha release. Propose a separate
bounded fairness diagnosis if sustained same-origin concurrent collection is a
selected release scenario. A fix would need a fair admission contract, cancellation
and deadline tests, and sustained serial/concurrent acceptance without starving
waiters. This application reports the failure and supports serial execution; that
is not owner acceptance of the library limitation. No library change is selected
by this batch.

The four-worker findings stress case initially exceeded a 64 KiB aggregate
in-flight snapshot budget before reaching the 1024-finding application limit.
A 1 MiB budget accommodates simultaneous bounded page-derived items; the same
stress case now reaches the application limit and reports delivery failure.
Response/link/request/deadline bounds are unchanged.

Distribution preparation is one directly executable utility at
`examples/html/prepare_application.panack`, with an explicit application argument.
Both A1 and A2 commands/tests now use it; the superseded A1 helper is removed.
This avoids parent-directory imports that standalone source entry points reject.

## Delivery evidence

The complete local focused gate passed in 181.90 seconds with the existing compile
cache, including compilation, paced fixture crawling and installed preparation/
relocation. It retains independently checked source/saved and serial/concurrent
reports, actual overlap, 24-product concurrent and 127-product serial capacity
workloads, 1024 findings, malformed input, partial failures and installed named
use. Shared A1 preparation and refusal/cleanup checks pass. Workflow routing,
source layout, fixture inventory, documentation links and whitespace checks pass.
Exact-head Linux/macOS hosted evidence is attached to the delivery PR. These
results do not resolve GAP-009 or accept the whole examples programme.
