# Cumulative v10 compiler and VM performance

GI#789 and GI#263. Development branch at ab571f27.
Performance acceptance and integration remain open.

## Results

With the default output format, the current v10 compiler and VM
finished sooner in all 18 uncached, cold and edited comparisons
with the earlier v10 pair. Comparing elapsed medians, uncached
compilation improved 11.03%, cold builds 11.26% and edited builds
15.39%. A full cache hit stayed at 0.04 s at the median.

Both steps helped in every one of those 18 comparisons. The VM
accounted for the larger step on uncached and cold builds. The
compiler changes accounted for the larger step after an edit,
taking the median from 7.180 to 6.450 s. Running that same compiler
on the current VM took it down to 6.075 s.

The compiler changes alone raised median cold peak RSS by 27 MiB.
The current VM recovered that increase and more. Across both steps,
median peak RSS fell by 51.87 MiB uncached, 47.40 MiB cold and
9.95 MiB edited. These are process peaks, not live heap measurements.

The saved tree and arrays ran faster in all six pairs each. Median
elapsed times dropped 8.77% and 13.74% respectively. The tree's
peak RSS was essentially unchanged. These are serial programs.
They provide no new evidence about worker scaling.

With v10 output enabled, all twelve uncached, cold and edited
comparisons also improved. The gains were smaller. Median elapsed
time fell 3.37% uncached, 4.13% cold and 2.48% after an edit.
Peak RSS fell 8.00%, 6.39% and 7.68% respectively. **An edited
build still cost almost as much as a cold build.** This is the
most important remaining finding for compiler performance.

## What changed

This follows the [retained VM assessment](concurrency-retained-vm-assessment.md)
and the [scalar array measurements](scalar-array-validation.md).
All compilers, the saved tree and the saved array program ran as
v10 bytecode. The first series holds the output format at the
existing default to preserve the comparison with the earlier
assessment. The second explicitly enables v10 output.

| Build | VM | Compiler |
| --- | --- | --- |
| A | Earlier | Earlier |
| B | Earlier | Current |
| C | Current | Current |

The earlier VM was rebuilt from an archive of ae8d0ea9. Its SHA-256
digest matched the executable in the retained assessment. The
earlier compiler is the same pinned typed artifact from that series.
The current VM is the validated build at ab571f27. The current typed
compiler is the one used for the scalar array trial. Compiler sources
have not changed since 5c308af1.

A to C measures the cumulative change. A to B measures the compiler
changes on the earlier VM. B to C holds the compiler fixed to measure
the recent VM changes. This separates the two steps along one upgrade
path. It cannot identify individual patch effects or tell us whether
the earlier compiler would gain as much from the current VM.

The compiler changes include [balanced assembly](balanced-cached-assembly.md),
[sharing the cache string table](shared-cache-texts.md) and
[skipping unrelated native lookups](native-value-lookup.md). VM changes
include [compact values](compact-base-values.md), [call contract reuse](scoped-call-reuse.md),
[frame storage](frame-storage.md), [reuse within an advance](live-call-frame-setup.md)
and the scalar array loop.

## Method

Each compiler built the same frozen tree from 8cbacad6 on an Apple
M5 Pro running macOS 26.5. The harness checked the 247 source files
before each invocation, replacing only the agreed edit in
`module_cache.panack`. Each build started a new process and included
VM startup, verification, compilation and writing the output. The
compiler, VM and output used fixed paths. The harness checked input
digests, exit status, stdout, output bytes and cache traces.

Uncached runs omitted the local cache option. Cold runs started with
an empty compiler cache. Warm runs repeated the same source. Edited
runs changed one file in that populated cache. The OS file cache was
left alone. No other project builds or tests ran alongside the timed
series. Ordinary desktop activity was uncontrolled.

Tables show separate medians and the medians of changes within
each round. A negative change means the later build used less.
Paired medians need not equal differences of separate medians or
add across steps. CPU is user plus system time. RSS is the process
high-water mark. Instructions are retired native instructions.
Measurements use `/usr/bin/time -l` with wall time to 0.01 s.

## Default output

Six rounds used ABC, CBA, BCA, ACB, CAB and BAC. Each build took
each position twice. The saved programs ran separately in the same
order with B omitted since they require only the VM. All 72 compiler
outputs matched the frozen v9 reference bytes for the relevant source
state. All edits reused 67 code modules. All 24 saved runs produced
the expected output. No timings were excluded.

