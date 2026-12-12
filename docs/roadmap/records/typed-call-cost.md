# Where typed compiler execution spends extra time

GI#789 and GI#263, 12 December 2026. The baseline is the
[packed named-value runtime](packed-named-value-storage.md) at e0c8cb39.
The two compiler encodings run on the same VM against the same frozen source
and both emit the v9 seed. This isolates the cost of running the typed compiler
from the cost of writing v10 output. It includes loading and verification.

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
