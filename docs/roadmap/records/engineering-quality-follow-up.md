# Engineering quality follow-up

<a id="rm-175"></a>

**RM#175: Engineering quality follow-up. In progress, 30 November 2026.**
[Roadmap](../../../ROADMAP.md#rm-175). Selected after the completed E1–E9 programme
and GI#577. This is a separate finite programme; its parent is not counted again.
No new GitHub issue has been created for this programme.

| Stage | Roadmap outcome | State | Weight | Completion | Earned |
| --- | --- | --- | ---: | ---: | ---: |
| EQ1 | [RM#176: Deep-value equality](#rm-176) | Accepted | 20 | 100% | 20 |
| EQ2 | [RM#177: Verifier scaling](#rm-177) | Accepted | 20 | 100% | 20 |
| EQ3 | [RM#178: Consistent nightly source](#rm-178) | Accepted | 10 | 100% | 10 |
| EQ4 | [RM#179: Body-checker modularity](#rm-179) | Accepted | 30 | 100% | 30 |
| EQ5 | [RM#180: macOS launch failure](#rm-180) | In progress | 20 | 0% | 0 |
| **Total** | **Provisional scope-based baseline** | **In progress** | **100** | | **80** |

Weights reflect implementation, regression, integration and acceptance effort;
modularity and the unexplained launch failure have the greatest uncertainty.
Start by preserving EQ5 evidence, deliver EQ1/EQ2 as a substantial product batch,
complete CI reliability, then decompose the checker against the stronger baseline.
Use focused development checks and one final full local validation per settled
product batch. Workflow-only changes use affected workflow/routing checks.
No retries, timeout relaxation or test removal may substitute for a repair.

## EQ1: Deep-value equality

<a id="rm-176"></a>

At baseline f104083, verified bytecode constructing 30,000 nested arrays and
comparing the value with itself crashed on a 512 KiB pthread stack. Depth 100
passed. Rendering and cleanup were iterative; equality still recursed through
collections and named values. PR #771 removes that recursion.

Replace recursive equality with a stack-safe implementation preserving existing
semantics. Cover shared and separately constructed values, equality and inequality,
collections, records and variants, and allocation-failure behaviour. Acceptance:
regression, native/sanitizer coverage and required product validation pass.

## EQ2: Verifier scaling

<a id="rm-177"></a>

A direct native verifier probe at baseline `f104083` accepted a dependency chain
of 4,001 functions and 8,003 instructions but took 20.70 CPU seconds on the review
Mac. At 601/1,201/2,401 functions it took 0.12/0.73/4.83 seconds. These are direct
Program-object measurements, not end-to-end decoding timings. Counts fit decoder
limits. Local-effect inference repeatedly scans functions with linear lookup.

Use indexed dependency processing. Preserve acceptance/rejection of valid calls,
cycles and effect boundaries. Add adversarial scaling coverage, repeat paired
measurements and check supported-size input. Do not invent a universal timing
budget from one machine. Acceptance includes bounded algorithmic work and
unchanged verifier semantics, not just a faster successful sample.

## EQ3: Consistent nightly source: accepted

<a id="rm-178"></a>

Matrix jobs independently resolve the selected branch. A concurrent advance can
mix source revisions under one successful aggregate; no historical mixed-source
run was demonstrated in the review. Resolve one immutable commit before fan-out,
use it in every validation job, and make source identity part of aggregate
acceptance. Test branch movement and missing/mismatched evidence. Preserve checks,
permissions and publication boundaries.

## EQ4: Body-checker modularity — accepted

<a id="rm-179"></a>

Done: [PR #772](https://github.com/sproates/panackelty/pull/772) separates type,
evidence, guard/domain and checked-call owners with acyclic dependencies, while
retaining central expression/statement binding. All original declarations and
public import routes are preserved. Diagnostic/artifact parity, full local
validation, bootstrap and coverage audit passed.
[Integration Check](https://github.com/sproates/panackelty/actions/runs/46508477394)
passed at `728788f`. No EQ4 acceptance remains; no separate issue exists.

## EQ5: macOS launch failure

<a id="rm-180"></a>

Scheduled run [46430984979](https://github.com/sproates/panackelty/actions/runs/46430984979)
failed its macOS runtime lane at source `4eb4735de28c5a445883a4fbe7bf53b801f1dda8`.
The source-mode `cli_explanations_proofs` fixture reported `launch_failed` for
"append retains the guarded item proof"; compilation and saved-bytecode modes
passed. Later integration passed, which does not establish the cause.

PR #694 already repaired one Darwin process-group race with deterministic fault
injection. This new log cannot prove recurrence: the dedicated explanation-test
helper discarded native error numbers even though the general command-testing
helper preserves them. Retain that distinction. Preserve evidence, fix diagnostic
loss, reproduce relevant launch conditions, and repair only a demonstrated cause.
Acceptance requires a cause, a regression and relevant macOS validation; diagnostic
improvement or an unchanged-code rerun alone leaves this item open.

## First product batch evidence

[PR #771](https://github.com/sproates/panackelty/pull/771) merged EQ1/EQ2 and the EQ5 diagnostic improvement. `make check`
passed in 826 seconds, including unit, functional, bootstrap, package and release
smoke checks. Native AddressSanitizer/UndefinedBehaviorSanitizer module and fault
suites passed; 2,465 allocation failures were checked. Focused source, compilation
and saved-bytecode regressions passed. Integration acceptance passed at `f317133`: [Check](https://github.com/sproates/panackelty/actions/runs/46505446614) and [bounded bytecode fuzzing](https://github.com/sproates/panackelty/actions/runs/46505446798). These are next integration gates, not full hosted Linux/macOS matrices. EQ1/RM#176 and EQ2/RM#177 are complete; 40/100 was accepted at that stage. EQ4 brought the programme to 70/100; EQ3 acceptance now brings it to 80/100.
EQ5 remains open and earns no completion credit.

Equality uses an explicit borrowed-value traversal and propagates allocation
failure through comparisons and map/set operations. The 30,000-level regression
covers independent equal and unequal arrays, records and variants on a 512 KiB
thread stack. No new nesting limit or equality semantics are introduced.

The same verifier chain probe now takes 0.0020/0.0040/0.0062/0.0062 CPU seconds
for 601/1,201/2,401/4,001 functions, compared with 0.12/0.73/4.83/20.70 at
`f104083`. These single-run macOS observations demonstrate the removed repeated
scans, not a universal latency budget. Tests preserve duplicate-edge, blocking
call and cycle behaviour. Graph storage is linear in functions and direct calls.

EQ5: 3,000 `/usr/bin/env` launches under concurrent local validation passed.
The explanation proof fixture now preserves native error numbers and tests both
zero and nonzero codes. The original nightly cause remains unconfirmed; retain
the next hosted failure evidence before selecting a further runtime repair.
Both manual runs 46512708378 and 46513696703 passed the macOS runtime lane,
including explanation proofs in source, compile and bytecode modes. This did
not reproduce the original launch failure and does not establish its cause;
EQ5 remains open.

EQ3: [PR #770](https://github.com/sproates/panackelty/pull/770) merged to
`main` as `6dd8693` with owner approval. Focused hosted
[Check](https://github.com/sproates/panackelty/actions/runs/46509734807), pinned-action
and Linux/macOS artifact contracts passed at `930a1ea`; local workflow and
documentation checks also passed. The same workflow change is integrated into
`next` through PR #774. Hosted acceptance requires all nightly lanes and their
source-agreement gate to pass. Manual acceptance run [46512708378](https://github.com/sproates/panackelty/actions/runs/46512708378)
then exposed a CI-test isolation defect: the compiler partitions cannot invoke
Ruby. PR #775 moved the unchanged YAML assertions into the dedicated
workflow-validation suite, retaining shell-only source-agreement regressions
in the isolated suite.
The corrected shell checks pass with no Ruby on PATH; focused workflow checks
pass. Corrected acceptance run
[46513696703](https://github.com/sproates/panackelty/actions/runs/46513696703)
passed all 17 lanes and the aggregate gate at source
`143a427ce9908e6d50a3a95bd491e38b6dd32ed7`. Every lane recorded and verified
that same revision. PR #775 integrated the isolation correction into `next`;
its integration Check 46513651374 passed. The matching two-file correction for
`main` merged with owner approval in
[PR #776](https://github.com/sproates/panackelty/pull/776) at `7cba9e9`, after
[focused hosted checks](https://github.com/sproates/panackelty/actions/runs/46518986820)
passed at `62ec77c`. The merged tests exactly match the nightly-validated `next`
versions. EQ3/RM#178 is accepted: immutable resolution, per-lane verification,
failure rejection and the successful full nightly are demonstrated. No separate
issue exists. No further full nightly repetition is required for the identical
test relocation; programme progress is 80/100.

EQ4 has an integrated implementation with type, evidence, domain and checked-call
owners. All 186 original declarations are preserved apart from visibility and
location. The candidate passes 266 explanation assertions and artifact oracles;
seed refresh reached a fixed point. Coverage review passed for all 111 measured
files, 79 assertion sessions and 122 executions. Executable totals remain
22,524 lines, 1,519 functions and 17,386 branches. The same six record declarations
remain excluded; other differences are imports and relocated positions. Two
body-cache decoder short-circuit edges were not observed in this collection;
coverage percentages remain informational. Full `make check` passed in 842
seconds, including unit, functional, bootstrap, package and release smoke.
Final removal of trailing blank lines in four extracted files preserved every
measured site and produced a byte-identical compiler on rebuild. The local
coverage candidate retains its original source hashes and is not a published
report. Integration acceptance passed at `728788f`.

Three alternating compilation pairs used the same explanation-test source and
host under concurrent validation. Baseline wall times were 3.08/2.93/2.98 seconds;
the candidate took 2.89/3.00/3.02 seconds. Each pair emitted identical bytecode.
Both compiler artifacts are 1,477,994 bytes. These observations show no material
regression in the measured workload, not a universal performance guarantee.

## Performance and website impact

EQ1/EQ2 affect runtime/verification cost and allocation; EQ4 affects compilation
and bootstrap. Measure those dimensions with fixed inputs/revisions. EQ3/EQ5 may
affect validation time and reliability. The programme changes no website API or
release pins; no website promotion is required unless implementation changes a
user-facing contract, in which case record it before delivery.