| Workload | Build | Wall s | CPU s | Peak RSS MiB | Instructions bn |
| --- | --- | ---: | ---: | ---: | ---: |
| uncached | A | 15.145 | 14.835 | 548.242 | 350.297 |
| uncached | B | 14.530 | 14.195 | 548.500 | 333.649 |
| uncached | C | 13.475 | 13.160 | 496.375 | 308.569 |
| cold | A | 17.135 | 17.030 | 571.672 | 411.190 |
| cold | B | 16.285 | 16.195 | 598.672 | 392.521 |
| cold | C | 15.205 | 15.070 | 524.273 | 359.513 |
| warm | A | 0.040 | 0.040 | 56.711 | 0.703 |
| warm | B | 0.040 | 0.040 | 56.789 | 0.704 |
| warm | C | 0.040 | 0.040 | 57.031 | 0.698 |
| edited | A | 7.180 | 7.075 | 235.945 | 179.342 |
| edited | B | 6.450 | 6.425 | 234.531 | 161.611 |
| edited | C | 6.075 | 6.040 | 226.000 | 151.634 |
| retention | A | 1.995 | 1.730 | 58.703 | 45.880 |
| retention | C | 1.820 | 1.540 | 58.656 | 39.819 |
| arrays | A | 0.655 | 0.650 | 23.953 | 17.829 |
| arrays | C | 0.565 | 0.555 | 22.844 | 16.199 |

| Workload | Comparison | Wall s | CPU s | RSS MiB | Instructions bn | Wall changes by round, s |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| uncached | A → C | -1.620 | -1.630 | -52.602 | -41.760 | -1.640, -1.780, -1.600, -1.580, -1.480, -1.740 |
| uncached | A → B | -0.645 | -0.615 | 3.453 | -16.701 | -0.850, -0.530, -0.730, -0.640, -0.650, -0.550 |
| uncached | B → C | -0.905 | -0.960 | -54.391 | -25.020 | -0.790, -1.250, -0.870, -0.940, -0.830, -1.190 |
| cold | A → C | -1.930 | -1.910 | -46.016 | -51.671 | -1.180, -2.490, -1.940, -1.950, -1.920, -1.890 |
| cold | A → B | -0.885 | -0.820 | 18.758 | -18.615 | -0.300, -1.080, -0.720, -0.950, -0.890, -0.880 |
| cold | B → C | -1.020 | -1.065 | -64.055 | -33.072 | -0.880, -1.410, -1.220, -1.000, -1.030, -1.010 |
| warm | A → C | 0.000 | 0.000 | 0.359 | -0.003 | 0.010, 0.000, -0.010, 0.000, 0.000, 0.000 |
| warm | A → B | 0.000 | 0.000 | 0.055 | 0.001 | 0.000, 0.000, -0.010, 0.000, 0.000, 0.000 |
| warm | B → C | 0.000 | 0.000 | 0.273 | -0.006 | 0.010, 0.000, 0.000, 0.000, 0.000, 0.000 |
| edited | A → C | -1.145 | -1.060 | -8.734 | -27.717 | -1.130, -1.160, -1.170, -0.870, -0.980, -1.170 |
| edited | A → B | -0.705 | -0.665 | -1.039 | -17.697 | -0.820, -0.800, -0.790, -0.620, -0.610, -0.600 |
| edited | B → C | -0.365 | -0.375 | -9.438 | -9.966 | -0.310, -0.360, -0.380, -0.250, -0.370, -0.570 |
| retention | A → C | -0.225 | -0.200 | -0.023 | -6.060 | -0.290, -0.120, -0.240, -0.230, -0.220, -0.150 |
| arrays | A → C | -0.085 | -0.090 | -1.102 | -1.630 | -0.090, -0.100, -0.060, -0.080, -0.060, -0.100 |

## V10 output

A second series set `PANACKELTY_EXPERIMENTAL_TYPED=1` for the
same frozen inputs and ran AC, CA, CA and AC. This tests the whole
upgrade. It does not separate the two steps. All 32 outputs carried
the v10 header. Every unedited result matched the pinned earlier
v10 compiler byte for byte. The edited results agreed with one
another and differed from the unedited result. The current VM
verified both distinct artifacts with `check`.

Every cold build missed and stored the artifact. Every unchanged
build hit the cache. Every edited build missed and stored the new
artifact, with no module hits. There were no exclusions.

