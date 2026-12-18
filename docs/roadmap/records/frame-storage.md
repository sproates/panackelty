# Frame storage and the retention workload

GI#789 and GI#263. The [call reuse candidate](scoped-call-reuse.md)
improved typed compilation but slowed the saved retention workload.
This study compares the VM before reuse (8f409336), the VM with
reuse (eaa15130) and a change to frame storage on top of reuse.

## Isolating cleanup

The saved program builds a binary tree of depth 17 and counts its
131,072 leaves twice per repetition for ten repetitions. Its recursive
calls overlap and can already share live contracts. Each of three
series used four rotated orders per encoding. All 96 runs produced
the expected transcript. Timings include process startup. Desktop
activity varied, so compare within a series.

In these tables base precedes reuse and current includes reuse.
Each row gives medians, the four wall time changes against base and
the median paired instruction change in billions. CPU is user plus
system time. Every series used a fixed executable path. Diagnostic
builds replaced the interpreter object only in the current VM.

* Control restores the original frame cleanup while retaining the
  scope around the interpreter. It cannot populate idle slots.
* Wrap moves scope management into a wrapper around dispatch.
  It is a timing probe only. The wrapper enters before the normal
  busy and waiting checks.

| Compiler | Build | Wall s | CPU s | Peak RSS MiB | Instructions bn | Cycles bn | Paired wall changes s | Paired instruction change bn |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| v9 | base | 1.745 | 1.480 | 50.633 | 38.542 | 6.480 | 0.000, 0.000, 0.000, 0.000 | 0.000 |
| v9 | current | 1.745 | 1.495 | 50.586 | 38.788 | 6.588 | 0.060, 0.050, -0.050, -0.030 | 0.236 |
| v9 | wrap | 1.745 | 1.505 | 50.641 | 38.781 | 6.637 | 0.130, -0.080, 0.000, 0.000 | 0.231 |
| v9 | control | 1.735 | 1.485 | 50.602 | 38.650 | 6.539 | 0.030, -0.120, 0.080, -0.020 | 0.104 |
| v10 | base | 1.960 | 1.710 | 58.711 | 46.014 | 7.437 | 0.000, 0.000, 0.000, 0.000 | 0.000 |
| v10 | current | 2.000 | 1.740 | 58.688 | 46.311 | 7.605 | -0.170, 0.030, 0.020, 0.110 | 0.369 |
| v10 | wrap | 1.960 | 1.715 | 58.734 | 46.390 | 7.463 | -0.150, -0.030, -0.030, 0.080 | 0.375 |
| v10 | control | 1.975 | 1.715 | 58.703 | 46.191 | 7.472 | -0.170, 0.010, -0.040, 0.090 | 0.097 |

Restoring cleanup narrowed the instruction difference on both encodings.
It also disabled idle transfers, so the typed comparison cannot isolate
the cost of passing the return flag alone. In the arm64 build the new
cleanup saves and restores an extra register pair. Moving the scope
alone gave no consistent advantage.

* Split selects indexed or named locals once per frame, releases
  the corresponding values and frees only the storage used.
* Both also returns the call pointer to the caller for release or
  reuse, removing the return flag from cleanup.

| Compiler | Build | Wall s | CPU s | Peak RSS MiB | Instructions bn | Cycles bn | Paired wall changes s | Paired instruction change bn |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| v9 | base | 1.785 | 1.520 | 50.625 | 38.546 | 6.558 | 0.000, 0.000, 0.000, 0.000 | 0.000 |
| v9 | current | 1.800 | 1.540 | 50.578 | 38.872 | 6.631 | -0.040, -0.060, 0.130, 0.140 | 0.327 |
| v9 | both | 1.745 | 1.510 | 50.609 | 38.598 | 6.469 | -0.050, -0.100, 0.040, -0.020 | 0.045 |
| v9 | split | 1.765 | 1.520 | 50.633 | 38.270 | 6.474 | -0.040, -0.060, 0.070, -0.010 | -0.277 |
| v10 | base | 1.985 | 1.745 | 58.734 | 45.937 | 7.521 | 0.000, 0.000, 0.000, 0.000 | 0.000 |
| v10 | current | 2.010 | 1.750 | 58.664 | 46.390 | 7.565 | -0.010, 0.040, 0.070, 0.030 | 0.455 |
| v10 | both | 1.985 | 1.725 | 58.672 | 46.104 | 7.482 | 0.050, 0.050, -0.020, -0.030 | 0.175 |
| v10 | split | 2.030 | 1.720 | 58.703 | 45.873 | 7.428 | 0.120, 0.060, 0.060, -0.030 | -0.054 |

