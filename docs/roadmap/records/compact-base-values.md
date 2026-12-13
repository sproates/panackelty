# Compact base values

GI#789 and GI#263, 13 December 2026. This comparison starts with
d80864a5, including the [empty array change](v9-live-value-memory.md).
Performance acceptance and integration remain open.

## Results

Keep the smaller base. Peak RSS fell in all 18 uncached, empty-cache
and edited comparisons. The v9 uncached median was 487.72 MiB, below
the 521.31 MiB [historical median](concurrency-retained-vm-assessment.md)
from a separate series. Only the comparisons with d80864a5 below were
paired in this run.

All six uncached pairs finished sooner. With an empty cache, v10 was
0.31–0.33 seconds faster. Two of the three v9 pairs were slower, with
a median paired increase of 0.13 seconds. Edited timings changed by
less than a tenth of a second in either direction.

The typed compiler retired slightly more instructions in every substantial
build pair. It still took 1.26 seconds longer than v9 at the uncached
median. The v10 retention and startup medians also rose slightly. Check
the cost of reading schema handles in typed execution before making
further layout changes. The paired results alone cannot isolate that cost.

## Layout and ownership

The earlier [allocation counts](v9-live-value-memory.md#what-changed-in-the-vm)
showed over four million live values at the sampled peak of an uncached
v9 compiler rebuild. Keeping two pointers on each of them cost about
61 MiB on this Mac, even when both pointers were null.

| Header on arm64 macOS | C size | Allocator block | Payload offset |
| --- | ---: | ---: | ---: |
| Previous | 80 | 80 | 32 |
| Base | 64 | 64 | 16 |
| Extended | 80 | 80 | 16 |

Figures are bytes. Allocator block sizes come from `malloc_size` for
a single header. Packed records and variants also reserve space for
pointers and names in that same allocation. Checked records and variants
use the extended header. Untyped ones use the smaller base.

The extended flag fits beside the tag. The two optional pointers now
follow the base and stay in the same allocation. Both closure and State
constructors reserve the extended header even for untyped callers.
All snapshot nodes use it, including copies of scalars. A checked record
in a snapshot can retain both its schema and its reservation. Each owner
releases its charge independently when the node dies.

## Worker limits

We repeated the [two-child comparison](v9-live-value-memory.md#why-keep-the-headers-distinct)
with the same native probe and the new VM objects. Two distinct empty
children still required 280 bytes, three nodes and ten work units.
Repeating a single child still required 200 bytes, two nodes and nine
work units. Both graphs passed at the exact limits. Lowering any one
limit by one rejected the graph with no retained charge. Each successful
copy preserved the original sharing and released its full charge.

## Measurements

Both VM binaries ran the same frozen 8cbacad6 compiler and standard
library using the [previous comparison method](v9-live-value-memory.md#production-build-comparison).
Each case ran three times with the order varied. Cold means an empty
compiler cache. Warm reused the whole build. Edited changed one module
and required positive module reuse. The checks compared all 48 compiler
outputs byte for byte with the original or edited reference and checked
the two saved workloads and 600 startup launches against expected output.

The table gives medians. Wall and CPU times are seconds except for startup
wall time, in milliseconds per launch over batches of 50. CPU adds user
and system time. Peak RSS is in MiB and instructions in billions. The
last two columns give median differences between runs in the same round.
A negative change means less time or memory. These local measurements
include desktop activity and make no claim about other hosts.

| Workload | Compiler | Wall before → after | CPU before → after | RSS before → after | Instructions before → after | Paired wall change | Paired RSS change |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| uncached | v9 | 13.340 → 12.990 | 13.300 → 12.750 | 537.813 → 487.719 | 311.285 → 310.792 | -0.540 | -50.094 |
| uncached | v10 | 14.520 → 14.250 | 14.470 → 14.230 | 521.969 → 497.000 | 343.526 → 344.018 | -0.150 | -21.219 |
| cold | v9 | 15.070 → 15.150 | 15.020 → 15.090 | 573.094 → 532.375 | 363.344 → 363.011 | 0.130 | -40.719 |
| cold | v10 | 16.890 → 16.580 | 16.840 → 16.530 | 573.297 → 546.719 | 405.040 → 405.319 | -0.310 | -21.781 |
| edited | v9 | 6.070 → 6.080 | 6.060 → 6.070 | 241.438 → 223.219 | 153.766 → 153.648 | -0.020 | -18.344 |
| edited | v10 | 7.030 → 7.000 | 7.010 → 6.970 | 237.406 → 226.563 | 179.157 → 179.374 | -0.020 | -12.391 |
| warm | v9 | 0.040 → 0.040 | 0.030 → 0.030 | 59.953 → 59.875 | 0.639 → 0.645 | 0.000 | -0.078 |
| warm | v10 | 0.040 → 0.040 | 0.040 → 0.040 | 56.703 → 56.781 | 0.726 → 0.727 | 0.000 | 0.078 |
| arrays | v9 | 0.530 → 0.510 | 0.520 → 0.500 | 24.844 → 22.844 | 14.197 → 14.218 | -0.010 | -2.000 |
| arrays | v10 | 0.670 → 0.650 | 0.660 → 0.640 | 23.844 → 22.844 | 17.838 → 17.896 | -0.030 | -1.000 |
| retention | v9 | 1.550 → 1.520 | 1.550 → 1.500 | 58.594 → 50.594 | 38.561 → 38.542 | -0.060 | -8.000 |
| retention | v10 | 1.720 → 1.740 | 1.700 → 1.720 | 58.688 → 58.672 | 45.942 → 45.928 | 0.010 | -0.016 |
| startup | v9 | 2.682 → 2.509 | n/a | n/a | n/a | -0.172 | n/a |
| startup | v10 | 2.348 → 2.458 | n/a | n/a | n/a | 0.033 | n/a |

## Follow-up

The [schema handle measurements](compact-schema-reads.md) left the implementation
unchanged and identified typed call entry for further investigation.

## Local evidence

SHA-256 digests identify the files in `/tmp/value64`.

```text
a08b824e98ef009758155344371ca21bb7828897f0ec0286033d8bd880a5b9d3  before
1d2d193c7f90c75f121d109dae83e2dfdbe666ed45cecb4a09be24cf91a0a740  after
c3efc6dffcf293136873a3607807bf5545bc4a0e81fece5786b6e9558cf8a92e  run.cjs
0c9af9ca629d2e3d5845ab5335ac6bbaf3e4759b047eeda42e04baddf8fa854f  series/report.json
c61374f5e4e825443a11c87a661a1d0c25865f634d7e49c51d99e1cdbfe3e418  summary.cjs
2f8cd03bb58ecedd20aff15cdd117ea7f6c8c4eb148e20d77fd889f99249a477  limits.c
2ed9468ab5149cb785dcfb06ea935955a8e50aee3c1c318afb8fe0b78b1b1b3e  layout.c
```
