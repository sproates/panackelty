# Compiler profile after typed variant matching

GI#789 and GI#263, 13 December 2026. Development VM at ab5025f5.
This refresh follows [numeric variant matching](variant-index-matching.md)
and uses the same workload as the [earlier instruction profile](typed-instruction-attribution.md).

## Product measurements

Both compiler encodings build the same frozen compiler source and emit
the reference v9 seed. The difference covers running the compiler,
including loading and verification. It does not measure writing v10 output.

Six pairs alternated which encoding ran first. Each fresh process ran
the same unmodified VM at the same path and wrote to a fixed output path.
No local compile cache, warmup, replacement or timing exclusion was used.
The two encoding columns are medians. Changes are v10 minus v9.

| Measurement | v9 | v10 | Paired median change | Changes by round |
| --- | ---: | ---: | ---: | --- |
| Wall (s) | 13.760 | 14.695 | 0.935 | 0.870 / 1.030 / 0.790 / 0.800 / 1.400 / 1.000 |
| CPU (s) | 13.415 | 14.405 | 1.090 | 1.120 / 1.060 / 0.800 / 0.880 / 1.400 / 1.120 |
| Peak RSS (MiB) | 552.422 | 546.883 | -5.539 | -20.063 / -4.188 / -4.328 / 1.063 / -6.750 / -16.531 |
| Instructions (billions) | 318.435 | 350.379 | 31.918 | 32.061 / 31.951 / 31.886 / 31.675 / 32.049 / 31.818 |
| Cycles (billions) | 59.326 | 64.016 | 4.917 | 4.897 / 4.937 / 3.488 / 3.901 / 5.357 / 5.055 |

The typed wall median was 6.80% higher, CPU 7.38% higher and peak
RSS 1.00% lower. Every typed process took longer and retired more
instructions. The paired median gap was 31.918 billion instructions,
down from 47.09 billion in the earlier series at 7a7bea18. The workload
and outputs match, but these series ran at different times on a desktop
with uncontrolled activity. The 7.45% wall gap measured during the
previous change and the 6.80% here are observations of the same VM.
No runtime change separates them.

## Where execution differs

The two encodings dispatched exactly the same number of instructions
as in the earlier profile. V9 executed 1,330,257,259 bytecodes and v10
executed 1,165,278,689. V10 dispatches 164,978,570 fewer bytecodes but
requires more native instructions inside several operations.

These are estimated differences in billions of native instructions.
Positive values indicate extra work for v10. The first two columns
use the cutoff described below. The last two retain long intervals.
The table includes the largest stable costs and offsets. It omits
small or inconsistent differences. Direct entry includes generic
calls, excluding built-ins and calls through a value.

| Operation | Pair 1 | Pair 2 | All samples 1 | All samples 2 |
| --- | ---: | ---: | ---: | ---: |
| Direct call | 18.02 | 18.20 | 18.02 | 18.15 |
| Record construction | 14.37 | 13.98 | 14.60 | 13.80 |
| Return | 7.41 | 7.79 | 9.94 | 8.23 |
| Variant construction | 4.32 | 4.34 | 4.32 | 4.34 |
| Built-in | 2.69 | 2.58 | 5.92 | 1.55 |
| Variant match | 1.19 | 0.52 | 1.15 | 0.37 |
| Pop | -2.96 | -3.13 | -2.89 | -3.18 |
| Constant | -6.23 | -6.56 | -6.15 | -6.68 |

Variant matching previously cost an estimated 9.41 and 9.31 billion
extra instructions. This fell to 1.19 and 0.52 billion after the
[handle reuse](typed-variant-matching.md) and index changes. The
[built-in result filter](native-results-and-function-entry.md) also
coincided with a smaller built-in difference, previously 7.98 and
7.89 billion. Long samples still make that estimate sensitive to the
cutoff. Direct entry fell from 19.15 and 19.40 billion but remains
the largest positive difference. Record construction remains second.
Gross costs and v9 offsets mean that these estimates are not shares
of the measured net gap.

## Inside typed operations

The following tables measure **gross v10 costs** in billions of native
instructions. They include nested work and come from separate builds.
They must not be added to the operation differences above or to each
other across overlapping ranges. Visits are exact for this workload.

| Section | Visits | Pair 1 | Pair 2 | All samples 1 | All samples 2 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Call creation | 15,288,823 | 9.204 | 9.260 | 9.209 | 9.312 |
| Contract and arguments | 15,288,823 | 7.312 | 7.407 | 7.349 | 7.475 |
| Frame call release | 15,288,823 | 3.837 | 3.813 | 3.859 | 3.837 |
| Return check | 15,288,823 | 2.150 | 2.155 | 2.132 | 2.152 |
| Native result classification | 25,169,816 | 0.520 | 0.526 | 0.499 | 0.523 |
| Built-in preamble | 25,169,816 | 2.118 | 2.132 | 2.139 | 2.134 |
| Typed variant match helper | 40,636,890 | 3.874 | 3.893 | 3.904 | 3.875 |
| Record type resolution | 7,415,529 | 0.636 | 0.635 | 0.628 | 0.629 |
| Variant type resolution | 9,412,468 | 1.077 | 1.110 | 1.062 | 1.101 |

