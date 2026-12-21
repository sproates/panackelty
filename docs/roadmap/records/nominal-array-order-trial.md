# Direct dependency ordering for arrays of nominal values

GI#789 and GI#263, 13 December 2026. The [cycle profile](typed-compiler-cycle-profile.md)
found that two-node arrays accounted for 67% of dependency walks. The
question was whether avoiding those walks would shorten compiler builds.

## Experiment

The candidate changed only the order calculation in resolve_validated.
After owner validation and the existing live-root lookup, a closed
array of a zero-argument nominal type has exactly one dependency.
The trial wrote the element and then the array into the existing scratch
order. It avoided clearing the state table and walking the graph in
that case. All other shapes used the general walker. Handle creation,
quota checks, partial cleanup and publication were unchanged.

## Ordinary builds

The baseline was the development VM at 3d9b9b2e. Six rounds alternated
VM and encoding order across the same frozen compiler build. Each
fresh process used fixed executable and output paths and emitted the v9
seed. There was no warmup, local compile cache or timing exclusion.
The table gives medians and the candidate minus baseline differences
in round order. Times are seconds, peak RSS is MiB, and instructions
and cycles are billions.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | base | 13.745 | 13.475 | 556.961 | 318.343 | 58.763 | n/a | n/a |
| v9 | candidate | 13.795 | 13.505 | 558.016 | 318.368 | 59.070 | 0.11 / -0.21 / -0.01 / 0.21 / 0.22 / -0.13 | 0.19 / -0.19 / 0.02 / 0.19 / 0.14 / -0.23 |
| v10 | base | 15.035 | 14.740 | 548.656 | 350.392 | 63.845 | n/a | n/a |
| v10 | candidate | 14.980 | 14.655 | 548.141 | 350.053 | 64.026 | 0.02 / 0.05 / -0.20 / 0.03 / 0.04 / -0.13 | 0.04 / 0.11 / -0.22 / -0.03 / 0.04 / -0.04 |

Typed builds used fewer instructions in all six comparisons. The paired
median saving of 0.373 billion was about 0.1% of the build. Wall time
improved in two pairs and CPU time in three. The paired median changes
were +0.025 seconds elapsed, +0.005 seconds CPU, -0.703 MiB peak RSS
and -0.129 billion cycles. The two largest wall movements favoured the
candidate. Comparing the separate wall medians gives a different sign
from taking the median of paired changes.

V9 never used direct ordering. Its paired median changes were +0.050
seconds elapsed and +0.080 seconds CPU. The largest movements in
opposite directions were -0.21 and +0.22 seconds.

## Saved programs

Four alternating pairs per encoding and workload produced these median
paired changes. All 32 transcripts matched.

| Encoding | Workload | Wall | CPU | RSS | Instructions | Wall changes |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| v9 | retention | 0.050 | 0.050 | -0.023 | 0.286 | 0.04 / 0.08 / 0.06 / 0.01 |
| v9 | arrays | -0.030 | -0.005 | -0.023 | 0.001 | -0.05 / -0.01 / -0.08 / 0.00 |
| v10 | retention | 0.025 | 0.025 | 0.016 | 0.189 | -0.09 / 0.05 / 0.01 / 0.04 |
| v10 | arrays | -0.010 | -0.010 | -1.516 | -0.005 | 0.01 / -0.03 / 0.07 / -0.05 |

The ordinary retention workload took longer in all four pairs.
The typed array workload split evenly. These measurements were taken
on a desktop under uncontrolled load.

## Same executable

A diagnostic binary selected the ordering strategy at budget creation.
Six pairs alternated which mode ran first using the typed compiler.
Both modes included the same switch and used the same code layout.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v10 | base | 15.100 | 14.780 | 544.492 | 350.425 | 63.891 | n/a | n/a |
| v10 | candidate | 14.850 | 14.570 | 558.703 | 349.928 | 63.230 | -0.07 / -0.07 / -0.22 / -0.23 / -0.60 / -0.16 | 0.01 / -0.03 / -0.12 / -0.21 / -0.43 / -0.15 |

Direct ordering improved elapsed time in all six pairs and CPU time in
five. Paired median changes were -0.190 seconds elapsed, -0.135 seconds
CPU, -0.496 billion instructions and -0.472 billion cycles. Peak RSS
rose by a paired median of 5.570 MiB. This series suggests a benefit
within the diagnostic binary. The difference from the ordinary series
does not establish code placement as the cause.

## Checking the order

