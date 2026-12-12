# Type identity and live leaf lookup

GI#789 and GI#263, 12–13 December 2026. The baseline is the
[validated VM at 746d5e58](native-results-and-function-entry.md).
The question is whether type checks and signature resolution can do less
work at function entry without weakening validation.

**Rejected for development.** The final candidate slowed default v9
compilation in all eight pairs across two series. The restored VM is
byte-identical to the baseline and passed the schema selection.
Performance and memory acceptance remain open.

## Isolated changes

- **Identity** checks for identical non-null handles before writing the
  first pair to the comparison workspace. It checks the work limit and
  charges one comparison, just as the first loop iteration would.
  Distinct handles still require the full comparison.
- **Leaf** looks for a live core or zero-argument nominal handle in the
  owner's existing slot after validation, before entering the general
  constructor. A hit requires a successful retain. Misses use the
  constructor. Parameter substitutions, guards and compound roots keep
  their original paths.
- **Both** combines these changes. Neither extends any handle lifetime
  beyond the original retain and release boundaries.

Each variant replaced only the schema object and passed the native
schema tests. The measured paths serve other operations as well as
function entry. Their whole-build differences cannot be assigned
exclusively to argument validation.

## Compiler runs

Each fresh process compiled the same frozen source with the indicated
compiler encoding. Every output matched the v9 reference byte for byte.
The runner checked source, executable and input hashes before and after
each run. There was no warmup, local compiler cache or result exclusion.
Desktop activity was uncontrolled. Wall and CPU times are in seconds,
RSS in MiB and retired instructions in billions. Columns show medians
followed by candidate minus baseline differences in round order.

The initial typed screen ran baseline, identity, leaf and both, then
reversed the order. Both changes reduced instructions in both rounds.
The combined wall differences cancelled exactly.

| Workload | Mode | Wall | CPU | Peak RSS | Instructions | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v10 | before | 15.090 | 14.970 | 548.039 | 359.014 | — | — |
| v10 | identity | 14.940 | 14.720 | 567.953 | 357.508 | 0.18 / -0.48 | -0.03 / -0.47 |
| v10 | leaf | 14.875 | 14.655 | 562.766 | 357.005 | 0.16 / -0.59 | -0.05 / -0.58 |
| v10 | both | 15.090 | 14.860 | 552.672 | 354.629 | 0.31 / -0.31 | 0.11 / -0.33 |

## Four paired rounds with a v9 control

The follow-up reversed compiler order each round. The baseline ran
first in rounds one and two, then second in rounds three and four.

| Workload | Mode | Wall | CPU | Peak RSS | Instructions | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v9 | before | 13.770 | 13.675 | 565.984 | 318.515 | — | — |
| v9 | both | 13.640 | 13.590 | 565.680 | 318.438 | 0.02 / 0.06 / -0.28 / -0.24 | 0.08 / 0.06 / -0.22 / -0.24 |
| v10 | before | 15.120 | 15.065 | 560.367 | 359.099 | — | — |
| v10 | both | 14.960 | 14.925 | 561.578 | 354.677 | 0.10 / -0.36 / -0.07 / -0.29 | 0.12 / -0.26 / -0.07 / -0.26 |

Typed wall time fell by 0.16 s at the median and CPU by 0.14 s.
The v9 control also fell by 0.13 s wall and 0.085 s CPU. Within each
round, subtracting the v9 wall change from the v10 change gives
+0.08, -0.42, +0.21 and -0.05 s. The analogous CPU differences are
+0.04, -0.32, +0.15 and -0.02 s. Neither series consistently favours
the candidate. The instruction reduction is more consistent, with
4.08–4.70 billion fewer instructions in each typed pair. Typed peak
RSS rose by 18.45 MiB in one pair and varied by under 1.3 MiB otherwise.

## Where the shortcuts apply

An independent diagnostic build counted the original paths in v10,
v9, v10 order. Both typed runs produced identical counters. The v9
control never entered an observed path. Instrumented times are excluded
from the timing comparisons.

| Resolution site | Requests | Live core hits | Live nominal hits |
| --- | ---: | ---: | ---: |
| Fresh call parameters | 24,367,286 | 9,205,093 | 11,103,709 |
| Fresh call results | 10,997,654 | 3,761,248 | 3,523,836 |
| Other validated resolver calls | 88,407,055 | 29,026,182 | 45,625,042 |

Hits count zero-argument roots with a live slot before resolution.
Dependencies visited within a graph are excluded. Fresh signature
resolution accounts for 27,593,886 of 102,245,110 such hits. Most of
the opportunity lies outside signature creation.