The match helper includes resolution, type validation and selection.
Its gross cost differs from the extra cost relative to v9 because v9
also tests variants. The entry sections include initial and indirect
calls. Frame release and return checks occur during return.

### Argument and return checks

The probe classifies types before measuring the runtime check, excluding
slot lookup and the frame's other validation. Identical nominal handles
still require a correct value kind. Distinct handles can be equivalent.

| Section | Visits | Pair 1 | Pair 2 | All samples 1 | All samples 2 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Scalar arguments | 11,952,206 | 0.817 | 0.810 | 0.835 | 0.818 |
| Identical nominal arguments | 17,627,361 | 1.602 | 1.578 | 1.583 | 1.607 |
| Distinct nominal arguments | 23,501 | 0.003 | 0.003 | 0.003 | 0.003 |
| Collection arguments | 6,557,176 | 3.580 | 3.560 | 3.582 | 3.561 |
| Scalar results | 4,115,448 | 0.305 | 0.300 | 0.300 | 0.304 |
| Identical nominal results | 8,019,181 | 0.701 | 0.699 | 0.679 | 0.691 |
| Distinct nominal results | 364 | — | 0.000 | — | 0.000 |
| Collection results | 3,153,830 | 0.959 | 0.955 | 0.964 | 0.941 |

Collections account for 6,557,176 of 36,160,244 arguments (18.1%) and
about 60% of the sampled work inside argument checks. A dash indicates
no sample. Values below half a million instructions round to 0.000.

### Collection checks by shape

| Section | Visits | Pair 1 | Pair 2 | All samples 1 | All samples 2 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Argument, empty arrays | 1,315,895 | 0.254 | 0.256 | 0.254 | 0.256 |
| Argument, scalar arrays | 481,697 | 0.385 | 0.382 | 0.383 | 0.382 |
| Argument, uniform nominal arrays | 3,020,369 | 0.962 | 0.958 | 0.968 | 0.959 |
| Argument, scalar sets | 515,489 | 0.841 | 0.840 | 0.842 | 0.840 |
| Argument, other sets | 8,952 | 0.002 | 0.002 | 0.002 | 0.002 |
| Argument, scalar to nominal maps | 1,214,704 | 1.159 | 1.146 | 1.161 | 1.148 |
| Argument, scalar to scalar maps | 70 | 0.000 | 0.000 | 0.000 | 0.000 |
| Result, empty arrays | 1,752,725 | 0.350 | 0.351 | 0.349 | 0.352 |
| Result, scalar arrays | 4,749 | 0.002 | 0.002 | 0.002 | 0.002 |
| Result, uniform nominal arrays | 870,165 | 0.278 | 0.279 | 0.280 | 0.279 |
| Result, scalar sets | 71 | 0.000 | 0.000 | 0.000 | 0.000 |
| Result, scalar to nominal maps | 526,120 | 0.333 | 0.341 | 0.333 | 0.341 |

The visit counts sum to the collection rows above for both arguments
and results. Scalar keys with nominal values account for the largest
single argument cost. Uniform nominal arrays and scalar sets also
contribute substantially. Even the largest shape accounts for only
about a third of collection argument work.

### Call creation and release

Simple nominal types have no type arguments. Other resolutions include
compound types and substitutions. Allocation measures the zeroed call
allocation itself. Slot release includes recursively released handles.

| Section | Visits | Pair 1 | Pair 2 | All samples 1 | All samples 2 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Allocate call | 10,997,654 | 2.614 | 2.596 | 2.612 | 2.594 |
| Release slots | 10,997,654 | 1.100 | 1.119 | 1.093 | 1.124 |
| Free call and release owner | 10,997,654 | 2.147 | 2.131 | 2.147 | 2.142 |
| Scalar parameters | 9,205,094 | 0.807 | 0.813 | 0.790 | 0.805 |
| Simple nominal parameters | 11,103,709 | 1.027 | 1.025 | 1.022 | 1.016 |
| Other parameters | 4,058,483 | 1.000 | 0.976 | 0.994 | 0.983 |
| Scalar results | 3,761,251 | 0.358 | 0.361 | 0.364 | 0.363 |
| Simple nominal results | 3,597,386 | 0.356 | 0.354 | 0.327 | 0.357 |
| Other results | 3,639,017 | 1.470 | 1.500 | 1.464 | 1.502 |

