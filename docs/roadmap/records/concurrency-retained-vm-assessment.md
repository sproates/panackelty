# Concurrency performance after the typed VM changes

GI#789 and GI#263, 13 December 2026. Development branch at ae8d0ea9.
This repeats the [12 December assessment](concurrency-final-performance-reassessment.md)
after the retained VM changes through [numeric variant matching](variant-index-matching.md).
The [call storage](typed-call-storage-trial.md) and
[array ordering](nominal-array-order-trial.md) experiments are excluded
because both were removed. Performance acceptance remains open.

## Findings

The retained v9 VM completed uncached and empty-cache builds faster
than the pre-concurrency VM in all three rounds. The median improvements
were 2.90% and 3.11%. Edited builds improved by 3.88% at the median
but one round was slower. Peak RSS rose by 39.91 MiB uncached and
18.08 MiB with an empty cache. The ranges for each of those memory
comparisons did not overlap.

The extra elapsed time for the typed compiler fell from roughly 25%
in the earlier series to 8.24% uncached and 9.89% with an empty cache.
The edited comparison was more variable. Its 15.19% median difference
represents 0.94 seconds. The v9 and v10 edited ranges overlap, although
v10 took longer in each matched round.

The saved array workload still shows a 25% gap between encodings.
Both encodings improved on the historical v9 time. The current v9
median of 0.52 seconds sets a much faster baseline than the previous
0.69 seconds. The typed median also fell, from 0.86 to 0.65 seconds.
The ratio alone obscures that improvement.

| Workload | v9 wall | v9 RSS | Typed wall | Typed RSS | Previous typed wall |
| --- | ---: | ---: | ---: | ---: | ---: |
| Uncached | -2.90% | +7.65% | +8.24% | -2.25% | +25.17% |
| Empty cache | -3.11% | +3.22% | +9.89% | +0.74% | +26.12% |
| Edited | -3.88% | +2.27% | +15.19% | -1.10% | +25.80% |
| Saved tree | -12.72% | +7.94% | +11.92% | +0.00% | +24.71% |
| Saved arrays | -27.78% | +0.13% | +25.00% | -4.14% | +24.64% |

The v9 columns compare the retained VM with the historical VM running
the same v9 bytecode. Typed columns compare v10 with v9 on the retained
VM. The last column gives the corresponding encoding difference in the
earlier assessment. Each percentage compares medians within a series.
The two dates have different desktop loads and no interleaved control
for the old development VM. The change in the gap describes the two
observations. It cannot isolate the effect of any single optimisation.

## Compiler and saved programs

Each cell is the median with the minimum and maximum in parentheses.
Wall and CPU time are in seconds, peak resident memory in MiB and
retired instructions in billions. CPU includes user and system time.
Peak RSS measures the process high-water mark. It does not identify
which allocations remain live.

