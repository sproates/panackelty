# Matching typed enum values

GI#789 and GI#263, 13 December 2026. The baseline at c8318e7b has
the [validated runtime from 746d5e58](native-results-and-function-entry.md).
The [earlier profile](typed-instruction-attribution.md) estimated roughly
9.4 billion extra instructions for variant matching in typed execution.

## How often the same subject returns

A diagnostic build observed the actual instruction stream. After a failed
typed arm, a repeat requires the failure destination to execute a load
immediately followed by another typed match in the same execution and
frame. The subject address and expected type expression must both match
the preceding attempt. Only numeric observations were kept between
instructions. No extra reference prolonged a subject's lifetime.

The two typed compiler builds produced identical counts. An intervening
v9 build executed 40,636,890 untyped arm tests and zero typed tests.
All three emitted the reference seed. Diagnostic timings are excluded.

| Per typed compiler build | First attempt | Repeat | Total |
| --- | ---: | ---: | ---: |
| Zero type arguments, identical handle | 6,601,849 | 27,834,314 | 34,436,163 |
| Type arguments, identical handle | 3,605,569 | 2,563,547 | 6,169,116 |
| Type arguments, distinct handles | 23,683 | 7,928 | 31,611 |
| All attempts | 10,231,101 | 30,405,789 | 40,636,890 |

Every failed arm in this workload led to a repeat, accounting for 74.82%
of all attempts. All 10,231,101 chains ended in a successful arm.
2,437,021 succeeded on their first attempt. The longest took 34.
The 31,611 distinct-handle cases show why pointer inequality alone
cannot decide that two types differ.

## Implementation

Each typed arm still checks the expression in the active call's owner
and observes budget closure. For a nominal expression with no type
arguments, the owner already has a canonical slot for its declaration.
An exact match between that live handle and the subject's handle proves
identity. The subject keeps it alive until the instruction completes.
This avoids a temporary retain, full resolution and release. Missing
or saturated handles and other expressions use ordinary call resolution.

The common variant matcher checks enum membership, the arm index and
the value kind. Identical handles need no further structural comparison.
For distinct handles the existing bounded runtime check still runs.
The variant name comparison is unchanged. No reference or cached result
crosses an instruction boundary. Coverage, suspension points, payload
ownership, bytecode and the v9 interpreter path are unchanged.

## Measurements

Each compiler process ran the same frozen source with either encoding
of the compiler, writing the same v9 reference seed. The executable
and output paths were fixed within each series. The runner verified
source, binary and output hashes. No warmups, local compiler cache
or timing exclusions were used. Desktop activity was uncontrolled.

Wall and CPU times are seconds, maximum RSS is MiB and retired instructions
and cycles are billions. Tables show medians and then within-round changes
relative to the baseline. Paired medians can differ from differences
between medians.

### Isolated build

The trial replaced the execution and schema objects. An initial compile
used the original header through an indirect include and failed before
any measurements. The corrected trial selected the matching header
and passed the native module suite. Four rounds per encoding were
followed by four more with the VM order reversed in every pair.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | base | 13.755 | 13.475 | 567.523 | 318.476 | 58.853 | — | — |
| v9 | candidate | 13.780 | 13.500 | 557.547 | 318.391 | 58.616 | -0.09 / 0.12 / 0.36 / 0.00 | -0.05 / 0.10 / 0.31 / -0.05 |
| v10 | base | 15.350 | 15.055 | 551.102 | 358.996 | 65.717 | — | — |
| v10 | candidate | 14.985 | 14.705 | 548.570 | 352.560 | 64.394 | -0.38 / -0.13 / -0.24 / -0.73 | -0.35 / -0.16 / -0.25 / -0.66 |

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | candidate | 13.955 | 13.640 | 563.648 | 318.308 | 58.956 | 0.38 / -0.52 / 0.04 / 0.21 | 0.28 / -0.48 / 0.13 / 0.09 |
| v9 | base | 13.945 | 13.635 | 556.672 | 318.625 | 58.972 | — | — |
| v10 | candidate | 15.160 | 14.885 | 547.070 | 352.525 | 64.323 | -0.36 / -0.89 / -0.15 / -0.25 | -0.30 / -0.72 / -0.18 / -0.17 |
| v10 | base | 15.510 | 15.150 | 547.859 | 358.936 | 65.476 | — | — |

Typed wall and CPU times improved in eight of eight pairs. Median paired
wall changes were -0.310 and -0.305 s. Instruction savings were 6.359
and 6.356 billion. V9 paired wall changes had medians of +0.060 and
+0.125 s, motivating a separate control on the integrated build.

### Saved programs before integration

Four alternating pairs used pinned saved bytecode for each workload
and encoding. Summary columns show paired median changes.

