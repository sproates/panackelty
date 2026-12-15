# Ordinary inline elements and dialog search recovery

RM#191 / GI#789, 15 December 2026. Baseline `37814a3b` (PR#844).

## Behaviour and review

The internal parser admits twenty ordinary inline elements: abbr, bdi, bdo,
cite, data, dfn, kbd, mark, q, samp, sub, sup, time, var, ins, del, label,
output, meter and progress. They retain attributes, nested text and links using
generic in-body insertion and end-tag recovery. They are not active-formatting
entries or special search barriers. Paragraph closure can search through them;
list and definition starts can close ordinary descendants with diagnostics.
Exact-name matching, special barriers and explicit formatting-reconstruction
limits remain. Unsupported block insertion beneath these inline parents still
fails rather than returning an incorrect tree.

Independent classification review found a pre-existing dialog barrier defect.
Dialog has paragraph-closing start and structural-end rules, but is absent from
HTML's special category. Treating every container as special incorrectly nested
a new li/dd/dt beneath dialog instead of closing its earlier item. The special
classification now excludes dialog, while its start/end rules remain unchanged.
The distinction was verified against the [HTML parsing categories](https://html.spec.whatwg.org/multipage/parsing.html#special)
and [in-body rules](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inbody).

The review supports the corrected classification, paragraph-search invariant and
factored block-start predicate. The private flow predicate now also recognises
li, without changing accepted parents: the insertion gate already handles li
first. Full formatting reconstruction, tables, foreign content, fragments and
public handles remain separate work. The future crawler is still independent of
this pure parsing component.

## Focused validation

The end-tag suite grows from 52 to 60 groups. Generated matrices exercise all
twenty names: attributes and Unicode text, same-name nesting, ordinary closure
in both directions, special barriers, missing targets, paragraph/list/definition
recovery, pre-body and formatting rejection, exact work/node/depth limits and
original offsets. Three complete-tree regressions cover dialog's li/dd/dt search
behaviour; existing dialog paragraph/start/end matrices remain.

The trip-notes extraction fixture retains links with mark/sup and kbd descendants,
alongside time, abbreviation, inserted/deleted text and data markup. The family
depth profile expands to 54 samples through depth 128, adding abbr/time/progress
to heading/dt/dd workloads and checking every ancestor and final text outside the
timer. Retained upstream corpora remain unchanged; no extra upstream conformance
passes are claimed from the manually generated cases.

All 298 native assertions and 90 coverage-integrity tests pass. The
[six-module evidence](html-inline-coverage.json) records 75/76 functions (one
un-emitted generated wrapper), 1,448/1,520 branch outcomes and 3,364/3,385 lines
(19 zero, two unavailable). Full session artifacts remain in
`build/html-inline-coverage`; published whole-project coverage is unchanged.
All ten suites pass, including complete example/error paths, source/saved
execution, retained corpora, generator consistency and wrong-oracle controls.
All 54 source/saved family-depth samples agree on trees, counts and work.
Documentation, affected shell syntax and diff checks pass. Independent final
review supports the bounded performance disposition; exact-head hosted checks
remain the integration gate. Compiler,
VM and bootstrap inputs are unchanged; this isolated component uses focused
local validation and the existing exact-head hosted integration gate.

## Early performance work

The first implementation used twenty name comparisons on paths reached by common
existing elements. Initial ordinary128 timings were 5.9–8.6% slower and merge512
timings 6.5–9.0% slower than the baseline. Grouping by first character reduced
some merge costs but did not consistently improve ordinary pages. The final
candidate also separates the block-start predicate from phrasing classification:
it avoids checking the enlarged inline family twice merely to identify a block.
Exact whole-name checks remain after the first-character dispatch.

The [raw evidence](html-inline-profile.csv) retains the initial linear and grouped
trials, both early factored-candidate cohorts and the final confirmation. Large
workloads show why a single cohort cannot establish a speedup:

| Workload, size 512 | Factored first | Factored repeat | Confirmation |
| --- | ---: | ---: | ---: |
| div page | -7.7% | +6.6% | +1.7% |
| article page | +2.1% | -2.5% | +0.3% |
| recovery page | +5.7% | +0.8% | -0.4% |
| inline page | not measured | not measured | -1.4% |
| list merge | -9.3% | +10.4% | -5.9% |
| late-body merge | -11.0% | +8.9% | -1.5% |
| many-edits merge | -6.6% | -2.9% | -4.1% |

Smaller final-candidate results are also mixed: the repeat article32 reading is
+16.9%, while the confirmation is -5.5%. Confirmation ordinary/inline32–128
results range from -12.1% to +0.9%; merge32–128 ranges from -9.3% to +3.1%.
The confirmation is encouraging, but does not replace the slower observations
or establish background noise as their cause. Neither first-character grouping
nor fewer predicate calls alone proves a timing improvement. The accepted
bounded feature trade-off has independent review support. The parser implementation
owner retains these controls for the next recovery slice;
general performance and comparative acceptance remain open.

The confirmation adds a pre-existing span/anchor workload to check inline-heavy
pages, verifying each attribute, parent and text node outside timing. Earlier
ordinary cohorts have identical timed workloads but the baseline driver retains
its earlier unused depth-family list. Confirmation rebuilds the baseline from
the final expanded driver, differing only in the document import. Measurement
runs finish before or start after local validation, with no overlapping task
compilations. Complete comparison sources are removed after measurement.
All 36 source/saved results from the expanded ordinary/inline driver agree on
counts and work, with its full tree/attribute assertions passing in both modes.

Measurements use this arm64 Mac, macOS 26.5 and the unchanged v10 compiler/VM.
Each cohort has six samples per workload in baseline/current/current/baseline
order. Construction and full tree verification are untimed. Desktop background
activity and thermal state are uncontrolled. Baseline production modules are copied
from `37814a3b` into an ignored directory in this checkout, changing only the
driver import. Compile with `PANACKELTY_BOOTSTRAP_ROOT=$PWD`, verify saved files
with `./panack-vm check`, and execute with `./bin/panack run`. Drivers are
`tests/html_page_profile.panack` and `tests/html_merge_profile.panack`.

## Programme position

Weights remain design 10, parser 25, queries 20, crawler 25, applications/docs 10
and comparative acceptance 10. Completion remains 70%, 45%, 10%, 0%, 10% and 10%:
22.25 points, about 22% overall. No whole area is accepted and the denominator
is unchanged. These additional element families do not justify a new coarse
programme estimate by themselves. GI#833 remains separate. No release allocation,
stable installed API or website publication changes.

Next: active-formatting representation and reconstruction, with bounded work,
complete-tree tests and early performance controls. Broader tree repair, public
navigation/selectors and crawler implementation remain ahead.
