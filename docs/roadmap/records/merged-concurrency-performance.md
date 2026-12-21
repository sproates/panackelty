# Compiler and worker performance after PR #809

The merged VM has recovered the large compiler slowdown. The remaining
developer cost is clearest when writing v10 after an edit. The [module reuse results](typed-module-cache.md)
led to the decision to default to v10 on the development branch. This is evidence for [GI#789](https://github.com/sproates/panackelty/issues/789)
and [GI#263](https://github.com/sproates/panackelty/issues/263). The owner later
[accepted the measured costs](v10-default-performance.md#recommendation).

## What changed

All times below are medians of three runs. Comparisons use the same sources
and the same compiler in each matched VM pair.

* **Default build.** From the pre-concurrency VM to the merged VM, uncached
  time fell from 12.16 to 11.74 seconds. Peak RSS fell from 523.61 to
  496.98 MiB. Empty-cache builds went from 13.40 to 12.91 seconds and
  edited builds from 5.23 to 5.10 seconds. All three timings improved in
  every pair. This evidence is specific to the compiler workload.
* **Running the typed compiler.** Keeping v9 output fixed, uncached time
  fell from 35.90 seconds on the slow VM to 12.38 seconds on the merged VM,
  a 65.5% reduction. Peak RSS fell by 132.66 MiB. The same comparison
  after editing went from 13.07 to 5.44 seconds.
* **Saved programs.** The typed tree workload fell from 2.66 to 1.38 seconds
  and arrays from 1.02 to 0.52 seconds. Both remain slower than v9 on the
  merged VM (1.13 and 0.46 seconds). Against the pre-concurrency v9 tree
  the paired results are mixed, and typed peak RSS is 4.36 MiB higher.
  Startup results vary with the order of the runs.

## What a default switch would cost

| Compiler on merged VM | Output | Uncached s | Empty cache s | Unchanged s | Edited s | Edited peak MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| v9 | v9 | 11.74 | 12.91 | 0.04 | 5.10 | 223.55 |
| v10 | v9 | 12.38 | 13.95 | 0.04 | 5.44 | 227.23 |
| v9 | v10 | 14.87 | 14.62 | 0.04 | 14.59 | 603.47 |
| v10 | v10 | 15.84 | 15.67 | 0.04 | 16.03 | 600.39 |

Running the compiler as v10 adds 0.34 seconds to the median edited build
when writing v9. Switching that compiler's output to v10 adds another
10.59 seconds and 373.16 MiB. The paired time differences were 10.60,
10.12 and 11.01 seconds. Even the v9 compiler takes 14.59 seconds when
writing v10. Changing the seed alone cannot solve this.

The [driver](../../../src/compiler/driver.panack) checks for a whole-artifact
hit first. After editing, v9 reused code from 67 modules. The v10 writer
checked and lowered the complete program again. Its edited and uncached
costs are similar. The comparison includes all differences between writers.
It does not imply that a cache would recover all 10.59 seconds.

## Reusing unchanged modules

A separate offline experiment used the existing dependency keys to group
functions from the unedited v10 compiler. Reversing the edit in a copy of
the v9 cache identified the same 67 matching keys out of 70. The changed
module was module_cache.panack. Its importers driver.panack and main.panack
also had to be rebuilt despite their unchanged text.

The VM disassembled both files. Function names, effects, parameters and
instruction counts identified unique boundaries in each file. The experiment
required identical shared tables before copying any old code. It took all
functions belonging to matching modules from the original file and the rest
from the fresh edited file. The assembled result matched the fresh file byte
for byte and passed the VM check.

| Edit | Matching module keys | Reused functions | Reused code bytes |
| --- | ---: | ---: | ---: |
| Change a literal | 67 / 70 | 1,235 / 1,287 | 1,743,929 / 1,815,931 |
| Extract a new reachable helper | 67 / 70 | 0 / 1,288 | 0 / 1,815,982 |

In the first case, 61 matching modules contributed reachable code, about
96% of the function section. In the second, adding a helper changed the
shared tables. All 1,235 candidate functions still matched individually,
but the conservative rule declined reuse. Identical bytes alone cannot
prove that an index still refers to the same declaration.

This experiment used fresh builds to obtain the tables and changed code.
It demonstrates a reuse opportunity. It did not skip compilation or measure
an incremental speedup.

### Proposed experiment

The compiler maintainer should prototype a separate v10 module cache in an
isolated build. Keep the existing [dependency rules](../../../src/compiler/module_cache.panack)
for the first trial. Invalidate a changed module and its importers, and
retain global invalidation for core and declaration changes. Key the entries
by format, compiler, VM, source, package identity and dependency inputs.
Never treat a v9 entry as typed evidence.

1. Store the module's checked signatures, effect and call dependencies, and
   emitted code with the identities needed to resolve type, binder and
   declaration references. Avoid rebuilding complete [checked syntax trees](typed-body-reuse.md)
   on a hit. The sparse trial saved only 0.22–0.29 seconds after an edit
   and added 7.34–7.84 seconds on a cold build.
2. Recompute global checks and reachability. Reuse a module only if all its
   referenced identities and contracts still resolve. Start with an exact
   table match, then test remapping on helper insertion and removal.
   Keep mapped output fresh. Fall back to fresh compilation on uncertainty.
3. Compare fresh and cached bytes, diagnostics and execution for the literal
   edit, a shared parser edit, import changes, invalid sources, package
   changes, altered contracts, stale entries and interrupted publication.
   Include cold, unchanged and edited wall time, CPU and peak RSS. Record
   how many modules actually skip checking and lowering. The previous
   [function reuse trial](typed-function-matching.md) saved time on a local
   edit and cost time on a widely imported parser edit.

Keep general VM tuning closed. Revisit the decision if the representative
workload changes or a repeated regression appears. The delivery maintainer
owns repeat measurements before proposing a default change. This record
changes no compiler, VM, seed or public API.

## Cooperative workers

The [fixed batch](concurrency-retained-vm-assessment.md#cooperative-workers)
contains 256 records with 16 lines each. Serial execution calls the calculation
directly. The other modes include setup, isolation, queues, scheduling and
teardown on one thread. Four warm-ups preceded four rotated rounds. Each
measurement used a fresh process. The interval excludes input preparation
and final output verification. Peak RSS includes both.

| Handlers | Wall ms | CPU ms | Peak MiB | Time / serial |
| --- | ---: | ---: | ---: | ---: |
| serial | 10.465 (9.690 to 10.934) | 10.459 (9.684 to 10.913) | 10.320 (10.313 to 10.344) | 1.00× |
| w1 | 19.023 (18.418 to 19.850) | 19.009 (18.405 to 19.822) | 10.898 (10.828 to 10.922) | 1.82× |
| w2 | 18.194 (17.771 to 19.734) | 18.176 (17.765 to 19.728) | 10.891 (10.875 to 10.906) | 1.74× |
| w4 | 20.438 (19.645 to 20.796) | 20.426 (19.632 to 20.789) | 10.922 (10.891 to 10.938) | 1.95× |

The older harness read four fields directly. Its first build failed after
the Value layout change. The local harness now uses value_schema and
value_snapshot for the same assertions. The workload, saved program, expected
bytes and accounting limits are unchanged. Normal and ASan/UBSan preflights
passed in all four modes. All 20 runs matched the independent expected bytes
and preserved the input. The worker checks still require 1,024 operations
and 512 leases to reconcile. The historical VM predates these workers.

Prefer a direct call for this CPU-only batch. Cooperative workers buy
isolation, bounded queues and cancellation at a measured cost. These results
say nothing about parallel speedup on multiple cores. Reassess if the
scheduler, snapshot representation or representative workload changes.

## Method

The [original assessment](../../../tests/VALIDATION_PROFILE.md#gi789-compiler-and-vm-performance-investigation-10-december-2026)
identified two reference VMs. I rebuilt those and the merged VM from Git
archives with the default optimised build on an Apple M5 Pro, macOS 26.5,
Apple Clang 21. The two earlier VM binaries matched the original SHA-256
digests. The merged binary matched the locally validated VM. The pre-concurrency
revision already includes the ergonomics work.

Every compiler run used the same merged source tree and one of two encodings
of the same merged compiler. This isolates VM changes when comparing revisions.
It doesn't estimate how long an old compiler would have taken to build its own
sources. The pre-concurrency VM only reads v9. The slow candidate already reads
v10. The last two rows below also change the output format.

| Key | VM revision | Compiler runs as | Writes |
| --- | --- | --- | --- |
| A | d5bbd969, before concurrency | v9 | v9 |
| B | 77ab7a82, slow candidate | v9 | v9 |
| C | 77ab7a82, slow candidate | v10 | v9 |
| D | 6979e8a5, merged | v9 | v9 |
| E | 6979e8a5, merged | v10 | v9 |
| F | 6979e8a5, merged | v9 | v10 |
| G | 6979e8a5, merged | v10 | v10 |

The three rounds ran in ABCDEFG, GFEDCBA and DEFGABC order. Each build
used a fresh process and the same executable, compiler and output paths.
Each row in each round started with its own empty compiler cache. The
uncached build bypassed it. The next build populated it, the unchanged build
hit it and the final build changed PANACK-MODULE-2 to PANACK-MODULE-3 in a
temporary copy of module_cache.panack. All other compiler inputs were fixed.
Unedited results had to match the corresponding self-build. Edited results
had to match separate uncached reference builds for each format.

The initial runner expected a module-hit count for both formats. It stopped
after checking the first F cold output byte for byte. The typed writer caches
whole artifacts only. The resumed runner verified the recorded miss and store,
kept that measurement and continued with the same cache. The following hit took
0.26 s wall time and 0.04 s CPU. All samples including this one are retained.
No workload or product code changed during the series.

The saved tree and array fixtures are the same files used in the
[retained assessment](concurrency-retained-vm-assessment.md). Each run had to
match its expected output exactly. Startup measures a batch of 50 fresh
hello-world processes including launch and output checks. It uses a separate
wall clock. Other timings use `/usr/bin/time -l` and include loading,
verification, execution and teardown. CPU sums user and system time. Peak RSS
is the process high-water mark. Desktop activity, CPU frequency and OS caches
were uncontrolled. Three observations describe this machine and workload.
Small differences and especially hundredths of a second need caution.

## Measurements

Each cell gives the median followed by the range. All 84 builds matched
the corresponding expected bytes. All 30 saved workload runs and 750
hello-world launches matched the expected output.

| Workload | Key | Wall s | CPU s | Peak MiB | Instructions, billions |
| --- | --- | ---: | ---: | ---: | ---: |
| uncached | A | 12.160 (12.010 to 12.200) | 12.070 (11.960 to 12.150) | 523.609 (512.625 to 524.359) | 291.866 (291.797 to 291.998) |
| uncached | B | 13.010 (12.970 to 13.070) | 12.970 (12.920 to 13.020) | 652.219 (649.375 to 655.656) | 300.397 (300.342 to 300.537) |
| uncached | C | 35.900 (35.500 to 36.120) | 35.800 (35.310 to 35.970) | 644.219 (636.063 to 648.688) | 717.407 (717.370 to 717.453) |
| uncached | D | 11.740 (11.350 to 11.760) | 11.680 (11.320 to 11.700) | 496.984 (491.422 to 498.641) | 275.595 (275.578 to 276.098) |
| uncached | E | 12.380 (12.240 to 13.130) | 12.340 (12.210 to 12.850) | 511.563 (497.859 to 511.750) | 294.455 (294.389 to 294.553) |
| uncached | F | 14.870 (14.830 to 15.010) | 14.490 (14.490 to 14.700) | 570.563 (567.984 to 572.109) | 352.804 (352.755 to 352.959) |
| uncached | G | 15.840 (15.750 to 16.190) | 15.580 (15.490 to 15.930) | 589.109 (587.984 to 600.109) | 378.029 (377.972 to 378.034) |
| cold | A | 13.400 (13.150 to 13.640) | 13.330 (13.090 to 13.550) | 563.453 (550.891 to 565.031) | 329.586 (329.544 to 329.779) |
| cold | B | 14.210 (14.030 to 14.590) | 14.140 (13.970 to 14.450) | 700.203 (687.813 to 700.688) | 340.374 (340.297 to 340.380) |
| cold | C | 40.600 (40.080 to 40.600) | 40.310 (39.910 to 40.390) | 672.219 (664.609 to 672.688) | 818.026 (817.998 to 818.231) |
| cold | D | 12.910 (12.660 to 13.110) | 12.860 (12.600 to 13.010) | 533.453 (506.781 to 534.156) | 314.240 (314.223 to 314.353) |
| cold | E | 13.950 (13.800 to 14.140) | 13.860 (13.740 to 13.910) | 536.375 (522.594 to 536.438) | 338.080 (338.037 to 338.147) |
| cold | F | 14.620 (14.400 to 14.640) | 14.530 (14.340 to 14.590) | 598.328 (577.141 to 603.188) | 353.004 (352.995 to 353.071) |
| cold | G | 15.670 (15.650 to 16.010) | 15.600 (15.600 to 15.860) | 623.891 (605.297 to 626.875) | 378.673 (378.509 to 378.703) |
| warm | A | 0.040 (0.040 to 0.040) | 0.030 (0.030 to 0.030) | 59.359 (59.297 to 59.375) | 0.590 (0.588 to 0.591) |
| warm | B | 0.040 (0.040 to 0.040) | 0.030 (0.030 to 0.030) | 60.266 (60.234 to 60.266) | 0.597 (0.597 to 0.604) |
| warm | C | 0.050 (0.050 to 0.050) | 0.040 (0.040 to 0.040) | 57.266 (57.234 to 57.344) | 0.758 (0.758 to 0.760) |
| warm | D | 0.040 (0.040 to 0.040) | 0.030 (0.030 to 0.030) | 60.266 (60.234 to 60.281) | 0.599 (0.592 to 0.600) |
| warm | E | 0.040 (0.040 to 0.040) | 0.040 (0.040 to 0.040) | 57.188 (56.969 to 57.219) | 0.689 (0.689 to 0.691) |
| warm | F | 0.040 (0.040 to 0.260) | 0.030 (0.030 to 0.040) | 60.250 (60.234 to 60.328) | 0.594 (0.594 to 0.600) |
| warm | G | 0.040 (0.040 to 0.040) | 0.040 (0.040 to 0.040) | 57.141 (57.016 to 57.172) | 0.693 (0.692 to 0.699) |
| edited | A | 5.230 (5.200 to 5.280) | 5.210 (5.180 to 5.220) | 234.797 (220.844 to 234.984) | 137.513 (137.489 to 137.578) |
| edited | B | 5.480 (5.400 to 5.590) | 5.470 (5.390 to 5.570) | 278.313 (277.969 to 278.953) | 141.567 (141.558 to 141.570) |
| edited | C | 13.070 (12.990 to 13.320) | 12.980 (12.920 to 13.140) | 263.656 (262.516 to 277.234) | 280.932 (280.765 to 280.947) |
| edited | D | 5.100 (5.030 to 5.170) | 5.080 (5.010 to 5.110) | 223.547 (223.500 to 234.922) | 131.125 (131.121 to 131.132) |
| edited | E | 5.440 (5.430 to 5.580) | 5.410 (5.410 to 5.550) | 227.234 (224.766 to 227.313) | 139.663 (139.645 to 139.747) |
| edited | F | 14.590 (14.440 to 14.600) | 14.520 (14.400 to 14.540) | 603.469 (603.422 to 609.594) | 353.265 (353.251 to 353.313) |
| edited | G | 16.030 (15.700 to 16.450) | 15.850 (15.640 to 16.120) | 600.391 (591.891 to 602.406) | 378.894 (378.738 to 379.168) |
| retention | A | 1.410 (1.350 to 1.430) | 1.390 (1.340 to 1.420) | 54.484 (54.453 to 54.563) | 37.293 (37.282 to 37.352) |
| retention | B | 1.490 (1.430 to 1.500) | 1.470 (1.420 to 1.490) | 70.953 (70.906 to 70.969) | 38.688 (38.590 to 38.696) |
| retention | C | 2.660 (2.570 to 2.670) | 2.630 (2.560 to 2.650) | 71.000 (71.000 to 71.000) | 72.685 (72.670 to 72.715) |
| retention | D | 1.130 (1.120 to 1.150) | 1.120 (1.110 to 1.140) | 50.734 (50.734 to 50.766) | 29.007 (29.003 to 29.007) |
| retention | E | 1.380 (1.360 to 1.450) | 1.370 (1.350 to 1.420) | 58.844 (58.828 to 58.859) | 36.620 (36.617 to 36.653) |
| arrays | A | 0.590 (0.570 to 0.600) | 0.580 (0.560 to 0.590) | 23.906 (23.844 to 24.813) | 17.731 (17.730 to 17.733) |
| arrays | B | 0.650 (0.640 to 0.670) | 0.630 (0.630 to 0.650) | 28.328 (28.297 to 33.938) | 18.273 (18.255 to 18.290) |
| arrays | C | 1.020 (0.960 to 1.030) | 1.010 (0.950 to 1.020) | 32.031 (28.375 to 33.094) | 26.994 (26.967 to 26.994) |
| arrays | D | 0.460 (0.460 to 0.480) | 0.450 (0.450 to 0.470) | 22.891 (22.891 to 22.922) | 13.157 (13.157 to 13.169) |
| arrays | E | 0.520 (0.520 to 0.530) | 0.520 (0.510 to 0.520) | 22.953 (22.906 to 23.844) | 15.143 (15.132 to 15.144) |

| Workload | Key | Wall s per 50 launches |
| --- | --- | ---: |
| startup | A | 0.551 (0.399 to 0.598) |
| startup | B | 0.562 (0.401 to 0.590) |
| startup | C | 0.409 (0.398 to 0.482) |
| startup | D | 0.508 (0.485 to 0.548) |
| startup | E | 0.435 (0.411 to 0.507) |

## Evidence

SHA-256 digests for the local comparison at merged revision 6979e8a5.

~~~text
1a172c666bb7a63b49710fc268fc847924a2d9af84b4422fedcea1f94c49f59d  d5bbd969/panack-vm
2cabf4072b20340a9e2c2249efab93e433c5bf8c77102af618426ecf8e7dfac4  77ab7a82/panack-vm
021c1764ba00ee4365fcfdfe795c0a85a0225e4b83e354ce1f2062007a0cb489  6979e8a5/panack-vm
d0605f8965491aea126c14f166162bf3ad36b0ffc5bab6635fbde4876202638c  v9.bc
0afee17dd65b63a8f6d2c4e00cda344840bb7efb3dc8b14376f6ecee3a265fba  v10.bc
e6a20dc32f691245c345843f9760379f5031b6d0591cd95df2fa09943cc13c0b  edited-v9.bc
a03106f96002ab07403f6473c2f12550899bbd01a5f7aa87685f45a4bbfb0996  edited-v10.bc
eafc7f0ed6a9ccb726df3fd821d1516d1fb8331a2d96522edb6bc935d8b5f47d  assess.cjs
b0070b545a18ef4ee85235f6caca6251cec794fcf436c94eb466f0e3fee0dced  resume.cjs
6026b54a4711518fd01047322e5ac1a893918dc062bec243633639ded1fc09e5  measurements.json
dc977396cce8169ca73d7d458a60cbd0e8a4616e2412866eeccbdd2982bc7c6c  workers/series.json
8090b4364f9b58cd014f99108578ae6e322fb9bb837ab60b55f4d3e6ee239bd7  modules.cjs
05cdf70f9e9ad26bd88cf90237ba1d0425d24f54aada07f5a2efa066cc5655b3  modules.log
~~~
