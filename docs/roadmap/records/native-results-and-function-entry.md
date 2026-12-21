# Native result names and function entry

GI#789 and GI#263, 12 December 2026. This follows the
[whole-build attribution](typed-instruction-attribution.md). The baseline
is the validated flat collection runtime at 7a7bea18, still current at
ec1afae7. The workload uses v9 and v10 encodings of the same compiler to
compile the same frozen source to the same v9 seed.

## Changes under test

The native result classifier compares the initial byte before calling
strcmp. Exact equality with one of the same six names is still required
and the operation IDs remain unchanged. No extra metadata is stored.
The previous census found that only 14,104 of 151,045,204 candidate
comparisons needed the full string after this check.

During function entry, the schema owner has already validated signature
indices, parameter ranges, binder scope and the result expression.
Call creation checks the budget, function ID, generic count and argument
owners before retaining the arguments. It now uses the same internal
resolver as the public API after those checks. The fresh call is private
and zero-initialised. Its result slot cannot supply a previously resolved
result. The ordinary resolution API retains validation and completed calls
still reuse a retained result where possible.

The resolver still checks individual type parameters, resolves compound
dependencies in order and accounts for each handle. No generic argument
or value check is skipped. The shared slot is published only after all
parameters and the result resolve. Partial construction still releases
the owned prefix. The change adds no new cache, allocation, budget charge
or bytecode version.

## Single executable

One isolated diagnostic build selected the name filter at startup and
the entry path at budget creation. Neither switch ships in the product.
Native modules passed with both enabled. Four rounds placed each mode in
each position once per encoding, reversing encoding order on alternate
rounds. All 32 outputs matched. The modes are the original behaviour,
name filter alone, entry change alone and both together.

For both tables below, numeric columns are medians. Wall and CPU times
are seconds, peak RSS is in MiB and instructions are in billions.
Differences are new minus original in round order. Each run used a fresh
process without a local compile cache. No warmups or results were omitted.
Desktop activity was uncontrolled. The series are kept separate.

| Mode | Compiler | Wall | CPU | Peak RSS | Instructions | Wall differences | CPU differences |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| before | v9 | 13.61 | 13.57 | 561.64 | 319.19 | 0.00 / 0.00 / 0.00 / 0.00 | 0.00 / 0.00 / 0.00 / 0.00 |
| before | v10 | 15.43 | 15.37 | 544.55 | 366.89 | 0.00 / 0.00 / 0.00 / 0.00 | 0.00 / 0.00 / 0.00 / 0.00 |
| name | v9 | 13.66 | 13.59 | 556.78 | 318.72 | -0.09 / 0.08 / 0.01 / 0.02 | 0.20 / 0.06 / 0.01 / -0.16 |
| name | v10 | 15.14 | 15.07 | 548.13 | 360.35 | -0.38 / -0.46 / -0.24 / 0.00 | -0.41 / -0.42 / -0.23 / -0.06 |
| entry | v9 | 13.75 | 13.69 | 558.51 | 319.06 | -0.06 / 0.22 / 0.18 / -0.08 | 0.26 / 0.22 / 0.16 / -0.10 |
| entry | v10 | 15.39 | 15.35 | 558.37 | 365.25 | -0.16 / 0.05 / -0.12 / 0.68 | -0.19 / 0.08 / -0.09 / 0.68 |
| both | v9 | 13.59 | 13.53 | 570.29 | 318.64 | -0.11 / 0.08 / -0.12 / 0.00 | 0.13 / 0.03 / -0.12 / -0.01 |
| both | v10 | 15.04 | 15.00 | 560.38 | 359.02 | -0.51 / -0.42 / -0.35 / -0.24 | -0.50 / -0.39 / -0.32 / -0.22 |

Compared with the name filter alone, adding the entry path changed typed
wall time by -0.13 / +0.04 / -0.11 / -0.24 seconds. Peak RSS was higher
in all four pairs by 49.05 / 0.16 / 1.13 / 10.41 MiB. The entry path
alone had mixed timing results. Both together improved typed wall and
CPU times in every round relative to the original path.

## Ordinary builds

