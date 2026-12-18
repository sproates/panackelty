# HTML pipeline improvement proposal

RM#191 / GI#789, 18 December 2026. Phase 2 of the
[performance recovery plan](html-performance-plan.md). **Proposed, awaiting owner
agreement.** This records the design, targets and effort limit before implementation.
The [bounded diagnosis](html-performance-diagnosis.md) is complete; no additional
performance experiment or production change is part of this design task.

## Decision proposed

Approve one library pipeline batch, capped at six active engineering hours,
including harness changes, focused checks, review and corrections. Reserve a
second batch of at most four hours only for a subsequent explicit decision.
Cap final crawler/lifecycle acceptance at two hours. Hosted queue time is recorded
separately; local testing and investigation count. These allowances persist across
turns. Stop earlier if the design cannot preserve a contract or the target becomes
implausible within this scope. Ten implementation hours is a ceiling, not a promise
that two batches will be necessary or sufficient.

Recommend complete extraction within **2 times each Beautiful Soup backend** on
every frozen workload, with each backend reported separately. Equivalently, the
fastest correct Beautiful Soup backend sets the binding threshold for that
workload. Parsel remains a separately reported stretch comparator. This gives
“comparable” a useful meaning without quietly choosing the slowest implementation.
The user still decides final acceptance.

This is ambitious. Historical observations imply roughly 33-fold improvement on
the 1,024-card case and 160-fold on W3C to reach twice the fastest Beautiful Soup
time. Those ratios are illustrative because the old lifecycle boundaries differ.
The design identifies removable work across all stages but does not establish that
library changes alone can deliver those factors. The six-hour batch buys a bounded
attempt with a clear stop, not a forecast of success.

An alternative, requiring explicit agreement, is 2 times html5lib for HTML5-oriented
workloads while reporting the gaps to html.parser and lxml prominently. That is a
weaker target, not interchangeable with the recommendation. A percentage gain
such as 50% is useful evidence but is not performance acceptance.

## One coherent library batch

The public string-selector API, opaque handles, document ownership and default
limits stay in place. No hidden process-wide cache, native HTML implementation,
compiler change, bytecode change or allocator rewrite is included.

### Text: build ordinary runs once

In `document.panack`, `text_part` currently slices/decodes ordinary characters and
calls `append_text` for each one. Scan a maximal unchanged run, then slice/decode
and append it once. End the run before the active delimiter, CR, a reference opener
when references are enabled, a recoverable null, or an unquoted-attribute character
requiring a diagnostic. Respect the caller's `until` boundary and UTF-8 character
boundaries. Use the existing slow path at each semantic boundary, then resume runs.

CR/CRLF normalisation, entity recovery, null handling, strict-mode error ordering,
source offsets and diagnostic truncation retain their existing behaviour. A run
scanner must not skip invalid-input diagnostics handled elsewhere. Attribute text,
raw text and ordinary text keep their distinct flags. Empty and non-ASCII runs
need explicit coverage; this must not become an ASCII-only correctness shortcut.

Charge scanning as it advances, before examining the next character, or bound the
scan in advance to a span fully covered by the remaining work allowance. Never
scan an arbitrarily long run and charge only afterwards. Preserve cancellation
opportunities and the earliest disallowed position, including a limit inside a
multibyte character. Charge copying and builder merges for work actually performed.
Check remaining work/output allowances before allocating a run. Preserve bounded failure
positions, and test exact/one-short limits for the new operation schedule. Previous
work totals may decrease because operations disappear; changing the numerical
limit or suppressing accounting is forbidden. Use the existing guarded Nat
subtraction idiom for nonnegative distances, avoiding the current `/ 1` Rat detour.

Keep the balanced text builder for combining transformed pieces. Do not replace it
with an unbounded flat append loop. The intended gain is fewer decoded slices,
Result/record constructions and builder updates per ordinary run.

### Preparation: emit completed navigation records in bulk

`query.link_tree` still updates parent and previous-sibling records for each child
through persistent paged maps. Replace this repeated reconstruction with a bounded
preorder builder after the existing canonical-order validation/remapping.

