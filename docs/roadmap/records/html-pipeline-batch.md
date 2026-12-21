# First HTML pipeline improvement batch

RM#191 / GI#789, 18 December 2026. The owner reduced the first batch to two
active hours, including implementation, local checks, review and corrections.
Work started at 12:10:15 CET. No second batch is automatically authorised.
This follows the [pipeline design](html-pipeline-design.md) and
[bounded diagnosis](html-performance-diagnosis.md).

## Retained implementation

Ordinary text is scanned into runs and decoded/appended once per run. The scanner
charges as it advances and checks output allowance at each character boundary;
copy work is checked before slicing. Delimiters, references, CR/CRLF, null recovery
and diagnostic-producing attribute characters return to the existing paths.
An incremental run length removes the per-character rational distance conversion
without requiring a compiler change. The general distance helper remains unchanged.

Prepared navigation now opens/closes canonical nodes with a persistent linked
stack and writes each completed Links record once in postorder. Canonical preorder
and parent validation happen first. On closure, the next canonical node determines
the next sibling only when it has the same parent; first/last child and previous
sibling come from the open parent state. Template content is a separate navigation
root and is excluded from its owner's ordinary child list. Deep input does not
create document-depth function calls or repeatedly copied array stacks.

The construction store rejects duplicate/out-of-range indices, incomplete stores,
node-limit excess and insufficient work, including an already over-budget incoming
counter. It uses the existing bounded 32-way paged maps. Each node is inserted once,
with page lookups/copies charged. The stack has at most one frame per open node;
completed frames are released as the parent resumes. Storage remains bounded by
the accepted node count. Path copying remains O(log base 32 N), with at most 32
entries per copied page. This is narrower than the proposed bottom-up whole-page
builder: it removes repeated record rewrites but retains one persistent insertion
path per node. No whole-tree growing flat map or uncharged buffer was introduced.

Single-compound selectors call the matcher directly without constructing ancestor
search state. Exact equal names skip byte-by-byte case folding; differing HTML
names retain ASCII-insensitive matching and foreign names remain case-sensitive.
The normal selector compiler, syntax checks, scopes, limits and public string API
remain. Public compiled selectors and caching are not part of this batch.

## Evidence and review

The complete results and review are recorded below. The baseline is
`247bd77aea2e45dcefb66b2db2d2d017c5c75378`; compiler, VM and bytecode format stay
unchanged. No lifecycle/crawler acceptance or release publication is implied.

## Matched complete-extraction results

All eight workloads produced their independent exact rows for baseline, candidate,
three Beautiful Soup backends and Parsel. Every deliberate wrong-oracle invocation
failed, including each external backend. Medians below exclude warm-up. Each sample
has its own Panackelty function frame; document and rows survive through its final
timestamp and are released before the next call. Python holds/releases the same
objects across the same boundary. These are latency results, not lifecycle results.

| Workload | Baseline ms | Candidate ms | Reduction | BS html.parser ms | BS lxml ms | BS html5lib ms | Parsel/lxml ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 128 | 253.784 | 190.846 | 24.8% | 5.142 | 4.414 | 10.615 | 1.761 |
| 512 | 1112.151 | 788.588 | 29.1% | 20.512 | 17.503 | 42.664 | 7.214 |
| 1024 | 2224.076 | 1599.238 | 28.1% | 41.460 | 34.919 | 84.931 | 14.160 |
| long | 1757.148 | 443.677 | 74.8% | 5.523 | 4.610 | 14.046 | 1.925 |
| python-appetite | 275.768 | 121.272 | 56.0% | 1.913 | 1.453 | 4.235 | 0.220 |
| python-interpreter | 429.252 | 220.912 | 48.5% | 3.483 | 2.734 | 7.457 | 0.293 |
| w3c-uri | 273.166 | 85.158 | 68.8% | 1.035 | 0.828 | 2.413 | 0.120 |
| rfc2606 | 143.400 | 50.076 | 65.1% | 0.562 | 0.472 | 1.348 | 0.094 |

