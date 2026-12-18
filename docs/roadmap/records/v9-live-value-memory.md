# Empty arrays in compiler rebuilds

GI#789 and GI#263, 13 December 2026. The
[retained VM assessment](concurrency-retained-vm-assessment.md) measured
a 39.91 MiB increase in median peak resident memory for an uncached v9
compiler rebuild. We found 22.201 MiB of additional live allocations at
the busiest sampled point. The two measures peak at different times.
We cannot attribute the remaining RSS difference by subtraction.

The largest opportunity was present in both VMs. Of 1,443,195 live
arrays, 1,237,176 were empty. Each empty array on this Mac had a 16-byte
allocation for zero elements. Together these allocations occupied
18.878 MiB. The current headers for those arrays occupied another
94.389 MiB.

## Trying two alternatives

We built one diagnostic executable from 05eaf281, replacing only the
execution object. A setting selected one of three paths for
`OP_MAKE_ARRAY` with a count of zero.

* Original used the existing temporary and backing allocations.
* Distinct pushed a fresh zero-initialised array value with no slots.
* Shared pushed the same immortal empty array each time.

All other array construction paths stayed unchanged. We rotated the
order through original, distinct, shared, then started each subsequent
round one position later. The typed compiler ran first in round two.
Each invocation ran in a fresh process without allocation probes.
Both compiler encodings rebuilt the same source to v9 bytecode.

| Compiler | Empty arrays | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall change s | Paired RSS change MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| v9 | Original | 13.710 | 13.600 | 556.766 | 318.237 | n/a | n/a |
| v9 | Distinct | 13.250 | 13.180 | 539.063 | 310.489 | -0.480 | -17.813 |
| v9 | Shared | 12.900 | 12.820 | 457.359 | 305.180 | -0.830 | -99.406 |
| v10 | Original | 14.930 | 14.820 | 547.453 | 350.448 | n/a | n/a |
| v10 | Distinct | 14.480 | 14.450 | 529.234 | 342.801 | -0.430 | -20.344 |
| v10 | Shared | 14.230 | 14.190 | 449.172 | 337.275 | -0.680 | -100.234 |

The table gives medians of three runs per case from macOS
`/usr/bin/time -l`. CPU adds user and system time. Each paired change
is the median of three differences from the original in the same round
and encoding. Desktop activity was uncontrolled.

Both alternatives took less time and used less peak memory in every
matched pair. Keeping arrays distinct saved 12.30–19.52 MiB on v9 and
17.23–22.25 MiB on v10. Sharing saved 96.63–115.63 MiB across the two
encodings. These are encouraging results for compiler rebuilds. Both
encodings benefited, so this experiment leaves the extra cost of typed
execution unexplained.

## What changed in the VM

We ran the same v9 compiler on d5bbd969 and 05eaf281. Both executed
1,330,257,259 instructions. Dynamic value counts by kind agreed at
every matched sample. The highest sampled live allocator total in each
dense run came at dispatch 1,330,252,665 with 4,002,110 live values.

* The value header grew from 64 to 80 bytes, adding 61.067 MiB.
* Packing record and variant names and pointers into the value removed
  5,044,180 string blocks and 2,649,389 pointer blocks. This saved
  38.867 MiB in allocator rounding after allowing for the larger headers.
* The net increase in tracked block sizes was 22.201 MiB before rounding
  the components. Other live allocations accounted for 22.532 MiB in
  both dense samples.

| Run | Peak live | Tracked | Other live | RSS at live peak | Peak RSS | Live after cleanup |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Regular 1 historical | 500.132 | 477.599 | 22.533 | 510.266 | 517.844 | 0.142 |
| Regular 2 current | 522.333 | 499.800 | 22.533 | 519.016 | 553.078 | 0.142 |
| Regular 3 current | 522.333 | 499.800 | 22.533 | 542.016 | 555.688 | 0.142 |
| Regular 4 historical | 500.132 | 477.599 | 22.533 | 506.578 | 527.766 | 0.142 |
| Dense 1 current | 524.049 | 501.517 | 22.532 | 490.672 | 549.781 | 0.142 |
| Dense 2 historical | 501.848 | 479.316 | 22.532 | 519.328 | 519.578 | 0.142 |

