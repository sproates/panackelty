[Roadmap index](../README.md) · [Current release and next work](../../../ROADMAP.md)

This is a retained planning record. Dates and checkpoints below describe their
original context; see the [roadmap](../../../ROADMAP.md) for current release status.

## Standing performance engineering — ongoing

### Release boundaries, 23 December 2026

The [independent tool releases and validation reuse plan](release-boundaries-and-validation-reuse.md)
maps the alpha.17 release jobs and component dependencies. The successful native
workflow took 1h58m16s, including 96m58s for complete validation. It proposes an
independent HTTP application pilot and qualified reuse of validation/artifacts,
with measured savings distinguished from scenarios. The owner subsequently
selected the eligibility rules and HTTP pilot. Focused Linux/macOS acceptance
passed in 37 seconds overall, including published runtime acquisition, with
application lifecycle times of 12s/14s. PR #959 merged as `039127d7`; its follow-up
PR #960 adds canonical capture and authenticated acquisition, merged as `4887869f`.
Required focused checks passed on both deliveries, with no full validation, core
smoke or package builds selected. Live positive acceptance awaits the first real
release-validation capture. The follow-through implements optional reuse on a
manual release retry, keeping fresh checks as the default and refusing invalid
evidence before packaging. The reused run cannot renew the producer's expiry.
The native archive slice implements independent Linux/macOS reuse from original
successful package jobs, with exact source/artifact checks and attempt-bound
downloads. Live validation/archive acceptance, command migration and publication
remain open; wider GI#106 acceptance is still the owner's decision. The historical
parallel package steps took 16m33s/18m22s; the saving after acquisition and transfer
costs is not yet measured. The explicit unpublished rehearsal route now requires
existing producer evidence and forbids fresh validation/builds or publication.
Live acceptance is blocked until normal promotion and an ordinary required
producer; the latest real alpha.17 release predates these evidence contracts.

### Runtime validation, 22 December 2026

GI#106 now includes the owner's selected [runtime-validation batch](../../history/performance/RUNTIME_VALIDATION_REUSE.md):
measure the three largest release-validation groups, reuse compilation and bound
parallel execution without removing assertions. The core development work keeps
the same compiler/VM and parser/crawler implementations. All 34 units passed
locally and on both hosted platforms. Two-worker group time fell from 85m26s to
44m13s on Linux and from 98m41s to 58m49s on macOS. The latter job hit its old
backstop immediately after the complete target succeeded; its cancelled workflow
status and successful test evidence are both retained. The manual backstop is
corrected, and ordinary exact-head integration checks remain required for PR #946.

Project-source loading remains a measured limitation: cache hits occur after the
loader, unlike the earlier standalone-input cache path. The next investigation,
if selected, is a project fast path preserving confinement and dependency
invalidation. This batch does not claim that cost is solved or close GI#106.

### HTML/crawl first-version disposition, 18 December 2026

