# Reusing call contracts within an execution step

GI#789 and GI#263. The [return profile](typed-return-cost.md)
found substantial work releasing and reconstructing function contracts.
This candidate starts from 8f409336. The earlier experiment used
64 slots in one diagnostic process. The implementation uses 16 slots,
which captured 83.7% of those hits in the capacity study.

## Ownership and limits

During one advance of verified typed execution, the schema budget can
hold the final reference to a returned nongeneric call. Its owner is
borrowed from the running program. A nested advance cannot replace
that owner. An eligible return uses the validated contract position
modulo 16 and releases any displaced call. The existing weak lookup
still identifies the exact call. A match transfers the idle reference
after the usual owner, closure, function and arity checks. Live
references still use saturating retain. Argument and result checks
remain in place.

The controller adds 17 pointers (136 bytes on this host). Calls and
their type graphs remain fully charged. Slot count bounds references,
while the existing schema limit bounds retained bytes. If a requested
charge would exceed the remaining space, all idle references go
before the VM retries the size check. This applies across owners and
during partial type resolution. The empty-array shortcut still falls
back to normal resolution on insufficient space. Closing the budget
also drains idle calls.

A normal return can populate a slot. Unwinding releases frames
directly. The advance drops all idle references before handing back
control, including on yield, wait, trap and allocation failure.
Suspended executions therefore hold no idle calls between advances.
No bytecode, source language or worker snapshot charge changes.

## Uncached comparison

Each VM ran first twice per encoding, with the encoding order also
balanced. Each fresh process compiled the frozen 8cbacad6 sources
and standard library to the reference v9 seed. The 16 builds used
fixed executable and output paths with no compile cache. All outputs
matched byte for byte. Tables show medians. CPU combines user and
system time. The final columns show the change within each pair.

| Compiler | Change | Wall s | CPU s | RSS MiB | Instructions bn | Cycles bn | Paired wall changes s | Paired CPU changes s |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | control | 13.365 | 13.080 | 487.359 | 310.841 | 56.703 | n/a | n/a |
| v9 | candidate | 13.485 | 13.190 | 486.617 | 310.175 | 57.418 | 0.320, 0.120, 0.270, -0.160 | 0.310, 0.080, 0.190, -0.180 |
| v10 | control | 14.790 | 14.435 | 505.977 | 344.304 | 62.564 | n/a | n/a |
| v10 | candidate | 14.575 | 14.180 | 496.938 | 335.111 | 61.404 | -0.770, -0.310, -0.120, 0.010 | -0.590, -0.330, -0.230, -0.010 |

The typed candidate retired about nine billion fewer instructions per
build. Three pairs were faster, with one 0.01 seconds slower. V9 took
longer in three pairs despite retiring fewer instructions. V9 does
not enable reuse. Both encodings run the changed interpreter binary.

## Wider comparison