All memory figures are MiB. Peak live is the highest sampled allocator
size in use. Tracked, other live and RSS at live peak refer to that
sample. Peak RSS is the process high water mark reported by getrusage
at the final sample. Allocator blocks and resident pages measure
different things. All tracked counters returned to zero after CLI
cleanup in all six runs. This check covers this workload only.

Regular runs sampled every 250,000 dispatches starting with the first.
Dense runs sampled every million, then every thousand after
1,329,250,000 and every dispatch after 1,330,250,000. They also sampled
every 50,000 releases near the end. Both series included startup and
cleanup. Even dense sampling can miss temporary allocations inside an
instruction.

## Live blocks at the dense peak

Counts refer to allocations. Requested and block sizes are totals in
MiB. Block sizes come from `malloc_size`. Record and variant rows
include packed payloads in the current VM. Immortal values are excluded.
Shared storage is counted once until its final release. Integer limbs
include temporaries. We recorded only block sizes for limbs and indexes.

| Allocation | Historical count | Current count | Historical requested | Current requested | Historical block | Current block |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| NAT | 541,296 | 541,296 | 33.038 | 41.298 | 33.038 | 41.298 |
| STR | 161,665 | 161,665 | 9.867 | 12.334 | 9.867 | 12.334 |
| ARRAY | 1,443,195 | 1,443,195 | 88.086 | 110.107 | 88.086 | 110.107 |
| RECORD | 793,955 | 793,955 | 48.459 | 150.674 | 48.459 | 158.636 |
| VARIANT | 1,061,479 | 1,061,479 | 64.788 | 113.508 | 64.788 | 120.129 |
| MAP | 515 | 515 | 0.031 | 0.039 | 0.031 | 0.039 |
| SET | 1 | 1 | 0.000 | 0.000 | 0.000 | 0.000 |
| BYTES | 3 | 3 | 0.000 | 0.000 | 0.000 | 0.000 |
| ITER | 1 | 1 | 0.000 | 0.000 | 0.000 | 0.000 |
| Text and byte buffers | 161,668 | 161,668 | 6.876 | 6.876 | 8.427 | 8.427 |
| Named strings | 5,044,180 | 0 | 60.612 | 0.000 | 105.383 | 0.000 |
| Named pointers | 2,649,389 | 0 | 62.012 | 0.000 | 70.691 | 0.000 |
| Collection items | 28,128 | 28,128 | 0.897 | 0.897 | 1.065 | 1.065 |
| Shared storage | 177,461 | 177,461 | 6.770 | 6.770 | 8.124 | 8.124 |
| Shared slots | 177,461 | 177,461 | 13.934 | 13.934 | 14.204 | 14.204 |
| Integer limbs | 538,772 | 538,772 | n/a | n/a | 8.221 | 8.221 |
| Indexes | 20 | 20 | n/a | n/a | 0.051 | 0.051 |
| Empty array slots | 1,237,176 | 1,237,176 | 0.000 | 0.000 | 18.878 | 18.878 |
| Other empty slots | 270 | 270 | 0.000 | 0.000 | 0.004 | 0.004 |

## Original recommendation

Try distinct empty arrays without slots in the VM first. Check append,
concatenation, iteration, disposal, allocation failure and native callers
with a null item pointer. Compare both compiler encodings again across
uncached, empty-cache and edited builds with the production binary.

Keep sharing as a separate experiment. The
[worker payload contract](composite-worker-payload-contract.md) allows
a shared node to be copied once. The [snapshot planner](../../../src/vm/snapshot.c)
compares source pointers. Sharing independently constructed arrays could
change which graphs fit node, byte and work limits. Check those boundaries
and closure traversal for repeated references and separate literals
before deciding whether to share headers. Neither experiment changes
the product. Performance acceptance and integration remain open.