Use depth-bounded open-parent state to discover sibling groups and subtree ends.
Record each node's parent, previous/next sibling and first/last child as scalar
metadata, then emit its final Links value once. Construct leaf pages of at most
32 entries and combine pages bottom-up, rather than inserting and rewriting a
full record through the paged tree for each relationship. The implementation must
show how pending metadata is stored without quadratic whole-array copying: bounded
pages and balanced concatenation, with every page/copy charged. A whole-tree mutable
buffer requiring new language/runtime support is outside this batch.

Each canonical node is opened and closed once. Working metadata is bounded by the
node/storage limit and stack depth; final navigation remains bounded indexed access.
Templates form separate navigation roots. TemplateContent, detached roots, fragment
roots and recovered/reordered trees must not gain cross-root sibling/parent links.
The root's first/last links and a sibling's next link are finalised on closure or
arrival of the next sibling, not guessed from adjacent indices. Preserve defensive
validation for internal forged trees.

Before implementing, write down the builder invariants and worst-case storage/work
bound from the selected page representation. If this cannot be expressed using
existing bounded library structures within the allocation below, stop and report
that design failure. Do not quietly substitute a runtime side quest.

### Query/extraction: avoid generic machinery for simple selectors

`prepared_select` currently recompiles the selector on each call, and `chain`
allocates a pending search even for a single compound. Keep the string API and
normal syntax/error checks. Add a single-compound execution path that calls the
compound matcher directly, retaining scope, namespace/case rules, result order,
limits and first-match behaviour. Compile tag/id/class/attribute compounds into
compact validated plans without unnecessary ancestor-search state. Complex groups
and combinators retain the existing general path.

Remove repeated encoding/name preparation within a single query where a bounded
local value can be shared. Use existing balanced result materialisation instead
of repeated growing-array copies. This improves ordinary calls made by existing
programs; benchmark programs must not switch to an undocumented compiled-plan API
or hoist work that users still pay. Reusable public selectors are a separate API
decision, not a hidden dependency of this target.

Selector compilation may remain material. No measured percentage is assigned to
this change because the diagnosis did not isolate it. Its benefit must appear in
the unchanged public workload; parser gains cannot conceal a query regression.

## Workloads and timing contract

Freeze this set before the candidate is built:

| Workload | Input and exact output |
| --- | --- |
| Catalogue 128, 512, 1,024 cards | Existing extraction-profile generator; four fields for every card in order |
| Long text, 128 cards | Archived E2 source: 125,785 bytes; all four fields, including padding |
| Four pinned real pages | Existing real-site fixture SHA256SUMS and expected.tsv; title, heading, selected href and resolved URL, including absent title |

This is eight workloads. Existing malformed/tree/template/budget cases remain
correctness gates, not silently added timing cases. Wrong-oracle controls must fail.
Use identical input bytes, output fields, ordering and URL-resolution work for
Panackelty, Beautiful Soup html.parser/lxml/html5lib and Parsel/lxml. If a backend
cannot produce the independent oracle, report it as non-comparable for that case;
do not remove a failed Panackelty case or change the oracle to agree with it.
At least one Beautiful Soup backend must match each workload's oracle. If none
does, that workload is unresolved and requires an owner decision; an empty set
of comparators never passes. Preserve every exclusion and its differing output.

Compile once before timing, with an ordinary optimised VM and saved v10 bytecode.
The product baseline for stage and memory gates is
`247bd77aea2e45dcefb66b2db2d2d017c5c75378`, as in the recovery plan; run it with
the aligned harness, rather than treating old cleanup-excluding results as gates.
Pin machine, compiler/VM/source identities and external dependencies. No network
fetch, fixture generation, file reading, expected-output construction or compilation
is inside timing. Query parsing, document construction, extraction and row creation
are inside timing. Retain document and results through the end timestamp in every
implementation, then verify the rows and release both. In Python, return/hold the
document as well as the rows so reference-count cleanup cannot slip inside one
backend's interval. Run explicit cyclic collection after release outside this
latency interval. Lifecycle cost is measured separately below.

Run baseline/candidate/candidate/baseline, with one checked warm-up and three
measured samples per process, six measured samples per cohort. External backends
use two processes of the same shape on the same machine/session, with backend order
reversed for the second round. Run serially after correctness checks finish.
For each workload use the median of six complete latencies and publish all samples,
range and per-stage times. Do not sum stage medians.

