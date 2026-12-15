# HTML extraction tree order

RM#191 / GI#789, bounded extraction correction, 16 December 2026.

Extraction previously assumed that node creation order was tree preorder. After
an early body/html ending and an outer comment, later inline text can belong to
an earlier anchor. The parser retained that text correctly, but extraction
stopped at the comment and silently omitted it. The regression fixture now
requires `ABCD` and a following independent `E` link, with the original two
diagnostics retained.

The correction validates earlier-parent and depth invariants, retains the
original array for natural preorder, and builds a private extraction view for
non-contiguous trees. Reverse-built first-child and next-sibling indexes preserve
creation order among siblings in the current append-only parser. This is not the
ordered topology backend needed for adoption-agency recovery. Parent indices in
the private reordered view still refer to the original arena.

Independent review found that fixed map-operation charges undercounted persistent
map rebuilding. The implementation now charges conservatively before copies and
lookups. A wide-tree regression rejects a small linear allowance and verifies all
33 links under a sufficient allowance. Multi-level ordering, exact/lower budgets,
invalid parent/depth metadata and empty documents also have assertions.

## Early performance evidence

Baseline: `48621a6b04875ef05d8f8397fed46d6907e29ee8`. The saved-v10 driver is
`tests/html_page_profile.panack`, with extraction isolated from parsing and result
verification outside timing. The baseline driver differs only in its document
import. Measurements ran on the existing arm64 Mac with unchanged compiler/VM;
background activity and thermal state were uncontrolled.
The retained [raw readings](html-extraction-profile.csv) include two baseline
and two candidate cohorts and the final late-content controls.

The initial repeated-scan fallback took about 242 ms for 1,034 nodes. Indexed
traversal with conservative accounting takes about 9 ms in the same late-many
512 case. This is a substantial improvement to the candidate, not a comparison
with a correct old implementation: the old implementation lost text.

The pre-decrement candidate's ordinary extraction controls showed material overhead
against the old minimal pass. First-cohort 512-case medians were 6.159 ms versus
1.152 ms for flat inline content, 6.008 ms versus 1.481 ms for many links, and
2.521 ms versus 0.443 ms for a deep link. These measurements do not establish
performance acceptance. The later guarded-decrement investigation below addresses
the dominant measured ordinary-path cost.

The 32 and 128 late-content cases fit one million logical work units; both 512
late-content shapes correctly exceed that allowance after accounting is fixed.
Persistent map construction and conservative charges remain potentially quadratic.
Faster native execution is not a linear-complexity guarantee. The future topology
backend must address this limitation rather than inheriting it unnoticed.

## Status and next work

Code review findings are addressed. All 301 native assertions and 90 coverage
integrity checks pass. The [native report](html-extraction-order-coverage.json)
records 77/78 functions (one unavailable), 1,498/1,571 branches, and 3,419/3,441
lines (20 zero, two unavailable). This focused collection excludes corpus runs.
All ten focused HTML suites passed at `db21eb69`, including retained corpora, source/verified
saved-bytecode comparisons, complete example outputs/errors, generator checks
and oracle negative controls. The extraction profile's source and saved results
agree on non-timing fields. Documentation and shell syntax checks pass.
Two earlier validation streams were stopped after a product edit and restarted;
only the completed final runs count. After the guarded decrement, tree tests,
saved-page outputs/error paths, the profile's three modes and native coverage are
refreshed. The other eight suites and 90 integrity checks reuse `db21eb69` results:
their implementation and assertions are unchanged. General comparative acceptance
remains open; bounded integration follows the exact-head hosted gate. No compiler,
VM, stable installation, public API, release allocation or website change is made.
The component remains internal and unreleased, so there is no live website impact.

The [formatting recovery design](html-formatting-recovery-design.md) records the
reviewed F0/F1/F2 sequence. Finish extraction acceptance, then measure ordered
topology/materialisation before formatting reconstruction and adoption recovery.
Programme weights and the provisional 22.25-point estimate remain unchanged.

