# Scalar record checks and temporary type handles

GI#789 and GI#263, 13 December 2026. The baseline at 62415f68 is the
validated VM from 746d5e58. **Keep the baseline.** Combining two scalar
shortcuts saved instructions in every ordinary typed compiler pair.
Elapsed time improved in five of eight pairs and typed peak memory rose
in seven. The saved workloads showed no median elapsed time benefit.

## Question

The [instruction profile](typed-instruction-attribution.md) attributed
about seven billion native instructions to resolving, checking and
releasing scalar fields. The [earlier borrowing trial](member-contract-resolution-trial.md)
left structural checking unchanged. This experiment separates the cost
of temporary references from the cost of setting up traversal for one
scalar. It tests both changes together on record fields only.

## Counted work

An isolated build classified each record field visited by members_check
and counted handle allocations inside vm_schema_record_field, including
dependencies. It excluded variant payloads, allocation of the record
value itself and type resolution outside that call. Two typed builds
gave identical counters. An intervening v9 build never entered the
instrumented record path. No timings from this build are used.

| Field shape | Visits | Resolver calls | Collection allocations | Nominal allocations |
| --- | ---: | ---: | ---: | ---: |
| Scalar with a live handle | 26,534,347 | 26,534,347 | 0 | 0 |
| Non-generic nominal | 4,768,757 | 4,768,757 | 0 | 0 |
| Applied nominal | 909,452 | 909,452 | 0 | 0 |
| Empty array | 8,540,825 | 1,407,807 | 0 | 0 |
| Populated scalar array | 145,218 | 145,218 | 3,428 | 0 |
| Populated array with uniform non-generic nominal type | 944,292 | 944,292 | 690,244 | 0 |
| Other collections | 112,532 | 112,532 | 13,399 | 7,426 |
| Total | 41,955,423 | 34,822,405 | 707,071 | 7,426 |

Every scalar field found an existing handle. Removing the temporary
reference saves lookup and reference-count work, with no allocation
saving on this workload. The existing [empty-array path](empty-array-member-specialisation.md)
avoided 7,133,018 resolver calls for record fields.

## Method

Every compiler run used a fresh process, the same frozen source and
the same output encoding. The executable path and output path stayed
fixed within each series. The runner verified inputs and executable
hashes and checked output against the reference v9 seed byte for byte.
No local compile cache, warmup or exclusion was used. Desktop load was
uncontrolled. The [layout study](schema-code-layout.md) illustrates
why timings from separate binaries need a v9 control.

Tables show medians in seconds for wall and CPU time, MiB for peak RSS
and billions for instructions and cycles. Changes are candidate minus
baseline in round order. A median of paired changes can differ from
a difference of medians.

### One executable, four modes

A temporary switch at schema budget creation selected the mode.
Each mode occupied each position once in four typed rounds.

- Base kept the ordinary resolver and structural traversal.
- Live used an existing, unsaturated scalar handle during the check
  without a temporary retain and release.
- Direct kept resolution and release and replaced structural traversal
  with the existing scalar predicate and the two ordered work charges.
- Both combined the shortcuts on eligible live handles.

The combined candidate required an open owner, checked arity, a
non-generic record, a non-null value and a non-Void core expression.
It preserved the failing work increment, continued checking later
fields after a mismatch and left other cases on the ordinary path.
No borrowed handle escaped. All modes and the separate candidate
passed the native schema selection, including work boundary tests.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v10 | base | 15.230 | 14.900 | 565.367 | 359.900 | 65.126 | — | — |
| v10 | live | 15.020 | 14.680 | 551.563 | 356.120 | 64.307 | -0.09 / -0.16 / -0.33 / -0.05 | -0.08 / -0.25 / -0.33 / -0.06 |
| v10 | both | 14.885 | 14.575 | 562.883 | 353.979 | 63.925 | -0.20 / -0.22 / -0.37 / -0.32 | -0.12 / -0.42 / -0.32 / -0.29 |
| v10 | direct | 15.285 | 14.945 | 563.367 | 357.834 | 65.448 | 0.25 / 0.02 / 0.13 / 0.08 | 0.33 / -0.06 / 0.15 / 0.09 |

Paired median wall changes were -0.125 s for live, +0.105 s for direct
and -0.270 s for both. Combining the shortcuts reduced instructions
by a paired median of 5.922 billion. The diagnostic switch affects
code generation, so these figures cannot predict the integrated gain.

### Ordinary builds