### Member and signature resolution

The resolution measurements include the empty-array shortcut. Successfully
handled empty arrays bypass the later member check and release. This
explains the different visit counts for collection fields and payloads.
The final two rows cover fresh calls only and overlap the split by type
in the preceding table.

| Section | Visits | Pair 1 | Pair 2 | All samples 1 | All samples 2 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Resolve scalar fields | 26,534,347 | 3.839 | 3.850 | 3.821 | 3.831 |
| Resolve nominal fields | 5,678,209 | 0.786 | 0.784 | 0.775 | 0.768 |
| Resolve collection fields | 9,742,867 | 1.608 | 1.587 | 1.610 | 1.593 |
| Resolve variant payloads | 6,303,893 | 0.913 | 0.903 | 0.917 | 0.907 |
| Check and release scalar fields | 26,534,347 | 3.566 | 3.565 | 3.596 | 3.587 |
| Check and release nominal fields | 5,678,209 | 0.625 | 0.636 | 0.633 | 0.637 |
| Check and release collection fields | 2,609,849 | 0.889 | 0.896 | 0.885 | 0.915 |
| Check and release variant payloads | 6,122,884 | 0.782 | 0.787 | 0.793 | 0.792 |
| Resolve parameters | 24,367,286 | 2.822 | 2.854 | 2.844 | 2.862 |
| Resolve results | 10,997,654 | 2.152 | 2.224 | 2.140 | 2.244 |

## How often could calls reuse storage?

Of 15,288,823 call requests, 4,291,169 shared a live environment.
The remaining 10,997,654 allocated fresh storage. Allocation and final
free including owner release together cost an estimated 4.76 and 4.73
billion instructions. Reusing storage would still require owner release,
slot cleanup, schema resolution and validation.

An independent counter build left allocation and release in place.
For each owner it tracked one hypothetical empty block per exact size.
A final release marks that size available, replacing any previous mark.
A fresh allocation consumes the mark for its size if present. The
distance counts intervening fresh allocations and final releases on
that owner. Shared calls never supply a block while any reference
remains. Each slot holds one generic, parameter or result handle.

| Slots | Bytes per block | Fresh calls | Available blocks used | Immediately after release |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 48 | 425,863 | 425,860 | 2 |
| 2 | 56 | 4,497,950 | 3,709,543 | 2,629,505 |
| 3 | 64 | 2,311,734 | 1,933,464 | 829,530 |
| 4 | 72 | 1,380,779 | 1,105,945 | 512,833 |
| 5 | 80 | 1,661,610 | 1,594,766 | 500,874 |
| 6 | 88 | 144,453 | 130,779 | 18,256 |
| 7 | 96 | 424,658 | 404,487 | 9,074 |
| 8 | 104 | 56,015 | 54,494 | 4,239 |
| 9 | 112 | 58,045 | 44,966 | 18,995 |
| 10 | 120 | 11,566 | 10,207 | 177 |
| 11 | 128 | 24,978 | 12,488 | 0 |
| 13 | 144 | 1 | 0 | 0 |
| 15 | 160 | 2 | 1 | 1 |

Across all sizes 9,427,000 requests (85.7%) could reuse storage,
including 7,829,216 within eight intervening events and 9,242,077
within 64. Just keeping the immediately preceding release would cover
4,523,486 requests (41.1%). Peak live storage reached 2,872 bytes
and the peak live count was 40. Both ended at zero. These figures
cover call blocks alone. The diagnostic owner counters enlarge the
owner and are excluded from the product measurements.

## Decision

Test one empty block per size for one through five slots. This covers
8,769,578 requests (79.7% of all fresh calls) for at most 320 bytes of
block storage per owner plus bookkeeping. These are simulated hits.
Whether this beats the system allocator remains open. The earlier
[signature trial](typed-call-cost.md), [identity trial](type-identity-and-live-leaves.md),
[scalar field trial](scalar-record-field-trial.md) and
[populated array trial](populated-array-member-trial.md) give reasons
to require a product comparison before retaining any change.