The catalogue's public parse/preparation median falls from 1,986.9 to 1,386.9 ms;
query/extraction falls from 240.4 to 213.1 ms. Long-text parse/preparation falls
from 1,727.7 to 416.1 ms. Every measured stage median improves, so the 10% stage
regression guard is not triggered. Stage medians need not sum to total medians.
These observations support run batching and reduced preparation reconstruction,
but this combined batch does not assign a measured gain to each individual change.

The recommended target is **missed**: the 1,024-card candidate remains about
45.8 times the fastest Beautiful Soup median, versus a target of at most twice.
Long text and real pages also remain substantially outside that target. Useful
library gains do not establish performance acceptance, and no next batch is started.

### Variability and limits

The initial six-sample cohorts were run serially in baseline/candidate/candidate/
baseline order. External backend order reverses in the second process round.
One confirmation was performed for the cohorts with max/min above 1.20; RFC2606's
Panackelty pair was repeated together. No ratio was within 10% of the acceptance
threshold. Confirmed cohorts use pooled twelve-sample medians; other cohorts use six.

Spread remains above 1.20 for Beautiful Soup html.parser at 512 cards; all external
backends on python-appetite; Parsel on python-interpreter and W3C; and every RFC2606
cohort except html5lib. Those precise comparisons remain inconclusive under the
chosen variability rule. In particular, RFC2606's reported reduction is descriptive,
not a stable acceptance result. The stable catalogue and long-text cohorts already
establish the target miss. No further sampling is authorised by this batch.

The pooled-range rule cannot erase an earlier outlier: adding samples cannot shrink
an existing min/max range. This conservative protocol limitation is recorded rather
than changing the rule after seeing results. Any future protocol change needs an
explicit decision before new measurements.

One confirmation-driver invocation rejected a misparsed case name before timing.
Its empty output was excluded; already completed valid confirmations were retained,
and only the unrun confirmations resumed after correcting the driver. No valid
sample was discarded or replaced. The maintained comparison program was unchanged.

Whole-process peak RSS is retained separately in the
[reproduction evidence](html-pipeline-batch-evidence.md): the maximum observed
across these processes was 31.25 MiB for baseline and 30.91 MiB for candidate.
It includes fixture
setup and does not prove the proposed repeated-lifetime or retained-output memory
criteria. Lifecycle, crawler throughput and their memory gates were not run because
the standalone target was not reached. Performance and release acceptance stay open.

## Validation and independent review

The 562 existing combined HTML assertions pass in source and verified saved v10,
including recovered/canonical trees, templates/fragments, deep trees and sibling
links across 32/1,024-slot boundaries. Five new focused assertions cover mixed text
and attributes, strict offsets, exact/one-short and early work/output limits,
postorder construction, duplicate/hole/out-of-range rejection and page growth.
They pass in both forms. The upstream text (14), attribute (290) and script (22)
accepted cases also pass in both forms. Their original inapplicable/out-of-scope
cases remain explicitly excluded. Documentation/local links and whitespace pass.
No compiler/runtime or whole-project validation was needed for these library changes.

Independent review caught an already-over-budget constructor entry and the benchmark
loop-local lifetime issue. Both were corrected and checked before final measurement.
The review confirmed that the completed-record builder is narrower than a bottom-up
whole-page implementation. Final review independently recomputed medians, sample
counts and spreads, checked the source/saved results and approved the retained code
and interpretation without remaining correctness blockers. Approval covers the
improvement, not performance/lifecycle/crawler acceptance.

## Effort and next decision

Charge 30 active minutes conservatively (rounded up) for implementation, focused
validation, measurements, review/corrections, records and integration bookkeeping.
This is within the owner’s two-hour cap; hosted integration waiting is separate.
The first implementation batch is complete. No second batch is automatically
authorised, and unused time does not start another optimisation hypothesis.

The remaining catalogue cost is mostly public parsing/preparation (1.39 seconds),
with another 0.21 seconds in query/extraction. The byte-heavy path improved strongly,
but short markup/attribute processing, persistent preparation paths and repeated
query compilation remain candidates rather than separately measured causes. The
next owner decision is whether to fund a specifically scoped second batch, change
architecture, revise release scope or defer acceptance. The evidence does not
justify promising that another small library batch will reach the 2x target.
