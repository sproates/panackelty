# HTML extraction tree order

RM#191 / GI#789, implementation checkpoint, 16 December 2026.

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

The final candidate's ordinary extraction controls still show material overhead
against the old minimal pass. First-cohort 512-case medians were 6.159 ms versus
1.152 ms for flat inline content, 6.008 ms versus 1.481 ms for many links, and
2.521 ms versus 0.443 ms for a deep link. These measurements do not establish
performance acceptance. Ordinary-path validation cost remains under investigation.

The 32 and 128 late-content cases fit one million logical work units; both 512
late-content shapes correctly exceed that allowance after accounting is fixed.
Persistent map construction and conservative charges remain potentially quadratic.
Faster native execution is not a linear-complexity guarantee. The future topology
backend must address this limitation rather than inheriting it unnoticed.

## Status and next work

Code review findings are addressed. All 301 native assertions and 90 coverage
integrity checks pass. The [native report](html-extraction-order-coverage.json)
records 77/78 functions (one unavailable), 1,497/1,569 branches, and 3,418/3,440
lines (20 zero, two unavailable). This focused collection excludes corpus runs.
All ten focused HTML suites pass, including retained corpora, source/verified
saved-bytecode comparisons, complete example outputs/errors, generator checks
and oracle negative controls. The extraction profile's source and saved results
agree on non-timing fields. Documentation and shell syntax checks pass.
Two earlier validation streams were stopped after a product edit and restarted;
only the completed final runs count. Performance acceptance and integration
remain open. No compiler,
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

Next, isolate the cost of validation's field reads, comparisons and parent walk
before selecting another change. Moving preorder materialisation into parsing
alone would not remove validation requirements for publicly constructible
documents. Do not infer a runtime or compiler defect from these timings.