## Distinct empty arrays in the VM

The development VM now handles a zero count in `OP_MAKE_ARRAY` by
creating one fresh array value. Its length is zero and its items and
storage pointers are null. The instruction needs neither a temporary
operand buffer nor a backing allocation. Separate literals still have
separate identities. The first append creates storage for the result.
Other array constructors and the bytecode format are unchanged.

Keep the distinct-array change. Uncached builds finished faster in all
six pairs and retired 6.77–7.52 billion fewer instructions each. The
median paired RSS reductions were smaller than in the diagnostic build.
One uncached v9 pair used 1.31 MiB more. With an empty cache, peak RSS
fell in four of six pairs, with median reductions of 24.97 MiB on v9
and 27.98 MiB on v10. Empty-cache v9 time was flat or slightly slower.

Edited builds saved little memory. The saved array workload retired
slightly more instructions in every pair. Median retention times rose
by 0.02 seconds on both encodings. These short runs give no evidence
of a general speedup. The typed compiler still took 1.20 seconds longer
at the uncached median. Performance acceptance remains open.

### Why keep the headers distinct?

A local probe used the snapshot test fixture with an array of arrays.
We passed two independently allocated empty children, then two references
to one empty child. Both inputs were equal by value. The snapshot planner
preserved each graph's sharing and released its entire reservation after
the copy was dropped.

| Children | Charged bytes on this Mac | Nodes | Work units |
| --- | ---: | ---: | ---: |
| Two distinct values | 280 | 3 | 10 |
| One repeated value | 200 | 2 | 9 |

Each graph passed at its exact limits. Reducing any one limit by one
rejected the graph without retaining a charge. Sharing every empty
literal would therefore change which messages fit existing worker
budgets. Keep the current distinction between separate construction
and reuse. Further memory work should preserve it.

### Production build comparison

We compared the normal VM build at c6babc35 with the same build after
the instruction change. Both ran the frozen compiler and saved workloads
from the [retained assessment](concurrency-retained-vm-assessment.md).
There were three rounds per case. We reversed the VM order between
comparisons. Each cache sequence began in a new directory, then reused
the whole build and finally edited one compiler module. Traces confirmed
zero initial hits, a whole-build hit and positive module reuse respectively.

The table shows medians. Times are seconds except for startup, which
gives milliseconds per launch over batches of 50. CPU combines user
and system time. Peak RSS is in MiB and retired instructions in billions.
The last two columns give median within-round differences. A negative
change means less time or memory. Desktop activity was uncontrolled.

| Workload | Compiler | Wall before → after | CPU before → after | RSS before → after | Instructions before → after | Paired wall change | Paired RSS change |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| uncached | v9 | 13.600 → 13.320 | 13.480 → 13.230 | 556.953 → 555.453 | 318.314 → 311.064 | -0.190 | -8.578 |
| uncached | v10 | 14.740 → 14.520 | 14.490 → 14.470 | 546.094 → 540.406 | 350.489 → 343.571 | -0.220 | -5.438 |
| cold | v9 | 15.270 → 15.350 | 15.130 → 15.110 | 587.609 → 562.641 | 370.190 → 363.874 | 0.010 | -24.969 |
| cold | v10 | 16.940 → 16.720 | 16.890 → 16.660 | 583.047 → 556.234 | 411.570 → 405.437 | -0.220 | -27.984 |
| edited | v9 | 6.160 → 6.050 | 6.140 → 6.020 | 242.359 → 241.281 | 154.276 → 153.937 | -0.120 | -0.813 |
| edited | v10 | 7.120 → 7.120 | 7.090 → 7.070 | 235.156 → 234.563 | 179.831 → 179.436 | -0.030 | -0.344 |
| warm | v9 | 0.040 → 0.040 | 0.030 → 0.030 | 59.844 → 59.750 | 0.652 → 0.652 | 0.000 | -0.047 |
| warm | v10 | 0.040 → 0.040 | 0.040 → 0.040 | 56.703 → 56.969 | 0.739 → 0.744 | 0.000 | 0.297 |
| arrays | v9 | 0.520 → 0.530 | 0.510 → 0.520 | 24.984 → 24.844 | 14.184 → 14.196 | 0.010 | -0.141 |
| arrays | v10 | 0.660 → 0.660 | 0.650 → 0.650 | 24.031 → 23.969 | 17.830 → 17.833 | 0.000 | -0.156 |
| retention | v9 | 1.490 → 1.510 | 1.480 → 1.500 | 58.625 → 58.609 | 38.669 → 38.561 | 0.010 | -0.016 |
| retention | v10 | 1.710 → 1.730 | 1.700 → 1.720 | 58.688 → 58.672 | 45.876 → 45.770 | 0.030 | -0.031 |
| startup | v9 | 2.498 → 2.529 | n/a | n/a | n/a | 0.099 | n/a |
| startup | v10 | 2.392 → 2.394 | n/a | n/a | n/a | 0.022 | n/a |

