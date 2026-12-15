# Ordered HTML text edits

RM#191 / GI#789, 15 December 2026. This concludes the bounded early optimisation
pass following PR #840. General parser performance acceptance remains open;
paragraph/list recovery resumes with the established performance controls.

## Result

Pending text is stored as ordered earlier edits plus the current maximum-index
edit. Repeated current edits need no map lookup or array rebuild. Earlier-node
revisits remain supported by binary search and a bounded array reconstruction;
correctness does not depend on the parser visiting indices monotonically.
Finalisation walks nodes and edits together once, charging `1 + 3 * node_count`.
The internal `text_edits` module exposes the helper for direct invariant tests;
its callers start with Empty and retain only states returned by merge.

Edit state now stays in the parse loop. Allocation helpers return an existing
node index only for text coalescence, and the loop applies that edit after the
same output checks and sibling scan. Ordinary node allocations no longer pass
edit state through their arguments or results. Error translation retains the
fragment offset; finalisation work failures remain at EOF.

At 512 independent edits, logical work falls from 1,506,826 in `7bd34499` to
62,740, a 95.8% reduction. It is also below the pre-deferred 323,845 total.
Generated 8/16/32 fixtures now have linear work growth. Running the same structural
suite against the previous parser fails exactly that new assertion; all other
21 groups pass. This establishes regression sensitivity without a timing threshold.
Earlier-index rebuilding and repeated string concatenation can still be costly;
this does not claim linear total parsing or physical memory bounds.

## Paired controls and disposition

Six saved-v10 samples per case were collected in ABBA order. Construction and
complete output checks are outside timing. Baseline is current `next` at
`7bd34499`; ordinary pages are also compared against a fresh build of pre-deferred
`e4bac699`. [Raw final-candidate measurements](html-ordered-text-profile.csv).

| Merge fixture, size 512 | Current baseline ms | Candidate ms | Change |
| --- | ---: | ---: | ---: |
| List whitespace | 62.557 | 67.426 | +7.8% |
| Late body text | 64.919 | 68.848 | +6.1% |
| Many edited nodes | 81.299 | 79.950 | -1.7% |

The work-budget correction therefore has a measured runtime trade-off on two
merge fixtures. Ordinary-page controls against current `next` range from -6.6%
to +3.3%. Against the fresh pre-deferred baseline they range from -6.6% to +3.4%
(the latter is +1.097 ms at div128). Article512 is 130.677 versus 122.100 ms
(-6.6%) in that comparison: the previous recurring article slowdown is not present
in this cohort. These measurements do not prove its cause or uniform improvement.

Independent review supports retaining the deterministic budget fix and simpler
no-edit path, recording the 6–8% merge-fixture costs, and returning to parser
features. No new passing threshold is introduced. The primary implementer retains
these controls in subsequent slices; general parser/crawler performance and
comparative acceptance remain open rather than triggering another standalone
optimisation search now.

## Acceptance and programme scope

Independent review approved insertion/replacement, state relocation and final
materialisation. Requested tests for insertion before the current maximum and
independent UTF-8 work charges were added. The matrix checks ascending, descending,
mixed and repeated updates against an independent map oracle after every change,
including exact and one-short budgets. Existing node/output/finalisation/strict EOF
regressions remain. All ten retained HTML suites pass, including source/verified
saved execution, corpora and wrong-oracle checks. All 248 native assertions, 90
coverage-integrity tests and documentation checks pass. The [fresh native
measurement](html-ordered-text-coverage.json) covers six production modules:
68/69 functions (one generated wrapper not emitted), 1,285/1,352 branch outcomes
and two unavailable lines. The edit-support module has complete function/branch
coverage in this focused session. The complete session is retained locally in
`build/html-ordered-coverage`; published suite coverage is unchanged. Hosted
checks on the final PR revision remain the integration gate.

Programme weights remain 10/25/20/25/10/10 and provisional completion
70/40/10/0/10/10%, or 21 points overall. This strengthens existing parser work;
it does not complete queries, crawling or comparative acceptance. No compiler/VM,
bootstrap, stable public API, release allocation or website change is selected.
GI#833 remains separate.

Hosted integration caught a missing global manifest registration after the new
module became tracked. The manifest/policy now explicitly account for it outside
the published measured corpus, matching the other HTML modules. Local integrity
checks were rerun with the file tracked. Measured scope, exclusions and assertion
sessions remain unchanged; focused six-module evidence is separate.
