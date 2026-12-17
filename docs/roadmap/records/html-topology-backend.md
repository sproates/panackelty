# Ordered HTML topology: measured slot-store candidate

RM#191 / GI#789, 16 December 2026, based on `2d5fe0b3` (PR #846).

PR #846 fixed extraction for the current append-only tree. F0 still needs ordered
links that can move an older node beneath a newer node without changing identity.
This slice supplies a tested storage candidate and its comparison evidence. It
does not yet activate ordered topology in the parser or implement formatting
reconstruction/adoption.

## Representation and scope

`packages/html/src/topology_slots.panack` uses a persistent tree with at most 32 entries in
each branch map and leaf page. Sequential IDs address logical slots. Capacity
grows from 32 to 1,024 to 32,768 by retaining the old root as the first child.
A write copies the selected path and bounded maps, sharing untouched branches
and payloads. Each slot stores parent, first/last child and previous/next sibling
IDs. Payloads and pending text edits remain separate from structural identity.

Tables must originate from `empty` and successful append/write results. This is
an internal constructor-origin contract, not a general validator for forged
Table records or a public stable-handle API. Read/write reject missing IDs and
malformed paths encountered during lookup. Node limits count logical slots,
including detached slots. Work charges bound traversals and copied structural
nodes separately; they do not promise exact machine-instruction or RSS bounds.
Node-limit failure precedes work checking on append. Read charges its initial
visit before rejecting an invalid ID. Failed operations cannot mutate snapshots.

The store deliberately does not validate sibling reciprocity, unique attachment,
cycles, root reachability or depth. Links may refer to newer IDs. Transactional
move operations must establish those invariants above storage. Materialisation
must export reachable preorder and remap public parent indices/depths; moved
internal IDs cannot be passed directly to the current extractor.

The ordinary append-only path remains a design requirement. This candidate does
not introduce per-node tree updates into existing parser execution. Activation,
repeated moves and final materialisation remain substantive F0 gates before
parser integration. Small repairs may also favour a simpler representation; this
measurement does not select an adaptive threshold.

## Comparison and result

Three candidates were measured: binary slots, 32-way branches with one value per
leaf, and 32-entry leaf pages. The first two remain benchmark fixtures, not
parallel production implementations. Initial pilots used an inline native Map
control. That control omitted the slot API's validation/structured return costs,
so it is retained as exploratory evidence, not the final matched comparison.

The final control implements the same append/read/write interface over one flat
Map. Both sides validate IDs, charge conservative logical work and return the
same-shaped results. Drivers differ only by imported module and both use `tree`
mode. The optional `map` mode is still the earlier inline diagnostic control.
Each case runs candidate/control/control/candidate with three samples per run.
The workload appends sequentially, reads sequentially and overwrites in reverse
order. Payload construction and checksum accumulation are identically timed;
complete payload and old-snapshot verification stay outside timing.

Six-sample medians in milliseconds:

| Slots | Paged append | Flat append | Paged read | Flat read | Paged update | Flat update |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 32 | 0.103 | 0.068 | 0.052 | 0.047 | 0.144 | 0.114 |
| 128 | 0.817 | 0.309 | 0.550 | 0.184 | 1.404 | 0.598 |
| 512 | 3.793 | 2.162 | 2.541 | 0.733 | 6.382 | 4.967 |
| 2,048 | 20.896 | 25.546 | 17.776 | 3.063 | 41.283 | 64.585 |
| 8,192 | 98.516 | 393.677 | 66.394 | 13.030 | 162.588 | 962.162 |

Paged updates are about 83% faster at 8,192 slots, but reads are about five times
slower and small workloads regress. This supports a repair-store candidate, not
an unconditional parser replacement. The binary and wide single-value-leaf
pilots were slower than paged storage at 2,048 slots and were not selected.

At 8,192 slots the paged/flat conservative work totals are 3,608,782/335,609,856
for append, 1,212,416/134,234,112 for lookup and 8,060,928/805,421,056 for update.
Flat-map lookup charges conservatively cover scans even when native indexing
makes execution faster. Work totals are not timing predictions. The paged
representation bounds each copied/searched map to 32 entries and the number of
levels grows logarithmically with allocation count.

The [raw profiles](html-topology-profile.csv) retain all pilots and final matched
cohorts. Measurements use the existing arm64 Mac and unchanged v10 compiler/VM;
background activity and thermal state are uncontrolled. No task compilation
ran during timed cohorts. The final driver's negative-control option changes
only untimed verification. Its timed regions match the recorded driver.

Reproduce with `sh tests/html_topology_benchmark.sh NEW_OUTPUT_DIRECTORY [COUNT]`.
The shell only prepares import variants, compiles/verifies artifacts and launches
the Panackelty driver. It retains all bytecode and CSVs. The checked-in rejected
candidates make the comparison reproducible without retaining scratch checkouts.

## Validation and next gate

Six focused groups exercise dense IDs, page/capacity growth, immutable snapshots,
invalid IDs/paths, exhausted incoming budgets, logical allocation limits, exact
and one-short charges, and both sides of 31/32/33 and 1,023/1,024/1,025 boundaries.
Independent hand-calculated work cases distinguish full/partial pages, root
growth and ancestor copying. Failure late in rebuilding is checked against the
unchanged input snapshot. Source and verified saved-bytecode results agree.
The profile also has checksum mutation controls and invalid-count checks.

Independent review requested the boundary/work oracles and clarified the storage
abstraction and logical-versus-structural allocation limits; those findings are
addressed. The source inventory accounts for the new module as unmeasured in the
published corpus. Existing measured scope, exclusion hash and published assertion-session
registrations remain unchanged. Focused native coverage is collected separately.
All 307 focused native assertions and 90 coverage-integrity checks pass. The
[seven-module report](html-topology-coverage.json) records 84/85 functions (one
unavailable), 1,531/1,613 branches and 3,480/3,503 lines (21 zero, two unavailable).
The ten existing HTML suites reuse the unchanged `2d5fe0b3` evidence. The new
topology suite, source/saved profile checks and reproduction harness were run
for this slice; no existing parser production module imports the candidate.
The original inventory run failed because the new source was not yet staged;
it was rerun after staging. An external temporary driver path was rejected by
module containment; the reproduction harness now uses a temporary build directory
inside the selected checkout. Neither failure is counted as a passing check.

The parser implementation owner now needs transactional append/insert/detach/move
operations, cycle/depth/attachment checks, activation from the append-only arena,
and canonical materialisation. Measure complete repair sequences and ordinary
pages before integrating the backend. No language/runtime primitive, public API,
release allocation, stable installation or website change is selected here.

Programme weights and completion estimates remain unchanged: design 10/70%,
parser 25/45%, queries 20/10%, crawler 25/0%, applications/docs 10/10% and comparative
acceptance 10/10%. This remains 22.25 points, about 22%, with no whole area accepted.
Candidate selection is not completion of the F0 topology gate.