The baseline and combined candidate ran in four rounds per encoding.
The second series reversed which VM ran first in each pair. Neither
executable contained a diagnostic switch.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | base | 14.040 | 13.705 | 557.070 | 318.676 | 59.206 | — | — |
| v9 | candidate | 13.950 | 13.660 | 562.219 | 318.812 | 59.134 | -0.06 / 0.00 / -0.32 / 0.03 | -0.09 / 0.04 / -0.22 / 0.11 |
| v10 | base | 15.245 | 14.975 | 562.508 | 358.901 | 64.718 | — | — |
| v10 | candidate | 15.280 | 14.955 | 562.328 | 353.490 | 64.675 | -0.05 / -0.06 / 0.08 / 0.26 | -0.05 / -0.13 / 0.07 / 0.20 |

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | candidate | 14.150 | 13.840 | 573.500 | 318.465 | 59.670 | 0.54 / -0.03 / 0.20 / 0.19 | 0.56 / -0.15 / 0.11 / 0.21 |
| v9 | base | 13.955 | 13.680 | 563.938 | 318.614 | 58.910 | — | — |
| v10 | candidate | 15.175 | 14.850 | 562.852 | 353.746 | 64.067 | -0.31 / 0.15 / -0.14 / -0.44 | -0.29 / 0.00 / -0.21 / -0.34 |
| v10 | base | 15.330 | 15.060 | 561.609 | 359.056 | 64.919 | — | — |

The first series split typed wall and CPU wins evenly. The paired
median wall change was +0.015 s. Reversing the order gave a paired
median of -0.225 s for typed compilation but +0.195 s for v9.
The typed paired instruction reductions were 5.486 and 5.223 billion.
Peak RSS rose in three typed pairs in the first series and all four
in the second. These variations do not establish an allocation cause.

### Saved workloads

Four alternating pairs per workload and encoding used pinned bytecode
and exact transcript checks. All numeric summary columns below are
medians of paired changes.

| Compiler | Workload | Wall | CPU | RSS | Instructions | Wall changes |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| v9 | retention | 0.030 | 0.000 | 0.000 | -0.084 | -0.03 / -0.12 / 0.12 / 0.09 |
| v9 | arrays | 0.025 | 0.000 | -0.133 | 0.001 | -0.08 / 0.07 / 0.00 / 0.05 |
| v10 | retention | 0.020 | 0.015 | 0.039 | 0.044 | 0.09 / 0.17 / -0.06 / -0.05 |
| v10 | arrays | 0.015 | 0.015 | -0.117 | 0.136 | 0.00 / -0.21 / 0.08 / 0.03 |

## Decision and next test

All 51 compiler outputs and 32 saved transcripts matched. The trial
stayed outside the repository. No product, build, test harness or seed
change was made. Full project validation was not run for this rejected
trial. Performance and memory acceptance remain open.

Populated arrays with a uniform non-generic nominal type accounted for
690,244 of 714,497 temporary handle allocations during record field
resolution (96.6%). This is a share of allocations in that narrow
operation, not a share of compiler time. Next measure whether checking
the existing representative element against its live nominal type
can avoid creating a temporary array handle. Preserve the budget,
reference limits, work accounting, owner identity and all mismatch
results. Keep the ordinary path whenever these conditions cannot be
proved. Compare both compiler encodings and saved programs before
considering retention.

## Local evidence

The timing analyser initially tried to pair the independent counter
runs against a baseline row. The corrected verifier checks their
artifacts without computing timings. No run was repeated or discarded.

SHA-256 values identify temporary files under record-fields.

| File | SHA-256 |
| --- | --- |
| candidate.c | 682d538aa6e20d01fd1d51542d014666fc73fc28ec2d06e6d29e8ed4951b9395 |
| trial.c | ffbcccee15955571a79f3ac55d34934a3ef457ed4cf11cdbd45a20cb1a3780ca |
| counts.c | 3f5f50178eeee2f361873584cd9280a853462059bd5c8a61ea5df3745b2e6de3 |
| build.cjs | b845d4d76b73c0c9dbb95ce3a1857e3cd37d8c50dc0605f62fb9cd59743064d6 |
| verify.cjs | dae3200adee86754aa44060b666e02fbeb0a91793c32cd9a7f94e91ab4a4f548 |
| modes/report.json | 724a51a9a121744e89768ca8bb4ee68d021018d4d10ef47fc6f3be4dd7bebf9c |
| ordinary/report.json | 3e4261bc47b9bafc0db073ab7a3b7b977a93cceabd7f226088e83eed82ceddd4 |
| reverse/report.json | 335f5b724743f150879cd058f418b7f1fb7495dcb71f6bc683b50923c06abf92 |
| saved-pairs/report.json | 8cfbc70acd46282fce1748246dfc2d7396eecd4ef86abd8ffcee28d8e16de792 |
| census/report.json | fcd501cb17b3443e5000d0065cf2bc309d21e4e9a185d9fde321f7406546851f |
