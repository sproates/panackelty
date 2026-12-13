# Final concurrency candidate performance reassessment

12 December 2026 · GI#789 · [Integration decision](concurrency-integration-disposition.md).

Performance remains unaccepted. All 63 compiler/runtime cells and all 20 worker
cells passed their output and accounting checks. The final candidate still has a
material typed-execution cost; retaining opt-in v10 is not acceptance of that cost.
No product implementation, default writer, seed, release allocation or stable
installation changed in this assessment.

## Later measurements

The [retained VM assessment](concurrency-retained-vm-assessment.md)
found v9 median build times 2.90–3.88% faster than the pre-concurrency
VM, with 2.27–7.65% higher peak RSS. Typed execution added 8.24–15.19%
to those build times. Cooperative workers took 1.66–1.84 times the
serial interval. Four independent VM processes delivered 3.76–3.81
times the throughput of one. Single-VM workers remain cooperative.
Performance acceptance and integration remain open.

The [empty array comparison](v9-live-value-memory.md#distinct-empty-arrays-in-the-vm)
found that skipping empty slot allocations kept literals distinct and
reduced uncached build time in all six pairs. Median paired peak RSS
fell by 8.58 MiB on v9 and 5.44 MiB on v10. Keep separate identities.
Sharing changes which payloads fit worker snapshot limits.

## Follow-up disposition

The [member-contract census and borrowing trial](member-contract-resolution-trial.md)
now follow this assessment. The scalar-member trial is rejected; the product
remained unchanged in that trial. The subsequent
[empty-array specialisation](empty-array-member-specialisation.md) is a bounded
product candidate with a repeated typed-compiler improvement and still-open
memory/control observations. Its separate record retains all follow-up evidence.
The original recommendation below records why the census was started.

## Findings

For the same final v9 compiler and source, the current VM adds 2.01% uncached,
2.83% empty-cache and 2.17% edited-build median wall time over the historical VM.
CPU medians rise 2.18–3.63% and retired instructions 2.17–2.62%. Empty-cache wall
ranges overlap and one of its three current runs is faster than the historical
run in that round; uncached and edited current runs are slower in all three rounds.
Peak RSS rises 9.14–12.27% across these builds. Ordinary saved tree/array execution
has lower median time and instruction counts but higher RSS. This is not a
uniform slowdown across all programs, nor a resolved ordinary-runtime cost.

On the current VM, executing the v10 compiler instead of v9 adds 25.17–26.12%
median wall time, 25.02–26.25% CPU and 22.12–22.69% instructions on the three longer
build scenarios. Typed tree/array execution adds about 25% wall time as well.
These longer typed wall ranges do not overlap their current-v9 counterparts.
The typed compiler uses 3.85–4.67% less peak RSS than current v9 in these builds;
that does not establish a general typed-memory advantage.

The worker comparison remains single-thread cooperative execution. Median
serial/W1/W2/W4 intervals are 10.825/18.250/18.511/20.193 ms: workers cost
1.69/1.71/1.87 times serial for the same 256 records. This includes isolation,
queueing, lifecycle and fixture-owner accounting; it does not isolate copy cost
or demonstrate multicore scaling. All worker ranges remain above serial here.

The prior 11 December results remain retained in the
[validation record](../../../tests/VALIDATION_PROFILE.md#gi789-bounded-representative-assessment-11-december-2026).
The final compiler and source differ from that assessment. Do not interpret
14.41/14.70/18.40s versus the earlier 13.29/13.83/17.04s as a runtime regression,
or the smaller ordinary percentage as proof of a new optimisation. Only matched
arms within each series isolate its runtime or encoding comparison.

## Pinned inputs and protocol

Product revision: `1b548ce1d9016a4a3399dde70c39b5559a2a2333`.
Source snapshot: `8cbacad6181366711f778a1425af7ed98e126fc8` (later changes are informational).
Every copied source file matches its Git blob; current VM sources also match the
product revision. Runtime and artifact bytes are hashed before and after cells.
The existing validated runtime was used; this is not a claim of a fresh VM build.

| Input | SHA-256 |
| --- | --- |
| historicalVm | 1a172c666bb7a63b49710fc268fc847924a2d9af84b4422fedcea1f94c49f59d |
| currentVm | 171ca5d67f5d947aea82bb776a4f1a1e16358e69bb2baebb1167581d053528cd |
| v9 | a5e96feaa24fbc1707dcbb797eda93e30a431f1e583822e1dc197dc2c9f3fb16 |
| v10 | a72df122ddf9052c9bc6c7617854e5632bed7453d143e5c2553d5116b411ad93 |

All compiler arms emit **v9 output** from identical source. The v10 arm changes
the encoding in which the compiler itself executes, not its requested output
format. It is not an assessment of v10-output emission or v10 module-body caching.
Historical-v9, current-v9 and current-v10 self-rebuilds exactly match the final
v9 seed; both current compiler encodings also agree on the edited reference.
The edit replaces the single PANACK-MODULE-2 magic with PANACK-MODULE-3 in the
private snapshot's module_cache.panack; source is restored after each edited cell.

The retained 63-cell protocol has three rotated rounds per scenario/variant,
no replacement observations and no excluded measurements. Each startup cell
contains 50 fresh launches; its interval includes host orchestration and output
checks, not a VM-only CPU interval. Saved tree and array fixtures retain their
original bytecode, expected output and 10/50 repetitions. Every compiler output
matches its reference byte-for-byte. Empty-cache zero hits, unchanged cache hits
and positive module reuse after editing are asserted. Nine private caches are
separate by round and variant. Empty cache does not mean a cold OS filesystem.

Compiler and saved-program rows use /usr/bin/time -l wall/user/system time,
retired instructions and process high-water RSS. CPU below is user plus system;
RSS is not live retained allocation. Three repetitions are descriptive, not
statistical confidence. Forty-millisecond warm hits are too coarse for precise
percentage claims. Background desktop activity was present; no idle-host claim
is made and no user application or preview server was stopped. Host load was
{ 4.26 4.03 4.11 } before and { 3.81 4.64 4.51 } after the main series.
No project builds, validation or profiling ran concurrently with timed cells.

## Compiler and saved-execution results

Each entry is median (minimum–maximum); times are seconds, RSS is MiB and
instructions are billions. Historical9/current9 run the same v9 artifact;
current10 runs its matching v10 encoding on the current VM.

| Scenario | Arm | Wall s | CPU s | Peak RSS MiB | Instructions bn |
| --- | --- | ---: | ---: | ---: | ---: |
| uncached | historical9 | 14.410 (14.100–14.440) | 14.200 (13.840–14.220) | 519.844 (517.828–531.063) | 337.391 (337.352–337.543) |
| uncached | current9 | 14.700 (14.560–15.260) | 14.510 (14.430–14.870) | 583.609 (580.219–593.328) | 344.728 (344.682–344.883) |
| uncached | current10 | 18.400 (18.270–18.460) | 18.140 (18.100–18.150) | 557.844 (545.031–559.422) | 420.973 (420.773–422.289) |
| cold | historical9 | 16.230 (15.890–16.710) | 15.990 (15.830–16.260) | 564.422 (545.672–567.656) | 386.063 (385.768–386.241) |
| cold | current9 | 16.690 (16.570–16.800) | 16.570 (16.410–16.730) | 618.297 (618.000–628.344) | 396.187 (396.157–396.242) |
| cold | current10 | 21.050 (20.950–21.240) | 20.920 (20.870–21.050) | 589.453 (587.625–595.641) | 486.092 (485.977–486.235) |
| warm | historical9 | 0.040 (0.040–0.040) | 0.030 (0.030–0.030) | 59.188 (59.172–59.203) | 0.668 (0.664–0.673) |
| warm | current9 | 0.040 (0.040–0.040) | 0.030 (0.030–0.030) | 59.531 (59.453–59.891) | 0.661 (0.660–0.664) |
| warm | current10 | 0.040 (0.040–0.040) | 0.040 (0.040–0.040) | 56.516 (56.500–56.859) | 0.754 (0.753–0.754) |
| edited | historical9 | 6.450 (6.340–6.460) | 6.410 (6.330–6.430) | 234.578 (234.469–235.422) | 162.667 (162.638–162.743) |
| edited | current9 | 6.590 (6.530–6.650) | 6.560 (6.470–6.580) | 256.016 (255.578–257.141) | 166.204 (166.176–166.285) |
| edited | current10 | 8.290 (8.250–8.440) | 8.260 (8.190–8.270) | 246.156 (244.953–249.516) | 203.561 (203.537–203.738) |
| retention | historical9 | 1.790 (1.690–1.820) | 1.700 (1.680–1.710) | 54.297 (54.281–54.297) | 43.221 (43.053–43.628) |
| retention | current9 | 1.700 (1.680–1.770) | 1.690 (1.670–1.760) | 62.594 (62.563–62.594) | 42.675 (42.658–42.682) |
| retention | current10 | 2.120 (2.060–2.160) | 2.050 (2.030–2.100) | 62.688 (62.656–62.734) | 54.191 (54.160–54.206) |
| arrays | historical9 | 0.700 (0.700–0.710) | 0.700 (0.690–0.700) | 23.688 (23.688–23.703) | 20.112 (20.111–20.362) |
| arrays | current9 | 0.690 (0.650–0.700) | 0.680 (0.640–0.690) | 25.906 (25.906–26.813) | 19.297 (19.281–19.298) |
| arrays | current10 | 0.860 (0.820–0.860) | 0.850 (0.810–0.850) | 29.766 (25.906–30.891) | 23.916 (23.916–23.923) |

Startup batch milliseconds per launch (median and range):

- historical9: 2.256 (2.254–2.343) ms.
- current9: 2.554 (2.266–2.720) ms.
- current10: 2.333 (2.270–2.396) ms.

## Worker results and correctness

The unchanged harness source was linked against final normal and sanitizer VM
library objects. Both preflights checked all four modes, independently recomputed
snapshot charges and exercised held-lease cancellation. Eight untimed branches
passed. Measured runs retain four warmups plus four rotated rounds per mode,
one fresh process per cell. All 256 outputs match the independent oracle;
workers reconcile 1024 unique outcomes, 512 lease releases and complete teardown.
The 8 MiB/256-node/16384-work bounds, eight wait records and 1024-instruction
quantum are unchanged. Timing starts after input preparation and includes owner
construction through teardown; result validation/write/release remain outside.
Peak RSS includes preparation and post-interval checking, not only execution.

| Mode | Wall ms | CPU ms | Peak RSS MiB | Median wall / serial |
| --- | ---: | ---: | ---: | ---: |
| serial | 10.825 (10.584–11.308) | 10.825 (10.578–11.307) | 10.906 (10.891–10.922) | 1.000 |
| w1 | 18.250 (17.535–19.046) | 18.236 (17.520–19.037) | 11.305 (11.297–11.313) | 1.686 |
| w2 | 18.511 (18.266–20.575) | 18.495 (18.252–20.476) | 11.344 (11.313–11.359) | 1.710 |
| w4 | 20.193 (19.423–21.219) | 20.178 (19.410–21.097) | 11.367 (11.359–11.516) | 1.865 |

The prior worker series is retained separately; these are not paired before/after
optimisation observations. Their differences do not establish improvement.
The separate per-record latency observations remain unchanged.

## Preparation failures retained

The first compiler preflight failed before measurements because /tmp resolved
to /private/tmp while the configured import roots still used /tmp. A fresh
canonical-path snapshot passed all five preflights. The original snapshot and
error remain under /tmp/panack-final-reassessment-inputs.

The first worker preparation passed normal checks but failed sanitizer linking
because the old standalone link recipe omitted prerequisites and the new
disassemble.o was missing. No worker timing ran in that attempt. Explicitly
building the complete library object set, then preparing a fresh harness directory,
passed normal/sanitizer checks. The failed attempt remains under
/tmp/panack-final-worker-assessment. Neither failure was dropped from a measured
series or used to replace an observation.

## Retained local evidence

These are machine-local artifacts, not installed product dependencies. The runner
adapts the previously recorded reproduction source to final input pins and a
Git-verified source snapshot; measurement order, parser and correctness assertions
are retained. Eighteen parser/plan checks pass. No shared test runner changed.

| Artifact | SHA-256 |
| --- | --- |
| /tmp/panack-final-assessment.cjs | ed1aa9f02290b27faeb9eb6dd81a3f56e125b3c69e3e78378ee9f85637364d2e |
| /tmp/panack-final-assessment-check-report.json | 4f275b7579cfc9ce40d0033cb98aa79dd0a9b3c88a4c8c35c81de8530f3e5ace |
| /tmp/panack-final-reassessment-inputs-canonical/manifest.json | d776cc1e11d8f29ad377a7000f8f77b5a558d33890846a2cf79cafe704535c4a |
| /tmp/panack-final-assessment/report.json | cfb37aa61fcb68c98f641dac805a21cc0d04f1ed0cc42010644fae18d2916dc3 |
| /tmp/panack-final-assessment/summary.json | bf743b6733251986e481ae72734e053b3f6e9f0608429cb9c06122412caa1218 |
| /tmp/panack-final-worker-assessment-complete-objects/harness.c | 09047c24612e423fb64fbe6e2e79ccf1b4e6523d0c9200d885979a84b841c382 |
| /tmp/panack-final-worker-assessment-complete-objects/harness-normal | 211342ed1b2ec9574c8153c3a8deb57d7448a6b96f34197c7f45f69a3f131c71 |
| /tmp/panack-final-worker-assessment-complete-objects/correctness.json | a4989f457592a77f77df4d6f3855dbec5a24219c084e8ba4c53e0fc9ac9a5878 |
| /tmp/panack-final-worker-assessment-complete-objects/manifest.json | 23674ae9a7e30e71332c3a5aaedf53cf34505dcbeb23740e913608d263eada18 |
| /tmp/panack-final-worker-assessment-complete-objects/series.json | ad12839b5b17001f238830dcbe9838ccad741409f4f161fd0117ce55b12bcd5e |
| /tmp/panack-final-worker-assessment-complete-objects/summary.json | 22fa7ea5e0f689be9b1c441c2e904dc61784174b516ca2f08706546dc52aab3a |

## Diagnostic profiles and next bounded investigation

Four separate interior profiles ran in order v9, v10, v10, v9, after all timed
series and worker validation. The existing protocol requests sampling two seconds
after launching the owned compiler process, for five seconds at one-millisecond
intervals. All four profiles passed process identity/liveness, attachment bounds,
sampler completion and byte-identical compiler-output checks. All 31 retained
parser cases pass. Main-thread root counts are 3841/3872/3852/3841; attachment
delays are 2049/2035/2037/2036 ms. No profile was replaced or excluded.

| Typed top-of-stack entry | First window | Second window |
| --- | ---: | ---: |
| vm_schema_resolve | 104 | 85 |
| new_handle | 55 | 64 |
| members_check | 40 | 49 |
| structural_check | 59 | 44 |
| schema_graph_order | 16 | 15 |

Dispatch, allocation, release and string comparison appear in both encodings.
The typed windows again show resolution, handle construction and member checks.
These are wall-clock windows, not equal-work intervals or exclusive whole-program
costs. Sampling perturbs execution; displayed entries below five observations
are suppressed, not known to be zero. The profiles support a target for a census,
not a claim that these functions account for all of the 25% difference.

**Recommendation: continue one bounded typed-construction investigation before
recommending integration.** The largest measured encoding difference remains
in typed execution. Count member-contract resolutions by caller, shape, generic
binding and live-handle reuse, then establish whether repeated resolution can be
reused within an existing constructor/call lifetime. Distinguish that work from
required payload validation and snapshot copying. This refines the existing
attribution rather than reopening a broad compiler optimisation search.

The earlier isolated scalar-check trial made performance worse and remains
rejected. Do not repeat it without a different demonstrated mechanism. No cache,
extra per-Value field, weakened check or runtime change is selected by this
record. An implementation trial requires a concrete avoidable-work count and a
bounded lifetime/memory design, followed by paired correctness-checked evidence
and applicable full validation. If no such mechanism emerges, report that finding
and bring the measured trade-off back to the owner rather than extending the
search indefinitely.

Ordinary-runtime memory remains a separate unresolved concern: source inspection
shows additional typed/snapshot ownership fields in Value, but these observations
do not isolate their allocator-size effect or retained allocation. Worker
admission/copy attribution also remains unresolved. Neither is accepted or closed
by prioritising the typed-construction investigation. Default v9 and opt-in v10
remain; no merge, CI run, release or stable-tool update is authorised by this
measurement checkpoint. The programme estimate remains 87% with unchanged weights.

No website change is required: this is unreleased internal performance evidence,
not a change to published language behaviour or documentation claims.

Diagnostic artifacts:

| Artifact | SHA-256 |
| --- | --- |
| /tmp/panack-final-interior-sample.cjs | b7470f735cfdcf11b618a83ad4e877e6ead05eaf4abaf3c74e10269e26596bfd |
| /tmp/panack-final-interior-samples/report.json | 0cceb05d27d48f774dadff4d3389cdbeb522d9c6175d105827a2edccc0929816 |
| /tmp/panack-final-interior-sample-analysis.json | 283f2bd9fa785bb7873dd1f18df35b69a2d29534bc86b809ba833a2b99dc8f4b |
| /tmp/panack-final-interior-sample-parser-report.json | 030cde6eac993c4be37193550abf9cfedabeddb99529bdce152bb31bf9e18460 |