The owner [accepted the first parser/crawler version](html-functional-completion.md#first-version-acceptance)
with its recorded performance limitation. The reviewed [feasibility pass](html-performance-feasibility.md)
measures about 1.55 seconds for the fixed 1,024-card extraction; the historical
matched Beautiful Soup target remains unmet. It no longer blocks first-version
implementation acceptance. Responsibility remains with the HTML/crawl programme
under RM#191 / GI#789; optimisation is deferred until separately prioritised,
and any renewed batch needs an explicit scope and budget. Release follow-through
must retain the limitation and must not claim competitive speed without evidence.
This disposition does not change unrelated performance gates or accept a new
regression. No further experiment, implementation or publication is started.

The [wrapper recovery controls](html-wrapper-attribute-recovery.md#retained-performance-controls)
compare against PR#858 with unchanged work/node counts. At size 512, ordinary
pages range from -3.55% to +0.33%, explicit/omitted tables cost 1.68%/1.67% more
and fostered rows cost 3.07% less. Medium article/div cases cost 12.79%/7.37%
more (4.814/2.669 ms). Independent review supports the bounded functional cost
with all deviations and prior cohorts retained. Comparative acceptance and the
existing foster budget breach remain open; no limits change.

The [head/document controls](html-head-special-tag-recovery.md#retained-performance-controls)
compare against PR#857. Work and node counts are unchanged. Explicit tables add
8.60%, 8.53% and 8.71% across the three sizes, or 20.178 ms at size 512; all small
controls are slower by 1.54–9.28%. This follows the preceding explicit-table
increase; both cohorts remain retained without claiming a measured cumulative
percentage. Independent review supports the bounded functional cost with
comparative acceptance and the foster work-budget breach still open.

The [generic-element/text-mode controls](html-generic-elements-text-modes.md#retained-performance-controls)
compare against PR#856 using the same compiler/VM and B/C/C/B cohorts. All size-32
controls are slower (+2.16% to +25.32%); explicit tables are slower at all sizes
(+2.16%, +6.26%, +5.75%). At size 512, ordinary pages range from -4.6% to +3.4%,
omitted tables cost 8.2% more and fostered rows 3.3% less. Work and node counts
are unchanged. Independent review supports this bounded functional cost with
deviations and retained controls explicit. The foster work-budget breach and
comparative acceptance remain open; example limits are unchanged.

The [body-element controls](html-body-element-recovery.md#retained-performance-controls)
compare against PR#855 with unchanged compiler/VM and B/C/C/B cohorts. At size
512, ordinary-page controls are 0.6–4.0% lower, fostered rows 1.9% lower, omitted
tables 1.7% higher and explicit tables 7.8% higher (about 18 ms). Independent
review supports this bounded functional disposition with retained controls and
the existing foster work-budget breach open. This is not overall comparative
acceptance or a change to example limits.

<a id="rm-123"></a>

**RM#123: Standing performance engineering** ·
[GI#263: Standing performance engineering](https://github.com/sproates/panackelty/issues/263).

**User decision, 2026-10-04:** performance is a continuing programme and a
cross-cutting requirement of substantive deliveries, not an occasional backlog
reminder. Maintain the scorecard below through deliveries, releases and planning
reports under the [performance review process](../ROADMAP_PROCESS.md#performance-impact-and-regression-decisions).
The standing programme has no lifetime completion percentage. The finite core
establishment tranche below has its own stable denominator.

## Development default after PR #810

### Functional HTML delivery balance, 16 December 2026

The [select/option slice](html-select-option-recovery.md) retains all three control
families. Largest ordinary-page medians cost 0.4–1.9% more (0.6–3.5 ms), while
largest table and foster cases are modestly faster. The new flat 512-option case
takes about 64 ms and 68,454 work units. Parser maintainers propose accepting this
bounded functional delivery, retaining controls and investigating widening costs
or practical-limit regressions. The earlier foster work-budget breach and final
comparative acceptance remain open; no limits are relaxed.

The subsequent [form/input slice](html-form-input-recovery.md) retains all three
control families. At size 512, ordinary-page medians cost 2.4–7.8% more (4–9 ms),
valid tables cost 5.0–8.7% less, and fostered rows cost 4.7% more (20 ms) than
PR#853. Parser maintainers propose accepting this bounded functional trade-off,
retaining the controls in the next slice and investigating widening costs or
practical-limit regressions. The existing foster work-budget breach remains open
under GI#789; example limits and final comparative criteria are unchanged.

The [foster-recovery slice](html-foster-recovery.md) retains mixed ordinary-page
controls and a 7.1/8.8% cost on large explicit/omitted valid tables (about 15–16 ms).
The new 512-row fostered-text profile takes about 479 ms and 27.8 million work
units, above the saved-page example's allowance. The parser maintainer retains
ordinary, valid-table and foster profiles in the next slice. These intermediate
costs are recorded without a noise explanation or final comparative acceptance;
functional completion takes priority over another optional storage experiment.

The [table slice](html-table-structure.md) retains ordinary-page controls, mixed
at 512 fragments from -4.7% to +3.4%. New 512-row tables take 211.7 ms with
explicit endings and 170.9 ms with omitted endings in the retained cohort.
Deep cell content still pays a charged ancestor scan per token. These bounded
costs remain visible while functional delivery continues; no comparative
superiority or final performance acceptance is claimed.

The [marker/button slice](html-formatting-markers.md) retains six-sample ordinary
controls: 512-fragment medians rise 0.2–0.9%; medium recovery/inline rise
11.3/14.6% (3.6/6.3 ms). These mixed observations are retained without attributing
them to noise. Bounded functional delivery continues, with final comparative
acceptance open and no extra optimisation study selected.

The [adoption slice](html-adoption-recovery.md) now activates ordered topology
only when subtree moves are required. Complete-result profiles cover actual
repair at 32/128/512 fragments; the largest median is about 960 ms and 73.5 million
logical work units. Ordinary-page controls are mixed: article128 +21.9% (7.2 ms), recovery128 +7.1%,
and inline +4.0–4.8%; 512 div/article/recovery fall 3.0/5.7/0.8%. These are
observations, not a noise explanation or universal parity. The bounded cost is
accepted for this functional slice, with comparative acceptance open. This delivers
functionality, not final performance acceptance; quadratic materialisation work
and the example's lower work allowance remain explicit.

The [formatting reconstruction slice](html-formatting-reconstruction.md) adds
active-formatting state and cloning. Six-sample existing-page controls at 512
fragments record +2.5% for div/article, -1.3% for ordinary recovery and +6.6%
for inline links, about 11 ms. This is an explicit intermediate feature cost;
retain the controls and continue implementation. The implementation owner keeps
final comparative acceptance open under GI#789.

Owner direction prioritises completing parser behaviour over further storage
experiments. Retain existing regression checks and investigate material
regressions or practical usability failures. The [ordered repair slice](html-tree-repair.md)
delivers activation, graph edits and canonical output; its 32/128/512-node controls
verify full results and record total work. Potentially quadratic traversal/output
charges remain explicit. The parser's ordinary path avoids activation;
comparative acceptance remains the implementation owner's responsibility.

### Early HTML optimisation — 15 December 2026

Owner direction moves optimisation into active implementation work now. The
[text-parent scan](html-early-optimisation.md) removes 396,032 unnecessary visits
on each 512-section profile. Paired medians improve 61.8% for div pages, 62.4%
for article pages and 65.0% for recovery pages; smaller cases also improve.
This is a pre-existing scaling issue found during regression investigation, not
a proven explanation for the incremental PR #837 slowdown below. The parser
implementation owner continues early profiling of text-merge rebuilding and
attribute lookup; final comparative acceptance is not the start of optimisation.

### HTML structural endings — 15 December 2026

The [end-tag comparison](html-scoped-end-tags.md#performance-disposition) records
an observed 19.388 ms (5.8%) increase for 512 div/paragraph sections and 0.687 ms
(7.3%) for 32 article sections. Independent review approved accepting these costs
for the bounded recovery slice, with all samples retained. The parser implementation
owner will profile representative depth/sibling mixtures and recovery frequency
before offline-toolkit comparative acceptance. No causal explanation or general
performance acceptance is claimed; existing tree-storage and lookup concerns remain.

### HTML attribute recovery — 15 December 2026

The [attribute comparison](html-attribute-recovery.md#performance-and-review)
records six samples per size against `56b76784`. Long names and the largest
unique-attribute case improve, while 32/128 unique attributes add 0.393/0.839 ms
(22.6/8.3%). Independent review approved accepting these measured costs for the
bounded recovery slice. The parser implementation owner retains quadratic name
lookup as an open item: profile realistic attribute distributions and evaluate
indexed lookup before offline-toolkit comparative acceptance. No cause is claimed
for the small-list overhead without profiling, and programme performance remains
open. The raw samples and repeatable Panackelty profile are retained.

The [v10 assessment](v10-default-performance.md) supports retaining module
reuse. The compiler maintainer should check shared invalidation on a real
project before spending more time on cache policy. A shared edit took
16.89 seconds against 6.74 seconds locally. The VM maintainer should repeat
the 2.5% array median increase with longer runs before release. Cooperative
workers cost 1.78–1.92 times the direct call on one thread. Measure copy
cost with the first representative application. The owner accepted the measured
costs on 14 December 2026. These GI#263 follow-ups remain open. The 1,033-second local validation
run for PR #810 remains part of GI#106's separate timing review.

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
[Development integration](concurrency-integration-acceptance.md)
passed hosted checks and merged into `next`. Final performance acceptance remains open.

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

The [12 December development integration proposal](concurrency-integration-disposition.md)
keeps the ordinary-runtime and typed costs below open, with explicit responsible
roles and pre-promotion review triggers. The owner's 12 December clarification
keeps performance open to revisiting. The [final-candidate reassessment](concurrency-final-performance-reassessment.md)
now passes 63 compiler/runtime cells, 20 worker cells and four profiles. Longer
builds retain 2.01–2.83% ordinary wall overhead and 9.14–12.27% RSS overhead;
v10 adds 25.17–26.12% wall. The [completed member-contract census and trial](member-contract-resolution-trial.md)
reject scalar-member borrowing despite fewer instructions: wall/CPU results do
not improve and ordinary RSS rises. A subsequent
[empty-array specialisation](empty-array-member-specialisation.md) avoids temporary
handles for eligible empty members. Four paired builds improve typed compiler
wall/CPU by 2.96%/2.92%, with exact outputs; full canonical validation passes in 1217 seconds. Ordinary
RSS and saved-array controls remain mixed. Ordinary memory, remaining typed cost
and worker-copy attribution remain open; neither owner acceptance nor default-v10
promotion is recorded.

The subsequent [packed named-value storage delivery](packed-named-value-storage.md)
passes canonical validation and fresh final-executable comparisons. Ordinary-v9 compiler wall/CPU medians improve 8.22%/7.59%; typed-v10 improves 7.41%/7.35%. Peak RSS medians change -3.32% for v9 and -0.30% for v10. Typed compilation still takes 22.94% longer than current v9 in this series.
The two-allocation prototype has lower compiler RSS than the selected faster
one-allocation prototype; that trade-off and the failed historical-count test
remain recorded. The owner has not accepted the remaining costs.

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

GI#789 acceptance work (10 December 2026): the delivery maintainer owns the
[performance analysis and optimisation checklist](typed-artifact-execution-contract.md#performance-analysis-and-optimisation-before-acceptance).
The [initial audit and comparison](../../../tests/VALIDATION_PROFILE.md#gi789-compiler-and-vm-performance-investigation-10-december-2026)
uses the same v9 compiler/source under pre-GI#789 and current VMs, then current
v10. Three full compiler-source runs per variant give median wall times of
18.95s, 21.49s and 42.65s, and median peak RSS of 460.56, 574.44 and 571.75 MiB.
The owner rejected the current overhead on 10 December 2026. The
[remediation delivery plan](typed-artifact-execution-contract.md#performance-remediation-delivery-plan)
holds default-v10 promotion, prioritises measured schema-resolution costs and
requires separate causal attribution of the v9 increase before choosing a fix.
The historical VM already includes preceding ergonomics work; identical compiler
bytes and source were used, so their differences cannot explain this paired result.
Repeat comparisons after remediation and seek explicit owner acceptance. The
delivery maintainer owns those next actions. Incremental caching, representative
programs and composed concurrency still need measurement; these initial local
samples do not establish statistical confidence or performance parity. The
rejected costs remain open and may not be carried forward as accepted trade-offs.

GI#789 first remediation checkpoint (10 December 2026):
[paired measurements](../../../tests/VALIDATION_PROFILE.md#gi789-schema-resolution-remediation-10-december-2026)
show v10 compiler-source compilation median 45.21s before and 28.33s after the
bounded resolver change, a 37.3% reduction with identical output. This is progress
against the slow candidate, not acceptance against the historical baseline.
The eight-run balanced v9 follow-up gives 20.695s before and 21.890s after, a 5.8%
median slowdown. The delivery maintainer owns a controlled binary-layout comparison;
the checkpoint stays provisional and the cost may not enter acceptance without
resolution or explicit owner disposition. A historical-VM control
with only larger Value padding raises median RSS from 461.70 to 576.91 MiB,
supporting layout/allocation costs as a major contributor without proving exact
attribution. The delivery maintainer next owns the bounded layout experiment,
continued profiling and final workload comparisons. All residual concerns remain
open; no performance acceptance is claimed.

The [compact-header checkpoint](../../../tests/VALIDATION_PROFILE.md#gi789-compact-value-header-and-code-placement-investigation-10-december-2026)
reduces Value from 88 to 80 bytes on the measurement host, lowering full-compiler
median RSS by 62.22 MiB (10.7%) for v9 and 59.03 MiB (10.2%) for v10. Timing
ranges overlap; no speedup or parity is claimed. Separately linked v9 controls
show a 1.2% median difference rather than the earlier 5.8%, without proving its
cause. Remaining ordinary/typed execution costs and final acceptance stay open.
Matching v9/v10 profiles and broader workload comparisons are next; default-v10
promotion remains held.

The [cleanup and HTTP classification checkpoint](../../../tests/VALIDATION_PROFILE.md#gi789-empty-cleanup-calls-10-december-2026)
removes empty metadata cleanup calls, releases only resolved generic arguments
and rejects unrelated HTTP operation names before table lookup. Reviewed failure/
retry and exact-ID tests pass. Separate paired series show modest reductions:
cleanup v9/v10 wall medians improve 2.1%/1.5%; the HTTP follow-up v10 median
improves from 26.46 to 25.52s (3.6%). The latter also changes v9 timing despite
v9 skipping that runtime classifier, so code-placement/measurement uncertainty
remains explicit. All 27 compiler outputs are identical. Final v10 still takes
24.9% longer than v9 in the follow-up. Contract construction/allocation is the
next measured target; broader comparisons and final acceptance remain open.

The [live core-handle checkpoint](../../../tests/VALIDATION_PROFILE.md#gi789-live-core-handle-sharing-10-december-2026)
shares existing immutable core handles within each owner, with a charged
104-byte owner index on this host and no retained handle cache. Native, complete
typed-execution and focused sanitizer checks pass after independent review.
Paired v10 median time falls 25.58 to 24.61s (3.8%) and retired instructions
fall 3.9%; all 15 compiler outputs match. Ordinary-v9 median is 1.6% slower,
and RSS medians rise slightly within overlapping ranges. Those concerns remain
open. Final v10 is still 17.6% slower than v9 in this series.

The [cached-build and saved-workload follow-up](../../../tests/VALIDATION_PROFILE.md#gi789-cached-builds-and-saved-workloads-10-december-2026)
records 120 observations across three rotated series, including 750 hello
launches in 15 timed batches. All expected outputs and cache reference bytes
match. Against the preceding VM, typed retained-tree, cold-cache and edited-build
medians fall 8.1%, 5.4% and 8.5%; typed arrays show no improvement. Current typed
execution still takes 33.7% longer than v9 on repeated trees, 21.3% on arrays,
and 18.6%/18.0% on cold/edited builds. Warm builds take 0.04–0.07s, too close to
timer resolution for fine percentage comparisons. Ordinary-v9 time/RSS concerns
remain open. Performance acceptance, final full validation and default-v10
promotion remain held.

The [constructor scratch checkpoint](../../../tests/VALIDATION_PROFILE.md#gi789-constructor-operand-scratch-10-december-2026)
removes temporary heap operands for constructors of up to eight members and
shares their dispatch block. Reviewed boundary/ownership tests and 7,192 allocation
failures pass normally and under sanitizers. Final paired tree medians improve
1.1%/1.7% for v9/v10 and arrays improve 7.9%/3.3%. All 80 observations across the
initial, follow-up and final series retain correct outputs. Final compiler wall
medians are +0.1%/-1.2%, with instruction counts +0.5%/+0.1%; the earlier mixed
compiler results remain visible, so compiler speed is inconclusive. Ordinary-v9
concerns, performance acceptance and promotion remain held.

The [live call-contract checkpoint](../../../tests/VALIDATION_PROFILE.md#gi789-live-call-contract-sharing-10-december-2026)
shares immutable nongeneric environments only while callers retain them, with
charged owner-local weak slots. Reviewed quota, lifetime and failure/retry tests
pass; existing work limits and value checks remain intact. All 36 measured outputs
match. Typed tree median time improves 12.0%, with instructions down 12.1%; compiler
v10 time improves 1.2%, with instructions down 1.8%; arrays are unchanged. Ordinary
v9 medians worsen 1.4–2.4% with overlapping ranges, so that concern
remains open. A [separate balanced v9 follow-up](../../../tests/VALIDATION_PROFILE.md#gi789-controlled-v9-follow-up-10-december-2026)
checks all 48 measured outputs and six warm-ups: tree median improves 2.28%,
but arrays/compiler worsen 1.43%/1.10%. Pair directions are mixed and ranges
overlap; instruction medians change by less than 0.1%. This does not establish
no regression. A fresh typed compiler profile confirms residual call setup and
value/allocation work. The [lookup experiment and partial layout control](../../../tests/VALIDATION_PROFILE.md#gi789-typed-function-lookup-10-december-2026)
retain all 64 correct measured outputs. Name-based typed lookup is rejected:
compiler median time worsens 6.12%, with no demonstrated tree/array benefit.
The runtime returns to its preceding baseline; useful entry regression tests stay.
Partial-layout v9 array/compiler medians improve 1.43%/1.05%, so the preceding
slowdown does not repeat there, but causal attribution and final v9 acceptance
remain open. This led to the direct-call index work below.

The [verified direct-call index checkpoint](../../../tests/VALIDATION_PROFILE.md#gi789-verified-direct-call-indices-10-december-2026)
reuses the existing instruction field after verification, with bounds and exact
pointer checks before callee access. External entry and owner/value checks remain.
Reviewed cache/re-verification regressions and full native, sanitizer, fault and
typed execution checks pass. In 48 paired observations, typed compiler median
time improves 3.76% with instructions down 0.78%; typed trees improve 1.19%,
and typed arrays are unchanged. V9 compiler median time worsens 6.16% in that
matrix; a separate six-pair follow-up plus two warm-ups gives effectively
unchanged time (-0.26%), so the slowdown does not repeat there. Both series
remain visible and ordinary-v9 acceptance is still open. Retain the candidate
on the development branch and audit residual typed value-validation/metadata
work next. Performance acceptance, final full checks and promotion remain held.

The subsequent [schema fast-path experiment](../../../tests/VALIDATION_PROFILE.md#gi789-schema-fast-paths-10-december-2026)
was rejected. Three shortcuts reduced typed compiler instructions by 1.33%,
but a warmed 60-launch comparison (12 warm-ups, 48 measured observations)
showed ordinary-v9 compiler median wall time up 3.97%, slower in all four pairs.
Typed compiler wall time improved only 0.42%, with mixed paired results.
The runtime is restored to the preceding direct-call index checkpoint; exact
work-limit, resolution and allocation-order regression tests are retained.
The evidence does not establish a cause for the slowdown. Repeated generic
environment validation during call construction remains a candidate for audit,
not an implemented optimisation. Acceptance and promotion remain held.

The [call-environment validation experiment](../../../tests/VALIDATION_PROFILE.md#gi789-call-environment-validation-10-december-2026)
also failed to improve performance and was rejected. Its fixed warmed series
shows typed compiler median time up 0.90%, slower in all four pairs, with
instructions up 0.09%. The previous runtime is restored; maximum-arity, public
validation and allocation-rollback tests are retained. Normal/sanitizer and
complete typed-execution checks passed for the candidate. The next bounded
experiment is terminal equality: assembly confirms traversal-stack setup before
simple comparisons, but its cost and any benefit from separation are unmeasured.
Exact comparison and allocation behaviour must remain unchanged. Performance
acceptance and promotion remain held.

The [terminal equality investigation](../../../tests/VALIDATION_PROFILE.md#gi789-terminal-equality-10-december-2026)
tested two distinct implementations; both were rejected. The first slowed
compiler medians 7.81% (v9) and 5.90% (v10). The second variant inlined its
classifier but still worsened medians 5.74% and 4.54%, despite lower instruction
counts. Separate focused tests showed terminal gains but
continued deep-equality losses. The runtime is restored; endpoint, mixed-value
and exact traversal-growth regression tests are retained. Next, characterise
root kinds, terminal decisions, nested visits and depth/allocation frequencies
in the retained compiler workloads before another refactor. Diagnostic counts
will require byte parity and are not performance evidence. Acceptance remains open.

The [compiler equality census](../../../tests/VALIDATION_PROFILE.md#gi789-compiler-equality-census-10-december-2026)
now supplies that diagnostic evidence. Four runs per probe preserve exact compiler
bytes and base counts: 170,571,073 calls, 132,466,511 structural roots, at most nine
live traversal frames and no traversal-growth allocations. The record-name
refinement accounts for all eligible roots; declaration and module identity
labels contribute 99.79%. Repeats agree within each format; v9 and v10 use
different raw label spellings but have the same counts. Counts are main-thread
events, not timings or source-call attribution. The next bounded experiment is
a name-mismatch prefilter in the two signature-array lookups, retaining full
identity checks and last-match behaviour. No product change or speed-up is claimed
here; performance acceptance and promotion remain held.

The [signature lookup experiments](../../../tests/VALIDATION_PROFILE.md#gi789-signature-lookup-experiments-11-december-2026)
reject both rewrites. Name-prefilter compiler medians worsen 7.14% (v9) and
7.31% (v10); reverse indexing fails its separate v9 screen. Original compiler
source is restored, with 24 lookup regressions retained and all 4,057 focused
assertions passing. A subsequent entry/return observer identifies 61,101 body
lookups over 1,655-entry arrays, totalling 101,122,155 full-scan comparison
opportunities; emission lookup contributes 360,790. Both baseline formats agree
and preserve exact output bytes. Counts are not timings or proof of shared array
identity. Next, assess an immutable name-bucket index bound to the exact signature
set and shared through body contexts, preserving full identity and last-match
selection while measuring construction and retained memory. No optimisation is
retained from this checkpoint; acceptance and promotion remain held.

The [shared body-signature index](../../../tests/VALIDATION_PROFILE.md#gi789-shared-body-signature-index-11-december-2026)
is retained as a development improvement. One immutable index per complete checking
pass is shared through guards, bodies, effects and derived contexts; lookup keeps
full identity and last-match behaviour. All eight measured compiler pairs improve:
v9 medians fall 19.050 to 12.970s (31.92%), and v10 22.455 to 16.765s (25.34%).
All outputs are byte-identical. The v10/v9 median gap nevertheless grows from
3.405 to 3.795s (29.26% over indexed v9), and v10 peak RSS median rises 8.84 MiB
(1.71%, with overlapping ranges). These concerns remain open. Focused suites pass
4,071, 467 and 14 assertions; the saved v10 fixture passes 32. Candidate v9
self-compilation and the rebuilt typed writer preserve exact compiler bytes.
Next, attribute typed work in index construction and repeated lookup before
another rewrite. Final seed/full validation, broader performance acceptance and
default-v10 promotion remain held.

The subsequent [schema attribution census](../../../tests/VALIDATION_PROFILE.md#gi789-typed-schema-attribution-11-december-2026)
finds one index construction and 61,101 lookups, with no collection traversal
inside the lookup hook intervals. Two repeats per format agree exactly and all
four compiler outputs match the frozen baseline. The typed workload makes
126,017,375 schema-resolution calls and 31,106,671 successful handle allocations;
more than 99% of each occurs outside the selected construction/lookup intervals.
These are overlapping event counts, not elapsed-cost attribution. Four native
profiles retain exact outputs but fail their endpoint-coverage gate, so their
resolver/allocation call chains are exploratory evidence only. A second repeated
census identifies 3,324,410 allocations (10.69% of the total) within requests
that could reuse an already-retained call result. This selects a bounded reuse
trial; it does not predict speed-up. Performance acceptance remains open.

The [retained call-result trial](../../../tests/VALIDATION_PROFILE.md#gi789-retained-call-result-schemas-11-december-2026)
reuses an existing result handle without new persistent storage, preserving
ordinary resolution on misses and failed retains. Full normal native-unit and
native-fault suites pass, including 7,142 injected allocation failures; focused
sanitizer schema checks also pass. All 20 compiler outputs match exactly. In the
four paired rounds, v10 median wall time falls 16.635 to 16.520s (0.69%) and retired
instructions fall 1.00%; wall time improves in three pairs and rises in one.
V9 wall changes split evenly in direction, with medians 12.750 and 12.725s.
This is a small development improvement, not a general performance guarantee or
proof of no v9 regression. V10 median peak RSS falls 0.82% in this series, which
does not resolve the earlier memory concern. The typed median remains 29.82% above
v9. Next, quantify repeated resolution during record-member validation and call
construction before choosing another optimisation. Final seed/full validation,
wider performance acceptance and default-v10 promotion remain open.

The subsequent [resolver-origin census](../../../tests/VALIDATION_PROFILE.md#gi789-resolver-origin-attribution-11-december-2026)
finds 27,782,261 remaining handle allocations in the fixed typed compiler workload.
Record-field resolution accounts for 12,955,799; call-construction parameters and
results account for 7,435,062. Closed collection-root requests account for
16,838,227 allocations across all origins (60.61%), including their descendant
handles. Two diagnostic repeats agree exactly and preserve the frozen compiler
output. These counts motivate a bounded trial of weak sharing for closed compound
roots; they are neither live-hit counts nor predicted runtime savings. The trial
must preserve generic binding and weak-slot cleanup, keep per-handle storage
unchanged, and demonstrate useful reuse and whole-workload performance before
retention. Performance acceptance remains open.

The [closed-root sharing trial](../../../tests/VALIDATION_PROFILE.md#gi789-closed-compound-root-sharing-11-december-2026)
now demonstrates 13,917,409 live hits and 51.04% fewer schema-handle allocations
on the fixed typed compiler workload. Full normal and sanitizer native suites
pass. The first ordinary-link timing series improved v10 but slowed v9 and was
not retained as-is. A separate sharing-plus-schema-last comparison improves
v10 median wall time from 17.415 to 16.590s (4.74%), with all four pairs faster.
V9 medians are 13.420 and 13.280s, with mixed pair directions; its median peak
RSS rises 5.97 MiB (1.14%), which remains an unresolved memory observation.
This supports provisional development retention, not programme acceptance.
Typed execution remains 24.92% above v9 in this series. Next, attribute the
remaining typed execution cost and assess the memory observation; final
seed/full validation, broader performance acceptance and default-v10 promotion
remain open. No website or release-publication change is involved.

The [post-sharing investigation](../../../tests/VALIDATION_PROFILE.md#gi789-isolated-core-structural-check-11-december-2026)
retains four valid interior profiles and two identical work censuses. Scalar
roots account for 25,956,611 structural checks; only 5,749 eligible child visits
find a live weak slot. This favoured an isolated scalar trial over broader child
sharing. That trial is rejected: typed median wall time rises 4.32%, with three
of four pairs slower and effectively unchanged retired instructions. The
retained runtime is restored exactly; additional scalar regression tests remain.
Four separate v9 memory diagnostics observe no main-thread schema owners and
only small, mixed live-allocator differences at execution return and cleanup.
They neither explain nor erase the earlier RSS observation. No further runtime
trial is selected here. Representative workload, memory, worker and final
programme acceptance remain open; no default-v10 promotion is authorised.

The owner-directed [bounded representative assessment](../../../tests/VALIDATION_PROFILE.md#gi789-bounded-representative-assessment-11-december-2026)
now completes all 63 cells with exact outputs and expected cache traces. Both
ordinary runtime arms use the same current indexed v9 compiler; this isolates
runtime changes rather than comparing different compiler implementations.
Uncached medians are 13.29s historical, 13.83s current v9 and 17.04s current v10.
Across uncached, empty-cache and edited builds, current ordinary wall overhead is
3.5–4.1% and peak-RSS overhead 9.5–13.9%; v10 adds 23–27% wall time over current
v9 while using 3.9–6.0% less peak RSS. Tree/array typed costs remain visible too.
Unchanged cached builds measure 40/40/50ms, too coarse for a precise ratio claim.
Five existing worker correctness selections pass, but the current native task
owner is single-threaded/cooperative and source adapters expose send/receive,
not owner creation. Representative worker throughput, latency and scaling remain
unmeasured. Three repetitions per scenario provide descriptive evidence, not
statistical confidence or general acceptance. No runtime change or further
optimisation trial was made; performance acceptance and default promotion remain
explicit owner decisions.

The [cooperative byte pipeline assessment](../../../tests/VALIDATION_PROFILE.md#gi789-cooperative-byte-pipeline-assessment-11-december-2026)
now passes all 16 fixed runs and lifecycle/output checks. For the same 256-record
normalisation workload, median native time is 0.533s serial and 1.105/1.584/1.801s
with one/two/four cooperative handlers. The 2.07x/2.97x/3.38x ratios are a material
cost of this current pipeline, not a historical regression or multicore scaling
result. Peak RSS rises by 0.102–0.180 MiB in this fixture. Runtime code is unchanged.
The delivery maintainer owns the unresolved cost; the next bounded diagnostic
will distinguish resumption, task bookkeeping and host observation before any
fix is selected. Transport attribution, composite performance, per-record latency
and explicit acceptance remain open. Broad compiler micro-optimisation stays
stopped and default-v10 promotion remains held.

The [bounded execution-path attribution](../../../tests/VALIDATION_PROFILE.md#gi789-worker-execution-attribution-11-december-2026)
now passes all 25 separate fixed cells. Median native times are 0.538s direct,
0.640s resumable, 1.089s for a queue-free worker group, 1.103s full pipeline and
1.096s with read-only observation disabled. The no-queue group already exhibits
substantial extra work; observation removal has mixed pair directions. The next
target is repeated task/group bookkeeping around each instruction, beginning with
an invariant audit that preserves cancellation, failure and authority boundaries.
No runtime fix, additive cost allocation or transport attribution is claimed.
The earlier 16-cell series stays intact and is not pooled with these controls.

The [final bounded scheduler assessment](../../../tests/VALIDATION_PROFILE.md#gi789-final-scheduler-assessment-11-december-2026)
passes six profiles and all 96 checked batches on the unchanged runtime.
Instruction-execution ancestry is separated from task-pump self work, but merged
addresses prevent attributing a substantial cost to the removable preparation
scan. Independent review supports stopping this search without another state
counter or runtime trial. The scan guard remains an unselected hypothesis;
remaining overhead is neither dismissed nor accepted. The delivery maintainer's
consolidated [decision record](../../NEXT_RELEASE_STATUS.md#current-concurrency-decision-record)
now presents retained gains, unresolved costs and remaining acceptance gates.
The supported State-poll regression covers same-time READY-count transitions;
the earlier real-network test label was too broad because the task owner exposes
no network grant. The recommended continuation is application completion/drain
semantics and a representative composed native-owned
service case. Public owner construction and multicore execution remain explicit
scope decisions. Performance acceptance is still the owner's decision.
No broad compiler rerun or default-v10 promotion follows from this assessment.

The [READY-root trial](../../../tests/VALIDATION_PROFILE.md#gi789-ready-root-trial-11-december-2026)
replaces only the worker group's preliminary registered-root scan with an exact
count. Normal and supported sanitizer native checks pass, as do all 48 fixed
observations. One/two-handler wall medians improve 3.35%/5.37%; two handlers improve
in all six pairs with separated ranges, and every worker instruction pair is
lower. Four-handler wall time and serial remain mixed; serial's median rises
0.44%, while four-handler RSS rises in five of six pairs. Independent review
supports retention. Canonical make check passes in 1227.4 seconds, including
unit, bootstrap, functional, release-smoke and quick-start checks. The
scheduler cursor, preparation and failure boundaries remain unchanged; broader
performance acceptance stays open.

The [post-guard attribution check](../../../tests/VALIDATION_PROFILE.md#gi789-post-guard-worker-attribution-11-december-2026)
passes all 60 fixed observations. Against the original runtime, the retained
guards reduce queue-free group and W1 pipeline medians by 11.19%/11.24%, with all
six matched pairs faster in each mode. This confirms the existing change, rather
than adding another optimisation. Current group/resume time remains 1.492 times;
pipeline/group is 1.015 times with mixed rounds and cannot be attributed to copies.
Direct execution is 1.43% slower by median, with mixed pairs; ordinary-runtime
parity and broader performance acceptance remain open. A source audit records
3,793,920 payload bytes copied across the fixed byte pipeline, not their duration.
An exact READY count remains an unmeasured candidate; no runtime change or further
timing trial is selected by this evidence-only checkpoint.

The [combined scheduling guards](../../../tests/VALIDATION_PROFILE.md#gi789-combined-scheduling-guards-11-december-2026)
now skip unchanged outcome collection and settlement scans while preserving all
pump preparation and instruction-level failure checks. All 72 fixed observations
pass. One/two/four-handler wall medians improve 9.87%/13.84%/17.47% against the
original runtime, with every matched worker pair faster. The serial control is
1.43% slower, with four of six pairs slower; that remains unresolved. Worker
instruction medians fall 11.58–26.52%, while small RSS differences have no assigned
cause. Independent review and normal/supported sanitizer native suites pass.
A stale expected package inventory caused the first full-check failure and has
been corrected. The four stale typed-worker registry test expectations are also corrected and
reviewed, with 764 focused compiler tests passing. Final canonical make check
passes in 1,184.3s, including unit, bootstrap, functional, release-smoke and
quick-start checks. Both guards are retained on the development branch; broader
concurrency performance acceptance remains open.

GI#789 endpoint descriptor observation (9 December 2026): descriptors reuse bounded
parameterised schema storage and the existing Value schema pointer. Minting retains
the descriptor and charges one Value header; binding compares the declared payload
under existing schema work bounds. No scheduler or message copy is added.

GI#789 generic handler observation (9 December 2026): native entry passes closed
type arguments through the existing checked call environment. The frame owns
retained handles and releases them on completion, cancellation or failed setup.
No scheduler, message-slot or payload-copy cost is added. Generic call metadata
uses the existing schema budget; final workload acceptance remains pending.

GI#789 handler admission observation (9 December 2026): dispatch retains the
existing snapshot rather than copying it again. Admission resolves a temporary
closed call contract for exact schema comparison, followed by ordinary checked
frame construction; the temporary contract is released before task admission.
The worker-group controller retains one additional borrowed Program pointer.
Representative end-to-end workload acceptance remains pending.

GI#789 native service observation (9 December 2026): configured queues reuse the
existing service and wait records; no per-message wrapper or additional scan is
introduced. Typed sends incur the already recorded snapshot copy. Native receives
report readiness and borrow the retained snapshot rather than copy its payload
again. This does not measure future typed language completion or handler dispatch.

GI#789 native queue observation (9 December 2026): typed admission adds bounded
snapshot planning/copy to the existing queue lifecycle, with no scheduler change.
A mode-selected payload union preserves the 40-byte message slot; the queue
controller grows from 80 to 96 bytes on this Mac. Snapshot workspace is allocated
only for typed queues and reported separately. Representative workload acceptance
remains batch-end work.

GI#789 native snapshot observation (9 December 2026):
Preliminary local cost evidence: `build/vm/test_snapshot --bench` took 4.286 ms
for 1000 snapshots of a 64-Nat array, versus 0.151 ms for shallow array construction
retaining the original elements. These perform different work; the latter provides
no isolation or retained-payload bound. The snapshot charged 6508 bytes, with
540752 bytes of separately reported workspace for the test configuration. The
reservation pointer increases Value headers from 80 to 88 bytes on this Mac.
This affects ordinary values too and remains a batch-end memory/performance
review item. The delivery maintainer owns representative workload measurements
and the final disposition; retaining this simple ownership model during development
is proposed, not final performance acceptance. No new numeric gate is introduced.

See the [snapshot checkpoint](composite-worker-payload-contract.md#native-development-checkpoint-9-december-2026).

Strings/local updates observation (3 December 2026): final paired compilation
of the same compiler source produced identical bytecode in 15.39s with the
baseline and 16.08s with the candidate. The 0.69s increase is a limited observation,
not an isolated parser-cost measurement. The delivery maintainer recommends
retaining the semantics and monitoring representative compilation under RM#123;
plain strings and simple local interpolation retain a fast path. See the
[batch evidence](strings-and-local-updates.md). No performance milestone is closed.

Named/default arguments observation (3 December 2026): compiling the same compiler
source with the baseline and final candidate produced identical bytecode in
15.10s and 15.19s respectively. Earlier development pairs measured 14.99s/15.10s
baseline and 15.83s/15.07s candidate, with the order reversed for the second pair.
These samples do not establish a consistent
regression. Omitted defaults use one pure declaration-owned helper call each;
existing positional calls retain their emitted code. The delivery maintainer
records this trade-off in the [batch evidence](named-arguments-and-destructuring.md).
Representative runtime optimisation remains under RM#123; no new timing threshold
or completed performance milestone is claimed.

GI#518 delivery observation (20 October 2026): the public API migration passed
canonical `make check` in 509 seconds on the macOS developer checkout, with warm
build artifacts and the configured three unit workers/one bootstrap worker.
The earlier runtime slice took 629 seconds, but these are different workloads,
not a paired speedup measurement. New acceptance exercises 1 MiB byte boundaries,
16 connections/four requests and real ten-second/one-second deadlines. The final
acceptance timing is retained in its
[register](../../design/routed-http-server/acceptance-register.md). These checks
establish bounded behavior, not throughput, resident-memory or latency baselines.
No new numeric performance gate is introduced. GI#106 reassessment and RM#56
representative runtime measurements retain their existing ownership and next
actions; this feature delivery does not close them.

P03c delivery observation (25 October 2026): canonical `make check` passed in
699 seconds (unit 404 seconds) against P03b's previous 680-second run (unit
399 seconds). This adds Git manifest/lock/shared-snapshot acceptance and is not
a matched performance experiment. A small local TLS diamond measured 0.67-second
cold lock and 0.18-second warm project run; the latter was 0.19 seconds in the
full run. Shared snapshots avoid duplicate acquisition/hash work within a graph;
file hashing uses 64 KiB reads. The package-tool handoff test proves no compiler
or seed rebuild after package-only edits. Keep the existing GI#106 alpha.15
validation-latency disposition: the delivery maintainer owns representative
baseline and bounded improvements, with owner acceptance still required. No
new speed threshold, waived assertion or completed performance milestone is
claimed. See [P03c evidence](../../design/PACKAGE_GIT_INTEGRATION_ACCEPTANCE.md).

P03d adds mixed remote-source acceptance tests without changing production
code, so there is no package runtime performance impact. Validation includes
additional selective updates and failure recovery against private TLS peers.
Canonical `make check` passed in 792 seconds versus the previous 699-second
P03c run, with different workloads and machine conditions. The
[remote acceptance record](../../design/PACKAGE_REMOTE_ACCEPTANCE.md) retains
that qualification; GI#106 ownership and owner acceptance remain unchanged.

P04a formats diagnostics only on failure and keeps bounded dependency
context. Successful acquisition and digest algorithms are unchanged; no runtime
speedup is claimed. Diagnostic acceptance adds transcript comparisons and recovery
commands to validation. Canonical make check passed in 709 seconds on macOS
arm64, versus 792 seconds for P03d under different workloads and conditions;
this is not a matched performance comparison.
GI#106 validation-latency ownership and owner acceptance remain unchanged. The
package-tool handoff check continues to prove compiler build independence.

The modules programme remains the principal feature initiative;
its checked declaration/signature identity slice merged in PR#275 as `0bcf092`;
bounded body identities merged in PR#284 as `9f8f8a0`. Ordinary expressions and
control flow merged in PR#297 as `1ffd023`; aggregate, pattern and generic
inference complete slice 2. [PR#321](https://github.com/sproates/panackelty/pull/321)
and [PR#326](https://github.com/sproates/panackelty/pull/326) complete slice 3 on
`next`, and [PR#327](https://github.com/sproates/panackelty/pull/327) completes
slice 4. [PR#329](https://github.com/sproates/panackelty/pull/329) completes
slice 5 effects/await on `next`; PR#349 now integrates and completes all seven
slice-6 identity-emission and standalone-loading gates on `next`. PR#351–PR#354
deliver Slice 7's retained pattern, declaration, local-annotation and explicit
call-type spans. This delivery closes Slice 7 acceptance with direct/receiver
under-arity diagnostic checks and the existing source-map identity/staleness
matrix. Slice 8 now has a coordinated compiler and standard-library namespace
migration, refreshed seed fixed points, and passing native, browser-WASI and
installed-package acceptance. Compiler APIs and selected imports cover the
compiler/tooling graph; standard-library modules publish documented APIs. The
public namespace subset passes source and saved-v9 execution. Project
compilation always uses checked identity emission; the flat compatibility path
has been removed. The previously deferred Map/Set receiver inference case
passes identity checking. An exhaustive identity-only check passes all 59
functional, compiler-contract, and top-level example roots. PR#358 merged this
acceptance to `next`; the 59-root audit now runs in the functional phase of every
canonical `make check`. Slice 8 receives its full scope credit on that merge. See
the current Slice 8 assessment and validation profile.
The matched clean canonical checks took
202s on base `d5dd68a` and 204s on the candidate; a single pair does not establish
causation. Both exceed the 120s budget. The slice 6 acceptance disposition is recorded in the
[slice 6 validation profile](../../../tests/VALIDATION_PROFILE.md#namespace-identity-emission-and-loading--2026-10-08).
Compiler understanding
remains paused. The selected build/validation baseline is established below;
no optimisation, runtime/resource benchmark execution, backend investigation or
automation starts with it. Remaining baseline scope requires separately selected
delivery. Website performance work remains
deferred, and ordinary website content updates wait for the next supporting
release; existing publication correctness defects retain their separate treatment.

### Continuous scorecard

**GI#789 incremental writer.** [Two paired rounds](typed-module-cache.md)
reduced the local v10 edit from 16.69–16.70 to 6.81–6.90 seconds.
Cold builds added 0.18–0.80 seconds and 6.31–26.39 MiB peak RSS.
Shared parser edits stayed close to baseline. Repeat representative
edit sequences with v10 as the development default. The compiler
maintainer owns that follow-up under GI#263.

**GI#789 after PR #809.** The [merged assessment](merged-concurrency-performance.md)
found an uncached median of 12.38 seconds for the typed compiler emitting v9,
down from 35.90 on the slow VM. After a small edit the same compiler took
5.44 seconds writing v9 and 16.03 writing v10. Edited peak RSS increased
from 227.23 to 600.39 MiB between formats. The cooperative worker batch cost
1.74–1.95 times the serial interval. The [module cache comparison](typed-module-cache.md)
covers cold builds, local edits and shared edits. Keep the worker cost visible for workload selection.
The owner retains the performance decision.

**7 November 2026, RM#28 persistent-cache candidate:**
[one-shot incremental compilation](../../internals/COMPILER_PERSISTENT_REUSE.md) measures
fresh, cold-cache, unchanged and edited builds separately. Cache construction
and typed-body decoding are material costs; the feature remains opt-in. The
delivery maintainer owns the recorded measurements; full local validation passed
in 551 seconds. Proposed
disposition: retain the faster edited/unchanged paths with the documented cold
cost, subject to owner review before integration. This does not complete GI#106
or establish a replacement validation-time budget.

| Area / existing work | Established target and current evidence | State, responsible role and next action |
| --- | --- | --- |
| Developer/build feedback · [RM#28: Incremental and modular builds](independent-website-publishing.md#rm-28) / [GI#106](https://github.com/sproates/panackelty/issues/106) | 2026-10-12 macOS arm64: clean-check median 608.81s at two workers; warm `check-compiler` median 114.44s at two workers and 105s at four; one fresh-cache probe 0.30s. PR #389 and same-tree post-merge Check took 8m11s and 10m14s; both passed. Earlier 120s/15s/75s/60s figures remain historical. A reused-tree `make check` for the diagnostics slice passed in 413s; this is not a matched performance comparison. | The [local/CI inventory](../../../tests/VALIDATION_PROFILE.md#gi106-workflow-inventory) and [representative change-impact map](../../../tests/VALIDATION_PROFILE.md#gi106-change-impact-map) are recorded. All three earlier `next` push failures followed green PR Checks on identical product trees. Paired jobs also used identical runner and base-image versions within each OS; Linux regions differed. This rules out image-version drift as an evident explanation, but the historical failures remain unexplained. PR #392's first hosted run exposed a test-ordering mistake: the checkpoint check ran in the compiler harness before the VM test binary was built. Moving it to the VM contract runner fixed the order; the corrected local VM suite and compiler harness passed. Corrected head `0609d09` passed all checks in [PR run #38224322156](https://github.com/sproates/panackelty/actions/runs/38224322156) (8m45s); merged as `6597c16`, whose [post-merge run #38225333320](https://github.com/sproates/panackelty/actions/runs/38225333320) passed (9m24s). That historical disposition is superseded by the owner-directed cadence change below. PR #394 kept all four compiler experiments on every PR in both OS lanes and skipped their exact-tree repeat on `push`; the [first post-merge run](https://github.com/sproates/panackelty/actions/runs/38228244756) confirmed they were skipped in both compiler lanes while the product gates passed. The PR run took 8m34 and the post-merge run 8m30, so this pair does not demonstrate a total wall-time improvement. It does remove measured experiment work from the repeated post-merge lanes without reducing product gates. PR #389 corrected the isolated measurement fixture and documented a direct single-probe command; PR #390 records paired CI evidence. Runtime/compiler behavior and required product coverage are unchanged. The owner accepted the current workflow for Alpha.13 on 2026-10-15; That alpha.13 gate remains accepted. On 2026-10-20 the owner reopened the work; the [alpha.15 milestone](next-release--agreed-scope-2026-10-06.md#alpha15-validation-speed) now requires measured local/CI improvements with preserved assertions and owner acceptance. Implementation has not started; the delivery maintainer owns the baseline, bounded fixes and acceptance evidence. |
| Compiler/runtime/resources · [RM#56: Performance baselines](groomed-development-and-engineering-work.md#rm-56) / [GI#141](https://github.com/sproates/panackelty/issues/141) | Prior profiles and source assessment exist; no maintained representative compile/run, startup, throughput/latency, memory or artifact-size baseline is accepted. No general numeric runtime budget is established. | Planned baseline; execution not started. Baseline delivery owner to be assigned when selected. Next: agree representative correctness-checked workloads, measurements, repeats and noise calibration before thresholds or optimisation. |
| Website preview service · [RM#101](current-status-and-grooming-2026-10-01.md#rm-101) / [GI#162](https://github.com/sproates/panackelty/issues/162) | Local existing 52-file assembly matched byte-for-byte. Saved-bytecode startup 16–18 ms; small requests 7.0–7.9 ms versus Node 0.15–0.21 ms; largest 706,607-byte requests 11.1–12.9 ms versus 0.27–0.34 ms. Two observations per mode, no general throughput or memory-growth claim. | Material relative latency regression. Accepted for bounded development previews after the owner inspected the responsive site positively on 2026-10-15; installation compiles once to avoid 1.34s source startup. GI#162 delivery maintainer will revisit if latency obstructs use. See [evidence and limits](../../design/GI162_STATIC_HTTP_PLAN.md#performance-evidence-and-proposed-disposition). |
| Website delivery · [RM#8: Website CI follow-ups](current-status-and-grooming-2026-10-01.md#rm-8) / [GI#187](https://github.com/sproates/panackelty-website/issues/3) | Existing website validation 120s / merge-to-live 180s targets remain as historically scoped; timing acceptance is incomplete. They are not native/runtime targets. | Deferred by user decision; website maintainer retains the record. No new trials or scheduling. Revisit on the existing user-request/correctness/staleness triggers; release preparation reviews the deferred record without automatically restarting it. |

**GI#106 CI configuration route (PR #414):** workflow and explicitly listed CI
routing/gate/contract-only changes take focused syntax and contract checks;
product, mixed, unknown and other shared changes retain full validation. The
first PR run completed in 40s and its post-merge `next` push in 36s. Both skipped
the product suites, package matrix, macOS compiler lane and source-coverage
collection while passing workflow validation and stable result gates. This
removes the unrelated 17m38 source-coverage job observed on workflow-only PR
#413. The 17m38 figure is one job, not a matched whole-run baseline, so these
observations demonstrate the new route's duration rather than a controlled
end-to-end speedup. GI#106 remains open for owner acceptance.

**GI#106 performance disposition update (2026-10-10):** after the clean
two/four-worker comparison (530.32s/379s), the exact merged alpha.12 candidate
passed a clean canonical `make check` on the macOS arm64 development host in
375s (unit 200s, functional 12s, bootstrap 133s, release smoke 1s, quick start
1s). The regular Linux/macOS hosted Check workflow passed for the same commit;
the separate clean-hosted focused profile measured cached `check-compiler` at
127s on Linux and 110s on macOS, against 15s, with cached `check-vm` at 145s and
114s. These component timings are not a canonical full-check measurement; all
raw observations and comparability limits are in the
[validation profile](../../../tests/VALIDATION_PROFILE.md#alpha12-performance-close-out--2026-10-10).

**Owner decision, 2026-10-10:** accept the known developer-validation latency as
a disclosed alpha.12 limitation following the evidence-backed performance
improvements in PR #363. Keep the 120s/15s/60s targets and all coverage
unchanged; no further optimization is an alpha.12 prerequisite. This decision
accepts only the validation-time trade-off; all three alpha.12 feature gates,
promotion, package/release validation and explicit release approval still
apply. GI#106 remains open. Revisit before the next compiler-heavy delivery or
if comparable evidence shows a material timing change.

**P3 nested graph safety test slice (2026-10-11):** canonical `make check`
passed in 402s on the reused macOS arm64 build tree (unit 225s, functional 13s,
bootstrap 135s, release smoke 4s, quick start under 1s). Functional, full-check,
and bootstrap budgets were respectively 13/75s, 402/120s, and 135/60s. The
aggregate unit phase is not the focused 15s workload. Compared with the prior
397s P3 overlap run, this single unmatched run is 5s longer; it does not show
that the added fixture caused a regression. The compiler/runtime source is
unchanged, and no application runtime benchmark was run. See the
[P3 graph safety test profile](../../../tests/VALIDATION_PROFILE.md#p3-nested-graph-safety-tests--2026-10-11).

**Owner direction, 2026-10-20:** validation latency is again an explicit delivery
concern. The alpha.13 acceptance remains valid; the new
[alpha.15 GI#106 milestone](next-release--agreed-scope-2026-10-06.md#alpha15-validation-speed)
requires implemented local/CI feedback improvements, comparable measurements and
owner acceptance while preserving existing assertions and supporting stronger
coverage. Status: planned, implementation not started. The delivery maintainer's
next action when selected is a representative baseline and critical-path profile,
then bounded fixes and regression evidence. Review unresolved costs at milestone
acceptance; no replacement numeric budget is selected by this roadmap update.

**Owner direction, 2026-10-12:** the former 120s clean-check, 15s focused-check,
75s functional and 60s bootstrap figures are historical comparisons, not current
acceptance gates. Reassess the full developer build/test workflow, what runs and when, how
tests map to possible regressions across component boundaries, and how much time
is active execution versus queueing or other waiting. Offer replacement NFRs and
improvements for the user's decision. The only acceptance criterion for GI#106
is that the user says they are happy with the result; the issue remains open
until then.

**Selected candidates and stdlib direction, 2026-10-12:** the user selected
dependency-aware compiled-probe reuse and a separate-compilation design, while
keeping every test assertion and the full validation gates. The local reuse
pilot's synthetic unrelated-edit comparison is recorded in the
[GI#106 findings](../../../tests/VALIDATION_PROFILE.md#gi106-findings-and-options): the
compiler-contract probe was reused in 0.04–0.05s instead of recompiling in
18.32–18.48s. This is not a representative bug-fix result or clean-check speedup.
The host-enabled local `make check` passed in 421s on a reused build tree; its
historical budget warnings are not current acceptance gates. A temporary-copy
red/green probe of the 42-assertion stdlib runner was also recorded:
deliberately breaking `path.display` failed in 0.598s, restoring it passed in
0.276s, and an unchanged repeat passed in 0.037s; changing the imported stdlib
dependency invalidated the bytecode cache. This confirms a focused stdlib edit
reruns the affected probe, but it is a synthetic fault cycle, not timing from
the merged migration or a broader-check result. The owner-directed stdlib API
replay is complete in merged PR#404. On the recorded Mac M5 Pro, the restored
baseline and candidate clean checks passed in 602s and 619s respectively; this
single pair cannot attribute the 17s difference or establish a general
regression or speedup. The exact-head hosted PR Check took 10m05s and the
post-merge Check 7m17s. The [replay evidence](../../../tests/VALIDATION_PROFILE.md#owner-approved-p4-replay-evidence)
records byte-identical focused probes, migration size, timings and limits. Use
the boundary evidence to review the separate-compilation design. No replacement
NFRs are set and GI#106 remains open until the user is happy.

The 2026-10-08 text-intrinsic bootstrap prerequisite passed final-tree canonical
`make check` in 205s (functional 4s, bootstrap 20s), above the 120s target.
This local observation establishes neither a regression nor a cause;
the existing GI#106/RM#123 disposition and next action remain unchanged. See the
[prerequisite validation record](../../../tests/VALIDATION_PROFILE.md#slice-8-text-intrinsic-bootstrap-prerequisite--2026-10-08).

The controlled baseline now establishes applicable full/focused observations; both
targets remain missed. Earlier PR#262 timings remain historical evidence, not a
retroactive rejection of its already authorised merge or proof of regression's cause.
The next critical-path/candidate comparison must retain the pinned workload evidence. Future affected
deliveries must present a mitigation, justified trade-off or owned remediation
proposal for explicit acceptance with merge approval; copying a warning is not acceptance. See
[the recorded measurements and limits](../../../tests/VALIDATION_PROFILE.md#namespace-raw-references-and-binding-resolution--2026-10-04).

The GI#131 feasibility delivery adds an isolated experiment, not production
instrumentation or a new canonical-check workload. Its
[cost evidence and validation limits](../../../tests/VALIDATION_PROFILE.md#source-coverage-feasibility--2026-10-05)
retain the existing GI#106 owner, targets and next action. The local two-worker
attempt failed at runner-smoke; the supported single-worker canonical retry
passed in 343s, still above the full budget. Hosted correctness evidence is
required in the delivery PR before integration.
Accept only the bounded experiment cost; no existing performance concern closes.

### Finite core establishment tranche

Provisional scope-based estimates established on 2026-10-04 total 100%. The larger shares
cover reproducible harness/workload design, repeated samples and resource evidence;
policy and independent acceptance are smaller. This denominator includes only the
initial core establishment, not endless maintenance or the explicitly deferred
website work retained above. Existing child outcomes are counted once, not again
under the standing parent. Later scope/weight changes require an explained revision.

| Task | Scope and status | Weight | Completion / earned contribution |
| --- | --- | ---: | ---: |
| <a id="rm-124"></a>**RM#124: Performance governance** | Done through PR#264: ownership, mandatory proportionate delivery assessment, scorecard and explicit regression disposition. | 20% | 100% / 20 pp |
| [RM#28: Incremental and modular builds](independent-website-publishing.md#rm-28), baseline slice · GI#106 | Done on this baseline delivery's merge: bounded isolated harness, three repeats of clean/full, warm/focused and unrelated/direct/transitive edit observations, pinned inputs and explicit budget disposition. | 30% | 100% on merge / 30 pp on merge |
| [RM#56: Performance baselines](groomed-development-and-engineering-work.md#rm-56) · GI#141 | Planned; execution not started. Correctness-checked compile/startup/run workloads, meaningful throughput/latency, memory and artifact-size evidence; calibrate noise before general thresholds. | 40% | 0% / 0 pp |
| <a id="rm-125"></a>**RM#125: Initial performance scorecard acceptance** | Planned; execution not started. Independent reproduction/review of both core baselines, qualified target applicability and initial scorecard acceptance. Requires RM#28/RM#56 baseline evidence. | 10% | 0% / 0 pp |
| **Total** | **Core establishment only** | **100%** | **50% on baseline merge; 20% accepted before it** |

RM#124 and RM#125 are scoped under GI#263; no duplicate implementation issues are
created. Governance earns 20 pp; this bounded build baseline adds 30 pp on merge.
This accepts measurement, not resolution of the measured performance concerns. Delivery owners maintain evidence
and unresolved actions until a named maintainer accepts handover; independent
reviewers assess measurements and dispositions, and the user selects priorities
and accepts trade-offs. The build baseline's owned remediation action is recorded
in the scorecard; runtime/resource measurements and combined initial acceptance
remain planned and require separately selected execution. No fixed-count review or scheduled automation is introduced.

Governance acceptance was recorded in PR#264. The build baseline adds repeated
correctness-checked evidence and independent review of scope, budget applicability
and the outstanding remediation disposition. Website impact: no public feature,
artifact, page or release pin changes; this is contributor tooling and policy.

The P04a wording correction retains acquisition algorithms and all existing
resource bounds. Git collision checks retain the conflicting path name for the
error message, within the existing entry/path limits. No new network or file
operations are added and no performance improvement is claimed. Validation
includes the expanded cause-specific tests. Canonical make check passed in
784 seconds on macOS arm64, compared with the earlier 709-second P04a run.
The workload and machine conditions differ; these are observations, not a
matched performance comparison.


### Incremental compiler follow-up, 8 November 2026

The initial batch and coverage-manifest correction are integrated in PRs #678
and #679 with green integration CI. Narrower declaration invalidation passed
24 CLI groups and full local validation in 591s. A real body edit reused 46/49
modules: local median 13.86s versus 15.91s fresh. The separate
[hosted trial](../../history/performance/COMPILER_HOSTED_CACHE_TRIAL.md) passed: on its warm runner,
restored unchanged compilation took 4.83s versus 32.73s fresh, and an edited build
took 21.11s versus 29.67s fresh. Outputs matched; save/restore overhead was about
2s/1s. These are single hosted observations, not a full-pipeline speedup claim.
The follow-up is included in this integration; automatic pipeline adoption remains
separate. Bootstrap stays fresh and RM#157/GI#106 are not declared complete.

### RM#154 preparation reuse disposition, 28 October 2026

[Final acceptance](../../history/performance/COVERAGE_PERFORMANCE_BASELINE.md#final-acceptance-28-october-2026)
meets the agreed timing targets: local repeat/reporting improvements 88.70%/88.75%,
cold/dependency regressions 0.65%/2.35%. Hosted collection is 30m22s cold and
3m35s warm. Warm collector RSS is 1125–1140 MiB versus 931–1056 MiB in the
available uncached repeat/reporting observations; separate subprocess peaks
fall to 330–342 MiB. Total simultaneous memory and a complete three-sample old
collector baseline are unavailable; no overall memory-saving claim is made.

Disposition: finish the bounded alpha.15 optimisation as directed by the owner,
retain current bounds and disclose the warm collector memory cost and slow cold
path. The subsequent coverage-approach review owns assessment of cold preparation
and retained decoded plans after alpha.15, now allocated to alpha.17 by the 28 November release boundary. No further
optimisation or new collection is a gate for this accepted bounded task. The
implementation remains the responsibility of the core coverage maintainer; the
next action is the separately scoped review, not an automatic repair campaign.

### Checked-body decoder trial, 8 November 2026

The [decoder follow-up](../../history/performance/COMPILER_EDIT_PROFILE.md#decoder-trial-8-november-2026)
reduced median isolated decoding by 12.0% and edited self-compilation by 6.3%
over three alternating pairs. The first whole-build pair was slightly slower;
all artifacts matched fresh compilation. Retain the bounded SourcePos decoder
with cache format, invalidation and bounds unchanged. Focused tests, bootstrap
fixed points and final `make check` (617s) passed; included in this integration.
This does not complete RM#157 or GI#106.

### Local compiler workflow adoption, 8 November 2026

The [local workflow](../../history/performance/COMPILER_EDIT_PROFILE.md#local-development-workflow-8-november-2026)
adds incremental candidate builds through `make compiler` and explicit fresh
comparisons through `make compiler-fresh`. Three paired source edits matched
fresh bytecode; median edited time was 13.81s versus 15.86s fresh. The existing
complete-artifact cache retained a 0.14s unchanged build. Cold cache population
took 21.03s in one observation. Focused checks and final `make check` (567s)
passed; the local workflow slice is included in this integration.
No normal CI or bootstrap entry point changes. This does not complete GI#106
or RM#157 and requires no website update.

### Public signature reachability, 8 November 2026

The [signature trial](../../history/performance/COMPILER_EDIT_PROFILE.md#signature-reachability-trial-8-november-2026)
found continued re-export resolution after a public route was already proved.
Two short-circuit conditions reduced median edited self-compilation by 18.4%
and fresh compilation by 21.8% in three alternating pairs. All artifacts matched;
fresh timings varied more, but every pair improved. Focused signature/privacy
and diagnostic checks, bootstrap fixed points and final `make check` (565s) pass.
The bounded improvement is included in this integration. RM#157/GI#106 remain open; no website
change or new persistent cache is included.

### Name-lookup traversal trial, 8 November 2026

The [follow-up trial](../../history/performance/COMPILER_EDIT_PROFILE.md#name-lookup-traversal-trial--not-adopted-8-november-2026)
reduced import-selector calls but did not improve ordinary compilation:
13.155s original / 13.170s candidate medians across three alternating pairs.
Artifacts matched and focused tests passed. The code was discarded; only the
evidence is retained. Repeated binding-conflict validation is the stronger next
candidate, subject to preserving diagnostics and invalid-graph checks. No new
implementation or website change is included, and RM#157/GI#106 remain open.

### Binding-validation reuse, 8 November 2026

The [bounded follow-up](../../history/performance/COMPILER_EDIT_PROFILE.md#binding-validation-reuse-trial-8-november-2026)
retains binding diagnostics with their exact input snapshots within a compilation.
Raw or changed inputs still validate normally. Three alternating pairs show median
fresh self-build savings of 29.9% and edited-build savings of 19.5%; all paired
artifacts match. Focused tests, exact negative diagnostics and native artifacts
pass. Bootstrap fixed points and final `make check` (611s) passed; the bounded
change is included in this integration. This does not complete
RM#157/GI#106 or alter the website; no new persistent cache is introduced.

### Post-optimisation reassessment, 8 November 2026

The [updated profile](../../history/performance/COMPILER_EDIT_PROFILE.md#post-optimisation-profile-8-november-2026)
compares five fresh/edited pairs on the merged compiler. Medians are effectively
level (10.713s fresh, 10.827s incremental), with substantial variation; unchanged
reuse remains useful at 2.834s. Saved-body decoding dominates the edited profile
at 4.494s, versus 0.146s checking changed bodies. A bounded decoder trial is the
next recommendation, not an implemented change. All 16 invocations and output
comparisons passed. This documentation-only reassessment does not complete
RM#157/GI#106, change defaults or affect the website.

### Decoder follow-up, 8 November 2026

The [span/tag decoder trial](../../history/performance/COMPILER_EDIT_PROFILE.md#span-and-body-node-decoder-trial-8-november-2026)
reduces median edited self-build time by 3.4% across three alternating pairs,
retaining formats and matching fresh bytecode. All 1,471 focused assertions,
native artifacts, bootstrap checks and final `make check` (560s) passed; the batch
is included in this integration.
This is a modest improvement, not resolution of the larger cost of restoring
checked-body trees. Representation/reconstruction alternatives are recorded as
future hypotheses, not approved scope. RM#157/GI#106 remain open; no website change.

### Retained-data assessment, 8 November 2026

The [consumer audit and payload model](../../history/performance/COMPILER_EDIT_PROFILE.md#retained-data-assessment-8-november-2026)
found substantial repeated immutable types and identities. Per-module sharing
models 14.4% smaller payloads for types alone and 31.5% with identities/bindings;
these are size estimates, not measured runtime gains. Straightforward unused
field removal saves only 2.6%. The recommendation is a bounded type-sharing
experiment with downstream consumers unchanged, before considering lowered-code
caching and effect summaries. This completes the investigation, not a product
change or RM#157/GI#106. No website impact.

### Shared-type cache trial, 8 November 2026

The [shared-type trial](../../history/performance/COMPILER_EDIT_PROFILE.md#shared-type-cache-trial-8-november-2026)
stores each distinct immutable type once per module. Three alternating compiler
self-build pairs show 10.5% lower median edited time, 9.4% lower peak memory and
14.4% smaller module-cache files, with bytecode matching fresh compilation.
Private cache formats advance to version 2; VM bytecode remains unchanged.
Focused, artifact, bootstrap and final `make check` (565s) passed; the bounded
change is included in this integration.
This bounded optimisation does not complete RM#157/GI#106. No website impact.

### Current-cache ceiling, 8 November 2026

The [current profile and snapshot control](../../history/performance/COMPILER_EDIT_PROFILE.md#current-cache-ceiling-experiment-8-november-2026)
justify a bounded encoded-function cache experiment: 3.444s restoring bodies,
1.270s in lowering/output, and an idealised in-memory edit at 5.48–5.51s.
These are investigation results, not a product speedup. All bytes match fresh
compilation. Small workloads still lose to cache overhead. Begin with compact
effect facts and exact diagnostic comparisons; retain conservative cache keys,
core reachability and the VM format. No implementation, CI or website change
is included here; RM#157/GI#106 remain open.

### Compact effect-facts foundation, 8 November 2026

The [facts API and differential tests](../../history/performance/COMPILER_EDIT_PROFILE.md#compact-effect-facts-foundation-8-november-2026)
preserve complete plain-mode diagnostics and fresh global permissions without
retaining body trees. All 1,517 focused assertions and native artifact contracts
pass, as do bootstrap and final `make check` (555s). The checkpoint remains on
the development branch, not yet integrated. Prepared-fact checking measures 0.681s
median versus 0.820s over bodies, excluding extraction and cache operations.
The normal loader remains on the existing checker. This is the prerequisite
for the encoded-function cache trial, not an end-to-end speedup or completion
of RM#157/GI#106. No website impact.

### Encoded-function cache, 8 November 2026

The [encoded-function trial](../../history/performance/COMPILER_EDIT_PROFILE.md#encoded-function-cache-trial-8-november-2026)
is implemented on the development branch, not yet merged into `next`. Three paired
compiler edits measure 26.2% faster than the previous body cache, 30.7% below fresh,
48.4% lower peak memory and 51.3% smaller module files, with exact fresh output.
Normal incremental compilation selects this path; signatures, guards, global
effects and core reachability are recomputed. Rich explanations keep full checking.
Conservative keys and corruption fallback remain; VM bytecode is unchanged.
Small-program cache overhead remains a limitation. The 1,832 focused assertions,
30 cache CLI groups, native artifacts and bootstrap pass; final `make check`
passed in 548s, with documentation checks also passing. This is a bounded local checkpoint, not completion of RM#28/GI#106 or
RM#157, and does not change the website or trigger CI.

The [post-code-cache profile](../../history/performance/COMPILER_EDIT_PROFILE.md#encoded-function-path-profile-8-november-2026)
at `cee968e` now locates 2.351s in lex/parse, 2.262s in cache payload restoration
and canonical record validation, and 0.791s in fresh global effects. Eight
invocations preserve exact output; the ordinary edited sample is 6.612s versus
9.884s fresh. A source-loading reuse control is recommended before another
implementation, with cheaper equally strict record validation as an alternative.
This measurement-only checkpoint changes no product code and does not complete
RM#28/GI#106 or RM#157.

### Standalone unchanged-build fast path, 8 November 2026

The [source-input ledger](../../history/performance/COMPILER_EDIT_PROFILE.md#standalone-source-input-fast-path-8-november-2026)
avoids parsing before an exact standalone whole-artifact hit. It rereads bounded
source/toolchain bytes and checks the existing content key; edits fall back to
discovery. Package confinement/loading stays unchanged. Three paired unchanged
compiler runs measure 2.480s versus 0.0437s median (98.2% lower wall time), with
exact artifacts. Final-seed observation confirms zero lexer/parser calls. All
36 cache CLI groups, hosted/policy tests, artifacts and bootstrap pass; final
`make check` passed in 553s, with documentation checks passing. This is a local branch checkpoint, not completion of
RM#28/GI#106 or RM#157, and triggers no CI or website change.

Integration selected, 8 November 2026: the owner approved merging the compact
effect-facts, encoded-function reuse and standalone input-ledger batch into `next`.
The final product tree passed local `make check` in 553s. Development/PR CI remains
suppressed; hosted checks start on integration. This does not close RM#28/GI#106
or RM#157. Earlier branch-only notes record the individual checkpoints.

### Parsed-module reuse controls, 8 November 2026

PR #691 merged the encoded-function/source-input batch; integration run
[42498471810](https://github.com/sproates/panackelty/actions/runs/42498471810) passed.
The [next isolated controls](../../history/performance/COMPILER_EDIT_PROFILE.md#parsed-module-reuse-controls-8-november-2026)
show full-tree decoding at 2.207s versus 2.681s lex/parse, but declaration summaries
at 0.195s versus 2.649s. Twelve exact 49-module comparisons pass. No product code
changes or end-to-end speedup are claimed. A distinct summary representation
paired with valid compiled functions is recommended, with complete parsing on a
miss and fresh diagnostic/artifact comparisons before adoption. RM#28/GI#106 and
RM#157 remain open.

### Module-summary implementation, 8 November 2026

The [summary-reuse slice](../../history/performance/COMPILER_EDIT_PROFILE.md#module-summary-integration-8-november-2026)
is complete locally on the experiment branch. Median edited self-builds fall from
7.91s to 5.61s (29.1%) with exact fresh bytecode; unchanged hits stay around 0.05s.
The cold comparison is 13.20s / 15.09s and is recorded as a first-build trade-off.
All 1,954 focused assertions, 43 CLI cache groups and 17 hosted/policy tests pass.
Native artifacts and bootstrap fixed points pass; final `make check` passed in
570s, including functional, packaging and installed smoke checks. Documentation
checks pass. The profile retains an intermittent existing TCP-test failure that
passed direct repeats and the final run; its cause is not claimed resolved.
The owner selected integration into `next` on 8 November. This integration includes
the validated summary-reuse slice. PR #692 merged as `ae52903`;
[integration checks](https://github.com/sproates/panackelty/actions/runs/42505863760)
passed. These are the lightweight next-push gates, not the full nightly matrix.
Development/PR CI is suppressed under the alpha.16 trial, and the merge starts
integration CI. The experiment branch is retained. This does not complete
RM#28/GI#106 or RM#157; no release or website publication is included.

### Return to real-program work, 8 November 2026

The optimisation phase is paused at the merged checkpoint. Further VM/compiler
optimisation and ordinary cross-run CI cache adoption remain future work; this
does not declare RM#157 or RM#28/GI#106 complete. The owner-approved article is
[published](https://panackelty.com/articles/making-panackelty-easier-to-develop/),
fulfilling the optimisation-wrap-up article reminder.

A clean branch, `feature/rm162-async-clock`, starts from current `next`. The next
RM#162 slice is the async clock API and a working uptime endpoint, following the
recorded async-module preferences. Implementation has not started. Anonymous
functions, closures and state retain their recorded design questions. Development
CI remains disabled until requested or integration; no CI is triggered by this
local handover. The previous optimisation branch is retained.

### EQ1/EQ2 observations — 30 November 2026

The engineering-quality batch passed full local validation in 826 seconds under
concurrent native sanitizer checks and later isolated checker preflights. The
printed 120-second warning remains a historical comparison under GI#106, not a
new acceptance failure. The delivery owner retains GI#106's validation-cost
review; next action is paired isolated measurement when selecting that work,
with no test removal or numerical target reset here. The verifier's 4,001-function
reverse chain fell from 20.70 to 0.0062 CPU seconds on this Mac. Equality now uses
heap-backed traversal at depth, with explicit allocation-failure propagation.
The programme record separates these bounded observations from broader latency
or memory guarantees. No material performance regression was established.

### EQ4 checker extraction observations — 30 November 2026

Three alternating compilations of the same explanation-test source took
3.08/2.93/2.98 seconds with the baseline compiler and 2.89/3.00/3.02 seconds with
the candidate, on the same Mac under concurrent validation. Each pair emitted
identical bytecode. Compiler size remains 1,477,994 bytes. The measured ranges
overlap; no material regression was established. Broader validation timing
remains subject to the existing GI#106 review and concurrent-load limitation.
Full EQ4 validation passed in 842 seconds while source-coverage collection ran
concurrently. That observation is not an isolated before/after timing claim.
The delivery owner retains GI#106's existing validation-cost review and its
next paired measurement; no timing target or required coverage was changed.

## Indexed HTML attribute detection, 15 December 2026

The [early attribute optimisation](html-attribute-index.md) reduces measured
512-attribute parse medians by 45.7–73.2% with unchanged conservative work totals.
Small controls are mixed; the first ordinary-page article512 regression did not
repeat. Independent review approved integration with those limits disclosed.
The primary implementer retains ordinary-page controls in upcoming slices.
Native map insertion still scans/copies and text-copy rebuilding remains open;
this is not final parser/crawler performance acceptance.

## Deferred HTML text updates, 15 December 2026

[Deferred updates](html-deferred-text.md) improve measured size-512 merge cases
by 23.9–40.9%. Ordinary article512 is repeatedly about 4% (5 ms) slower; this
regression remains open. Independent review supports the targeted gains with
that trade-off disclosed. The primary implementer will profile edit-state
plumbing on non-merging pages and measure a fast path; causality is unproven.
Many-edits512 logical work rises from 323,845 to 1,506,826 under conservative
map/finalisation charges; previously sufficient work limits can fail. Reducing
that budget cost is also open. No new passing threshold or final parser
performance acceptance is claimed.

## Ordered HTML text edits, 15 December 2026

[Ordered edits](html-ordered-text-edits.md) reduce many-edits512 work from
1,506,826 to 62,740. Edit state stays outside ordinary allocation helpers. Two
merge controls cost 6–8% more than PR #840, while ordinary results are mixed;
the fresh pre-deferred article512 comparison does not show the earlier recurring
slowdown. Independent review supports ending this bounded pass and resuming
paragraph/list recovery. The primary implementer retains these controls during
feature work; overall parser performance and comparative acceptance remain open.

### Paragraph/list recovery: 15 December 2026

The [recovery slice](html-paragraph-list-recovery.md) initially added 11.9–14.5%
to large ordinary div/article medians. Removing a redundant insertion pass and
skipping impossible paragraph searches reduces the final size-512 cost to
4.4–5.2%; size-128 controls retain 7.1–10.4%, and small controls are mixed.
The parser implementation owner proposes accepting this bounded feature trade-off;
independent review supports it. Retain the ordinary and deep-scope controls and
review changes during the next body/generic-end recovery slice, before integrated
comparative acceptance. No general performance threshold or acceptance is implied.

### HTML body-ending recovery: 15 December 2026

The [body-ending slice](html-body-end-recovery.md) retains both ordinary-page
ABBA cohorts. Slower cases move between cohorts: first article128 +7.7%, then
repeat div512 +7.5% and recovery512 +8.0%. Merge512 changes are +0.4–2.2%.
The parser implementation owner accepts this bounded recovery trade-off with
independent review support, without classifying the observed slowdowns as noise
or settling general performance. Review the ordinary/merge/depth controls during
the next element/recovery slice and investigate repeatable worsening before
integrated comparative acceptance. Source, raw samples and reproduction limits
remain in the linked record.

### HTML heading and definition-list recovery: 15 December 2026

The [heading/definition slice](html-heading-definition-recovery.md) retains early
ordinary, merge and depth controls. Ordinary512 changes are 0.0%, +0.9% and -1.1%.
The initial merge512 list result is +9.0%; a second ABBA cohort is retained rather
than replacing it. Its list result is +2.9%, while late-body moves from -1.4% to
+6.1% and many-edits from -3.1% to +1.5%. The repeat many-edits128 result is +8.9%.
Independent review supports the bounded feature trade-off. These mixed observations do not demonstrate no overhead or establish noise as a
cause. Scope remains bounded; comparative performance acceptance is still open.
The parser implementation owner will rerun these controls during the next
recovery slice and investigate repeatable worsening before comparative acceptance.

### HTML ordinary-inline classification: 15 December 2026

The [ordinary-inline slice](html-inline-elements.md) profiles during implementation.
The initial linear name family costs 6.5–9.0% on merge512; grouped names and a
separate block-start predicate reduce redundant classification. All trial and
final-candidate samples are retained. Two final-candidate cohorts disagree
substantially; a confirmation cohort adds existing span/anchor pages and rebuilds
identical drivers. Confirmation ordinary/inline512 changes -1.4% to +1.7%, and
merge512 changes -5.9% to -1.5%. Earlier list512 +10.4% and article32 +16.9%
observations remain explicit; the confirmation does not prove they are noise.
Independent review supports the bounded feature trade-off; general performance
acceptance remains open. The parser implementation owner will retain ordinary,
inline, merge and depth controls through the next recovery slice and investigate
repeatable worsening before comparative acceptance.

### HTML extraction order, 16 December 2026

The [extraction checkpoint](html-extraction-tree-order.md) records early comparison
of a repeated-scan fallback and indexed traversal. The candidate reduces the
1,034-node late-content case from about 242 ms to 9 ms, while conservatively
accounting for persistent-map costs. A guarded Nat decrement then reduces ordinary
extraction by 64–74% against the earlier correct candidate. End-to-end cohorts
remain mixed and index construction remains potentially quadratic. Independent
review supports the bounded correction; general comparative acceptance remains
open. The parser implementation owner will revisit these controls during F0
topology selection and if representative inputs exhaust work limits.

### HTML repair-store candidate, 16 December 2026

The [backend comparison](html-topology-backend.md) evaluates binary, wide and
paged persistent stores before parser integration. Paged updates at 8,192 slots
are about 83% faster than the matched flat Map API, with much lower conservative
work totals. Reads are about five times slower and small workloads regress.
The paged store is a candidate for repair-heavy work, not an ordinary-path
replacement. The parser owner must measure activation, complete moves and
materialisation before selecting integration; rejected candidates and raw
measurements remain reproducible.

RM#191 / GI#789's [doctype batch](html-doctype-recovery.md) retains 252 samples
against `384f1d1b`, with unchanged work/node counts. Small foster is slower by
19.33% (+4.293 ms), in both candidate cohorts; medium foster adds 2.47% and large
foster improves 1.10%. Size-512 ordinary controls range from -4.77% to +3.74%,
explicit tables improve 3.96% and omitted tables add 2.43%. Review supports
continuing the bounded functional delivery with this regression visible. The
implementation owner will compare small foster again at the next substantive
HTML slice. Prior table cohorts and the foster512 work-budget breach remain
recorded; comparative acceptance remains open and no limits are raised.

The subsequent [noscript batch](html-noscript-recovery.md) retains 252 samples
against `1d28890a`, again with unchanged work/node counts. Large foster adds
7.63% (+33.448 ms); both candidate cohort medians exceed both baseline medians.
Small and medium foster add 3.03% and 0.40%, so these results do not establish a
consistent scaling change or resolve the earlier small-foster observation.
Independent review supports retaining this explicit functional cost: inspection
found additional fixed policy checks, without a new traversal, copying loop or
allocation mechanism on the control paths. The implementation owner will repeat
the fixed controls at the next substantive slice and investigate before further
integration if this slowdown persists or grows. Comparative acceptance and the
27,811,095/16,777,216 foster work-budget breach remain open; no limits change.

The [processing-instruction batch](html-processing-instructions.md) retains 252
fixed-control samples against `d12f8fd6`, with unchanged work/node counts. Large
ordinary pages improve 2.63–5.90%, while explicit/omitted tables add 2.62%/2.35%
and large foster adds 1.19% (+5.363 ms). A separate isolated 54-sample follow-up
compares pre-noscript `1d28890a`, merged noscript `d12f8fd6` and the candidate.
It does not reproduce the earlier large-foster regression: noscript adds 0.17%
and the candidate is 1.34% faster than pre-noscript. Candidate small/medium foster
still cost 4.48%/3.18% more in that cohort. Independent review considers the
requested investigation satisfied and finds no basis for a targeted code change.
Earlier observations remain recorded without claiming a cause or resolution.
Comparative acceptance and the 27,811,095/16,777,216 foster budget breach remain
open. The implementation owner retains the fixed controls for subsequent slices;
no limits or acceptance thresholds change.

### Embedded foreign content, 16 December 2026

RM#191 / GI#789's [SVG/MathML batch](html-foreign-content.md#performance-disposition)
retains 252 isolated fixed-control samples against the preceding merged parser.
Work/node counts are unchanged. Large ordinary-page timings range from -2.30% to
+3.96%; explicit/omitted tables cost +4.57%/+5.61%, while large fostered tables
improve 1.86%. The maintainer proposes retaining these mixed costs for functional
delivery; independent review found no objection. Comparative acceptance stays
open, owned by the maintainer. The unchanged foster512 work-budget breach remains
part of that acceptance review; no bounds are increased. Optional optimisation
studies remain deferred under the current functional-completion priority.