Keep the [call lifetime and budget rules](typed-artifact-execution-contract.md#development-hidden-call-environments).
Release every handle, clear slots before reuse and preserve the last
reference rule for escaping closures. Account for retained memory,
reclaim it under quota pressure and drain it on closure or teardown.
Test partial failures, exact limits, closed budgets and escaping calls.
Compare uninstrumented typed and ordinary builds in alternating order,
including memory, instructions and output parity. Performance acceptance
remains open.

## Follow-up

The [call storage trial](typed-call-storage-trial.md) cut the paired median typed
instruction count by 3.700 billion. The corresponding wall saving was
0.025 seconds and CPU time rose by 0.040 seconds. Keep the current
allocator and measure where typed execution spends CPU cycles.
Performance acceptance remains open.

## Measurement and limitations

The product runs used /usr/bin/time -l. Each of eight separate diagnostics
replaced the execute or schema object and used a renamed main with an
exit reporter. Each ran v10, v9, v9, v10. Exact event counts repeated
by encoding. All 44 outputs matched the reference byte for byte.

The [earlier sampling method](typed-instruction-attribution.md) uses
proc_pid_rusage with RUSAGE_INFO_V4. The two pairs used xorshift32 seeds
93829 and 715234. Sampling rates were one in 4,096 for opcode and loop,
one in 512 for sections and one in 64 for the collection breakdown.
The storage census counted every event. For sampled work two counter
reads before and one after allow subtraction of the first interval from
the second. Estimates scale the resulting mean by actual visits.

The cutoff treats intervals reaching 17,000 instructions on either
side as zero for opcode and loop estimates. It affected 242, 322, 249
and 255 of 284,659, 325,013, 324,475 and 284,120 opcode samples in run
order. Section estimates instead omit those samples from the denominator
and subtract a measured empty bracket. The all-sample columns retain
long operations, which may include genuine work.

Summing all signed opcode differences gives 39.48 and 31.94 billion
instructions with the cutoff, or 43.97 and 31.64 without. The separate
loop probe includes fetch, switch and coverage handling but excludes
part of the loop condition, startup and teardown. It estimates 32.33
and 35.08 billion with the cutoff, or 36.48 and 35.73 without.
Instrumentation affects generated code and process counters can pick
up unrelated work. Two seeds help check the ranking. The estimates
cannot precisely reconcile the product gap.

## Local evidence

SHA-256 digests identify this machine's temporary reports under
/tmp/reprofile and the inputs used for this measurement.

~~~text
a5e96feaa24fbc1707dcbb797eda93e30a431f1e583822e1dc197dc2c9f3fb16  bootstrap/compiler-v9.bc
a72df122ddf9052c9bc6c7617854e5632bed7453d143e5c2553d5116b411ad93  /tmp/panack-typed-maps-transition/stage3.bc
cdfa55a67379cd05aa7e78d964adc7b8d611a5d1919f017b7c54774d9bb312e0  panack-vm
0df190fe6d07d8cf5d1d98a8f6c78100665266282752a038130b41fc4f116a1a  ordinary/report.json
2fbd4f734e280187323da3da53b4ed925728374c3b8e8a8b36171124a0ef23fa  result.cjs
146c914b1d916eb8862ca34443abee2f834ddbb3db8ca6a5b1a3620866fb90a2  op-cost-counts/build.json
e41095a0d2ca93ea583ddafce43db4c308c98d594230943cdd50592855d5fe66  op-cost-counts/report.json
63c6cc8f7530fd0b5ba66e28d37d26a681a9043cb8519b45c0a845ffa05a0981  op-loop-counts/build.json
8ae62cb475717d080bb1e8a93edf6d5b5dfa8fcfece4383e79bcebd96df51fce  op-loop-counts/report.json
7f8658e6861f037b4fb1b543e7d6645df3ca78ba02676749c00d1dd6797442bb  op-phases-counts/build.json
563b49a02b81e50dc7d6019b53dddab4f7a4ae633c8c3439a939ae202248e684  op-phases-counts/report.json
ca296168c63822ee48f915cea9c0629a61a424b3fab99cf5c35a79376c987d2d  op-members-counts/build.json
2b4b08a206e645a9a99fca12dc59b745f5680f363377fca35c0af55f4c151f66  op-members-counts/report.json
df10af2f66b8f762047b27c3d4d066dc00b80523a9609d0d1caefb3a9f83ae62  op-args-counts/build.json
7c01b1fa42b38c1634f203aad7d1b087b3883072a9d827991b497830c9f37663  op-args-counts/report.json
1c6e76b949a67281a7d9a523e78c590a2b319d53740549e33833eb6376442f91  op-create-counts/build.json
363e71a78ead57511c29802fb3af67faa2752cc587182b7b29274844c7101c00  op-create-counts/report.json
7afbb8ea0981abc4170c0f10179206b299940f8b1fb4d749d6b762be70fba0db  op-collections-counts/build.json
f8cdb9083a732a85c68b5bbdbd17b8c35945534878779ff08ef8db86b371a20b  op-collections-counts/report.json
25605f22d48183039829c8e3963c93224deb725d665d6b0d3aff6308d1a27235  op-sizes-counts/build.json
dce178c91210209116ec3698cbd182901c29209b388f84990cc27e9174056f5c  op-sizes-counts/report.json
~~~