Split reduced median instructions on both encodings. Elapsed times
were mixed. The indexed path still allocated and freed two arrays
of value pointers for a typical call.

## One allocation for indexed frames

When a frame has indexed locals, allocate their zeroed pointers
followed by the first 16 operand slots. The locals pointer owns the
block. Stack growth checks the size, reallocates the entire block
and updates both pointers only on success. Failure releases the
incoming value and leaves the old block available to unwind.
Frames without locals still allocate the stack on demand. Named
locals keep their independent names and storage.

Pack4 and pack16 combine this layout with split cleanup. Pack4 starts
stacks at four slots. Pack16 preserves the previous starting capacity.

| Compiler | Build | Wall s | CPU s | Peak RSS MiB | Instructions bn | Cycles bn | Paired wall changes s | Paired instruction change bn |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: |
| v9 | base | 1.760 | 1.515 | 50.602 | 38.544 | 6.539 | 0.000, 0.000, 0.000, 0.000 | 0.000 |
| v9 | current | 1.775 | 1.545 | 50.609 | 38.790 | 6.631 | 0.000, 0.040, 0.030, 0.010 | 0.244 |
| v9 | pack16 | 1.645 | 1.355 | 50.578 | 34.321 | 5.864 | -0.190, -0.160, -0.080, -0.050 | -4.305 |
| v9 | pack4 | 1.610 | 1.360 | 50.594 | 34.159 | 5.897 | -0.150, -0.210, -0.120, -0.140 | -4.386 |
| v10 | base | 1.990 | 1.730 | 58.711 | 45.914 | 7.470 | 0.000, 0.000, 0.000, 0.000 | 0.000 |
| v10 | current | 2.015 | 1.765 | 58.680 | 46.474 | 7.611 | 0.070, -0.010, -0.010, 0.070 | 0.553 |
| v10 | pack16 | 1.800 | 1.565 | 58.656 | 41.935 | 6.772 | 0.100, -0.230, -0.220, -0.170 | -3.985 |
| v10 | pack4 | 1.820 | 1.575 | 58.672 | 41.742 | 6.831 | -0.040, -0.210, -0.220, -0.130 | -4.172 |

Both reduced CPU time and instructions on both encodings. Keep 16
to avoid introducing growth for programs using five to 16 operands.
This reserves the first stack slots even for an indexed frame that
stops before its first push. The VM keeps the same frame header,
value references, call scope, bytecode and worker accounting.

## Isolating the compiler effect

These 16 uncached compiler rebuilds compare eaa15130 with the normal
build of pack16. Each VM ran first twice per encoding and the encoding
order was balanced. All rebuilt the reference v9 seed byte for byte
from the frozen 8cbacad6 compiler and standard library. Tables show
medians with changes within each pair. No exclusions or replacements
were used.

| Compiler | Change | Wall s | CPU s | RSS MiB | Instructions bn | Cycles bn | Paired wall changes s | Paired CPU changes s |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | control | 13.345 | 13.055 | 491.805 | 310.121 | 56.538 | n/a | n/a |
| v9 | candidate | 13.145 | 12.865 | 494.172 | 303.871 | 55.733 | 0.060, -0.130, -0.680, -0.270 | -0.060, -0.120, -0.640, -0.220 |
| v10 | control | 14.680 | 14.305 | 497.203 | 335.089 | 61.921 | n/a | n/a |
| v10 | candidate | 14.205 | 13.900 | 509.813 | 328.078 | 60.324 | -0.480, 0.550, -0.520, -0.520 | -0.380, 0.490, -0.430, -0.450 |