A separate diagnostic saved both indices supplied by the shortcut,
called the original walker and required exactly the same length and
indices before continuing. Both typed builds matched in 2,273,615 cases
each, as predicted. The other 1,117,855 resolutions that needed an
order used the general walker directly. The two intervening v9 builds
recorded zero in both categories. No timings from this check are used.

## Reversed order

The ordinary and same-executable comparisons disagreed, so a second
series used the original two product binaries with each typed pair in
the opposite order. The same saved programs ran again with reversed
order in each pair. All original measurements remain included.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v10 | candidate | 15.065 | 14.735 | 548.883 | 350.152 | 63.763 | 0.24 / -0.03 / -0.36 / 0.03 / 0.02 / 0.27 | -0.02 / -0.06 / -0.27 / 0.09 / -0.10 / 0.27 |
| v10 | base | 15.040 | 14.740 | 557.320 | 350.342 | 63.856 | n/a | n/a |

The saved-program rows again give median paired changes.

| Encoding | Workload | Wall | CPU | RSS | Instructions | Wall changes |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| v9 | retention | 0.000 | 0.000 | 0.023 | 0.285 | 0.01 / -0.01 / -0.05 / 0.01 |
| v9 | arrays | 0.000 | 0.010 | 0.000 | 0.003 | 0.03 / -0.02 / 0.02 / -0.07 |
| v10 | retention | -0.015 | 0.020 | 0.008 | 0.095 | 0.08 / -0.08 / -0.01 / -0.02 |
| v10 | arrays | -0.030 | -0.015 | -2.055 | -0.003 | -0.02 / -0.04 / -0.10 / 0.01 |

The reversed typed series again favoured direct ordering in two of
six pairs, with the same +0.025 second paired median wall change.
The earlier v9 retention slowdown did not repeat. The typed array
workload improved in three pairs this time.

## Decision

Keep the general walker. Across the twelve ordinary typed pairs the
candidate used fewer instructions in ten, less CPU time in seven
and less peak memory in ten. The paired median changes were -0.233
billion instructions, -0.025 seconds CPU and -3.297 MiB peak RSS.
It finished sooner in only four pairs. The favourable same-executable
result did not translate into a repeatable elapsed time improvement
in the product. These data do not establish a reliable slowdown either.

Reassess the retained VM across the broader compiler, saved-program
and worker workloads in the [earlier assessment](concurrency-final-performance-reassessment.md).
Compare ordinary memory with the pre-concurrency baseline as well as
comparing the two compiler encodings on the current VM. Use the
remaining costs to prioritise further work. Performance and memory
acceptance remain open.

## Validation

The candidate passed all 178 native VM contracts. The added fault test
exercised a longer nested order followed by a two-node order, both
allocation failures, retry, exact quota, one byte below quota, live
root sharing and full charge release. Both diagnostic modes passed the
native module checks. All 52 compiler outputs matched the pinned seed
and all 64 saved transcripts matched.

The trial and its dedicated test were removed. The restored product VM
matched the baseline byte for byte. Only informational records changed,
so the full product suite was not run. No published behaviour or
website claims changed.

## Local evidence

SHA-256 digests identify the temporary files under /tmp/array-order.

~~~text
cdfa55a67379cd05aa7e78d964adc7b8d611a5d1919f017b7c54774d9bb312e0  base
26d0a04cf7c838e5dccde4c92fcd30a3c7902594b0fe6a4ffb9085c52904a68a  candidate
d759a3205fb01ee53c32446954d5cd637b6ca37b79a6d3a61431cc74f371a9cd  toggle
6a0a08a94ccc325ce1ff9c7da33a58118e82555a11331d5b133e000ff4a28ec3  trial.patch
da4f13e51f9c1f2704180b50f9fc6e24c9da9a8859aa12788ae510f7f98925ca  ordinary/report.json
249a0f9182c41e194ecbc17ede7910f36fd80272f6072490dbb50d9c86f2e9c3  saved-pairs/report.json
1187dd722a244eaed2e8aa345b16bad319251eefe7db18aa5b422c275a92dee6  controlled/report.json
b2e8cca92021533f1c84d220eec0b568335ce13c22703f3727a3a66ad12066fc  op-order-counts/report.json
8e56ed56867f5f40c50ec72cf76ef0e4a6da06ffbeefff9f79202b9865c038c3  reverse/report.json
196ce878285e935d2966ce66bac95e7fb5eb0541bdb389e742fcdf935790a505  saved-repeat/report.json
~~~
