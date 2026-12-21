# Populated array member validation

GI#789 and GI#263, 13 December 2026. Follow-up to the
[scalar record census](scalar-record-field-trial.md) at f6f3d33b.

**Keep the existing VM.** The trial removed 690,244 temporary handle
allocations per typed compiler build. Only three of eight typed builds
finished faster. The result does not justify another special case in
the validator. Performance and memory acceptance remain open.

## What the trial changed

The [empty-array check](empty-array-member-specialisation.md) already
proves that resolving a missing array root would fit the schema budget
and reference limits. The trial extended this check to populated arrays
in non-generic records and variant payloads. It required all of the following.

- The constructor established a uniform nominal kind and type handle
  across the array's immutable logical prefix.
- The expected element was a zero-argument nominal type. The first
  value had the required record or variant kind and its handle was the
  exact live handle in the expected owner.
- The original five work units remained available for two schema
  visits, the array value, the representative element and its stamp.

The shortcut charged all five units. A failed precondition used ordinary
resolution, preserving partial work charges, mismatches and errors.
The trial introduced no retained reference or new value metadata.

## Allocation census

Two instrumented typed builds produced identical counters. An intervening
v9 build never visited the counted path. The only changed row relative
to the preceding census was the populated uniform nominal array row.

| Per typed compiler build | Baseline | Trial |
| --- | ---: | ---: |
| All record field visits | 41,955,423 | 41,955,423 |
| Populated uniform nominal array visits | 944,292 | 944,292 |
| Resolver calls for these arrays | 944,292 | 254,048 |
| Temporary handles allocated for these arrays | 690,244 | 0 |
| Temporary handles allocated across all record field resolution | 714,497 | 24,253 |

The 96.6% reduction applies only to temporary handle allocations during
record field resolution. The counters exclude variant payloads, storage
for record values and allocations outside the resolver. They do not
measure peak memory or time. Instrumented timings were excluded.

## Ordinary compiler builds

The unmodified VM and an isolated VM with only the schema object replaced
compiled the same frozen source using each compiler encoding. Each fresh
process wrote the reference v9 seed to a fixed output path. The runner
used the same executable path for both VMs, verified input and executable
hashes and checked every output byte for byte. Each series had four pairs
per encoding. Encoding order alternated. The second series reversed
which VM ran first in each pair. There were no warmups, local compile
cache or excluded results. Desktop load was uncontrolled.

Wall and CPU times are seconds, peak RSS is MiB and instructions and
cycles are billions. Columns show medians followed by candidate minus
baseline changes in round order. The median of paired changes can
differ from the difference between medians.

### First series

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | base | 13.900 | 13.645 | 569.953 | 318.443 | 59.420 | — | — |
| v9 | candidate | 13.795 | 13.500 | 557.750 | 318.826 | 58.759 | -0.28 / -0.15 / -0.06 / -0.15 | -0.04 / -0.16 / -0.13 / -0.13 |
| v10 | base | 15.315 | 15.030 | 550.109 | 359.084 | 65.316 | — | — |
| v10 | candidate | 15.300 | 15.000 | 561.984 | 357.947 | 65.348 | 0.18 / 0.02 / 0.08 / -0.25 | 0.11 / -0.05 / 0.01 / -0.14 |

### Reversed series

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | candidate | 14.035 | 13.675 | 557.422 | 319.197 | 59.063 | -0.16 / 0.30 / 0.26 / -0.02 | -0.14 / 0.18 / 0.17 / -0.05 |
| v9 | base | 13.880 | 13.565 | 570.031 | 318.493 | 58.678 | — | — |
| v10 | candidate | 15.345 | 15.035 | 563.148 | 358.162 | 65.082 | 0.12 / -0.76 / 0.09 / -0.03 | 0.08 / -0.70 / 0.03 / -0.14 |
| v10 | base | 15.420 | 15.160 | 562.000 | 359.085 | 65.448 | — | — |

Typed instruction counts fell in every pair. The paired median savings
were 1.137 and 0.801 billion instructions respectively. Typed wall time
increased by paired medians of 0.050 and 0.030 s. CPU time improved
in four of eight pairs. Peak RSS rose in five. V9 paired wall changes
also varied, from a median of -0.150 s to +0.120 s. The evidence does
not establish a reliable speedup or a reduction in peak memory.

## Saved workloads

Each encoding and workload ran four alternating pairs using pinned
bytecode and exact transcript checks. Summary columns are medians
of paired changes in the same units as above.

| Compiler | Workload | Wall | CPU | RSS | Instructions | Wall changes |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| v9 | retention | 0.010 | -0.020 | -0.008 | 0.186 | -0.07 / 0.00 / 0.04 / 0.02 |
| v9 | arrays | 0.060 | 0.010 | -0.836 | -0.001 | -0.15 / 0.14 / 0.11 / 0.01 |
| v10 | retention | 0.045 | 0.020 | 0.008 | 0.183 | 0.10 / 0.00 / 0.05 / 0.04 |
| v10 | arrays | 0.005 | 0.000 | -0.266 | -0.001 | -0.04 / 0.00 / 0.01 / 0.03 |

## Validation and disposition

The candidate passed the native module suite. A temporary extension to
the array member tests passed the schema selection against both builds.
It compared member validation with public resolution and checking for
record and variant parents. Cases included a uniform pair, a uniform
array from another owner and a mixed array, with live and absent array
roots, exact and short budgets, closed budgets and work limit boundaries.
It compared status, match results, work counters and restored charges.

All 35 compiler outputs and 32 saved transcripts matched. The trial
and test extension remained outside the checkout. No canonical full
check or sanitizer run is claimed for the rejected trial. Runtime,
seed and bytecode are unchanged.

Next measure [typed variant matching](typed-instruction-attribution.md)
separately from record construction. Count repeated type resolutions
and name comparisons for successive arms on the same value before
choosing another optimisation.

## Local evidence

SHA-256 values identify files in the temporary array-member directory.

| File | SHA-256 |
| --- | --- |
| candidate.c | c83cd30bdcf457712f296f0dfca9490613d5b97c23e515a0331cf8534d17d626 |
| tests.c | ccc94d2bfbcf761744c95abce7382695a384e0271e0be2749bad681e6e2ef74c |
| counts.c | 59f6c1ce89e155c7575e2350aa7493f72207cade285a7c9446294d59c911ae56 |
| build.cjs | abd56bf1b408717e6943d37008a5ed0ff78d0c3dfc62dc7d33409b6a33366bec |
| verify.cjs | de58ef5375c6e1b73d98db8d41e0a3d533844b27f952c5f91620b8ecad0fdaa5 |
| ordinary/report.json | c2dcdc9af39a4fa78f0b042c0fcd40ce65a09f448d255d285d5f3c36261681b7 |
| reverse/report.json | 93ac77ce2835587843f605d2c553128b9948162ea601108772c4db39f9f99788 |
| saved-pairs/report.json | 29b4991d4e6244c056391f9ad1c1b0bdee3cdd82ff9b309a205ed540a1c983a7 |
| census/report.json | e7c9af4ee01f1a9ffae55c1aa073bf0f4371ef3c1406dbf89806c981af99b869 |
