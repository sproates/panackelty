# HTML structural acceptance and measured coverage

RM#191 / GI#789, 15 December 2026. This test-only delivery addresses weaknesses
identified in the parser's coverage review. Flattened text can hide incorrect
parents and sibling order; tests now compare complete trees through parent links
and also compare every field in a hand-written node snapshot. Deliberate tree and
diagnostic mutations exercise the comparisons. Selected original upstream trees
provide an independent oracle alongside local expectations.

The twelve new assertion groups cover generated sibling and nested trees,
independently calculated input/output/node/depth limits, numeric scanner work
charges, list/attribute and late-head insertion, trailing body text around outer
comments, every closing-tag prefix across five text modes, contextual legacy
references, numeric Unicode boundaries, NUL recovery and exact unsupported-input
locations. Strict mode and diagnostic caps are exercised with multibyte text and
CRLF before the relevant errors. The tree corpus selects ten of 112 pinned cases;
its other cases are explicitly excluded, not counted as conformance passes.

The focused source-coverage session executes the 40 comment, 148 document and
twelve structure assertion groups. It does not collect the upstream corpora, so
measured coverage is scoped to these assertions. Existing corpus checks still
run independently in source and saved bytecode. The published suite baseline's
119-file scope remains unchanged; the five HTML production modules are measured
separately here. Test modules and entity-generation tooling are outside the HTML
production metrics.

## Review and validation

Independent review accepted the initial tree comparisons and resource formulas.
It identified narrow wrapper-heavy upstream selection and a reader that removed
input line breaks. The reader now preserves line breaks, while local complete-tree
checks add list/attribute and late-head/trailing-body interactions. The retained
upstream selection and its limitations remain explicit. Follow-up review approved
all twelve groups with no blocking findings. All 200 focused assertions and the
new tree suite passed source/verified saved-v10 checks. Every retained HTML corpus,
example/error path, generator/oracle check, all 90 coverage-integrity checks and
documentation checks passed. Hosted integration remains a separate exact-head gate.

No parser, compiler, VM or bootstrap behaviour changes. The focused HTML route
covers every existing component corpus, source and verified saved-v10 execution,
examples/error paths, generator consistency, oracle-sensitivity, coverage integrity
and documentation. Source coverage requires stable preparation inputs: an initial
development collection was rejected when test files changed during preparation;
that attempt is not acceptance evidence.

## Source measurements and collection boundary

The validated HTML assertion session measures 59/59 functions and 1,026/1,100
branch outcomes (93.27%). Of 3,114 executable start lines, 3,097 are reached,
16 have zero observations and one is unavailable. No complete line percentage is
claimed. Generated entity data contributes 2,233 reached lines; excluding that
data leaves 864/881 reached lines, 16 zero and one unavailable. These counts
measure execution, not correctness or full HTML conformance.
The [retained measurement identities](html-coverage-depth.json) bind these figures
to the compiler, VM, production sources, artifact, inventory and raw session.

| Production module | Reached lines | Zero / unavailable lines | Functions | Branch outcomes |
| --- | ---: | ---: | ---: | ---: |
| Comments | 131/134 | 3 / 0 | 8/8 | 131/142 |
| Documents | 617/630 | 12 / 1 | 39/39 | 769/828 |
| Diagnostics | No executable items | 0 / 0 | — | — |
| Generated entities | 2,233/2,233 | 0 / 0 | 2/2 | No branch outcomes |
| References | 116/117 | 1 / 0 | 10/10 | 126/130 |

The unavailable line is the `text_part` default-parameter signature. Zero lines
include comment state transitions, defensive document error translations and
numeric references without semicolons; they remain visible, not excluded to raise
coverage. Further tests should target these paths where publicly reachable.

Reproduce the focused collection with
`sh tests/html_source_coverage.sh NEW_OUTPUT_DIRECTORY`. It uses the native
Panackelty compile, inventory, session and aggregate commands, verifies all 200
assertions and retains artifact, inventory, raw session and source-observation TSV.
The optional `make html-source-coverage` target uses `build/html-focused-coverage`;
choose a fresh destination when repeating. Existing output is never overwritten.

An attempted complete suite baseline stopped at its existing
`disasm-hello-world` session: the program returned normally but the raw record had
gap flag 1. `src/bytecode/decoder.panack` invokes inspection through
`process.run_isolated`; `src/vm/host_capabilities.c` deliberately marks isolated
subprocess environments as unobserved during collection. The HTML session itself
has a complete returned record with flags zero. The broad run is not reported as
passed, and neither its gap check nor its assertion manifest was weakened. Global
HTML registration is deferred until that separate collector/inspection boundary
is resolved; this delivery supplies the focused measurement instead.
The separate blocker is tracked in
[GI#833](https://github.com/sproates/panackelty/issues/833). A focused disassembly
rerun reproduced the same gap footer. Native HTML collection and aggregation
passed independently and reproduced the recorded counts; final independent
review approved this scoped acceptance without weakening the global gate.

## Remaining acceptance and programme position

This is stronger evidence for the implemented subset, not full parser acceptance.
The selected upstream tree corpus remains small. General tree repair, malformed
attribute recovery, processing instructions, tables/templates/foreign content and
fragments remain outside the implementation. Comprehensive generated/fuzzed
conformance and comparative performance/memory acceptance remain ahead. Independent
numeric work tests do not prove complete charging in every parser path; repeated
malformed data-token coalescing still has its previously recorded prefix-copy cost.

Production performance is unchanged because this delivery changes only tests,
coverage collection tooling and documentation. Broader adversarial timing profiles
remain part of comparative acceptance.

Programme estimates remain unchanged from the
[previous record](html-tag-open-recovery.md): weights 10/25/20/25/10/10 and estimated
completion 70/35/10/0/10/10% for design, parsing, queries, crawling, applications/docs
and comparative acceptance. Contributions remain 7/8.75/2/0/1/1, or 19.75 points
(roughly 20%). Stronger tests increase confidence, not implemented scope. No whole
area has final acceptance. GI#789 remains open; public query APIs and the crawler
are still ahead. No release allocation or website publication is part of this work.