| Compiler | Workload | Wall | CPU | RSS | Instructions | Wall changes |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| v9 | retention | 0.025 | -0.010 | -0.016 | -0.016 | -0.02 / 0.04 / 0.01 / 0.05 |
| v9 | arrays | 0.020 | 0.020 | -0.500 | 0.013 | -0.01 / 0.05 / 0.05 / -0.04 |
| v10 | retention | -0.025 | -0.035 | -0.016 | -1.529 | -0.01 / -0.04 / 0.03 / -0.05 |
| v10 | arrays | 0.005 | -0.005 | 0.813 | 0.014 | 0.02 / -0.01 / -0.01 / 0.12 |

### Integrated build

Both modified object files were byte-identical to the isolated trial.
Six fresh rounds per compiler encoding balanced the starting VM and
alternated encoding order after the full local check.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | base | 14.025 | 13.725 | 560.656 | 318.539 | 59.691 | — | — |
| v9 | candidate | 14.070 | 13.745 | 556.727 | 320.010 | 59.946 | -0.20 / -0.05 / 0.10 / 0.28 / 0.08 / -0.06 | 0.03 / -0.06 / 0.06 / 0.22 / -0.05 / -0.08 |
| v10 | base | 15.425 | 15.080 | 558.586 | 358.960 | 65.613 | — | — |
| v10 | candidate | 15.320 | 14.995 | 550.328 | 353.971 | 65.266 | 0.12 / 0.45 / -0.01 / -0.24 / -0.20 / -0.40 | 0.12 / 0.25 / -0.04 / -0.48 / -0.20 / -0.15 |

### Saved programs after integration

The same saved workloads were repeated with the starting VM reversed.

| Compiler | Workload | Wall | CPU | RSS | Instructions | Wall changes |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| v9 | retention | 0.010 | -0.010 | -0.008 | 0.179 | 0.05 / 0.02 / -0.02 / 0.00 |
| v9 | arrays | -0.020 | -0.025 | -1.773 | -0.002 | 0.06 / 0.04 / -0.14 / -0.08 |
| v10 | retention | 0.035 | -0.025 | -0.039 | -1.446 | 0.06 / -0.11 / 0.01 / 0.17 |
| v10 | arrays | 0.005 | -0.020 | -2.141 | -0.002 | 0.14 / 0.03 / -0.02 / -0.03 |

## Disposition

Retain for development. The integrated VM improved typed wall and
CPU time in four of six pairs. Paired median changes were -0.105 s
wall, -0.095 s CPU and -4.868 billion instructions. All six typed
pairs retired fewer instructions. The integrated wall medians were
15.320 s for typed compilation and 14.070 s for v9, a gap of 8.88%
in this series. The baseline gap in the same series was 9.98%.
A change in v9 speed also changes that percentage.

V9 split evenly on wall and CPU time, with paired median changes
of +0.015 s wall and -0.010 s CPU. Its paired median instruction
count increased by 1.569 billion. The integrated typed peak RSS
difference was +1.313 MiB at the paired median. Saved-program wall
results varied, including a reversal for typed retention. There is
no general saved-program speedup claim. The initial and integrated
VM binaries differ only in their build identifier and signature.
The different magnitude of the instruction savings remains unexplained.
Keep v9 instruction counts, saved workloads and memory under review
before acceptance. No merge or release decision follows from this test.

## Validation

The native regression exercises a failed arm followed by a matching
arm when the subject owns the final type reference. It covers a
different owner, another declaration, wrong kind with a correct stamp,
invalid expression and variant indices, equivalent generic applications,
closed budgets and cleanup. Native modules passed with AddressSanitizer
and UndefinedBehaviorSanitizer, with leak detection disabled.

Full make check passed in 1,109 seconds against the 120 second target.
Bootstrap reproduced the existing seed. All 59 compiler outputs
(including three diagnostic executions) and 64 saved transcripts matched.

## Local evidence

SHA-256 values identify temporary files under match-arms.

| File | SHA-256 |
| --- | --- |

| counts.c | 2de49696f6b8a8a5f7e6cfa13d0d6475527e1a0f787bfb8f899a6031103a00a6 |
| census/report.json | 128ca5244565b3e25421d77d40d7eeeed7a6019d45a296826268c4668cb6dc9e |
| ordinary/report.json | 8ece2301ed06bc8a5f083af12d37661ac8d105ebd3548496567e8ccbc5bc6542 |
| reverse/report.json | 462983331ad15645666cea5d685a4394b67a9857115769de6576d12fba5c4383 |
| saved-pairs/report.json | fa820f697db633f72ac9d0d0f871d6b949723732116fba13284b7deacc6665ff |
| final/ordinary/report.json | 656e544b529db53abddeb93e1b3dd1ae5a83e6e8628f42a3ddc9ae4d8bc51891 |
| final/saved-pairs/report.json | c796f36ba69065aecd096307d27a35f12dcb3e61fd784709007afa684f0ce70c |
| base | ee64ce7c7c176fdf3a6c387e6ef3f613946cabca98cb5c6328bca5dbe4c549ca |
| final/candidate | e36167db8fa7501a745eed0e274247c522b6b0acf156575aebbcab7c81e13fc3 |
