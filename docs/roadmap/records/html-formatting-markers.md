# HTML formatting markers and button recovery

RM#191 / GI#789, 16 December 2026. Baseline: PR #850, `166f5193`.
Delivery takes effect on validated integration into `next`.

## Behaviour and scope

Applet, marquee and object now reconstruct pending formatting before insertion,
then push a marker on the active list. Their matching in-scope ends generate
implied endings, close through the matching element and discard formatting up
to the last marker. A blocked or unmatched end diagnoses without clearing it.
This permits independent anchors and nobr elements inside a marker context while
preserving the outer formatting after it closes.

These elements are also general scope boundaries. Paragraph and list-item
searches cannot cross them; ordinary ends stop at their special classification.
Body/html ends blocked by these boundaries diagnose without changing insertion
mode or moving later comments outside the current node. Nested markers clear
only the innermost suffix. Reconstruction, equivalent-entry eviction and adoption
bookmarks preserve entries on the other side of a marker.

Buttons have separate rules: a start closes an in-scope earlier button before
reconstruction, and a button end uses general scope and implied endings. A
button stops a paragraph's button-scope search, but does not bound general scope
and does not create a formatting marker. Thus formatting popped by a button end
can reconstruct afterwards. The implementation follows the
[HTML in-body rules](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inbody)
for these admitted names; no resource is fetched and no embedded code executes.

Tables, templates, foreign content, forms, select handling and fragments remain
unsupported. Table/template marker contexts are not claimed by this delivery.
No compiler, VM, installed API, release allocation or website changes are included.

## Tests and review

Seven groups in `tests/html_markers.panack` cover all three marker names and their
nested combinations, pending reconstruction before insertion, blocked ends,
structural and document scope, synthetic paragraphs, button reconstruction and
nested-button recovery, independent anchors/nobr, equivalent-entry boundaries,
source provenance, work limits and pre-body/non-void self-closing gates.

The adoption interaction crosses two formatting ends inside each marker, closes
that marker, then appends text to the still-live outer formatting element. It
checks complete trees, including empty original/replacement nodes, rather than
only flattened text. Strict/permissive policies and diagnostic caps share the
same tree or first-error expectations. Tokenizer errors precede marker-close
errors on the same token.

A forty-entry outer formatting prefix makes marker clearing more expensive than
locating the syntax diagnostic. A binary search finds the first budget at which
strict mode reports that diagnostic. Permissive mode at the same budget must
return WorkLimit at the marker-closing offset, not at later EOF. A temporary
mutation removing the guard must fail that assertion, guarding against a test
that accidentally passes for unrelated later work.

Independent review requested the adoption interaction, a precise paragraph
invariant comment and that strict-resource regression. Follow-up review tightened
the failure-offset check to make the regression sensitive to the intended guard.
Those corrections are included.

The pinned upstream selection grows from 41 to 47 of 112 full trees, adding cases
24–26, 81, 97 and 98. The remaining 65 are exclusions. The saved-page marker
fixture requires four exact links and one diagnostic in source and verified
saved v10. Existing tree/profile wrong-oracle controls remain in force.

## Performance

The [raw controls](html-marker-controls.csv) retain baseline/candidate/candidate/
baseline cohorts, three samples per cohort, giving six samples per variant and
case. Compiler and VM are unchanged; construction and full-tree verification are
outside the timers. No heavy validation ran during measurement. Values are median
milliseconds, baseline to candidate.

| Control | 32 fragments, ms | 128 fragments, ms | 512 fragments, ms |
| --- | --- | --- | --- |
| div | 9.458 → 9.126 (-3.5%) | 35.477 → 37.281 (+5.1%) | 131.780 → 132.121 (+0.3%) |
| article | 9.514 → 8.828 (-7.2%) | 35.633 → 36.003 (+1.0%) | 131.664 → 132.418 (+0.6%) |
| recovery | 9.934 → 9.202 (-7.4%) | 31.809 → 35.410 (+11.3%) | 111.907 → 112.901 (+0.9%) |
| inline | 12.075 → 12.139 (+0.5%) | 43.031 → 49.325 (+14.6%) | 168.498 → 168.884 (+0.2%) |

The largest controls rise 0.2–0.9%. Medium recovery and inline cases rise 11.3%
and 14.6%, about 3.6 and 6.3 ms respectively; other observations are mixed. These
cohorts do not establish noise as the explanation or universal performance parity.
The bounded costs do not block functional delivery. Retain the controls for final
comparative acceptance; no additional optimisation study is selected. Adoption's
previously recorded topology/materialisation costs remain open and unchanged.

## Programme and next work

This delivers another part of parser scope, while retaining the coarse provisional
estimate of 55% for the parser and 24.75 programme points (about 25%). Weights are
unchanged: design 10, parser 25, queries 20, crawler 25, applications/docs 10 and
comparative acceptance 10; completion is 70%, 55%, 10%, 0%, 10% and 10%. No whole
area is accepted. Do not infer progress solely from the number of added tags or PRs.

Next are the remaining insertion modes, with table construction and its foster
parenting/marker behaviour a substantial outstanding parser requirement. Public
document/query APIs and crawling follow; comparative acceptance remains open.
GI#789 stays open and GI#833 remains separate. Website impact: none for this
internal unreleased functionality; the site continues to describe released APIs.

## Validation evidence

The fresh focused native collection passes 340 assertions. The separate
[eight-module report](html-marker-coverage.json) records 108/109 functions (one
unavailable), 1,935/2,052 branches and 4,039/4,075 lines (28 zero, eight unavailable).
The production source and assertion inventory match the collected revision.
Published coverage scope, exclusions and policy are unchanged. All 90 coverage
integrity tests, layout contracts, shell syntax and documentation checks pass.

The stronger marker suite passes in source and verified saved v10. Removing the
strict-close guard in an isolated temporary copy produces exactly one failed
group, the intended resource regression. The other six pass, so the mutation did
not merely break compilation or unrelated tree behaviour. The temporary copy is
not part of the delivered source.

Full retained component suites and complete example/error transcripts use the
isolated HTML validation route. Whole-project compiler/VM validation is not
claimed. Hosted checks still gate the exact integration head. The saved-page
launcher retains its repeated source compilation cost, already recorded in the
adoption delivery; no harness rewrite is included in this slice.

Final local validation passed: all ten retained parser suites and the topology
suite, source and verified saved v10, all saved-page transcripts and error paths,
generator/corpus and wrong-oracle controls. The strengthened marker suite was
rerun in source/saved form and the native collection refreshed after the final
test edit. Independent follow-up review confirms all findings are addressed and
reports no remaining material blocker. Exact-head hosted validation remains the
integration gate.
