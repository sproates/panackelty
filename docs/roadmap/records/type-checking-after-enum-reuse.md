# Type checking after enum reuse

GI#789 and GI#263, 12 December 2026. This follows the
[nominal handle change](nominal-enum-handles.md) at 9ea6bd41. Each compiler
encoding compiles the same frozen source to the same v9 reference. The
workload measures execution of the compiler including loading and verification.

## Native profiles

Four five-second samples began about two seconds after launch. V9, v10,
v10 and v9 recorded 3,846, 3,854, 3,790 and 3,860 main-thread samples.
Every output matched. The typed windows showed these functions at the top
of the stack. They did not appear in either v9 summary, which omits counts
below five. The windows cover different parts of the build. Use these
observations to select counters, not to estimate whole-build savings.

| Function | First v10 | Second v10 |
| --- | ---: | ---: |
| structural_check | 78 | 72 |
| vm_schema_resolve | 62 | 72 |
| new_handle | 43 | 54 |
| vm_schema_handle_release | 38 | 37 |
| members_check | 32 | 35 |
| vm_schema_runtime_check_work | 31 | 33 |
| handle_equal_work | 20 | 26 |

## Full-build counts

The instrumented VM ran v10, v9 and v10. Both typed counts agreed exactly.
V9 recorded zero events. The table counts structural checks, visits to
schema nodes and visits to values including each root. Work also includes
nested comparisons. All structural checks matched on this workload.
The earlier empty-array optimisation bypasses structural checking for some
members, so these counts describe remaining checks only.

| Root | Checks | Schema visits | Value visits | Work |
| --- | ---: | ---: | ---: | ---: |
| Scalar | 29,220,496 | 29,220,496 | 29,220,496 | 58,440,992 |
| Empty scalar array | 609,667 | 1,219,334 | 609,667 | 1,829,001 |
| Populated scalar array | 641,335 | 1,282,670 | 5,623,494 | 6,906,164 |
| Empty array of non-generic nominal types | 4,045,975 | 8,091,950 | 4,045,975 | 12,137,925 |
| Populated array of non-generic nominal types | 4,903,238 | 9,806,476 | 9,806,476 | 24,516,190 |
| Other populated arrays | 1,487 | 4,461 | 12,281 | 21,569 |
| Maps and sets | 2,377,938 | 6,609,302 | 44,423,746 | 62,559,350 |
| Total | 41,800,136 | 56,234,689 | 93,742,135 | 166,411,191 |

Of 123,771,995 resolver requests, 41,992,523 core and 60,252,587
non-generic nominal requests already had a live handle. Only four core
and 120,580 such nominal requests lacked one. The remainder comprised
2,472,265 parameter, 7,503,369 collection and 11,430,667 other requests.
Separately, 91,459,481 handle comparisons started with identical pointers
and 160,075 with distinct pointers. Counters overlap and cannot be added
to estimate time saved.

## Isolated comparison

The first prototype returns a retained live core or non-generic nominal
handle directly inside the resolver after the ordinary validation. A
missing handle takes the original construction path. The second builds on
the first by returning early for identical pointers before touching the
comparison workspace, preserving the limit check and one unit of work.
Both passed native module tests.

Three rounds rotated the baseline, live-handle shortcut and combined
shortcut through all positions. The middle round reversed compiler
encoding order. All processes ran fresh without the local compile cache.
No warmups, exclusions or replacements were used. Times are seconds,
peak RSS is in MiB and retired instructions are in billions.

| Build | Compiler | Wall | CPU | Peak RSS | Instructions |
| --- | --- | --- | --- | --- | --- |
| Baseline | v9 | 13.43 / 13.64 / 13.81 | 13.39 / 13.62 / 13.73 | 573.77 / 573.64 / 558.81 | 318.99 / 318.88 / 319.00 |
| Baseline | v10 | 15.33 / 15.60 / 15.42 | 15.30 / 15.56 / 15.38 | 561.38 / 562.38 / 561.69 | 367.32 / 367.59 / 368.46 |
| Live | v9 | 14.17 / 13.47 / 13.70 | 13.74 / 13.42 / 13.66 | 575.98 / 573.05 / 573.08 | 318.28 / 318.22 / 318.27 |
| Live | v10 | 15.28 / 15.24 / 15.57 | 15.22 / 15.20 / 15.45 | 557.83 / 564.64 / 546.06 | 363.90 / 363.98 / 363.90 |
| Combined | v9 | 13.98 / 14.37 / 13.42 | 13.64 / 14.33 / 13.39 | 573.52 / 573.61 / 574.30 | 318.16 / 318.41 / 318.22 |
| Combined | v10 | 15.27 / 15.55 / 15.39 | 15.22 / 15.50 / 15.34 | 562.75 / 561.86 / 535.28 | 362.51 / 362.45 / 363.84 |

