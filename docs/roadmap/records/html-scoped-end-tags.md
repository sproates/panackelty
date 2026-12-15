# HTML structural end tags and EOF recovery

RM#191 / GI#789, 15 December 2026. This slice builds on `ee2c21e6` to recover
ordinary structural endings without inventing active-formatting reconstruction.

Container, pre/listing and ul/ol end tags find the nearest matching element in
HTML scope. An absent match emits UnexpectedEndTag and leaves the tree/stack
unchanged. A match generates the supported implied p/li endings, diagnoses an
intervening ordinary element, then pops through the matching ancestor. Existing
nodes retain their parentage; following content belongs to the remaining parent.
Matching the current node remains a direct path. Scope search and implied pops
consume work before changing the active stack.

Popping an active-formatting element is still Unsupported because later content
could require reconstruction. General p/li/generic end-tag rules, body-end
recovery, tables, forms, foreign content and fragments are outside this slice.
All scope-boundary elements other than html are currently rejected on insertion.
Structural end tags before the body remain explicitly Unsupported. Review found
that allowing them through the earlier insertion phases could wrongly relocate
subsequent head content. The guard precedes those transitions; full-document
regressions cover BeforeHtml, BeforeHead, InHead and AfterHead in both policies.

At EOF the existing tree is retained. One EofWithOpenElements diagnostic is
reported if any open element is outside the supported optional-ending set
(html/body/p/li). EOF needs no later formatting reconstruction, so existing
formatting nodes may remain in the final tree. Text-element EOF diagnostics
retain their earlier precedence. Strict mode stops at the first diagnostic;
permissive caps limit details, not the total. Positions use original input bytes.

The rules follow the structural end-tag and in-body EOF entries in the pinned
[WHATWG source](https://github.com/whatwg/html/blob/f63f8faa86838bae5fc2cc168a12023c89733354/source).

## Acceptance

Ten focused groups compare complete trees, every supported container, nearest
matches, absent targets, implied paragraph/list endings, tokenizer-before-tree
diagnostic order, caps, strict first-error positions, exact work/node bounds,
EOF trees and explicit formatting boundaries. The pinned tree adapter expands
from ten to sixteen cases by adding original cases 63–68, with all exclusions
accounted for and its wrong-oracle control retained. A saved-page example keeps
two links while reporting three recovery diagnostics.

All ten HTML suites passed, including source/saved-v10 examples and error paths,
retained corpora, generator checks and wrong-oracle controls. Fresh native coverage
passed 236 assertions: the five production modules measure 66/67 functions,
1,256/1,322 branch outcomes and 3,249/3,268 lines. Seventeen lines are uncovered
and two unavailable; the un-emitted generated `$default$text_part$8` wrapper
remains unavailable. [Measurement identities](html-end-coverage.json) bind source,
compiler, VM and session artifacts. All 90 coverage-integrity tests, documentation/
link checks and shell/diff checks passed. No whole-project local validation is
claimed under the isolated HTML route. Exact-head hosted checks remain the
integration gate.

Independent follow-up review approved the phase guard and all four pre-body
regressions. No remaining correctness blockers were reported.

## Performance disposition

The existing saved-v10 `html_page_profile.panack` driver compares baseline
`ee2c21e6` with this final implementation on the same Mac/runtime. Six samples
per case use ABBA order, with source construction and full result verification
outside the parse timer. [Raw samples](html-end-profile.csv) retain work and time.

| Container | Sections | Previous ms | Current ms |
| --- | ---: | ---: | ---: |
| div | 32 | 10.189 | 10.294 |
| div | 128 | 46.101 | 46.154 |
| div | 512 | 336.167 | 355.554 |
| article | 32 | 9.384 | 10.070 |
| article | 128 | 46.056 | 46.429 |
| article | 512 | 346.676 | 346.236 |

The 512-div case regresses by 19.388 ms (5.8%), and article-32 by 0.687 ms (7.3%).
These observed costs are not dismissed as noise; their causes are not isolated.
An earlier larger small-div overhead was reduced by retaining the direct matching
close path. Independent review approved accepting the remaining measured costs
for this bounded recovery slice. The parser implementation owner retains structural
scaling for comparative acceptance: profile representative depth/sibling mixes and
recovery frequency before offline-toolkit acceptance. This does not settle wider
parser performance or claim parity with other toolkits.

This is intermediate internal work, with no release allocation or website change.
Programme weights remain 10/25/20/25/10/10. On validated integration, provisional
completion estimates become 70/40/10/0/10/10% for design/parser/queries/crawler/
applications/comparative acceptance: 21 points, up from 19.75. The parser increase
from 35% to 40% reflects the combined delivery of attribute recovery, ordinary page
structure and scoped endings/EOF, rather than assertion counts. No whole weighted
area has final acceptance; the scope denominator and all other estimates are unchanged.
Public representation, queries, crawling and comparative acceptance remain ahead;
GI#833's independent global coverage gap remains open.
