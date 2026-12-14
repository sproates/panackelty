# Where typed compiler execution spends extra time

GI#789 and GI#263, 12 December 2026. The baseline is the
[packed named-value runtime](packed-named-value-storage.md) at e0c8cb39.
The two compiler encodings run on the same VM against the same frozen source
and both emit the v9 seed. This isolates the cost of running the typed compiler
from the cost of writing v10 output. It includes loading and verification.

The [product comparison](#product-comparison) supersedes the preliminary
decision below. Direct function lookup is retained on the development branch.
The other experiments remain isolated.

## Function entry

Four five-second interior profiles starting about two seconds after launch
showed call creation and member checks in both typed windows. V9, v10, v10
and v9 produced 3,841, 3,876, 3,799 and 3,838 main-thread samples. Sampling
covers different parts of the build in each format. We used it to choose
what to count across complete builds.

Two separate instrumented builds each ran v10, v9 and v10. The typed counts
repeated exactly. V9 recorded zero events in these paths. All six outputs and
the four profiled outputs matched the seed byte for byte.

| Call creation | Non-generic | Generic |
| --- | ---: | ---: |
| Requests | 15,265,322 | 23,501 |
| Binary search iterations | 159,370,311 | 258,329 |
| Function ID matched table position | 15,265,322 | 23,501 |
| Existing environment reused | 4,291,169 | 0 |
| New environment | 10,974,153 | 23,501 |

The second build inspected each slot immediately before resolving it.
For non-generic calls, 23,447,428 of 24,320,466 parameters and 9,490,365 of
10,974,153 results already had a live core, nominal or closed compound handle.
The resolver already shares these handles. A quicker route to them can save
lookup work. It cannot remove 32.9 million allocations.

The first prototype checks whether the requested function ID matches the
entry at that position, falling back to binary search for sparse tables.
The second also retains live handles directly during construction, using
ordinary resolution on misses and failed retains. Both preserve argument
and result checks. Neither changes the owner lifetime or adds a cache.

Both prototypes passed native module checks. The combined build initially
hit the zero-grace TCP completion assertion. That fixture uses an untyped
program. The unchanged baseline and combined binaries then passed both
the network selection and the complete native suite. The original failure
remains unexplained.

## Timed comparison

The preliminary lookup experiment used two alternating pairs per encoding.
The independent three-way comparison rotates baseline, direct lookup and
combined through all three positions, reversing encoding order in round two.
Each run starts a fresh process without the local compile cache. Every run
must emit the same v9 seed. Desktop activity was uncontrolled. These small
series describe this machine and workload. No measurements are pooled.

All 26 timed builds matched the v9 seed. In the preliminary pairs, the
v10 minus v9 wall gap changed from 2.70 and 3.02 seconds to 2.49 and 2.49.
The three-way series below reports each round separately. Time is in seconds,
peak resident memory in MiB and retired instructions in billions.

| Build | Format | Wall | CPU | Peak RSS | Instructions |
| --- | --- | --- | --- | --- | --- |
| Baseline | v9 | 13.72 / 13.81 / 13.93 | 13.66 / 13.69 / 13.88 | 565.48 / 556.55 / 574.63 | 319.41 / 318.20 / 318.37 |
| Baseline | v10 | 16.81 / 16.80 / 16.64 | 16.67 / 16.73 / 16.60 | 545.47 / 561.84 / 561.58 | 382.99 / 381.98 / 382.94 |
| Direct | v9 | 13.43 / 13.53 / 13.76 | 13.40 / 13.50 / 13.71 | 577.78 / 573.42 / 573.50 | 318.53 / 318.66 / 318.57 |
| Direct | v10 | 16.10 / 16.12 / 16.08 | 16.06 / 16.08 / 16.05 | 562.36 / 561.88 / 562.94 | 380.39 / 380.75 / 380.40 |
| Combined | v9 | 14.23 / 13.56 / 13.66 | 13.72 / 13.52 / 13.62 | 567.83 / 573.38 / 574.02 | 320.35 / 318.45 / 320.29 |
| Combined | v10 | 16.16 / 16.36 / 15.99 | 16.12 / 16.24 / 15.88 | 561.66 / 561.42 / 562.19 | 378.31 / 377.89 / 378.31 |

## Decision

Direct lookup reduced median typed time from 16.80s to 16.10s. The v9
control also moved from 13.81s to 13.53s despite never using this path.
Subtracting each binary's own v9 time gives a more useful comparison.

| Round | Baseline gap | Direct gap | Reduction | Combined gap |
| --- | ---: | ---: | ---: | ---: |
| 1 | 3.09s | 2.67s | 0.42s | 1.93s |
| 2 | 2.99s | 2.59s | 0.40s | 2.80s |
| 3 | 2.71s | 2.32s | 0.39s | 2.33s |

The direct lookup is the stronger candidate for product validation. Its
median paired gap shrank by 13.4%. V9 median peak RSS rose from 565.48
to 573.50 MiB in this series. The preliminary pairs had mixed directions.
The memory effect and the contribution from binary layout remain uncertain.

The combined shortcut reduced instructions but took 16.16s at the typed
median. Its first gap also benefited from a slower v9 control. Leave it out.
The next substantial target is the 10,974,153 fresh non-generic environments.
Measure how often the same function is called again after its last environment
is released before considering any change to the current weak sharing policy.
Any reuse must preserve budget, lifetime and value checking.

Both prototypes remain isolated. The shipped behaviour and the development
runtime at e0c8cb39 are unchanged. Performance acceptance remains open.

## Rebuilding after final release

A separate counting VM ran v10, v9 and v10 against the frozen source.
Both typed runs produced the same counts, v9 recorded zero and every output
matched the seed. One owner supplied every observed non-generic contract.
Requests split exactly into live hits and fresh builds. Each fresh build
had one final release.

| Other fresh non-generic builds since the same function's final release | Builds |
| --- | ---: |
| First use | 444 |
| 0 | 3,256,269 |
| 1–3 | 2,175,468 |
| 4–15 | 2,595,374 |
| 16–63 | 1,669,044 |
| 64–255 | 826,596 |
| 256 or more | 450,958 |

In 8,027,111 builds (73.15%), at most 15 other builds intervened.
In 8,679,449 builds all parameter and result handles were already live
before resolving the first slot. The two groups overlap in 6,641,493 builds.
A short interval alone says nothing about whether those handles survived
continuously. A released environment cannot safely supply its old pointers.

The next experiment reuses only empty storage. Each budget reserves 16 blocks
of 80 bytes on this host, separate from the 64 KiB scratch workspace.
Calls with no generic arguments and at most four parameters fit a block.
Every call still incurs its original logical charge and resolves every slot.
Final release clears the weak entry and releases all handles and the owner.
The next allocation clears the type slots before use. Larger calls, generic
calls and overflow use the heap. The extra 1,280 bytes per budget and the
change in allocation failure sites need consideration before adoption.

A separate instrumented copy recorded 8,982,124 block allocations and
matching releases in each typed build (81.85% of fresh non-generic calls).
Another 1,272,311 found all blocks busy and 719,718 were too large.
The intervening v9 build recorded zero. All three outputs matched the seed.

The isolated VM passed the native module suite. Eight fresh processes
compared direct lookup with and without the blocks, reversing both format
and VM order in round two. The source, binaries and output were checked
for every run. Units match the table above.

| Build | Format | Wall | CPU | Peak RSS | Instructions |
| --- | --- | --- | --- | --- | --- |
| Direct | v9 | 13.55 / 13.61 | 13.51 / 13.58 | 573.81 / 573.19 | 318.30 / 319.63 |
| Direct | v10 | 15.86 / 16.03 | 15.82 / 15.98 | 562.92 / 563.41 | 380.28 / 380.41 |
| Direct with blocks | v9 | 13.78 / 13.66 | 13.43 / 13.62 | 573.69 / 573.72 | 318.69 / 318.83 |
| Direct with blocks | v10 | 15.89 / 16.07 | 15.85 / 16.02 | 561.98 / 562.31 | 377.51 / 376.81 |

The v10 minus v9 wall gap fell from 2.31 to 2.11 seconds and from 2.42 to
2.41 seconds. The v9 control slowed by 0.23 and 0.05 seconds. Typed wall
and CPU times both rose by 0.03 and 0.04 seconds despite the reduction in
instructions. Two pairs cannot establish a slowdown. They provide no timing
case for taking on the extra storage and allocation paths. Leave them out.

Direct lookup remains the stronger candidate. The next comparison should
isolate the effect of code layout on that result and repeat the ordinary
memory measurement before changing the runtime.

## Controlling for executable layout

The earlier lookup prototypes linked different executables. To separate the
algorithm from changes in code placement, one diagnostic executable selected
the strategy at budget creation. Both modes used the same extra flag and
passed the native module suite. The product has no flag. The four rounds
cover both VM orders within each encoding order. All 16 builds emitted the
same v9 seed. The following rows give seconds and peak MiB in round order.

| Lookup | Compiler | Wall | CPU | Peak RSS |
| --- | --- | --- | --- | --- |
| Search | v9 | 13.66 / 13.18 / 13.82 / 13.62 | 13.17 / 13.15 / 13.74 / 13.58 | 574.20 / 574.48 / 556.92 / 573.45 |
| Direct | v9 | 13.14 / 14.16 / 13.53 / 13.72 | 13.10 / 13.75 / 13.48 / 13.64 | 573.33 / 569.70 / 572.11 / 559.83 |
| Search | v10 | 16.47 / 16.40 / 16.32 / 16.33 | 16.30 / 16.36 / 16.28 / 16.29 | 547.20 / 560.94 / 562.80 / 561.36 |
| Direct | v10 | 15.69 / 15.96 / 15.85 / 16.09 | 15.65 / 15.83 / 15.81 / 16.06 | 560.98 / 557.09 / 561.95 / 561.97 |

Typed wall savings were 0.78, 0.44, 0.47 and 0.24 seconds. CPU time fell
in every typed pair too. The ordinary control moved in both directions,
including a 0.98 second wall increase in round two. That exaggerates the
reduction in the paired gap. V9 median peak RSS moved from 573.83 to
570.91 MiB. The earlier increase did not repeat. Process peaks vary even
with identical code, so this does not establish a memory saving.

## Enum lookup during type checks

Two instrumented typed runs agreed exactly. All 15,288,823 call requests
matched the direct slot. The intervening v9 build recorded zero calls.
The same runs counted 199,800,337 enum lookups in v10 and zero in v9.
Of those typed lookups, 120,701,968 found an enum. The remaining 79,098,369
concerned records with fields. Together these searches took 1,123,970,847
binary search iterations, including 457,201,210 for records with fields.
An extra diagnostic run saw 37 enum groups across 241 declarations, with
gaps between group IDs. All four outputs matched the seed.

Validation already requires an enum declaration to have no record fields.
A separate prototype used that fact to return early on records with fields.
It passed native modules and all 12 timed outputs matched the seed. Against
direct function lookup alone, typed wall times changed from 15.97 / 16.10 /
16.18 to 15.99 / 16.00 / 16.12 seconds. CPU times changed from 15.93 /
16.06 / 16.13 to 15.91 / 15.96 / 16.05 seconds. Ordinary wall times moved
from 13.38 / 13.70 / 13.68 to 13.99 / 13.51 / 13.67 seconds. With mixed
wall results and only 0.06 seconds median paired typed saving, leave this
shortcut out. The larger remaining opportunity is repeated positive enum
lookup. Any index needs to account for sparse declarations, empty records,
uninhabited enums and the owner's memory charge.

## Product comparison

The development VM checks the executable ID against the entry at that
position before using it. Out-of-range IDs and mismatches use the original
binary search. Strict ordering makes an exact match unique. The new test
uses IDs 1 and 257. Looking up 1 must select slot 0, even while slot 1
exists and takes a different number of generic arguments. Missing IDs,
owner checks, weak sharing, resolution and failure handling remain covered.
The change adds no owner storage, allocation, opcode or bytecode version.

The schema unit selection passed. Full make check passed in 1,099 seconds
against the 120 second target. Unit took 700 seconds, bootstrap 98,
functional 272, release smoke 11 and quick start 1. Unit and bootstrap
overlap. The standing validation time issue remains open.

Four alternating pairs per encoding compare the original packed runtime
with the rebuilt product. All 16 results matched the v9 seed. The change
column compares medians before rounding. Each difference is new minus old
within a round. Delta is the within-round v10 minus v9 gap. Times are in
seconds, RSS in MiB and instructions in billions.

| Measure | Before | Direct | Change | Differences |
| --- | ---: | ---: | ---: | --- |
| v9 wall | 13.66 | 13.93 | 1.98% | -0.26 / 0.31 / 0.30 / 0.57 |
| v9 cpu | 13.61 | 13.89 | 2.02% | 0.12 / 0.30 / 0.29 / 0.56 |
| v9 rss | 573.25 | 566.45 | -1.19% | -18.83 / -9.48 / -6.97 / 0.81 |
| v9 instructions | 318.94 | 318.50 | -0.14% | -0.84 / 1.49 / 0.12 / -1.01 |
| v10 wall | 16.62 | 16.12 | -3.04% | -0.69 / -0.43 / -0.59 / -0.49 |
| v10 cpu | 16.55 | 16.07 | -2.90% | -0.64 / -0.43 / -0.56 / -0.48 |
| v10 rss | 561.77 | 562.39 | 0.11% | -0.08 / 1.45 / 3.38 / -0.14 |
| v10 instructions | 382.08 | 380.49 | -0.42% | -0.35 / -1.71 / -1.47 / -2.20 |
| delta wall | 2.91 | 2.18 | -25.26% | -0.43 / -0.74 / -0.89 / -1.06 |
| delta cpu | 2.93 | 2.19 | -25.38% | -0.76 / -0.73 / -0.85 / -1.04 |

V10 took 15.64% longer than v9 using the new wall medians. The apparent
25.26% reduction in the median paired gap includes slower v9 execution.
The defensible typed improvement in this series is 3.04% on wall time
and 2.90% on CPU time.

Three alternating pairs per saved workload and encoding produced all 24
expected transcripts. These short runs show small changes in both directions.
Array CPU time rose by 0.01 seconds on v9 and 0.02 seconds on v10.

| Saved workload | Before | Direct | Change |
| --- | ---: | ---: | ---: |
| v9/retention wall | 1.54 | 1.53 | -0.65% |
| v9/retention cpu | 1.53 | 1.52 | -0.65% |
| v9/retention rssMiB | 58.56 | 58.53 | -0.05% |
| v9/arrays wall | 0.52 | 0.53 | 1.92% |
| v9/arrays cpu | 0.51 | 0.52 | 1.96% |
| v9/arrays rssMiB | 24.92 | 24.80 | -0.50% |
| v10/retention wall | 1.85 | 1.86 | 0.54% |
| v10/retention cpu | 1.85 | 1.84 | -0.54% |
| v10/retention rssMiB | 58.67 | 58.59 | -0.13% |
| v10/arrays wall | 0.69 | 0.71 | 2.90% |
| v10/arrays cpu | 0.68 | 0.70 | 2.94% |
| v10/arrays rssMiB | 23.94 | 23.88 | -0.26% |

### Ordinary compiler recheck

The first product series showed higher v9 CPU time in all four pairs.
Six fresh v9-only pairs reversed the initial order and alternated thereafter.
All 12 outputs matched. Wall differences were -0.02 / -0.18 / +0.20 /
-0.39 / -0.05 / +0.01 seconds. Median wall time changed from 13.55 to
13.45 seconds (-0.74%), CPU from 13.500 to 13.415 (-0.63%) and peak RSS
from 573.27 to 573.91 MiB (+0.11%). One pair differed by 28.02 MiB.
Instruction medians differed by 0.006%. Keep the series separate.
The slowdown did not repeat. Ordinary performance remains uncertain.

Retain direct lookup for development. Both the single-executable control
and the rebuilt product show lower wall and CPU time in every typed pair.
The delivery maintainer should revisit ordinary compiler and saved-array
costs with the next candidate before acceptance. GI#789 remains open.

The [follow-up](nominal-enum-handles.md) measures positive enum lookups and retains
the result on each nominal handle.

## Local evidence

The [previous measurements](packed-named-value-storage.md) identify the
baseline VM and frozen inputs. The following local reports preserve the
individual observations and trial sources.

| File under /tmp | SHA-256 |
| --- | --- |
| panack-typed-delta-interior-samples/report.json | 83912806891273f735debb6d7325ae3f45c7d8c599ce7d148cf379eae32d1755 |
| panack-typed-delta-counts/report.json | 807a3be416a5c9f4dbe728f123aa74068b56cd545f7c62af49d8ccbde820743c |
| panack-typed-live-counts/report.json | 5b033195a55c6bb340d15a809e5763dc2237cae0d8c4e438ecb0a99f72efc3ca |
| typed-delta-index/pairs/report.json | 5e5bedca7e757c24b2b651f5bc6201829f88e199d1f74a8ae8044680d9395904 |
| typed-delta-index/schema.c | dc67250ff608f9961afa9c3b77476eba3c274c8f7c69c2eb721a148288a70986 |
| typed-live-trial/schema.c | 93c146be2390a43f5f6293a34ea6337fca3ce74f2fcec7754ee029874ce6a70c |
| typed-live-trial/recheck.json | 2310fa224ddbc0edd173201bedc35e7aae9afc5dd35077fe0dcc5fb82e3f7d53 |
| typed-live-trial/pairs/report.json | e829d817f6d776e01f0df6b8ee2216dca1e5d62d2724f7d6c97e63197093d8f8 |
| panack-typed-rebuild-counts/report.json | 0680e95ec0cd82262aff43e5f8ccb916d9da3613dcdad8f97aa8e931f6c129ee |
| typed-block-trial/schema.c | 8f3c969de5ee0f9e63ea5c48b121520fbfeff95f381c6a19c91fe20381722320 |
| typed-block-trial/pairs/report.json | a51a7ed5d9e85be0f1f9b26d4a785ec9ebc0802cb06f39aadc11e3e4899ace22 |
| panack-typed-block-counts/report.json | e2b7205eaae58a3bef720e1f391ce03fdd82cc91e76577696c29f63e77283ded |
| typed-same/schema.c | 254ec2b4607181bf88453700724e9daeea255f8ecb67f397fe478ef936bb27bb |
| typed-same/pairs/report.json | efa22d9e8c080bee9df9e5d48905834e6a194382f9cd316ba56141ad16b040e3 |
| panack-typed-enum-counts/report.json | 2b6738f39bce1107edb0779233e3c502b79de292103204ae954aca476222edd6 |
| panack-typed-distribution-counts/report.json | 66bb340e94b7f9e7ed03edc4f1afc85f51880d0ac34027acc275589f65a85fae |
| typed-enum/schema.c | f0432273588df20d34d6c633e4c507d83b8aac8d7ffab105fc6122b3b288733c |
| typed-enum/pairs/report.json | 61ae7cfb36f2e156db0fc1e1f21f6fb12bbf6e9bded9b2030ff263cc6338df6a |
| panack-lookup-full.log | 8751cd8058783b03083727aacfd6652328a35b1a844318218817b9a3282fd6da |
| panack-lookup-final/build.json | 3ba267403949777911be634b40f2c57792d5d082cf63de29369ce2e2d40ded08 |
| panack-lookup-final/pairs/report.json | 1f3f58b6997e9d98a4a9968ff8f89fec64b249359c9d23aa18c34202c31633a6 |
| panack-lookup-final/saved-pairs/report.json | 9f12ea0cf98859aca66fbcd595e454843e3419bd15a2b8c941a24a7d658593e9 |
| panack-lookup-final/recheck/report.json | 43a33f2d416c0ce547d305357d20daf37aaa006689564a5336cd15a28cf15383 |
