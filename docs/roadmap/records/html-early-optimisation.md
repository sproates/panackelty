# Early HTML parser optimisation

RM#191 / GI#789, 15 December 2026. The owner directed that optimisation start
now, alongside implementation, rather than waiting for final comparative
acceptance. This takes priority over the next paragraph/list recovery slice.

Performance investigation and optimisation remain active throughout parser and
crawler implementation. Each substantive slice checks relevant workloads; known
regressions receive prompt investigation. Final comparisons against other toolkits
remain an acceptance gate, but are not the starting point for optimisation.

## First finding: text sibling scans

Baseline `6822e123` searches backwards through the entire arena when storing a
new text node until it finds the previous child of the same parent. For a first
child, no such node exists, so each repeated paragraph scans all earlier sections.
This gives quadratic scan work on otherwise simple sibling pages.

Nodes are allocated after their parent. Entries at or before that parent cannot
be earlier children of it. Stop the search at parent + 1, retaining the old fallback
for a node without a parent. This preserves element barriers between text siblings
and late body text coalescing across comments outside the body. Removed visits
are no longer charged; allocation, actual visits and text-copy charges remain.
Logical work is an implementation resource bound, not a stable timing metric.

The generated structural suite now checks exact coalescing/parentage and linear
logical-work growth for 16/32/64 repeated sections. The same tests against the
baseline fail exactly the new scaling assertion, establishing sensitivity to the
removed scan. Full trees and parent/text fields are verified outside the timing
window in the saved-v10 profile. Recovery pages join balanced div/article pages
in the comparison.

Independent review approved the allocation invariant, sibling boundaries and work
accounting. The baseline control failed exactly one of fourteen groups, the new
scaling assertion; the optimised version passed all fourteen. The removed visits
for 512 sections are independently `sum(7 + 3i)` for i=0..511, or 396,032 visits.
Measured work falls by that exact amount in all three 512-section contexts.

## Paired measurements

Six saved-v10 samples per case were collected in ABBA order on the same Mac and
runtime. Source construction and complete parent/text validation are outside the
parse timer. Recovery pages also verify the expected diagnostic total. The
[raw samples](html-text-scan-profile.csv) retain timings, work and node counts.

| Context | Sections | Baseline ms | Optimised ms | Reduction |
| --- | ---: | ---: | ---: | ---: |
| div | 32 | 9.004 | 8.660 | 3.8% |
| div | 128 | 44.242 | 31.488 | 28.8% |
| div | 512 | 342.933 | 130.947 | 61.8% |
| article | 32 | 9.253 | 8.353 | 9.7% |
| article | 128 | 48.583 | 31.771 | 34.6% |
| article | 512 | 341.091 | 128.107 | 62.4% |
| recovery | 32 | 9.792 | 9.157 | 6.5% |
| recovery | 128 | 43.071 | 28.882 | 32.9% |
| recovery | 512 | 327.131 | 114.507 | 65.0% |

This fixes a pre-existing scaling cost found while investigating the recent
regressions. It does not establish the cause of PR #837's incremental overhead.
No measured case regressed in this comparison, and the optimisation is protected
by a deterministic work test rather than an unstable wall-time threshold.

## Acceptance and remaining work

Independent review approved the change. All ten retained HTML suites pass, including
source/verified saved execution, corpora and wrong-oracle controls. All 238 native
coverage assertions, 90 coverage-integrity tests and documentation checks pass.
The [fresh focused measurement](html-text-scan-coverage.json) records 66/67 functions
(one generated wrapper not emitted), 1,257/1,324 branch outcomes and two unavailable
lines across the five production modules. The complete native session is retained
locally in `build/html-scan-coverage`. Exact-head hosted checks gate integration.
This does not claim whole-process memory bounds, linear total runtime, or comparative
superiority. Text-copy rebuilding and unique-attribute lookup remain candidates
for early profiling; they are not postponed automatically until final acceptance.

No compiler/VM/bootstrap, public API, release allocation or website change is
selected. Programme weights remain 10/25/20/25/10/10, with provisional completion
70/40/10/0/10/10% and overall 21 points. This optimisation strengthens the parser
slice; it does not complete general parser or comparative acceptance. GI#833 stays
separate.
