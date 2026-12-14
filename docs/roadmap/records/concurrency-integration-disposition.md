# Concurrency integration and performance disposition

Proposed development integration, 12 December 2026, for the concurrency foundation
supporting [GI#789](https://github.com/sproates/panackelty/issues/789).
**Owner decision pending.** This record does not accept the previously rejected
performance costs or allocate the work to a release.

## Current recommendation

The [compiler investigation](compiler-performance-recommendation.md) is complete.
Proceed to the owner decision on development integration with the
validated product changes. Keep the cache prototypes separate.
No hosted checks, merge or final acceptance are implied.

## Owner clarification, 12 December 2026

Performance is not settled. The owner is prepared to revisit it. The earlier
recommendation to stop investigating is not acceptance of the remaining costs,
and development integration with those costs is not the presumed outcome.
A fresh comparison of the final candidate comes before a merge recommendation.
Further optimisation remains a possible outcome of that assessment.

## Retained VM assessment, 13 December 2026

The [retained VM assessment](concurrency-retained-vm-assessment.md)
found v9 median build times 2.90–3.88% faster than the pre-concurrency
VM, with 2.27–7.65% higher peak RSS. Typed execution added 8.24–15.19%
to those build times. Cooperative workers took 1.66–1.84 times the
serial interval. Four independent VM processes delivered 3.76–3.81
times the throughput of one. Single-VM workers remain cooperative.
Performance acceptance and integration remain open.

The [schema handle trials](compact-schema-reads.md) reduced typed instruction
counts without a reliable elapsed-time gain across both encodings.
The [call entry trial](compact-call-entry.md) also left the VM unchanged.
The [field name trial](packed-schema-field-names.md)
saved time on typed uncached builds but slowed eight of nine substantial
v9 builds in the wider comparison. The allocator stays unchanged.

The [typed return study](typed-return-cost.md)
found call release more expensive than result checking. Reusing idle
contracts reduced median typed rebuild time by 3.6% in a diagnostic VM.
The [16-slot implementation](scoped-call-reuse.md)
saved 0.14–0.40 seconds at the paired median across substantial typed
builds. V9 build times were mixed. The [frame storage change](frame-storage.md)
then improved all six retention pairs against the VM before call reuse.
All nine substantial typed builds improved. Cold typed builds used
8.34 MiB more peak RSS at the paired median.
The [six-round follow-up](cold-compiler-memory.md)
found faster combined builds in every round and mixed peak RSS.
Sampled peak live heap differed by 1,344 bytes.
The [cached assembly change](balanced-cached-assembly.md)
reduced elapsed time in 15 of 16 cold and edited pairs. Peak RSS
rose in six of eight v9 pairs and fell in all eight typed pairs.
The [refreshed compilers](refreshed-compiler-comparison.md) beat
historical v9 at the median on uncached and cold builds. After an
edit, v10 took 4.12% longer than historical v9 and 13.88% longer
than current v9. The typed tree used 8.01% more peak RSS than
historical v9.
The [shared string table](shared-cache-texts.md)
then reduced the typed edit gap from 13.12% to 7.82% in a separate
trial. The wider v9 check found mixed timings and a paired median
peak RSS increase of 11.22 MiB on the codec edit. Two diagnostic
pairs showed only 3,952 extra bytes of sampled peak live heap.
The [native lookup filter](native-value-lookup.md)
saved about half a second on cold builds for both encodings.
The edited gap between medians stayed at 0.425 seconds in that
comparison. The [call trials](typed-call-arguments-and-reuse.md)
left the compiler and 16-slot VM unchanged. More slots helped cold
typed builds but gave mixed edit timings and slowed the typed tree.
[Reusing frame storage](live-call-frame-setup.md) saved 55 ms
at the paired median over eight repeated v10 edits. All four typed
tree pairs improved. Cold compilation showed no clear time saving.
[Scalar array checks](scalar-array-validation.md) cut a repeated
array workload from 150 to 100 ms. All four v10 edits improved,
while twelve cold pairs split evenly. The [cumulative v10 comparison](cumulative-v10-performance.md)
found the current compiler and VM faster in all 30 uncached, cold
and edited pairs. With default output, median edit time fell from
7.180 to 6.075 s. With v10 output, it fell from 32.285 to 31.485 s.
A v10 artifact miss still triggers a full build.
[Sorting by emitted name](typed-function-ordering.md)
then cut median uncached v10 output time from 31.395 to 16.980 s.
Edited builds fell from 31.070 to 16.635 s, with 21.92 MiB higher
median peak RSS. The
[typed body trials](typed-body-reuse.md) reused 67 of 70
modules. The smaller cache saved 0.22–0.29 s per edit but added
7.34–7.84 s cold and over 50 MiB of peak memory after editing.
The [compiled function trial](typed-code-reuse.md)
reused 1,231 of 1,283 functions. It saved 3.45–3.47 s on the
same edit and added 0.29–0.31 s cold. With
[verification and fallback](verified-typed-reuse.md), the
saving was 2.96–3.16 s. Adding a reachable helper lost all hits.
[Matching by name and identity](typed-function-matching.md)
retained 1,231 hits on both insertion and removal. The prototype
cost 0.53–0.57 s on a shared parser edit. The
[performance recommendation](compiler-performance-recommendation.md)
is to stop the trials and keep the cache separate from PR #808.
Development integration and final performance acceptance remain open.

The [compact base layout](compact-base-values.md)
reduced peak RSS in all 18 substantial paired compiler builds.
Median paired uncached savings were 50.09 MiB on v9 and 21.22 MiB
on v10. Worker snapshot charges stayed the same. The typed execution
gap remains open.

The [empty array comparison](v9-live-value-memory.md#distinct-empty-arrays-in-the-vm)
found that skipping empty slot allocations kept literals distinct and
reduced uncached build time in all six pairs. Median paired peak RSS
fell by 8.58 MiB on v9 and 5.44 MiB on v10. Keep separate identities.
Sharing changes which payloads fit worker snapshot limits.

The earlier checkpoints below retain their original measurements.

## Final-candidate reassessment, 12 December 2026

The [completed assessment](concurrency-final-performance-reassessment.md) retains
63 passing compiler/runtime cells, 20 passing worker cells, normal/sanitizer
worker correctness and four valid diagnostic profiles. Across longer builds,
ordinary-runtime median wall overhead is 2.01–2.83% and RSS overhead 9.14–12.27%;
v10 adds 25.17–26.12% wall over current v9. Worker/serial median ratios are
1.69/1.71/1.87 for W1/W2/W4. Earlier figures below remain historical evidence.

The [member-contract census](member-contract-resolution-trial.md) is complete.
Its scalar-borrowing trial is rejected: fewer instructions did not translate to
a wall/CPU improvement, and ordinary RSS rose. The
[empty-array specialisation](empty-array-member-specialisation.md) now avoids
temporary handles for eligible empty members while preserving budget/work limits.
Four paired compiler builds improve typed wall/CPU by 2.96%/2.92%, with identical
outputs. Full canonical validation passes in 1217 seconds. Ordinary RSS is higher in the initial pairs
and saved typed-array timing is mixed; neither observation is accepted or erased
by the compiler benefit. The candidate retains about 21% typed wall overhead. Ordinary memory and worker-copy attribution remain separate open items.
Performance is unaccepted; the PR remains a draft with CI skipped. The original
five-step protocol below is retained; its measurement stages are now complete.

The [packed named-value storage result](packed-named-value-storage.md)
passes full canonical validation in 1050 seconds and fresh final-executable
comparisons. Ordinary-v9 compiler wall/CPU medians improve 8.22%/7.59%; typed-v10 improves 7.41%/7.35%. Peak RSS medians change -3.32% for v9 and -0.30% for v10. Typed compilation still takes 22.94% longer than current v9 in this series.
It is retained for development; neither the historical costs above nor these
common-runtime gains establish performance acceptance. Hosted integration and
default-v10 promotion remain open.

The [checked lookup comparison](typed-call-cost.md#product-comparison)
passed full validation in 1,099 seconds against a 120 second target.
Direct function lookup reduced typed compiler wall time by 3.04% and CPU
time by 2.90%. The initial v9 wall increase of 1.98% did not repeat in six
further pairs (-0.74%). Typed compilation took 15.64% longer than v9 in
the product comparison. Ordinary performance and acceptance remain open.
The delivery maintainer should recheck v9 and saved arrays alongside the
next candidate. Keep the change in development pending that review.

The [nominal handle comparison](nominal-enum-handles.md) passed full validation in
1,100 seconds against the 120 second target. Typed compiler wall time fell 4.52% and CPU time fell 4.74%. The typed
wall median was 13.39% above v9 in this series. V9 wall medians changed
+0.40% initially and -0.22% in a separate recheck. Most v9 pairs slowed.
Ordinary performance and acceptance remain open.
Retain the change for development. The delivery maintainer should recheck
ordinary compiler and array costs under controlled load before integration.

The [flat collection checks](type-checking-after-enum-reuse.md#rebuilt-product) passed full validation
in 1,100 seconds against the 120 second target. Median time fell 27.50% and 42.86% in programs repeatedly passing
4,096-entry scalar sets and record maps respectively. Typed compiler
wall time fell 0.32% and v9 fell 0.04%. The typed median was 13.80% above
v9. Both ordinary saved workloads slowed by 0.01 seconds at the median.
Retain for development. The delivery maintainer should recheck ordinary
workloads under controlled load before acceptance.

The [updated compiler profile](compiler-profile-after-variant-matching.md) measured a 6.80% typed
wall time gap across six pairs. Direct calls remain the largest extra
instruction cost.

The [call storage trial](typed-call-storage-trial.md) cut the paired median typed
instruction count by 3.700 billion. The corresponding wall saving was
0.025 seconds and CPU time rose by 0.040 seconds. Keep the current
allocator.

The [cycle profile](typed-compiler-cycle-profile.md) measured a 7.04% typed wall
time gap. Arrays with a nominal leaf accounted for 2,273,615 of
3,391,470 dependency walks.

The [direct ordering trial](nominal-array-order-trial.md) improved elapsed time
in four of twelve ordinary typed pairs. Both series had a paired
median slowdown of 0.025 seconds. Keep the general walker. Performance acceptance remains open.

The [numeric variant index](variant-index-matching.md)
replaces the name comparison after enum type validation. Typed compiler
wall time improved in five of six pairs, with a paired median saving of
0.315 s. The v9 control also improved. Performance acceptance remains open.

The [typed variant matching change](typed-variant-matching.md)
avoids resolving a non-generic enum again when the subject holds
the expected canonical type. The integrated typed wall time improved
by a paired median of 0.105 s. V9 timings split evenly and its paired
median instruction count rose by 1.569 billion. Retain for development
and keep performance and memory acceptance open.

The [populated array trial](populated-array-member-trial.md)
removed 690,244 temporary handle allocations per typed build, but only
three of eight typed comparisons finished faster. The trial was rejected.
The runtime is unchanged and performance acceptance remains open.

The [scalar record trial](scalar-record-field-trial.md)
reduced typed instructions in eight of eight ordinary compiler pairs.
Timing gains varied and typed peak RSS rose in seven pairs. The trial
was rejected. Populated uniform nominal arrays accounted for 96.6%
of temporary handle allocations during record field resolution.

The [schema layout comparison](schema-code-layout.md)
found that moving code alone slowed v9 in five of six rounds but sped
it up in three of four rounds with fixed paths. Neither shortcut alone
showed a consistent timing benefit. All 86 compiler outputs matched.
The VM remains unchanged and performance acceptance stays open.

The [identity and live type lookup trial](type-identity-and-live-leaves.md)
reduced typed compiler instructions by about 4.15 billion, but default
v9 compilation slowed in all eight final pairs. The trial was removed.
The restored VM matches 746d5e58 byte for byte. Performance remains open.

The [native result and function-entry changes](native-results-and-function-entry.md)
passed validation in 1,105 seconds against the 120 second target.
Typed compiler wall and CPU medians fell 1.26% and 1.63%.
The typed wall median was 12.03% above v9. Higher v9 compiler and typed
array memory peaks in the first series did not repeat at the same scale.
Memory and performance acceptance remain open.
The delivery maintainer should repeat memory checks under controlled
load before integration.

## Proposed outcome

Integrate the validated feature branch into `next` as a development checkpoint,
retaining default v9 compilation and the v9 bootstrap seed. Typed v10 execution,
composite transport, disassembly and source maps remain explicitly selected with
`PANACKELTY_EXPERIMENTAL_TYPED=1`. The native-owned cooperative service remains the
selected concurrency boundary. Public worker construction, multicore execution,
HTML parsing and crawling are not delivered by this PR.

The common VM changes also affect ordinary v9 programs. Keeping the typed writer
opt-in does **not** isolate the measured ordinary-runtime overhead. One possible
disposition is to carry that unresolved cost on `next` for continued development,
subject to the owner’s decision on the measured trade-offs. Release
promotion and performance acceptance remain open.

## Evidence and proposed disposition

The [current decision record](../../NEXT_RELEASE_STATUS.md#what-the-performance-evidence-establishes)
links the pinned workloads, repetitions, comparisons and their limitations. These
figures describe separate experiments; they cannot be combined into a speedup.

| Concern | Retained evidence | Proposed disposition and review trigger |
| --- | --- | --- |
| Ordinary-runtime cost | The same indexed v9 compiler takes 13.29s on the historical runtime and 13.83s on the assessed runtime: +4.06%. Peak RSS rises from 462.891 to 527.156 MiB: +13.88%. | Reassess the final candidate before recommending development integration. Keep this concern open under GI#789 and RM#123. The delivery maintainer must present a matched representative comparison and an explicit accept/remediate recommendation before promoting this runtime to `main` or a release. |
| Typed v10 cost | Assessed compiler-source compilation takes 17.04s versus current-v9 13.83s: +23.21%, with lower RSS in that workload. Typed tree and array workloads also retain time costs. | Keep v10 opt-in and the seed/default writer on v9. The delivery maintainer must bring the retained and any materially changed workload evidence to the owner before default-v10 promotion. Further optimisation remains open if the reassessment identifies a worthwhile target. |
| Cooperative worker cost | Fixed serial/W1/W2/W4 composite-workload medians are 10.779/18.637/18.125/21.775 ms, with exact results and ownership accounting. Worker/serial ratios are 1.68–2.02×. | Reassess the cost alongside its isolation, backpressure and lifecycle semantics; do not treat the earlier retention recommendation as owner acceptance. It is one-thread coordination, not multicore scaling. The delivery maintainer must revisit the comparison if the owner model or representative workload changes; admission/copy attribution remains unresolved. |
| Recent writer and mapping changes | Focused unmapped before/after ranges overlap; all compared artifacts match. Latest full local validation and both compiler fixed points pass. | Use these results for this incremental integration, without treating them as a new broad runtime assessment or acceptance of the costs above. |

These are proposals for the owner's decision, not approved exceptions. The
implementation maintainer owns evidence and follow-up; the owner decides whether
the trade-offs are acceptable. Keep the concerns visible in the standing
performance scorecard until resolved or explicitly accepted with their review
triggers. A green correctness pipeline alone cannot make that decision.

## Bounded reassessment before the merge recommendation

The delivery maintainer will reuse the [representative assessment protocol](../../../tests/VALIDATION_PROFILE.md#gi789-bounded-representative-assessment-11-december-2026)
and fixed worker fixtures, preserving their correctness assertions and measurement
limits. Do not compare unlike compiler revisions and attribute their differences
to the runtime.

1. Pin the final compiler, current VM and retained pre-concurrency VM by exact
   hashes. Verify source and artifact equality for each matched comparison and
   confirm that the retained harness still runs the intended scenarios.
2. Execute matching v9- and v10-encoded compilers on the same host and inputs,
   emitting identical v9 artifacts to isolate execution encoding:
   uncached, empty-cache, warm-cache and edited builds. Include the retained saved
   execution workloads. Keep startup, compilation and execution results separate.
3. Repeat serial/W1/W2/W4 on fixed total composite work, with the same ownership
   and exact-output checks. Keep single-thread coordination distinct from CPU
   scaling. Reuse the original warm-up and rotated repetition protocols; do not
   benchmark alongside validation or profiling.
4. Report wall/CPU time, peak RSS and ranges, with paired revisions, commands and
   environment. Investigate inconsistent or timer-resolution-limited samples
   before drawing a conclusion. Retain the original results alongside the new
   measurements rather than replacing the baseline.
5. For a material repeatable cost, identify the largest attributable component
   before proposing a bounded optimisation. Present the owner with evidence and
   an accept, optimise or defer recommendation. No new acceptance threshold is
   assumed, and no cost is accepted merely because implementation tests pass.

This is a bounded reassessment, not a commitment to an endless optimisation loop.
An implementation trial follows a concrete finding, with unchanged correctness
checks, comparable before/after evidence and applicable validation.

## Integration evidence and sequence

The baseline before empty-array specialisation is
`1b548ce1d9016a4a3399dde70c39b5559a2a2333`.
Its base is `4f46d0f7` on `next`, with no intervening base commits at preparation.
The final product tree passed `make check` in 1157 seconds: unit 743s, bootstrap
108s, functional 298s, release smoke 12s and quick start 1s. Both compiler fixed
points and v9/v10-hosted launcher checks pass. The [validation record](../../../tests/VALIDATION_PROFILE.md#gi789-typed-source-map-replay-12-december-2026)
retains the exact hashes, earlier failed run, watchdog correction and focused
performance results. The subsequent empty-array implementation passes a fresh
canonical full run in 1217 seconds: unit 788s, bootstrap 108s, functional 299s,
release smoke 11s and quick start 2s. The current implementation and measured
trade-offs are retained in the [specialisation record](empty-array-member-specialisation.md).

Integration self-review checks ancestry, default-v9 selection, the explicit v10
switch, source-free artifact execution, the recorded acceptance boundaries and
unchanged release/workflow configuration. The implementation has incremental
component reviews and validation; this is not a new independent review of every
line in the accumulated branch.

1. Prepare a draft PR into `next` with this proposal and the retained evidence.
   Preserve the existing no-CI development policy while the decision is pending.
2. The reassessment and compiler investigation are complete. Obtain the
   owner's decision on development integration and integration checks.
3. Run the existing `next`-target hosted checks for the exact integration head.
   Their bounded Linux smoke and shared gates are not the full release matrix.
   Address failures and revalidate changed behaviour before proceeding.
4. If the owner accepts the development disposition and required checks pass,
   merge through the PR, verify the resulting branch and record the decision.
   Leave GI#789 open: the wider HTML/crawler programme and final performance
   acceptance are not completed by this integration.

No stable-tool installation, release publication or website change is included.