Of 36,160,244 frame argument checks, 11,952,206 involved core values,
6,557,176 involved collections and 17,650,862 involved nominal types.
The nominal argument's schema pointer matched the expected handle in
17,627,361 cases. The remaining 23,501 still require comparison. Pointer
inequality alone cannot reject an argument.

Across all callers, 91,459,481 of 91,619,556 root comparisons (99.83%)
had identical handles. These counts overlap the argument checks.
Matching identity saves workspace setup only. The VM must still check
value kind, ownership where applicable, and work limits.

## Same executable

A diagnostic VM selected both shortcuts together at budget creation.
Six typed pairs alternated which mode ran first. The executable and
code layout were fixed. Both modes passed the schema suite. The switch
adds work to this build, so timings are compared only within the series.

| Workload | Mode | Wall | CPU | Peak RSS | Instructions | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v10 | before | 15.335 | 15.255 | 548.359 | 362.209 | — | — |
| v10 | both | 15.000 | 14.950 | 561.883 | 357.722 | -0.71 / -0.51 / -0.18 / -0.48 / 0.06 / -0.25 | -0.37 / -0.46 / -0.15 / -0.48 / 0.05 / -0.24 |

Five of six pairs improved on wall and CPU time. Every pair used fewer
instructions. Peak RSS moved in both directions, from 15.47 MiB lower
to 30.20 MiB higher. The diagnostic VM cannot establish the production
speedup or settle memory acceptance.

## Integrated build and validation

The integrated schema object matches the combined trial object byte for
byte. The two linked Mach-O binaries differ only in the UUID and code
signature. The integrated trial contained no diagnostic counters or switches. The regression tests
resolve both live root kinds, check pointer identity and unchanged
charges, release the extra references, close the budget, reject further
lookups with cleared outputs and compare retained handles. The existing
boundary tests cover the last work unit and exhausted budgets.

The native suite passed with AddressSanitizer and UndefinedBehaviorSanitizer
with leak detection disabled. Full make check passed in 1,116 s against
the 120 s target. Unit took 708 s, bootstrap 101 s in parallel, functional
277 s, release smoke 11 s and quick start 1 s. The compiler seed stayed
at its verified fixed point.

The final comparison alternated pair order and compiler order in four
rounds after validation. Saved workloads used three alternating pairs
per encoding and fixture. Each transcript matched the reference.

| Workload | Mode | Wall | CPU | Peak RSS | Instructions | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v9 | before | 13.575 | 13.530 | 565.883 | 318.533 | — | — |
| v9 | trial | 13.845 | 13.680 | 556.227 | 319.248 | 0.38 / 0.12 / 0.36 / 0.23 | 0.19 / 0.11 / 0.29 / 0.19 |
| v10 | before | 15.320 | 15.230 | 547.945 | 359.006 | — | — |
| v10 | trial | 14.995 | 14.950 | 560.164 | 354.863 | -0.41 / -0.09 / -0.28 / -0.37 | -0.31 / -0.06 / -0.28 / -0.28 |

| Workload | Mode | Wall | CPU | Peak RSS | Instructions | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v9 retention | before | 1.510 | 1.500 | 58.547 | 38.684 | — | — |
| v9 retention | trial | 1.540 | 1.540 | 58.547 | 38.496 | 0.03 / 0.01 / 0.03 | 0.04 / 0.02 / 0.02 |
| v9 arrays | before | 0.550 | 0.540 | 24.922 | 14.188 | — | — |
| v9 arrays | trial | 0.530 | 0.520 | 26.281 | 14.202 | 0.00 / -0.02 / -0.01 | 0.00 / -0.02 / -0.01 |
| v10 retention | before | 1.780 | 1.770 | 58.609 | 47.667 | — | — |
| v10 retention | trial | 1.760 | 1.750 | 58.656 | 46.748 | -0.02 / -0.02 / -0.06 | -0.02 / -0.02 / -0.07 |
| v10 arrays | before | 0.650 | 0.640 | 23.938 | 17.828 | — | — |
| v10 arrays | trial | 0.640 | 0.630 | 23.938 | 17.775 | -0.01 / -0.01 / -0.01 | -0.01 / -0.01 / -0.02 |

Typed wall and CPU times improved in every final compiler pair, while
v9 regressed in every pair. The smaller gap between encodings therefore
overstates the typed gain. Typed peak RSS rose in three pairs. The v9
retention fixture also took longer in each pair.