The [compact layout workloads](compact-base-values.md#measurements)
ran in three rotated rounds. Cold starts with an empty compile cache.
Warm is a complete hit and edited reuses modules after a single change.
Times are seconds except startup in milliseconds per launch in batches
of 50. RSS is in MiB and instructions in billions. The last columns
give medians of paired differences. Other columns give separate medians.

| Workload | Compiler | Wall before → after | CPU before → after | RSS before → after | Instructions before → after | Paired wall change | Paired RSS change |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| uncached | v9 | 13.400 → 13.420 | 13.340 → 13.320 | 486.031 → 500.609 | 311.257 → 310.194 | 0.020 | 14.578 |
| uncached | v10 | 14.460 → 14.250 | 14.430 → 14.210 | 496.234 → 507.641 | 343.870 → 335.039 | -0.140 | 0.766 |
| cold | v9 | 14.820 → 14.870 | 14.760 → 14.800 | 531.734 → 513.031 | 363.318 → 362.450 | 0.150 | -26.188 |
| cold | v10 | 16.690 → 16.300 | 16.590 → 16.250 | 526.844 → 529.438 | 406.113 → 392.756 | -0.400 | 2.422 |
| edited | v9 | 6.110 → 6.020 | 6.030 → 6.000 | 223.250 → 224.031 | 154.159 → 153.672 | -0.090 | -3.016 |
| edited | v10 | 7.040 → 6.820 | 7.020 → 6.790 | 227.094 → 228.234 | 179.865 → 174.214 | -0.190 | 0.984 |
| warm | v9 | 0.040 → 0.040 | 0.030 → 0.030 | 59.891 → 59.750 | 0.683 → 0.677 | 0.000 | -0.141 |
| warm | v10 | 0.040 → 0.040 | 0.040 → 0.040 | 56.781 → 56.828 | 0.765 → 0.762 | 0.000 | 0.047 |
| arrays | v9 | 0.540 → 0.510 | 0.530 → 0.500 | 28.844 → 22.844 | 14.221 → 14.192 | -0.030 | -6.000 |
| arrays | v10 | 0.650 → 0.590 | 0.640 → 0.580 | 22.906 → 22.859 | 17.893 → 16.172 | -0.070 | -0.047 |
| retention | v9 | 1.490 → 1.530 | 1.480 → 1.520 | 50.594 → 50.609 | 38.542 → 38.869 | 0.040 | 0.016 |
| retention | v10 | 1.730 → 1.740 | 1.730 → 1.730 | 58.672 → 58.672 | 46.100 → 46.471 | 0.020 | 0.000 |
| startup | v9 | 2.599 → 2.581 | n/a | n/a | n/a | -0.005 | n/a |
| startup | v10 | 2.363 → 2.392 | n/a | n/a | n/a | 0.009 | n/a |

All 48 compiler outputs matched the original or edited reference.
Cache traces, 12 saved workload transcripts and 600 startup launches
passed. Neither series used warmup exclusions or replacements.
Desktop activity was uncontrolled and three rounds give limited
evidence about small elapsed time changes.

## Decision

Keep the candidate on the development branch. Seven of nine substantial
typed builds improved, one tied and one slowed. Median paired savings
were 0.14 seconds uncached, 0.40 seconds cold and 0.19 seconds edited.
The typed array workload also improved in every pair. Peak RSS varied,
with increases in all three typed cold and edited pairs.

The default compiler took longer in five of nine substantial builds.
The retention workload slowed in all three v9 pairs and two v10 pairs.
It retired more instructions every time on both encodings. Next,
isolate the change in ordinary frame cleanup and compare retention
and compiler workloads against the same baseline before accepting
the trade-off. Performance acceptance and integration remain open.

There is no website impact. The opt-in development VM exposes no new
syntax or published performance guarantee.

## Validation

Native schema tests cover idle transfer, collisions, concurrent live
references, budget closure and reclamation by a second owner at the
exact limit. Synchronous and asynchronous executions yield after the
callee returns and release the caller on cancellation. Focused schema,
snapshot and typed execution tests passed normally and under AddressSanitizer
and UndefinedBehaviorSanitizer. Native schema fault injection also passed.

Full local make check passed in 1,087 seconds, exceeding the advisory
120-second target. The validated VM matched the timed candidate byte
for byte. Hosted integration remains pending.

The [frame storage comparison](frame-storage.md) follows up the retention result.

## Local evidence

SHA-256 digests identify files under `/tmp/scoped-reuse`.

```text
1d2d193c7f90c75f121d109dae83e2dfdbe666ed45cecb4a09be24cf91a0a740  product/baseline
9f5bc703070b1e9060b8c53ec5e10ffbf20834a4afe8e1b55b007fa03565927c  product/candidate
67cdc7e583d05a3655833272b3839eb104513b53802709b88ee150f257c28f26  product/run.cjs
a090444a7c8922e868945e88f0fc3ca5b5fd49a3f3639c900f20cf97f03e6de4  product/series/report.json
61559e6e5389b3f07b48799df3fd705db769faddc81140ed7a5ddb98fa89c299  wider/run.cjs
c3115a11f8160c38412c823723c184ccaf7a2074d50b9858405c1c3720e6eeee  wider/series/report.json
```