A latency pass requires candidate median / backend median <= 2 for every comparable
Beautiful Soup backend on every workload. Also require no stage median to regress
more than 10% against the frozen product baseline under this same harness. Repeat
the affected complete cohort once only if max/min exceeds 1.20 or a binding ratio
is within 10% of its threshold. Pool both rounds, use the median of 12, and require
the same threshold. Continued >20% spread is inconclusive, not a pass. Retain
unchanged evidence; there is one final matrix per implementation batch, not one
matrix per helper. A process has a 120-second execution deadline; a timeout fails
the workload rather than extending it automatically.

## Lifecycle, memory and crawler acceptance

After the standalone target passes, or the owner explicitly accepts a trade-off,
run one final acceptance batch. Do not infer memory behaviour from peak RSS alone.

Standalone lifecycle: one process per backend repeatedly parses/extracts/releases
the 1,024-card input. Warm up 20 cycles, then measure 100 cycles in five blocks of
20. Time the entire block, including document/result release and Python cyclic
collection at each block boundary. Retain no document between cycles. A second
mode retains the exact rows for each cycle until the block ends, then releases them.
Check every row in both modes. Report cycles/second and sampled RSS at each settled
block boundary, with a separate whole-process peak. This is deliberately a defined
batch lifecycle, not a claim about every garbage-collector policy.

Lifecycle throughput is 100 cycles divided by the sum of the five measured block
durations, separately per mode/backend. Require candidate/backend throughput >=0.5
for each comparable Beautiful Soup backend. Each complete lifecycle process has
a 360-second deadline, including warm-up; a timeout is a miss. Repeat an affected
mode/backend cohort once if block-duration max/min exceeds 1.20 or a throughput
ratio is within 10% of 0.5. Pool both rounds as 200 cycles divided by their summed
time. Continued >20% block-duration spread is inconclusive. Apply memory gates to
every round, not averaged memory. No additional repeats are permitted.

Proposed memory gates in both modes: peak RSS <=128 MiB and <=1.25 times the
baseline using the same harness; final settled RSS <= first measured block's
settled RSS +8 MiB; no block's settled RSS may exceed that first value by >8 MiB.
Require lifecycle throughput >= half each comparable Beautiful Soup backend.
These memory numbers are engineering budgets proposed for this bounded fixture,
not established measurements or universal limits. Retained-row memory is included.

Crawler fixture: serve 256 unique catalogue pages, each with 128 cards and links
to the next two pages (where present), from one local Panackelty server. One seed,
exactly 256 successful unique page fetches and 32,768 extracted records, zero
unexpected failures or duplicates. Keep all traffic local. Run concurrency 1 and 4,
with request-start spacing 0 ms and 10 ms per origin, making four fixed cohorts.
Disable automatic throttling/retries in both crawlers; no redirects or robots fetch
is timed in this success-throughput fixture. Existing retry/robots/redirect tests
remain correctness evidence. Identical User-Agent, response bytes and output work;
use a count/check sink with bounded buffering, then a retained-row mode which holds
all rows until completion and releases them. Check records by the independent
page/card key and exact fields, allowing concurrency to change delivery order.
Reject missing, duplicate or unexpected keys, not just an incorrect total.
Match Scrapy's duplicate filtering,
concurrency, pacing and sink behaviour explicitly; unmatched semantics invalidate
the cohort rather than justify a favourable ratio.

Deterministic fixture specification: reuse the 128-card extraction-profile body,
with page identity added to each record key. Serve page numbers 0 through 255 at
`/catalogue/N.html` (decimal N, no leading zeroes). Append a `nav` containing only
the next one/two catalogue anchors in ascending order, class `next-page`; omit
out-of-range anchors. Discover only `nav a.next-page`, resolving against the page
URL, so product-detail anchors never enter the frontier. Seed page 0 and admit
discovered links in source order; concurrency may alter subsequent completion and
admission interleaving. Use origin/path identity with identical duplicate handling.
The server returns static UTF-8 bytes, HTTP 200, fixed Content-Length, no compression,
no artificial delay and identical connection policy for both clients. Freeze the
generated response hashes, generator revision, server version/options and complete
independent key/field oracle at the one-hour harness checkpoint, before candidate
timing. A fixture change afterwards invalidates both sides' affected measurements.

