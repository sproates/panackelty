# Deferred HTML text updates

RM#191 / GI#789, 15 December 2026. Early parser optimisation continues from
baseline `e4bac699`, after attribute indexing.

## Behaviour and resource accounting

Coalescing text previously rebuilt the whole node array on every merge. The
parser now stores pending text by node index and applies those updates in one
final pass. Parent links, node indices and all metadata remain authoritative;
internal text readers must consult pending edits until finalisation. The current
parser only reads arena text during merging, and that path uses the latest edit.
Returned documents contain fully materialised text, including late body text
which coalesces across an outer comment. Element barriers remain intact.

The logical work budget charges conservative map-entry lookup/update visits,
text concatenation bytes, and the final array rebuild before those operations.
The final pass charges `nodes * (2 * edited_nodes + 1)`, covering two worst-case
lookups and copying per node. Consequently work totals change; a finalisation
work-limit error is reported at EOF. This can reject a document at a previously
sufficient work limit. At size 512, repeated-one-node work falls from 451,616 to
190,516 (list) and 467,162 to 205,548 (late body), but many independent edits rise
from 323,845 to 1,506,826 because final map lookups are budgeted conservatively.
These logical charges are not wall time; the many-edits runtime still improves
23.9%. Reducing that conservative budget cost remains open. Syntax and unsupported-input failures still
return before finalisation. Input fragments count once toward public retained
output; pending duplicate storage does not count as new output. Node limits still
apply to new nodes, not coalesced fragments.

Pending entries are bounded by allocated text nodes. The map and original text
add transient storage, and string concatenation and map insertion still copy.
This is not a linear-time or whole-process memory guarantee. A trial replacing
the rebuilding loop with an array-map callback was much slower and was discarded.

## Measurements and open regression

Verified saved-v10 comparisons use six samples per case in ABBA order. Input
construction and complete result checks are outside the timer. The new fixture
covers repeated list-whitespace merges after a large preceding tree, late body
text across an outer comment, and many independent edited nodes. Existing
ordinary-page controls were measured twice. [Raw measurements](html-deferred-text-profile.csv).

| Merge fixture | Size | Baseline ms | Candidate ms | Reduction |
| --- | ---: | ---: | ---: | ---: |
| List whitespace | 512 | 104.854 | 62.016 | 40.9% |
| Late body text | 512 | 101.982 | 69.228 | 32.1% |
| Many edited nodes | 512 | 115.139 | 87.615 | 23.9% |

Smaller fixtures are mixed: 32 independent edits increase by 0.163 ms (3.0%).
The ordinary article512 control regresses in both cohorts: 126.233 to 131.179 ms
(+3.9%) and 123.512 to 128.478 ms (+4.0%). This repeatable approximately 5 ms cost
remains open. The repeated recovery32 control is +0.636 ms (+7.1%), while its
first cohort improved; other repeated page controls range from -6.6% to +0.9%.
Do not infer uniform gains or zero overhead.

Independent review supports retaining the targeted gains with this bounded
trade-off disclosed. The primary implementer owns the next experiment: profile
edit-state arguments/results on non-merging pages and measure a fast path. That
is a hypothesis, not an established cause. Parser performance acceptance stays
open; no new passing threshold has been invented.

## Acceptance

Independent review approved the implementation and requested output-boundary and
strict-EOF tests. Those were added and received follow-up approval. Structural
checks also cover multiple pending entries, element barriers, late body text,
exact node capacity and final work-budget failure. All ten retained HTML suites
pass, including source/verified saved execution, corpora and wrong-oracle checks.
All 245 native assertions, 90 coverage-integrity tests and documentation checks
pass. The [focused coverage measurement](html-deferred-text-coverage.json) records
66/67 functions (one generated wrapper not emitted), 1,261/1,328 branch outcomes
and two unavailable lines. The complete native session is retained locally in
`build/html-deferred-coverage`; published suite coverage is unchanged. Exact-head
hosted checks gate integration.

This is an intermediate optimisation, not general parser/crawler acceptance.
Programme weights remain 10/25/20/25/10/10, with provisional completion
70/40/10/0/10/10%, or 21 points overall. No public API, compiler/VM/bootstrap,
release allocation or website change is selected. GI#833 remains separate.

## Follow-up, 15 December 2026

[Ordered text edits](html-ordered-text-edits.md) replace the pending map, remove
the inflated many-edit budget and relocate edit state out of ordinary allocation.
That record gives current measurements and the decision to resume parser features.
The figures above remain evidence for this earlier slice.