| Workload | VM and compiler | Wall | CPU | Peak RSS | Instructions |
| --- | --- | ---: | ---: | ---: | ---: |
| Uncached | Historical v9 | 14.120 (14.120 to 14.290) | 14.050 (13.960 to 14.240) | 521.313 (517.391 to 521.516) | 337.583 (337.389 to 337.621) |
| Uncached | Retained v9 | 13.710 (13.180 to 13.910) | 13.090 (13.050 to 13.760) | 561.219 (555.109 to 566.734) | 318.262 (318.200 to 318.749) |
| Uncached | Retained v10 | 14.840 (14.530 to 14.940) | 14.600 (14.360 to 14.730) | 548.578 (539.188 to 550.594) | 350.527 (350.473 to 350.570) |
| Empty cache | Historical v9 | 16.070 (15.990 to 16.170) | 16.000 (15.900 to 16.060) | 560.984 (556.672 to 563.938) | 386.138 (386.137 to 386.174) |
| Empty cache | Retained v9 | 15.570 (15.350 to 15.600) | 15.400 (15.220 to 15.510) | 579.063 (578.109 to 586.703) | 370.407 (370.348 to 370.423) |
| Empty cache | Retained v10 | 17.110 (16.870 to 17.230) | 16.980 (16.800 to 17.080) | 583.344 (574.953 to 600.656) | 411.864 (411.654 to 412.161) |
| Cache hit | Historical v9 | 0.040 (0.040 to 0.040) | 0.030 (0.030 to 0.030) | 59.203 (59.141 to 59.203) | 0.681 (0.681 to 0.687) |
| Cache hit | Retained v9 | 0.040 (0.040 to 0.040) | 0.030 (0.030 to 0.030) | 59.563 (59.563 to 59.719) | 0.675 (0.675 to 0.676) |
| Cache hit | Retained v10 | 0.040 (0.040 to 0.050) | 0.040 (0.040 to 0.040) | 56.750 (56.719 to 56.766) | 0.768 (0.762 to 0.768) |
| Edited | Historical v9 | 6.440 (6.390 to 6.470) | 6.400 (6.370 to 6.410) | 234.375 (222.375 to 234.688) | 162.850 (162.807 to 162.909) |
| Edited | Retained v9 | 6.190 (6.170 to 7.020) | 6.150 (6.140 to 6.760) | 239.703 (226.578 to 252.781) | 154.609 (154.583 to 154.673) |
| Edited | Retained v10 | 7.130 (6.940 to 7.170) | 7.100 (6.910 to 7.160) | 237.078 (234.875 to 237.109) | 180.020 (180.017 to 180.036) |
| Saved tree | Historical v9 | 1.730 (1.660 to 1.760) | 1.710 (1.650 to 1.740) | 54.281 (54.250 to 54.313) | 43.116 (43.048 to 43.677) |
| Saved tree | Retained v9 | 1.510 (1.490 to 1.710) | 1.500 (1.480 to 1.690) | 58.594 (58.547 to 58.594) | 38.675 (38.668 to 38.678) |
| Saved tree | Retained v10 | 1.690 (1.690 to 1.710) | 1.680 (1.680 to 1.700) | 58.594 (58.578 to 58.609) | 45.878 (45.877 to 45.881) |
| Saved arrays | Historical v9 | 0.720 (0.680 to 0.780) | 0.710 (0.670 to 0.750) | 24.891 (23.719 to 30.750) | 20.118 (20.111 to 20.370) |
| Saved arrays | Retained v9 | 0.520 (0.520 to 0.530) | 0.510 (0.510 to 0.520) | 24.922 (24.906 to 24.922) | 14.184 (14.184 to 14.189) |
| Saved arrays | Retained v10 | 0.650 (0.640 to 0.660) | 0.640 (0.630 to 0.650) | 23.891 (23.891 to 23.984) | 17.830 (17.824 to 17.831) |

Median milliseconds per launch were 2.398 historical, 2.385 retained
v9 and 2.418 retained v10. Unchanged cached builds had the same
0.040 second median in each arm. The measurement resolution makes
small differences in those builds hard to interpret.

### Value layout

On this Mac, a standalone C probe compiled against each revision found
that sizeof(Value) rose from 64 to 80 bytes. The payload offset moved
from 16 to 32 bytes. A single zeroed allocation occupied 64 and 80 bytes
respectively according to malloc_size. The retained header has pointers
for schema and snapshot metadata even in v9. This difference makes the
header worth measuring. Multiplying it by a guessed number of values
would ignore allocator behaviour and the change to packed records.

### Protocol

The historical VM is the pre-concurrency d5bbd969 build. The same
v9 and v10 compiler artifacts and frozen compiler and standard-library
source from 8cbacad6 were used throughout. All compilation arms emitted
v9. V10 here means running the compiler encoded as v10. The measurements
include startup, verification, compilation and writing the result. They
do not time emitting v10 bytecode.

The 63 cells used the original three rotated rounds with no replacements
or exclusions. Three observations give a descriptive comparison. The
machine was in ordinary desktop use. No other project build, validation
or profiling was run alongside the timing series.

- Each startup cell launched 50 fresh processes and included orchestration
  and output checks. The two saved workloads used the unchanged bytecode
  and expected transcripts for the tree and array fixtures.
- Each round and arm had its own cache. An empty cache required zero module
  hits. The unchanged build required a cache hit. The edited build changed
  the module cache magic in a temporary copy and required module reuse.
  Empty cache refers to the compiler cache only.
- The unedited and edited outputs were checked against their respective
  pinned references. The historical and retained VMs used identical v9
  inputs. All timed runs used the existing executables.