Six of eight builds were faster. Every pair retired fewer instructions.
Peak RSS rose by 12.61 MiB between the typed medians.

## Combined comparison

The wider baseline is 8f409336, before both call reuse and frame
packing. The [seven workloads](compact-base-values.md#measurements)
ran in three rotated rounds. Cold uses an empty compiler cache, warm
a full hit and edited a single changed module. Times are seconds except
startup in milliseconds per launch over batches of 50. RSS is in MiB
and instructions in billions. The final two columns give medians of
paired changes. Other columns give separate medians.

| Workload | Compiler | Wall before → after | CPU before → after | RSS before → after | Instructions before → after | Paired wall change | Paired RSS change |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| uncached | v9 | 13.150 → 13.040 | 13.090 → 12.690 | 501.188 → 500.891 | 311.152 → 303.684 | -0.510 | -2.734 |
| uncached | v10 | 14.360 → 13.640 | 14.330 → 13.610 | 495.625 → 496.141 | 344.287 → 328.317 | -0.700 | 0.516 |
| cold | v9 | 14.960 → 14.610 | 14.910 → 14.540 | 516.625 → 519.594 | 363.507 → 354.366 | -0.370 | 0.344 |
| cold | v10 | 16.490 → 15.890 | 16.440 → 15.830 | 520.578 → 532.016 | 406.104 → 383.501 | -0.590 | 8.344 |
| edited | v9 | 6.090 → 6.090 | 6.070 → 6.060 | 223.344 → 223.531 | 154.335 → 151.613 | 0.000 | 0.188 |
| edited | v10 | 7.010 → 6.680 | 6.970 → 6.670 | 226.359 → 224.500 | 180.062 → 172.133 | -0.350 | -1.859 |
| warm | v9 | 0.040 → 0.040 | 0.030 → 0.030 | 59.781 → 60.094 | 0.689 → 0.693 | 0.000 | 0.297 |
| warm | v10 | 0.040 → 0.040 | 0.040 → 0.040 | 56.797 → 57.016 | 0.775 → 0.771 | 0.000 | 0.172 |
| arrays | v9 | 0.510 → 0.520 | 0.500 → 0.510 | 22.844 → 23.156 | 14.216 → 14.225 | -0.010 | 0.313 |
| arrays | v10 | 0.620 → 0.560 | 0.610 → 0.550 | 22.875 → 22.703 | 17.892 → 16.199 | -0.060 | -0.156 |
| retention | v9 | 1.480 → 1.350 | 1.470 → 1.340 | 50.594 → 50.594 | 38.556 → 34.155 | -0.130 | 0.000 |
| retention | v10 | 1.700 → 1.540 | 1.680 → 1.530 | 58.688 → 58.641 | 45.915 → 41.764 | -0.160 | -0.031 |
| startup | v9 | 2.711 → 2.473 | n/a | n/a | n/a | -0.237 | n/a |
| startup | v10 | 2.350 → 2.520 | n/a | n/a | n/a | 0.002 | n/a |

All 48 compiler outputs matched the original or edited reference.
Cache traces, 12 saved transcripts and 600 startup launches passed.

**Keep the combined change on the development branch.** Retention
improved in all six pairs. All nine substantial typed builds were
faster. Six v9 builds were faster, one tied and two slowed, including
one edited build by 0.79 seconds. All 18 retired fewer instructions.
Peak RSS rose in every cold typed pair by 6.22–12.94 MiB. The
uncached typed RSS change was mixed across rounds.

## Cold build frame census

Separate instrumented builds compared eaa15130 with the combined
allocation. Each ran once per encoding with an empty cache. All four
outputs matched the seed and the traces confirmed zero module hits.
Both encodings reached 681 active frames. Each had 1,991,556 calls
without locals and 42,821 frames that grew beyond 16 operands.

| Compiler | Frames | Allocation requests before → after | Peak requested bytes before → after | Peak allocator bytes before → after |
| --- | ---: | ---: | ---: | ---: |
| v9 | 21,545,461 | 41,186,528 → 21,632,623 | 242,744 → 242,744 | 262,704 → 265,248 |
| v10 | 21,545,521 | 41,186,648 → 21,632,683 | 373,904 → 373,904 | 388,528 → 412,064 |

Requests count successful allocations and reallocations of locals
and operand arrays. The probe summed live capacities and macOS
malloc_size for their backing blocks after allocation and growth.
It removed the old size before growth and checked that both totals
returned to zero. The measures exclude transient copying, allocator
metadata, freed pages, frame headers and the values themselves.

Packing removed 19,553,965 requests on v10. The increase of 23,536
bytes in peak live allocator space is too small to explain the cold
RSS difference directly. The wider comparison also includes call
reuse. Next, repeat the cold comparison with identical cache inputs
and measure allocation churn and resident memory by compiler phase
before changing capacity. Performance acceptance remains open.

## Validation

Named and indexed frame tests checked argument identity, operand order
and reference balance after growing beyond 16 and 32 slots. The indexed
allocation sweep exercised failure with both locals and operands live.
Focused locals, allocation failure and saved typed execution tests
passed normally and with AddressSanitizer and UndefinedBehaviorSanitizer.
Full local make check passed in 1,079 seconds, above its advisory
120-second target. The validated VM matched the timed candidate.
There is no website impact. No published behaviour changes.

The [cold compiler follow-up](cold-compiler-memory.md) measures live heap and resident memory by phase.

## Local evidence

SHA-256 digests identify files under `/tmp/retention-isolate`.

```text
fe3ffa16cc8279f94c56ea93fdb4c7a24a62503dec28eb8f34c72deff940adc8  gen.cjs
1023b9a860b11defeb5ef0effe6de78f096644c69a0cb7ed95eb04cb4094f831  run.cjs
4c333c19fa4f6c4a99e31bb41fcd7293bceb985ec9b9651269f3ac333de42d51  report.json
1987fb467c974d39808470efbe825a11d6b6d995a56203784d57b319d6007c4a  local/gen.cjs
1c810424bc75b5002948d361e92e2a2eec8e711764cddde8f0ec7107579e41d7  local/report.json
ceedb44ef9926c506c94d1366fb513f985c8c60aead9f2b7df4c34690138d7e8  packed/gen.cjs
c1957b77ebca39b28c6c67296922dae251911aa0a1300529bda40efce9819857  packed/report.json
9f5bc703070b1e9060b8c53ec5e10ffbf20834a4afe8e1b55b007fa03565927c  product/baseline
43c0f639271737adc0b8835d06ce7326934a4777d3e6032b3ef3167158222d67  product/candidate
67cdc7e583d05a3655833272b3839eb104513b53802709b88ee150f257c28f26  product/run.cjs
a0e7a3350da462abe46d1bdffb52f5b002db3a120acecfe3f4f8d230b71fe4c5  product/series/report.json
1d2d193c7f90c75f121d109dae83e2dfdbe666ed45cecb4a09be24cf91a0a740  wider/before
ab3f31c41f7ad8a8926a37c0cbbb57773718588677ec9f777c17aa41f4154ac3  wider/run.cjs
efe4bded13305d2f8d3fc3035448a1ddc0a53804b17b6d9e046d19836e3f6a8a  wider/series/report.json
100d215f75699b1ed553aae72f04cfb232923fe9ce91958c8ba6ede0485be947  census/gen.cjs
b7016147a15c451c2bf2e69349ffe3ca06dc6eff3586ab0584e21c44176fc95f  census/run.cjs
5aa9306eca63969fda69426b46e98ab35f7c15039ebca5b5e759af8ee12afbaa  census/results
```
