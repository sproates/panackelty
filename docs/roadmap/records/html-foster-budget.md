# Closing the recorded fostered-table work-budget breach

RM#191 / GI#789, 18 December 2026. Delivery takes effect on validated integration
into `next`. This closes the specific 512-row parser-side budget issue retained
in the programme summary; it does not establish general parser scaling or
comparative acceptance.

## Reproduction and fix

The current baseline, `f802afcf`, consumes 27,821,407 work units for the retained
512-row fixture. This reproduces the earlier 27,811,095-unit observation with
later parser changes, still above the example allowance of 16,777,216. The input
repeats `<tr>x<td>y` inside a table. Recovery moves the misplaced `x` text before
the table and preserves the rows and cells in their expected order.

The final topology materialisation step maintained a growing original-ID to
output-position map, even though its input had already been validated and walked
in preorder. That repeated map work was unnecessary. A node's parent must be on
the previous output node's ancestor chain. The implementation now follows that
chain and checks the original parent ID and depth before emitting the remapped
parent position. Each completed branch is climbed once; output parents point
backwards, so the new lookup cannot cycle.

Forest validation, detached-component checking, depth enforcement and traversal
remain unchanged. Every inspected ancestor is charged, and existing output-copy
charges are retained. No work or other resource limit is raised. Other traversal
and assembly costs remain quadratic in the accounting model; this is a bounded
fix, not an overall linear-complexity claim.

## Evidence

The [raw samples](html-foster-budget.csv) use saved v10 on the same local VM,
with compilation and input construction outside timing. Baseline and candidate
were run sequentially, with three samples per size; other host activity was
uncontrolled. The complete expected tree, source offsets and diagnostic count
are checked outside timing. These small samples are regression evidence, not a
statistical throughput claim.

| Rows | Baseline work | Candidate work | Baseline median | Candidate median |
| --- | ---: | ---: | ---: | ---: |
| 32 | 356,809 | 291,488 | 28.269 ms | 27.262 ms |
| 128 | 2,558,893 | 1,635,332 | 97.131 ms | 97.817 ms |
| 512 | 27,821,407 | 13,511,606 | 477.793 ms | 467.996 ms |

The largest case now fits the unchanged 16,777,216 allowance. Work accounting
falls by about 51%; elapsed time stays similar. These quantities are distinct.
The profile regression now runs under that allowance instead of a billion-unit
measurement allowance. It also requires exact-work success with an identical
document and a WorkLimit failure with one unit less.

Independent review found no blocking algorithm defect and requested an independent
charge assertion. The six-node topology sample now checks 48 output-copy units
plus eight ancestor inspections, in addition to its existing exact/one-short
limits. Its separately calculated one-node total changes from 42 to 30.

Focused validation covers topology moves, detached/corrupt trees and budgets;
source/saved recovery and profile oracles; pinned document, template and fragment
trees; and documentation/inventory checks. Compiler, VM, tokenizer-only and crawler
validation are not repeated for this isolated materialisation change.

## Programme and publication

The separate recovered-tree query-preparation defect was fixed in
[PR #876](https://github.com/sproates/panackelty/pull/876). This change closes the
parser-side foster fixture's recorded breach. Broader conformance, practical
applications and comparison with Beautiful Soup/Scrapy remain open.

No public API, supported HTML rule or published release changes. The fix belongs
with the eventual HTML package release; no current website or article correction
is needed because alpha.16 does not include the package.
