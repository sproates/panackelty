# Reusing enum metadata in nominal type handles

GI#789 and GI#263, 12 December 2026. The baseline at 1927d20f includes
[direct function lookup](typed-call-cost.md#product-comparison). The earlier
record-field shortcut still searched for every enum. This investigation
counts searches by caller and tests whether a nominal handle can answer
the same question throughout its lifetime.

## Where the searches happen

An instrumented VM counted nine sites that already have a nominal handle.
Both v10 compiler executions gave identical counts. The intervening v9
control recorded zero. All three compiled the frozen source and produced
the reference v9 bytecode. The two columns distinguish searches that
returned no group from those that returned a group.

| Operation | Record | Enum |
| --- | ---: | ---: |
| Variant payload | 0 | 6,123,066 |
| Record field | 34,822,769 | 0 |
| Structural value check | 15,874,054 | 560,313 |
| Empty array member | 0 | 360,186 |
| Member validation | 7,415,711 | 9,413,014 |
| Runtime value check | 20,982,852 | 54,184,227 |
| Variant construction | 0 | 9,413,014 |
| Variant match | 0 | 40,636,890 |
| Conversion | 0 | 0 |
| Total | 79,095,386 | 120,690,710 |
| Newly allocated nominal handles | 568,074 | 924,659 |

Runtime checks and matching alone account for 94,821,117 positive
lookups. The nine sites account for 199,786,096 of the 199,800,337
searches in the previous census. They need only 1,492,733 new handles.
Counts describe this compiler workload. They do not predict time saved.

## Ownership and validation

Each nominal handle now borrows the group from its immutable schema owner
when created. A null pointer identifies a record. An enum with no variants
still has a group. The handle already retains that owner. No external
table, reference cycle or extra allocation is required. Lookups that have
only a declaration ID still use the ordered table.

Guard handles need an owned base and never describe nominal types. The
two pointer fields share a union. Snapshot discovery and iterative release
only follow the base for guards. The release path also checks for a null
base during partial construction. Clang reported 64 bytes and alignment 8
for both layouts on this host. Work counters, value checks, budget charges,
bytecode and compiler output rules are unchanged.

The regression puts an uninhabited enum, an empty record and an inhabited
enum in one schema. It drops the caller's owner reference and changes the
original input table. Construction still distinguishes all three. Snapshot
eligibility and variant matching work after budget closure and final
release returns the budget to zero. The schema test and the full native
module suite under ASan and UBSan passed with leak detection disabled.

## Isolated screen

The prototype passed native modules. Two fresh pairs per compiler encoding
reversed order in round two. All eight outputs matched. With the same
frozen inputs as above, wall seconds changed as follows.

| Compiler | Baseline | Prototype |
| --- | --- | --- |
| v9 | 13.28 / 13.52 | 13.74 / 13.50 |
| v10 | 15.81 / 15.97 | 15.09 / 15.26 |

Typed CPU seconds fell from 15.77 / 15.92 to 15.04 / 15.22. Retired
instructions fell from 380.36 / 380.62 to 366.44 / 366.30 billion.
The first ordinary control moved by 0.46 seconds. The rebuilt product
requires a separate comparison.

## Rebuilt product

Full make check passed in 1,100 seconds against the 120 second target.
Unit took 700 seconds, bootstrap 98, functional 274, release smoke 11
and quick start 1. Unit and bootstrap overlap. The sanitizer run used
a separate build directory and overlapped the start of validation.
All timing comparisons ran separately from validation.

A second counting build recorded 1,506,974 searches including 935,917
positive results, identical in both typed runs. The intervening v9 build
again recorded zero. All three emitted the same reference artifact.
The totals reconcile exactly. Removing the nine handle-based searches
leaves 14,241 searches, including 11,258 positive results. Adding one
lookup per new nominal handle gives the observed totals. The reduction
is 99.25% of searches in this workload.

### Compiler

Four alternating pairs per encoding ran in fresh processes with no local
compile cache, warmups, replacements or exclusions. Every source and binary
pin was checked and all 16 outputs matched the v9 seed. Both encodings
compile the same source to v9. These measurements include loading and
verification. They do not measure writing v10 artifacts. Desktop activity
was uncontrolled.

Times are in seconds, peak resident memory in MiB and retired instructions
in billions. Change compares medians before rounding. Differences are new
minus old in run order. Delta uses the v10 minus v9 gap within each round.

| Measure | Before | After | Change | Differences |
| --- | ---: | ---: | ---: | --- |
| v9 wall | 13.64 | 13.70 | 0.40% | -0.42 / 0.15 / 0.27 / 0.10 |
| v9 cpu | 13.57 | 13.66 | 0.70% | -0.08 / 0.17 / 0.27 / 0.14 |
| v9 rss | 573.51 | 573.35 | -0.03% | 9.08 / -7.03 / -6.78 / -0.05 |
| v9 instructions | 318.47 | 319.26 | 0.25% | 0.72 / 0.67 / 0.76 / 1.05 |
| v10 wall | 16.27 | 15.54 | -4.52% | -0.57 / -0.58 / -1.02 / -0.60 |
| v10 cpu | 16.23 | 15.46 | -4.74% | -0.62 / -0.59 / -1.05 / -0.60 |
| v10 rss | 562.33 | 556.42 | -1.05% | -3.38 / -15.72 / 11.33 / -1.70 |
| v10 instructions | 380.59 | 367.14 | -3.53% | -13.53 / -13.43 / -13.73 / -12.83 |
| delta wall | 2.49 | 1.77 | -28.71% | -0.15 / -0.73 / -1.29 / -0.70 |
| delta cpu | 2.58 | 1.77 | -31.26% | -0.54 / -0.76 / -1.32 / -0.74 |

Typed wall and CPU times improved in all four pairs. The new typed wall
median was 13.39% above ordinary v9. The 28.71% reduction in the median
paired gap includes movement in the v9 control. The direct typed wall
improvement was 4.52%.

### Saved workloads

Three alternating pairs per encoding and workload produced all 24 expected
transcripts. The retention workload builds a tree. The short array runs
are sensitive to the timer's 0.01 second resolution.

| Measure | Before | After | Change |
| --- | ---: | ---: | ---: |
| v9/retention wall | 1.51 | 1.50 | -0.66% |
| v9/retention cpu | 1.50 | 1.49 | -0.67% |
| v9/retention rssMiB | 58.56 | 58.52 | -0.08% |
| v9/arrays wall | 0.53 | 0.54 | 1.89% |
| v9/arrays cpu | 0.52 | 0.53 | 1.92% |
| v9/arrays rssMiB | 24.89 | 25.48 | 2.39% |
| v10/retention wall | 1.86 | 1.77 | -4.84% |
| v10/retention cpu | 1.85 | 1.76 | -4.86% |
| v10/retention rssMiB | 58.63 | 58.64 | 0.03% |
| v10/arrays wall | 0.71 | 0.69 | -2.82% |
| v10/arrays cpu | 0.70 | 0.68 | -2.86% |
| v10/arrays rssMiB | 23.89 | 23.98 | 0.39% |

### Ordinary compiler recheck and decision

Six additional v9 pairs reversed the starting order and alternated thereafter.
All 12 outputs matched. Median wall time moved from 13.57 to 13.54 seconds
(-0.22%), CPU from 13.475 to 13.500 (+0.19%) and peak RSS from 573.68 to
573.88 MiB (+0.03%). Instruction medians rose 0.09%. The individual wall
differences were -0.01 / -0.32 / +0.52 / +0.17 / +0.41 / +0.21 seconds.
Four of six wall pairs and five CPU pairs were slower. The median paired
wall difference was +0.19 seconds. A small ordinary cost remains plausible
even though v9 never executed the changed searches.

Retain the change on the development branch. The typed improvement
repeated across all compiler pairs and both saved typed workloads.
Keep performance acceptance open. The delivery maintainer should check
ordinary compiler and array behaviour under controlled load before
integration and profile the remaining typed cost on this new baseline.

## Local evidence

| File under /tmp | SHA-256 |
| --- | --- |
| panack-typed-group-counts/report.json | 30fe0bc2076da85e6b18efd1a75bbb4c110f4dc06c1a5deb7e9b239b24b383ad |
| typed-group/schema.c | 79c0ba4167bce4ad66b00385c714455d2ee76d32a9a47acc97121ffd3dada790 |
| typed-group/pairs/report.json | 80d71d2729f750340021609aed6bbaeb22924c564e2f836551a306b3761ff52a |
| group-layout.txt | 5d9abb9fd807e561f4a4635b7ffd1b0621150664b758278fadd35be5b7d55a0e |
| group-sanitize.log | 1b6e5b6ee112597d2d660e620be92e41fe7f0c6c0c9d91ff409b07ea37b31560 |
| panack-group-full.log | ae954560e955412c8540c243139179d49bb0d855da92bccf3c1da3e80650da8a |
| panack-typed-postgroup-counts/report.json | 818300d222e96c758676bff846bf6523a5eccc364d2cf6fc7af52c4d829dd22e |
| panack-group-final/build.json | df492a31053e87c4fad07b462028b347e0f6e6a5a4b85d8ff4bc72d9e3bcea35 |
| panack-group-final/pairs/report.json | a8864f42a01906e8f1b47af996d870aa6f541d667b853b6c63e8f1a014810f8a |
| panack-group-final/saved-pairs/report.json | 27105e255e07b9e38561b53d0dbdc244206317283032e5c3493556cb0155d0b3 |
| panack-group-final/recheck/report.json | 094ad4cef37e14f7bd357674500d5eaa6332dde8491ff47322a9ff58b58e1092 |