The unmodified executable, filter-only build and combined build then
rotated through each position in three rounds without diagnostic switches.
Both candidate builds passed the schema selection. A stale executable
pin stopped the first harness before any measurement. The corrected run
pinned the saved baseline separately. The analyser matched /tmp and
/private/tmp paths to the same pinned files. All 18 outputs matched.

| Build | Compiler | Wall | CPU | Peak RSS | Instructions | Wall differences | CPU differences |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| before | v9 | 13.70 | 13.52 | 568.00 | 318.41 | 0.00 / 0.00 / 0.00 | 0.00 / 0.00 / 0.00 |
| before | v10 | 15.38 | 15.29 | 548.58 | 365.49 | 0.00 / 0.00 / 0.00 | 0.00 / 0.00 / 0.00 |
| name | v9 | 13.69 | 13.56 | 573.67 | 318.31 | -0.22 / -0.10 / 0.31 | -0.20 / -0.07 / 0.32 |
| name | v10 | 15.15 | 15.06 | 561.70 | 359.74 | -0.14 / -0.45 / -0.53 | -0.19 / -0.40 / -0.52 |
| both | v9 | 13.76 | 13.64 | 556.44 | 318.68 | -0.06 / 0.06 / 0.25 | -0.11 / 0.09 / 0.21 |
| both | v10 | 15.04 | 15.00 | 561.70 | 359.00 | -0.25 / -0.36 / -0.65 | -0.25 / -0.32 / -0.63 |

Adding the entry path to the filter changed typed wall time by
-0.11 / +0.09 / -0.12 seconds. Its incremental benefit is smaller and
less consistent than the classifier gain. The two candidates had the
same median typed peak RSS to two decimals. Both were above the original.
The follow-up compares the exact validated executable against the baseline.

## Product validation

The native tests cover all six operation IDs, null and empty input,
every proper prefix, single-byte substitutions at every position and
an extra suffix. The typed native results suite exercised malformed
results, saved programs, canonical identity, ownership and allocation
rollback. Generic execution, signature rejection, shared-call charge
boundaries and partial construction checks passed. The native modules
also passed under ASan and UBSan with leak detection disabled.

Full make check passed in 1,105 seconds against the 120 second target.
Unit took 702 seconds, bootstrap 97, functional 275, release smoke 11 and
quick start 1. Unit and bootstrap overlap. A separate sanitizer build
overlapped the start of validation. Timing ran after validation. The
validated VM matched the ordinary combined binary byte for byte.

### Compiler

Four alternating pairs per compiler encoding emitted all 16 expected
outputs. Differences are new minus old for each round. Delta is the
v10 minus v9 gap within the round. The change column compares medians
before rounding. Units match the earlier tables.

| Measure | Before | After | Change | Differences |
| --- | ---: | ---: | ---: | --- |
| v9 wall | 13.64 | 13.59 | -0.40% | -0.14 / -0.04 / 0.07 / -0.34 |
| v9 cpu | 13.59 | 13.55 | -0.26% | -0.12 / -0.02 / 0.06 / -0.29 |
| v9 rss | 556.59 | 573.08 | 2.96% | 19.11 / 16.38 / -0.80 / 0.03 |
| v9 instructions | 318.60 | 318.56 | -0.02% | 0.39 / 0.04 / -0.26 / -0.23 |
| v10 wall | 15.42 | 15.22 | -1.26% | -0.19 / -0.32 / 0.00 / -0.30 |
| v10 cpu | 15.38 | 15.13 | -1.63% | -0.27 / -0.33 / -0.07 / -0.32 |
| v10 rss | 560.31 | 547.88 | -2.22% | -25.70 / -10.17 / -14.69 / 12.14 |
| v10 instructions | 365.43 | 359.01 | -1.76% | -5.96 / -7.11 / -6.07 / -6.72 |
| delta wall | 1.77 | 1.61 | -9.30% | -0.05 / -0.28 / -0.07 / 0.04 |
| delta cpu | 1.80 | 1.56 | -12.81% | -0.15 / -0.31 / -0.13 / -0.03 |

Typed wall time improved in three pairs and tied in one. CPU time and
retired instructions fell in all four typed pairs. The new typed wall
median was 12.03% above v9. The reported 9.30% reduction in the paired
gap is distinct from the 1.26% reduction in typed compiler wall time.

### Saved controls

Three alternating pairs per encoding and workload produced all 24
expected transcripts. The retention workload constructs a tree.