| Workload | Build | Wall s | CPU s | Peak RSS MiB | Instructions bn |
| --- | --- | ---: | ---: | ---: | ---: |
| uncached | A | 32.665 | 32.300 | 637.211 | 843.566 |
| uncached | C | 31.565 | 31.045 | 586.250 | 805.912 |
| cold | A | 32.775 | 32.625 | 648.102 | 843.801 |
| cold | C | 31.420 | 31.330 | 606.719 | 806.360 |
| warm | A | 0.040 | 0.040 | 56.648 | 0.738 |
| warm | C | 0.040 | 0.040 | 56.984 | 0.732 |
| edited | A | 32.285 | 32.075 | 651.586 | 844.042 |
| edited | C | 31.485 | 31.325 | 601.531 | 806.914 |

| Workload | Comparison | Wall s | CPU s | RSS MiB | Instructions bn | Wall changes by round, s |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| uncached | A → C | -1.280 | -1.380 | -52.195 | -37.517 | -1.110, -1.540, -0.760, -1.450 |
| cold | A → C | -1.255 | -1.280 | -41.359 | -37.428 | -1.220, -1.240, -2.070, -1.270 |
| warm | A → C | 0.000 | 0.000 | 0.328 | -0.004 | 0.000, 0.000, 0.000, 0.000 |
| edited | A → C | -0.825 | -0.830 | -51.086 | -36.992 | -0.960, -0.780, -0.870, -0.780 |

## What to investigate next

The [compiler driver](../../../src/compiler/driver.panack) chooses
`driver_compile_typed_source` after an artifact miss. That path
checks the complete project. It bypasses the default format's
module body and encoded function caches. The current v10 output
took 31.485 s after an edit and 31.420 s cold. The unchanged
source hit still took just 0.040 s. With default output the edit
cost 6.075 s and the cold build 15.205 s.

Missing module reuse explains why the edit still triggers a full
build. It cannot explain the entire cost of producing v10. With
caching disabled, the current build retired 805.9 billion native
instructions for v10 output and 308.6 billion for default output.
The output series ran separately, so the difference in wall time
is descriptive. The paths also perform different checking and
lowering. The difference cannot all be assigned to serialisation.

The compiler maintainer should profile an uncached v10 output
build first. Separate checking, selecting reachable functions,
ordering them and encoding the artifact. The
[typed compiler](../../../src/bytecode/typed_body_codec.panack)
scans checked functions for each selected body and then uses
insertion sort. Measure these loops before changing them. Preserve
the two verified output digests. Assess incremental reuse separately
with explicit dependencies for typed artifacts.

This measurement changes no product or website files. It does
not settle worker performance, accept the programme or authorise
integration. Hosted checks remain for integration into next.

The [follow-up profile](typed-function-ordering.md) measured both loops and
led to a change in function ordering.

## Local evidence

SHA-256 digests identify the inputs, local harnesses and reports.
The typed outputs shown are the unchanged and edited cases.

~~~text
cdfa55a67379cd05aa7e78d964adc7b8d611a5d1919f017b7c54774d9bb312e0  early
b5ac5ec546cc4be2cb0bf9d5c50ff20544ec730bca8a454edca147223ca3ad10  current
a72df122ddf9052c9bc6c7617854e5632bed7453d143e5c2553d5116b411ad93  early.bc
fc4394aa9c72b87bcfec5e22aa8892da8b9ec694b2dcc4dca2d90de571f3bf33  current.bc
c8e92d402b16b392233453bb9e3d4b514133e000b6ebbf332dc176f44673b633  run.cjs
6156df88852f94dc4ea529511f02296b48ab9ea456504a52d0d448a6e53d67d4  report.json
93e030b5eed47533911315882193b666a84c1d59734b749514047d42d754cf5b  summary.cjs
32cedbbc46e2d8794689a909ee3f7d29f9dadc984e42cef23e9895c344961864  typed/run.cjs
eef700ca5c5ef58afe318710e883497e867514fc5fc23640690fad7196349457  typed/report.json
e66278e212d8e7646987accc41ff9304d6576e8ad3dcd75a784e1593a11d264f  typed/summary.cjs
a72df122ddf9052c9bc6c7617854e5632bed7453d143e5c2553d5116b411ad93  typed/0.bc
b9dac9c4c815ccedb3a1853395f429ac391c9c232240586d6625787a32e38d11  typed/3.bc
d776cc1e11d8f29ad377a7000f8f77b5a558d33890846a2cf79cafe704535c4a  /tmp/panack-final-reassessment-inputs-canonical/manifest.json
ab3f31c41f7ad8a8926a37c0cbbb57773718588677ec9f777c17aa41f4154ac3  /tmp/retention-isolate/wider/run.cjs
~~~