All 18 timed builds matched the reference. The live shortcut saved 0.05 and
0.36 seconds in two typed pairs but lost 0.15 seconds in the third. The
combined shortcut saved 0.06 / 0.05 / 0.03 seconds against baseline.
Its ordinary median rose from 13.64 to 13.98 seconds. The first two v9
controls also moved substantially despite recording no resolver work.
The lower instruction counts did not translate into a convincing time
saving. Leave both prototypes out. These small samples on an uncontrolled
desktop cannot establish a regression or isolate a code layout effect.

## Collection breakdown

A second instrumented build split the maps and sets by type and occupancy.
The same v10, v9, v10 sequence reproduced the totals exactly for checks,
schema visits, value visits and work. Resolver and equality counts agreed
too. All six instrumented outputs across the two builds matched the seed.

| Shape | Checks | Value visits | Work |
| --- | ---: | ---: | ---: |
| All sets | 526,209 | 19,482,528 | 20,534,946 |
| Of which populated sets of scalars | 306,434 | 19,262,753 | 19,875,621 |
| All maps | 1,851,729 | 24,941,218 | 42,024,404 |
| Of which populated maps with scalar keys and nominal values | 1,412,261 | 24,461,253 | 40,222,532 |

These two populated shapes account for 98.42% of map and set value visits
and 46.64% of all structural value visits. This measures traversal volume.
It cannot tell whether a value is repeatedly checked, how much time is
spent per visit or whether every nominal value is a non-generic record.

The original proposal was to compare a flat loop for scalar sets with
the current traversal, then measure the map case independently. Keep
the same schema preflight, key and value order, mismatch behaviour,
owner and type checks, and per-visit limits. A map can contain generic
types or variants. Do not infer a uniform stamp from the first entry.
Compare complete builds against the ordinary control and measure saved
workloads before considering any product change.