## Cooperative workers

| Mode | Wall ms | CPU ms | Peak RSS MiB | Wall relative to serial |
| --- | ---: | ---: | ---: | ---: |
| serial | 10.534 (10.116 to 11.585) | 10.529 (10.114 to 11.579) | 10.641 (10.625 to 10.672) | 1.000 |
| w1 | 17.471 (17.183 to 18.066) | 17.461 (17.169 to 18.050) | 11.063 (11.047 to 11.063) | 1.659 |
| w2 | 18.041 (17.622 to 18.971) | 18.026 (17.617 to 18.965) | 11.078 (11.047 to 11.094) | 1.713 |
| w4 | 19.404 (18.544 to 19.718) | 19.392 (18.538 to 19.703) | 11.063 (11.047 to 11.109) | 1.842 |

W1, W2 and W4 took 1.66, 1.71 and 1.84 times the serial interval.
All measured worker ranges were above the serial range. These are
cooperative execution costs for this batch.

The existing native harness ran a batch of 256 records with 16 lines
each. Serial executes the same computation directly. W1, W2 and W4
run one, two and four handlers on one cooperative thread. These modes
include isolation, queues, service setup, pumping, accounting and
teardown. They cannot establish the cost of copying alone.

The harness ran four warmups and four rotated measured rounds, with
a fresh process per cell. Input preparation and final oracle checks
are outside the measured interval. Peak RSS includes both. Each worker
cell must reconcile 1,024 operations and outcomes, 512 leases and
releases, unchanged input, retained output and service destruction.
Normal and address/undefined-behaviour sanitizer preflights also check
snapshot charges and cancellation with a held lease.

## Independent processes

| Job | Processes | Batch ms | Speedup | CPU / elapsed |
| --- | ---: | ---: | ---: | ---: |
| serial | 1 | 209.725 (202.880 to 218.819) | 1.00 | 0.61 |
| serial | 2 | 106.361 (104.673 to 115.050) | 1.97 | 1.20 |
| serial | 4 | 55.773 (55.224 to 59.216) | 3.76 | 2.40 |
| w1 | 1 | 296.840 (288.928 to 306.423) | 1.00 | 0.72 |
| w1 | 2 | 151.046 (147.809 to 162.239) | 1.97 | 1.43 |
| w1 | 4 | 77.960 (76.696 to 80.818) | 3.81 | 2.84 |

Four processes completed the fixed work 3.76 times as fast for direct
jobs and 3.81 times as fast for W1 jobs. Even at four processes, jobs
using W1 took longer than direct jobs at the same process count.

Each batch processed 12 identical jobs of 256 records each, a fixed
3,072 records. Each job used its own fresh process and output file.
The parent ran one, two or four processes at a time, starting the next
job on a lane after its predecessor exited. Each mode used all six
permutations of process counts, alternating whether serial or W1 ran
first. No warmups or replacements were used. The table gives median
wall milliseconds and ranges. Speedup divides the one-process median
by the median at each width for the same job.

The batch clock includes process launches, input preparation, in-process
validation, output writing and exit. Parent checks ran after timing.
CPU / elapsed is the median sum of the harness computation CPU intervals
divided by the full batch wall interval. It excludes CPU outside those
intervals, so a ratio above one is conservative evidence of parallel
execution. The processes share neither an owner nor a queue. These
figures describe throughput for independent jobs. They do not predict
the latency of one batch split across workers in a single VM.


## Diagnostic checks

Four five-second interior profiles requested one millisecond sampling
about two seconds after launch. All four passed the process identity,
attachment, completion and bytecode checks. In v9, v10, v10, v9 order
the main-thread sample counts were 3838, 3849, 3847, 3854.
The following top-of-stack counts cover the two typed windows. They
sample different portions of compilation and cannot apportion the
whole-build gap. Counts below five are suppressed.

| Function | First typed window | Second typed window |
| --- | ---: | ---: |
| structural_check | 60 | 66 |
| resolve_validated | 54 | 48 |
| new_handle | 44 | 33 |
| members_check | 31 | 30 |
| vm_schema_handle_release | 32 | 35 |
| schema_graph_order | 9 | 14 |