Measure from seed admission to final acknowledged sink completion and teardown,
including worker/session shutdown and output release. Server startup is excluded.
Use one warm-up plus three measured crawls per cohort/mode/backend. Report median
pages/second and records/second, client peak/settled RSS, server CPU and observed
request timestamps. Target >= half Scrapy throughput in every matched cohort;
Panackelty concurrency 4 must not be >10% slower than concurrency 1 at the same
pacing. No multicore speedup is promised on a network-paced workload. Pacing must
never start requests earlier than configured (allow 1 ms measurement resolution).

For each crawl cohort/mode, use median elapsed time and derive throughput from
the fixed page/record count. Repeat both clients' affected cohort once if elapsed
max/min exceeds 1.20 or either acceptance ratio is within 10% of its threshold.
Pool the six measured crawls and use their median. Continued >20% elapsed spread
is inconclusive. Apply memory/correctness/pacing gates to every run. No further
repeats are allowed; inconclusive evidence remains unaccepted at the effort cap.

Crawler memory: peak client RSS <=256 MiB in streaming mode and <=512 MiB retaining
all rows; after shutdown/release, RSS <= post-warm-up settled RSS +16 MiB across
three measured crawls in the same process. Report server memory separately. Each
crawl has a 120-second deadline. Scrapy results are reported with the same client
boundaries, not combined with server memory. These are proposed acceptance budgets;
exceeding one means a miss, not an automatic allowance increase.

Reuse one event loop/reactor per client process for its successive crawl sessions;
do not require restarting a stopped reactor. A settled sample follows completed
session teardown, output release and explicit Python collection, with no active
requests. Collect RSS externally at these signalled boundaries using the same
OS facility for every client. Record resolution and units. Process startup is
outside the timed crawl, but worker startup after admission is included.

## Effort, checkpoints and validation

| First batch allocation | Maximum active time |
| --- | ---: |
| Builder invariants, harness/lifecycle alignment and baseline preparation | 1 hour |
| Run-based text and arithmetic changes | 1.5 hours |
| Bulk preparation and bounded query improvements | 2 hours |
| Focused correctness, final standalone matrix, independent review/corrections | 1.5 hours |
| Total | 6 hours |

Use these as a time cap, not pressure to omit checks. Record time at each checkpoint;
if validation/review needs the remainder, reduce implementation scope and report
incompleteness. Stop at the one-hour checkpoint if the representation, accounting
or harness cannot be made concrete. No fresh exploratory benchmark is permitted
before that approved implementation work; the three diagnosis slots remain used.

A first-batch target miss ends at an owner decision even if improvements are large.
Present exact remaining stage costs and whether a second batch can plausibly close
the gap. The optional four-hour batch requires explicit scope and hypothesis before
starting; it cannot automatically become a compiler/VM investigation. Final
acceptance has a separate two-hour active cap. At either cap, preserve evidence,
state unfinished checks and stop. Queue waits never justify extra implementation.

The bulk-builder representation and its invariants are first-hour deliverables,
not a claim of an already validated algorithm. Unsuccessful representation work
counts against the six-hour cap just like successful code.

Validate changed text/recovery paths, strict/permissive errors and offsets, work
and output exact/one-short boundaries, deep/wide/32-slot/1,024-slot navigation,
canonical reorder/fostered nodes, template and fragment isolation, simple/general
selector equivalence, namespace and escaped-identifier cases, public lifetime
behaviour and complete examples. Use source and verified saved bytecode for the
affected checks. Reuse unrelated passing compiler/VM and transport evidence; no
whole-project validation is proposed for library-only changes. Review the final
code and interpretation independently, address findings within the cap, and retain
normal exact-head integration gates.

## Approval record

Independent review approved this proposal after corrections to incremental scan
accounting, lifecycle statistics/deadlines/variability, minimum comparator coverage
and the deterministic crawler fixture. The review confirmed the effort stops and
the distinction between measured evidence and unproven implementation hypotheses.
No implementation or new benchmark was performed during design.

Pending: owner choice of recommended or alternative latency target; the complete
memory/lifecycle/crawl contract above; six-hour first batch, conditional four-hour
second batch and two-hour final acceptance cap. Approval of this design document's
publication is not implementation or performance acceptance. Release scope,
broader conformance and website publication remain separately tracked.