The two handle experiments left the VM unchanged. The [collection follow-up](#flat-traversal-experiment) below implements the next experiment.

## Local evidence

| File under /tmp | SHA-256 |
| --- | --- |
| panack-after-group-interior-samples/report.json | 35471348a5932826ab7bddb1bd05a4e1f266ea5205f980192290756e01c45a2b |
| panack-after-group-interior-sample-analysis.json | c1158bf0ad2f20a8863dd2830330d4ce4d87c0ef7ab35ce089d65c18ee991b4c |
| panack-typed-shapes-counts/schema.c | ada796f5c503f3ff030c5eeaa4ca4dc58d00c9a741ea79630b4a99e771c53fbf |
| panack-typed-shapes-counts/report.json | 385e06043ecb638a4657c5efc36847302bcc06722f8950d3093ffd98e9589d30 |
| panack-typed-mapshape-counts/schema.c | fffcd2181856492484d076f58a445f308cf32cd44882fca4437d78044a7513c5 |
| panack-typed-mapshape-counts/report.json | f145d647588f118238dd6c86fce1e72362f3a8998233203850a14f9ca6596cc7 |
| shape-leaf/schema.c | 0e8a3d1b757ca8deca8399de5ec7662b883bc0f53ea2f5ddf8ce9cea8b5102b6 |
| shape-both/schema.c | 441757bda4b33cca4da18fa1c63fc45f3b5a38a20d63f1317149c3ebaca13ecd |
| shape-both/pairs/report.json | 0f60cdd7e1d4d381a23fdb4767c150a6b93e5d430ae761bb75a2873197ecf572 |

## Flat traversal experiment

A follow-up on the same VM compared scalar sets alone, maps with scalar
keys and nominal values alone, and both together. The changes applied to
top-level checks after full schema preflight, root kind and map parity
checks. The general traversal still handled nested collections. The set
loop checked every scalar in order. The map loop checked each key before
the associated value, verified record or variant kind and used ordinary
handle equality for every stamp. Neither shortcut remembered a result
between calls or assumed that all values had the same type.

Each isolated build passed the native module suite. An additional local
C harness compared the original traversal and all three candidates on
synthetic inputs. It compared status, match flag and final work counter.
It used scalar sets, record maps and variant maps, both checking modes,
lengths zero through four, four substitution positions, eight possible
entries, five handle relationships and 19 starting work counts. Those
included null and Void entries, mismatched kinds, missing stamps,
different owners and generic arguments, odd lengths and near-limit
failures. All 273,600 comparisons agreed. Some inputs repeat, for example
when a substitution falls outside the logical length. This is a check of
the traversal itself, separate from public API and constructor tests.

### Timing

Four rounds placed each executable in each position once per encoding.
The encoding order alternated. Each cell used a fresh process, the same
checked compiler source and the v9 reference output. There were no warmups,
exclusions or replacements. These measurements include loading and
verification on a desktop with uncontrolled background activity.

The first four numeric columns report medians. Differences are candidate
minus baseline in each round. Times are in seconds, peak memory in MiB
and retired instructions in billions.

| Build | Compiler | Wall | CPU | Peak RSS | Instructions | Wall differences | CPU differences |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| before | v9 | 13.74 | 13.68 | 574.59 | 319.28 | 0.00 / 0.00 / 0.00 / 0.00 | 0.00 / 0.00 / 0.00 / 0.00 |
| before | v10 | 15.57 | 15.50 | 561.92 | 367.24 | 0.00 / 0.00 / 0.00 / 0.00 | 0.00 / 0.00 / 0.00 / 0.00 |
| set | v9 | 13.68 | 13.65 | 573.57 | 318.56 | 0.16 / 0.16 / -0.17 / -0.28 | -0.18 / 0.15 / -0.11 / -0.28 |
| set | v10 | 15.32 | 15.29 | 555.52 | 366.52 | -0.11 / -0.23 / -0.27 / -0.26 | -0.12 / -0.22 / -0.21 / -0.33 |
| map | v9 | 13.68 | 13.64 | 573.41 | 318.51 | 0.20 / 0.13 / -0.05 / -0.27 | -0.19 / 0.13 / 0.01 / -0.28 |
| map | v10 | 15.29 | 15.23 | 565.58 | 365.69 | 0.10 / -0.30 / -0.37 / -0.23 | 0.06 / -0.31 / -0.32 / -0.22 |
| both | v9 | 13.52 | 13.47 | 573.80 | 318.25 | 0.06 / -0.14 / 0.25 / -0.32 | -0.28 / -0.15 / -0.01 / -0.34 |
| both | v10 | 15.36 | 15.29 | 563.61 | 365.16 | -0.01 / -0.15 / -0.29 / -0.08 | -0.03 / -0.21 / -0.23 / -0.07 |

### Controlling for code layout

Separate executables can change unrelated code placement. A diagnostic
build selected the paths once at schema budget creation. The same binary
then ran all four modes in the same balanced plan. It passed native modules
with both paths enabled. These switches are absent from the product.

| Build | Compiler | Wall | CPU | Peak RSS | Instructions | Wall differences | CPU differences |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| before | v9 | 13.80 | 13.69 | 574.77 | 318.58 | 0.00 / 0.00 / 0.00 / 0.00 | 0.00 / 0.00 / 0.00 / 0.00 |
| before | v10 | 15.49 | 15.45 | 561.12 | 366.67 | 0.00 / 0.00 / 0.00 / 0.00 | 0.00 / 0.00 / 0.00 / 0.00 |
| set | v9 | 13.59 | 13.54 | 572.91 | 318.62 | -0.28 / -0.18 / -0.16 / -0.09 | 0.08 / -0.10 / -0.22 / -0.10 |
| set | v10 | 15.45 | 15.41 | 557.36 | 366.26 | -0.02 / 0.01 / -0.27 / 0.14 | -0.02 / -0.05 / -0.30 / 0.15 |
| map | v9 | 13.73 | 13.69 | 568.27 | 318.56 | -0.05 / -0.19 / -0.10 / 0.17 | 0.30 / -0.12 / -0.11 / 0.14 |
| map | v10 | 15.46 | 15.39 | 561.38 | 365.86 | 0.00 / -0.06 / -0.19 / 0.15 | 0.00 / -0.09 / -0.19 / 0.11 |
| both | v9 | 13.79 | 13.76 | 572.66 | 318.52 | 0.31 / -0.24 / 0.08 / -0.12 | 0.56 / -0.17 / 0.10 / -0.11 |
| both | v10 | 15.38 | 15.32 | 561.45 | 365.37 | -0.02 / -0.13 / -0.17 / -0.07 | -0.04 / -0.15 / -0.18 / -0.08 |

All 64 compiler outputs matched the reference. The set-only and map-only
timings were mixed in the single executable. Enabling both loops reduced
typed wall and CPU time in all eight rounds across the two experiments.
Median paired wall savings were 0.115 seconds with separate binaries
and 0.10 seconds in the single binary. These are small compared with
ordinary control variation. The two series remain separate.

### Collection-specific workloads

Two temporary Panackelty programs built 4,096 unique entries and passed
the same immutable collection to a typed length function 20,000 times.
Each checked the returned length every time. The set used Nat elements.
The map used Nat keys and a record with one Nat field. The timed command
ran the saved v10 program, including construction. This deliberately
amplifies validation cost and does not represent general application speed.

The typed project writer initially rejected fixture source paths outside
the checkout. Both sources compiled from build, were decoded from hex
and checked as v10 before timing. With four alternating pairs in the
single binary, set times changed from 0.22 / 0.21 / 0.21 / 0.22 seconds
to 0.14 in each run. Map times changed from 0.50 / 0.51 / 0.51 / 0.51
to 0.52 / 0.28 / 0.28 / 0.28. The slower first map observation remains
in the results. All 16 transcripts matched.

## Rebuilt product

The integrated version retains both loops without switches. Schema tests
now check the work boundary for a scalar set and a two-entry nominal map.
The tests include mismatches before a later limit, missing stamps, null
values, odd lengths and empty maps. The native module suite also passed
under AddressSanitizer and UndefinedBehaviorSanitizer with leak detection
disabled. Full make check passed in 1,100 seconds against the 120 second
target. Unit took 699 seconds, bootstrap 97, functional 274, release smoke
10 and quick start 2. Unit and bootstrap overlap. The separate sanitizer
build overlapped the start of validation. Final timing ran afterwards.

### Collection programs

Six alternating pairs for each saved program compared the original and
rebuilt VMs. All 24 transcripts matched. Every pair favoured the new VM,
though the last two map savings were much smaller. These timings include
program startup and construction as well as repeated argument checks.

| Workload | Original wall seconds | New wall seconds | Median change |
| --- | --- | --- | ---: |
| Set | 0.20 / 0.20 / 0.20 / 0.20 / 0.19 / 0.20 | 0.14 / 0.15 / 0.16 / 0.15 / 0.14 / 0.14 | -27.50% |
| Map | 0.48 / 0.47 / 0.50 / 0.57 / 0.48 / 0.51 | 0.28 / 0.28 / 0.28 / 0.28 / 0.45 / 0.47 | -42.86% |

### Compiler and saved controls

Four alternating pairs per encoding produced all 16 expected compiler
outputs. The change column compares medians before rounding. Differences
are new minus old within each round. Delta is v10 minus v9 within the
same round. Units match the prototype series above.

| Measure | Before | After | Change | Differences |
| --- | ---: | ---: | ---: | --- |
| v9 wall | 13.56 | 13.55 | -0.04% | -0.41 / 0.01 / 0.01 / -0.02 |
| v9 cpu | 13.52 | 13.52 | 0.00% | -0.01 / -0.01 / 0.02 / -0.02 |
| v9 rss | 573.21 | 574.08 | 0.15% | 17.09 / 1.58 / 0.50 / -7.03 |
| v9 instructions | 318.76 | 318.47 | -0.09% | -0.70 / -0.07 / -0.52 / 0.02 |
| v10 wall | 15.48 | 15.43 | -0.32% | 0.04 / -0.15 / -0.08 / -0.07 |
| v10 cpu | 15.43 | 15.39 | -0.29% | 0.04 / -0.06 / -0.07 / -0.06 |
| v10 rss | 553.80 | 553.10 | -0.13% | 12.11 / 7.52 / -18.20 / 0.45 |
| v10 instructions | 367.67 | 365.52 | -0.58% | -2.26 / -2.00 / -2.39 / -1.44 |
| delta wall | 1.91 | 1.87 | -1.84% | 0.45 / -0.16 / -0.09 / -0.05 |
| delta cpu | 1.88 | 1.87 | -0.80% | 0.05 / -0.05 / -0.09 / -0.04 |

Three alternating pairs per saved workload and encoding produced all
24 expected transcripts. The retention workload builds a tree.

| Measure | Before | After | Change |
| --- | ---: | ---: | ---: |
| v9/retention wall | 1.53 | 1.54 | 0.65% |
| v9/retention cpu | 1.52 | 1.53 | 0.66% |
| v9/retention rssMiB | 58.55 | 58.56 | 0.03% |
| v9/arrays wall | 0.52 | 0.53 | 1.92% |
| v9/arrays cpu | 0.51 | 0.52 | 1.96% |
| v9/arrays rssMiB | 24.94 | 24.92 | -0.06% |
| v10/retention wall | 1.81 | 1.79 | -1.10% |
| v10/retention cpu | 1.80 | 1.78 | -1.11% |
| v10/retention rssMiB | 58.59 | 58.63 | 0.05% |
| v10/arrays wall | 0.70 | 0.69 | -1.43% |
| v10/arrays cpu | 0.69 | 0.68 | -1.45% |
| v10/arrays rssMiB | 23.94 | 23.91 | -0.13% |

### Decision

Retain the loops for development because the collection-specific programs
improved consistently. The compiler benefit is small. The typed wall
median was 13.80% above v9 in this series. Both v9 saved workloads took
0.01 seconds longer at the median. Process memory varied in both directions.
The delivery maintainer should recheck ordinary workloads under controlled
load before acceptance. The next compiler investigation should measure
where the remaining roughly 47 billion extra instructions arise across
complete builds before adding more special cases.

### Additional local evidence

| File under /tmp | SHA-256 |
| --- | --- |
| flat-set/schema.c | e124ff0a3fb3f3daf40813cf0131be2a12d5779ef97e9377deb97f94f89ca787 |
| flat-map/schema.c | 5ae3e9ed9fda52c147e704aaf87075e2639af1f42b98da2b2554ce99cd94d8e1 |
| flat-both/schema.c | 6212921edbd64a2c52d185267e414ddfc74a8167ee56e9f78361aab521be5ce2 |
| flat-diff.c | cbb9b4a0a7ed68ca34661f0f2908b55232cd104df1ac4069a94c11ae726a90cf |
| flat-both/pairs/report.json | 20832799b250c344129687ce37eb24d8970dda2df3775b466dd30f2172b85477 |
| flat-toggle/schema.c | 531b8d350755242beb5039495ddb2ff4ecc5ba89f66ef0a97374468763e2917f |
| flat-toggle/pairs/report.json | ee143f5bab33fc18426c6ee49e59231cb79cd65729d0c1bfe6f400147c644d1b |
| flat-work.cjs | ba15f5c93aab09aee145e22cffaaf02e0f59b0b97049891031582c1cc8f434d6 |
| flat-work/report.json | b1dc853a4490f51a49d49c953e49f88ca657dff477f18a7dccff8356c334f955 |
| flat-work/final.json | 121efd296a65ed02d7e8f60784714c7d11a1537ae144b158865505a652d91d00 |
| flat-sanitize.log | 1b6e5b6ee112597d2d660e620be92e41fe7f0c6c0c9d91ff409b07ea37b31560 |
| panack-flat-full.log | 64226b462b3195dff4ac682fd58f7e8cf7ed4c204e4c1682e63894f44a5f347e |
| panack-flat-final/build.json | da1c1f174820297292bdf2dc64b0ed9f9e42468470ea6f204f382c8267e97712 |
| panack-flat-final/pairs/report.json | a81cfef5b94e26def93417cb0821fa1c4e711b982616dea329d3f6216a8ffde0 |
| panack-flat-final/saved-pairs/report.json | 764274edc24c9c672da57c0b024f2b0cce54ef456c55f6ced763ef246529ac5b |