All 48 compiler outputs matched the corresponding original or edited
reference byte for byte. Both saved workloads and all 600 startup
launches matched their expected output. The native tests cover empty
iteration, distinct identities, equality, append, concatenation,
release and allocation failures.

Local SHA-256 digests under `/tmp/distinct-arrays` follow.

```text
cdfa55a67379cd05aa7e78d964adc7b8d611a5d1919f017b7c54774d9bb312e0  before
a08b824e98ef009758155344371ca21bb7828897f0ec0286033d8bd880a5b9d3  after
c97c98098c5e6449db3fa0ca637e4bad6ba6f359ce3ed33bbf7f504404924f3e  run.cjs
c61374f5e4e825443a11c87a661a1d0c25865f634d7e49c51d99e1cdbfe3e418  summary.cjs
2f8cd03bb58ecedd20aff15cdd117ea7f6c8c4eb148e20d77fd889f99249a477  limits.c
179810808d03c5b5e4a76e919f50d5f16111996069014607cf50528788785c8d  series/report.json
```

## Follow-up

The [compact base layout](compact-base-values.md) reduces the cost of values
without a schema or snapshot while preserving worker charges.

## Original local evidence

We used the frozen 8cbacad6 compiler source and standard library from
the retained assessment. All six instrumented and 18 diagnostic builds
produced byte-for-byte identical v9 output. These SHA-256 digests identify
local experiments under `/tmp/v9-live`. The probes are outside the tree.

```text
a5e96feaa24fbc1707dcbb797eda93e30a431f1e583822e1dc197dc2c9f3fb16  v9 input and output
a72df122ddf9052c9bc6c7617854e5632bed7453d143e5c2553d5116b411ad93  v10 input
e84d356a2a060db16fc06047a65d4ebcf8a5103aafbafb8832c31db0563d757e  series/report.json
fd3647f65f910ba5abd654774f2736aa01b51009e99d84ad45dd8f68090934a3  fine/series/report.json
74f8c57b4a3014abdd4824619618a4c1d172872a33d88b9c59514b9be71179cb  instrument.cjs
ad930138a6a61272a1741832c6bf91c4927aa51c5d60bbeb102f6710314b4400  fine/instrument.cjs
26cf7dd5fef1cee3becde822bf2e7b44d888a5e5f6d676d4e57d51fcae8befec  live.c
42a7e57f017f046e1db7d68ac5010083e6e1b363a75a20bd8e4eca130cf43e39  run.cjs
630f710273c88c647fb05fbff6341d01c38635051e39326718ce6e2d813a15ea  read.cjs
0b6bb5841164e1692743b734371923231fa8d873a7381721fd7fdabc2456eb87  analyse.cjs
0bf2016ee6f0f103d5ce13fa078d3330035608fce38b002a6e73cdf59c18166d  test.cjs
542fefd06d1ef226636cb838be7b421e9295b3dd6d813658efd267b45e0907bc  control/report.json
2fc069a569a2e630820998a9b054b07533fef5176b13a557598b3382a52069bc  compare.cjs
```