| Measure | Before | After | Change |
| --- | ---: | ---: | ---: |
| v9/retention wall | 1.53 | 1.53 | 0.00% |
| v9/retention cpu | 1.52 | 1.53 | 0.66% |
| v9/retention rssMiB | 58.56 | 58.56 | 0.00% |
| v9/arrays wall | 0.54 | 0.53 | -1.85% |
| v9/arrays cpu | 0.53 | 0.52 | -1.89% |
| v9/arrays rssMiB | 24.95 | 24.94 | -0.06% |
| v10/retention wall | 1.80 | 1.76 | -2.22% |
| v10/retention cpu | 1.79 | 1.75 | -2.23% |
| v10/retention rssMiB | 58.64 | 58.61 | -0.05% |
| v10/arrays wall | 0.69 | 0.69 | 0.00% |
| v10/arrays cpu | 0.68 | 0.68 | 0.00% |
| v10/arrays rssMiB | 23.97 | 27.64 | 15.32% |

### Memory rechecks and disposition

The first product comparison showed a 16.49 MiB increase in v9 compiler
median peak RSS and a 3.67 MiB increase for the saved typed array workload.
Two additional series reversed the starting order and alternated thereafter.
All outputs matched. Keep the results separate.

* Twelve typed array pairs gave peak medians of 23.93 and 23.95 MiB.
  Ranges were 23.89–27.45 and 23.89–27.92 MiB. Wall medians were 0.68
  and 0.66 seconds. CPU medians were 0.67 and 0.65 seconds.
* Six v9 compiler pairs gave peak medians of 573.51 and 566.54 MiB
  (-1.22%). The individual differences were +0.58 / -1.05 / +3.91 /
  +18.25 / -18.45 / -16.81 MiB. Wall medians were 13.560 and 13.455
  seconds (-0.77%). CPU medians were 13.515 and 13.405 (-0.81%).

Neither increase repeated at the initial magnitude. The variation is
large enough that a small regression cannot be excluded. Retain both
changes for development. The entry change improved on the filter alone
in five of seven typed comparisons and keeps one resolution implementation.
The filter has stronger evidence individually. Before acceptance, the
delivery maintainer should repeat ordinary and typed memory measurements
under controlled load and compare the remaining typed overhead with the
agreed baseline. The next investigation should isolate the cost of argument
checks and fresh signature resolution without weakening either contract.

## Local evidence

| File under /tmp | SHA-256 |
| --- | --- |
| entry-toggle/schema.c | b4eb49a83bb246bcd15f4c77c1286a795add865a4a182c39f3a85b92a58f341b |
| entry-toggle/typed_native.c | 6766b63e7bf670882dfaa7704d70f88f055b7a3692fbb98f8dcb223eddde9d7f |
| entry-toggle/pairs/report.json | e9953472c2aac887edab15548f00c5f278e0dbf428a89b76fdb3304d7fed717e |
| entry-actual/build.json | 03e398e4b920b2cce9b8a7b44cc5195df24fe8e2758c82f0d007fdde0a6acb1a |
| entry-actual/pairs/report.json | d61c794947b82324f568fe7f51d84c8243fdce77ff26f7e070df3ce989058e5c |
| entry-sanitize.log | 1b6e5b6ee112597d2d660e620be92e41fe7f0c6c0c9d91ff409b07ea37b31560 |
| panack-entry-full.log | 3079ddadb2478fb10c9161e85be538f79ad02465f4a6b6395248c45a82a1894d |
| panack-entry-final/build.json | 45c5c1d3f16c2ee622d33306c27fec91958242a7a1201d4079b1853f792853d3 |
| panack-entry-final/pairs/report.json | 96368d6922029552f20bdfc543352fc5f80c476014cefde556aafb662938ad6e |
| panack-entry-final/saved-pairs/report.json | ed4b109d61dc2fd031054f14a80a9a7a253405ef2a4f05e94a330ebc71de4d34 |
| panack-entry-final/arrays-recheck/report.json | 6779fb7ca6ee5cf76f622990ec62b49391d384d217bd716c0490d2521f8c8621 |
| panack-entry-final/recheck/report.json | 7acb30e54c6902b6349a47ee656a8905ff3be81d21ce1921526132373bb30add |