An additional candidate cached the previous validated node's depth and parent,
recognising direct-child and same-parent-sibling transitions before the general
checks. Its 25 structural groups passed, but it was rejected on timing: in a
direct/cached/cached/direct cohort, 512-case medians changed from 5.633 to 8.442 ms
for flat content, 6.094 to 8.948 ms for many links, and 2.681 to 2.810 ms for deep
content. The [paired raw readings](html-extraction-cache-experiment.csv) preserve
that result. The candidate never replaced the reviewed implementation.

The guarded-decrement investigation below completes that narrow follow-up.
Moving preorder materialisation into parsing
alone would not remove validation requirements for publicly constructible
documents. Do not infer a runtime or compiler defect from these timings.

## Guarded decrement and final controls

The next isolation identified a concrete cost: `distance(index, 1)` uses general
arithmetic and numeric conversion. Validation alone took about 4.5 ms in the
512 wide cases. Replacing that helper call with a guarded Nat decrement preserves
its value for every index in the loop, including work charges and diagnostic
positions. Independent review confirms the equivalence.

Paired previous-candidate/final/final/previous-candidate extraction medians were:

| 512 case | Previous candidate | Guarded decrement | Change |
| --- | ---: | ---: | ---: |
| Flat inline content | 6.200 ms | 1.939 ms | -68.7% |
| Many links | 6.490 ms | 2.307 ms | -64.5% |
| Deep link | 2.801 ms | 0.732 ms | -73.9% |

This reduction is against the correct but slower candidate, not the original
minimal extractor. A separate final cohort against `48621a6b` measured ordinary
extraction at 2.368 versus 1.206 ms (flat), 2.582 versus 1.755 ms (many), and
0.889 versus 0.584 ms (deep). Correct topology validation still has a cost.

The expanded driver also supports `--extract-pipeline`, timing parsing plus
extraction while retaining construction and complete result verification outside
timing. Initial and reverse cohorts gave 512 total-operation changes of +1.4%
then +5.3% (flat), +8.0% then +11.2% (many), and +2.1% then approximately zero
(deep). Those observations remain evidence; they are not discarded as noise.

A final cohort added a timestamp between parse and extraction. Its 512 medians
were:

| Case | Baseline total | Final total | Baseline extraction | Final extraction |
| --- | ---: | ---: | ---: | ---: |
| Flat | 70.659 ms | 68.225 ms | 1.269 ms | 1.970 ms |
| Many | 104.761 ms | 100.143 ms | 1.965 ms | 2.467 ms |
| Deep | 115.048 ms | 113.778 ms | 0.492 ms | 0.798 ms |

The additional timestamp distinguishes parse time from extraction time; it also
changes instrumentation, so this cohort does not overwrite earlier cohorts.
The median extraction deltas are about 0.3–0.7 ms, while total timings remain
mixed despite unchanged parser code. The evidence supports the narrow arithmetic
improvement and a bounded correctness trade-off, not end-to-end performance
parity, a diagnosed runtime defect or final comparative acceptance.

All [final raw readings](html-extraction-final-profile.csv) are retained, including
validation-only, paired decrement, ordinary extraction, both initial pipeline
cohorts, the split pipeline and late-content controls. Baseline and candidate use
the same driver per cohort, differing only in the document import. Measurements
completed before validation compilation. Compiler/VM remain unchanged.

Independent final review supports integrating this bounded correctness trade-off
after local and exact-head hosted acceptance. Final pipeline instrumentation
only calls the intermediate clock in pipeline mode; isolated extraction keeps
its original two-clock timer. Extraction medians above use per-sample timestamp
differences, not subtraction of aggregate medians.

The parser implementation owner retains these controls for F0 topology/backend
selection. Revisit index construction before moving/reparenting support, when
representative documents exhaust work limits, or when comparative measurements
show material regressions. Persistent-map construction is still potentially
quadratic. No broad compiler/runtime or collection optimisation is selected here.