## Reversed starting order

These findings prompted a separate repeat with the first VM reversed
in every pair, including the saved workloads. Both series are retained.

| Workload | Mode | Wall | CPU | Peak RSS | Instructions | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v9 | trial | 13.730 | 13.675 | 564.938 | 318.662 | 0.29 / 0.03 / 0.13 / 0.18 | 0.29 / 0.00 / 0.12 / 0.14 |
| v9 | before | 13.520 | 13.470 | 571.695 | 318.647 | — | — |
| v10 | trial | 14.885 | 14.830 | 560.078 | 354.856 | -0.23 / 0.02 / -0.06 / -0.07 | -0.19 / 0.03 / -0.02 / -0.07 |
| v10 | before | 15.000 | 14.930 | 547.859 | 359.015 | — | — |

| Workload | Mode | Wall | CPU | Peak RSS | Instructions | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v9 retention | trial | 1.500 | 1.500 | 58.563 | 38.493 | -0.02 / -0.02 / -0.03 | -0.02 / -0.01 / -0.03 |
| v9 retention | before | 1.530 | 1.520 | 58.516 | 38.682 | — | — |
| v9 arrays | trial | 0.520 | 0.510 | 24.906 | 14.201 | -0.04 / 0.00 / -0.01 | -0.04 / 0.00 / -0.01 |
| v9 arrays | before | 0.530 | 0.520 | 24.922 | 14.185 | — | — |
| v10 retention | trial | 1.760 | 1.750 | 58.656 | 46.743 | -0.02 / -0.02 / -0.05 | -0.03 / -0.02 / -0.04 |
| v10 retention | before | 1.790 | 1.780 | 58.625 | 47.662 | — | — |
| v10 arrays | trial | 0.650 | 0.640 | 25.047 | 17.775 | 0.01 / 0.01 / 0.00 | 0.01 / 0.01 / 0.00 |
| v10 arrays | before | 0.640 | 0.630 | 23.953 | 17.830 | — | — |

## Decision and next experiment

The second series reproduced the v9 compiler slowdown in all four
pairs, including a CPU tie. The median wall penalty was 0.21 s after
0.27 s in the first series. The saved v9 retention result reversed.
Typed compiler wall time improved in seven of eight final pairs overall.
The two typed instruction medians fell by 4.14 and 4.16 billion, while
the median peak RSS rose by about 12 MiB in each series.

All 119 executions matched their expected outputs. The 71 compiler
outputs include three counter runs. The other 48 runs checked saved
transcripts. The full check covers the trial, which has since been
removed along with its test additions. No bytecode or seed change.

The control never entered the counted paths. The two ordinary VM
executables have different layouts, and the preliminary v9 comparison
did not reproduce the later slowdown. A layout effect is plausible,
but these measurements cannot distinguish it from other variation.
Next compare v9 and v10 using each shortcut separately, with both
switch positions in one executable and a fresh ordinary rebuild for
each candidate. Require an ordinary v9 comparison before retaining
either change. Keep the compiler source, seed and execution order
balanced, and recheck typed memory.

## Local evidence

Files under the temporary argtrial directory are identified by SHA-256.
The patch is relative to 746d5e58 and contains the candidate and tests.

| File | SHA-256 |
| --- | --- |
| candidate.patch | 23fe955a2e3450cf05418e8699781eb445d368d984a00bd88ca8ab2647c78471 |
| pairs/report.json | 11b030788fd90c18ce67f5839dfce7c19a6855d832aa105f4eeec56034c00994 |
| confirm/report.json | fd9a4fed46b40f2fabffacec230671b3195ba5c149a622fe36402ab87ad13e26 |
| census/report.json | 891c8f0e42da785c101e6e67209f90e481140f048e4392e721c22920e7512b03 |
| controlled/report.json | 710eeb987642825fec60ed88d41ee9858ebb1875c8dd22e6a4837e323c3ef7a0 |
| final/pairs/report.json | 62f074e528f46ab9896ccbdf12ee7fe5e3da566419e162307e517266a163e1da |
| final/saved-pairs/report.json | 8cc411dd955a88743a58c89b941742ea8c553523f8973006949d8a10e15b411d |
| final/reverse-pairs/report.json | b623ce3094a3651d73505f1e72d2e0b90fccc730d5abbe0e14cad9ec5ca2bc96 |
| final/reverse-saved-pairs/report.json | a24e51e0afb1fcd93c7df1b0981f3258f28c0ce3be665754d375cd84f6b39ec7 |