All 63 compiler and runtime cells, eight worker correctness branches,
20 cooperative cells and 36 process batches passed. All 432 jobs in
the process batches reproduced the oracle. The local tools passed 18
plan and metric checks and 31 profile parser checks.

## Decision and next investigation

Keep performance acceptance open. The ordinary compiler is now faster
at the median on all three substantial build workloads. The clearest
remaining ordinary cost is peak memory. Measure live values by kind,
requested size and allocator block size at comparable compiler phases
in historical and retained v9 runs. Include packed named values and
separately owned buffers. Reconcile those counts with peak RSS before
changing the representation. The uncached build is the first target
because it showed the largest absolute increase.

Keep typed edited builds and saved arrays as regression controls.
For worker performance, measure the time spent in snapshot copying,
queue operations and owner accounting against the same 256-record
serial computation. Independent processes show that multiple cores
can help this workload. A parallel worker backend would be separate
work with its own ownership, cancellation and resource limits.

This assessment changes no runtime, compiler, public API, release
allocation or installation. There is no website impact. The existing
draft remains open for the owner's performance decision.

## Follow-up

The [empty array comparison](v9-live-value-memory.md#distinct-empty-arrays-in-the-vm)
found that skipping empty slot allocations kept literals distinct and
reduced uncached build time in all six pairs. Median paired peak RSS
fell by 8.58 MiB on v9 and 5.44 MiB on v10. Keep separate identities.
Sharing changes which payloads fit worker snapshot limits.

## Local evidence

SHA-256 digests identify the inputs and local reports. Temporary files
are under /tmp/retained-assessment. The original frozen input manifest
still identifies the earlier development VM. The new run checks its
original pin before substituting the retained VM digest in memory.
The source and compiler pins remain unchanged.

~~~text
1a172c666bb7a63b49710fc268fc847924a2d9af84b4422fedcea1f94c49f59d  historicalVm
cdfa55a67379cd05aa7e78d964adc7b8d611a5d1919f017b7c54774d9bb312e0  currentVm
a5e96feaa24fbc1707dcbb797eda93e30a431f1e583822e1dc197dc2c9f3fb16  v9
a72df122ddf9052c9bc6c7617854e5632bed7453d143e5c2553d5116b411ad93  v10
bc836dc197d8d55ec1d4ec79267883caf6e09408a89cf9d901d96042249cf6a5  run.cjs
d45be4946423a516db44c9799509628dcf1f081288617360688d4950ec3ce23e  checks.json
8114041b3fbdb46f71eb444d0f9ee7f9784ff6a80262461b74f7178799a8c537  series/report.json
bef067124e894779cd3ff007e193ff13bb3704683414432547d519526b7d741a  series/summary.json
09047c24612e423fb64fbe6e2e79ccf1b4e6523d0c9200d885979a84b841c382  workers/harness.c
732bec55537a55a965b2a96acf73e42577757317734aaed83648c674fdfe87fa  workers/correctness.json
7f5076869fdf074db734225cfdd4943e1ab6a42df73c81b4915bf9572247540c  workers/manifest.json
84b393e9c528d783f85780641a4fa02d47d6e378ea6840e356da1930d1008be0  workers/series.json
5fea3f057481b8f82b171fd5effa6fc17865f46f1c311dac9bed598f2f642de3  workers/summary.json
2876f630ef473659728767ea999084edd7e6fded2c971f95b70915dfd2cecbb7  multi.cjs
9b3a02ccd324031fba3e700e065b836dd7b5a88f97d91c17149645e1071245b7  multi/report.json
5baeabffd31264e124390ef2a9112960f45b05e0b8eb2a8183c8e15ba666f664  sample-parser-report.json
9fcf183432b987e9a22ed628d8dd3f2f7a37752df23abcd820cd7f7899fee760  samples/report.json
90118c7306585dae4cf72a80c673057e67a7d1098443baeb1fbfb6fb7710b9a9  sample-analysis.json
90f97eb5685e2aa3ef319f4f351717927e06b452def1dde7b2584efd22708e57  layout.c
f6465d37a2de87b63b903212d6398e8321c5e73f3200d16a7eb176e3abe166d6  layout.log
~~~
