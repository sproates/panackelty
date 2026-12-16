# Ordered HTML tree repair

RM#191 / GI#789, 16 December 2026. Functional F0 slice based on `5a12f592`.
Delivery takes effect on validated integration into `next`.

## Result

The internal tree layer now attaches, inserts before a sibling, detaches and
moves subtrees, and moves all children in order after existing children. Dense
IDs survive reparenting and detachment. Root zero cannot be moved, cycles are
rejected and depth checks include all descendants at their prospective depths.
A failed compound operation returns no partially edited result.

Activation accepts nonempty creation-order parent links, including trees whose
subtrees are noncontiguous. Forest checking includes detached components and
rejects unreachable cycles. Canonical materialisation returns root-reachable
payload IDs in preorder, with parents remapped to output indices and depths
recomputed. This separates stable builder identities from final document order.
The caller projects payloads without changing text, attributes, offsets or implied
flags. Detached nodes still count towards allocation limits. Text nodes are not
coalesced by moves; insertion-time coalescing remains the parser's responsibility.

The graph API requires constructor-origin tables changed through its operations.
It does not promise to repair arbitrary malformed slot records. The explicit
forest checker is tested against malformed links. Work charges precede storage
access, scans and copies; resource errors expose no partial successful tree.

This is functional infrastructure, not active-formatting support. The parser
still uses its existing append-only arena. Next is token-specific formatting
reconstruction and no-furthest-block recovery, followed by adoption moves using
this layer. Production activation and payload projection belong to integration.
No public API, compiler, VM, installed toolchain, release allocation or website
publication changes. The live website describes released functionality, so this
internal unreleased helper needs no website edit.

## Validation and review

Ten new source/saved test groups cover complete tree shapes, sibling endpoints,
old-child/new-parent moves, whole-subtree depths, cycle/root/wrong-sibling errors,
detached allocation, page-boundary edits, old snapshots and work limits. The
insert test tries every insufficient work budget. Compound tests include failure
after the first child has moved successfully. The activation oracle explicitly
uses noncontiguous parents and checks remapped output parents. A real parsed
HTML example moves text between elements, projects the original payloads and
verifies changed extraction with original source offsets retained.

The source/saved repair driver exercises activation, subtree movement, child
movement, detachment, reattachment and final materialisation at 32, 128 and 512
nodes. Every resulting node and the complete earlier snapshot are checked outside
timers. A deliberately wrong depth oracle must fail in both execution modes.
Existing storage tests and profile controls remain in `tests/html_topology.sh`.

Independent review found that empty activation could succeed with a rootless tree
or exhausted incoming work budget. Activation now checks incoming work and rejects
empty input. Review also requested late compound failure and noncontiguous
activation regressions; both are included. The reviewer found the representation
suitable for adoption without another storage study. All sixteen tree/storage
groups pass in source and verified saved v10 execution, along with profile parity
and wrong-oracle rejection. All 317 focused native assertions, 90 report-integrity
checks and affected layout/documentation checks pass. The unchanged ten HTML
parser suites reuse the `2d5fe0b3` evidence retained in the previous delivery;
parser production files have not changed. No whole-project local check is claimed.

The [eight-module focused report](html-tree-repair-coverage.json) records 93/94
functions (one unavailable), 1,634/1,733 branches and 3,659/3,688 lines (23 zero,
six unavailable). The new source is explicitly unmeasured in the published
corpus; its manifest/policy update changes no measured scope, exclusions or
published assertion sessions. Native session evidence is retained separately.

## Performance disposition

Functional delivery is the priority. Retain regression controls and investigate
material regressions or practical usability failures; do not turn each new tree
operation into a separate backend optimisation project. This applies throughout
the remaining parser work, with comparative acceptance still open.

The new layer is not imported by production parsing, so it adds no work to the
ordinary parser path. Its traversal arrays and final flat position map retain
potentially quadratic conservative work charges. These are explicit limits,
not claims of logarithmic whole-graph operations. The repair driver records
complete sequences and their work totals; it is a usability/regression control,
not a comparative speedup claim. Further optimisation is deferred unless a
material problem appears during functional integration. The implementation owner
retains responsibility for that integration and final performance acceptance.

The retained [single source-execution observation](html-tree-repair-profile.csv)
uses the unchanged Mac arm64 compiler/VM. At 512 nodes it records about 41 ms
activation, 0.4 ms repair and 25 ms materialisation, with total work 3,751,280.
The 32/128-node totals are 70,047 and 417,440 work. This is a bounded smoke
observation with uncontrolled background load, not a distribution or speedup
claim. Input creation and complete result verification are outside the timers.
Reproduce with `./bin/panack tests/html_tree_repair_profile.panack` from the
checkout with `PANACKELTY_BOOTSTRAP_ROOT` set to that checkout; the functional
harness also verifies its saved-bytecode result and work totals.

## Programme position

This completes the ordered-operation portion of F0; parser activation and
formatting reconstruction remain. The coarse programme estimate is unchanged:
design 70% of weight 10, parser 45% of 25, queries 10% of 20, crawler 0% of 25,
applications/docs 10% of 10 and comparative acceptance 10% of 10. Total 22.25
points, about 22%; no whole area is accepted. GI#789 stays open; GI#833 is separate.
