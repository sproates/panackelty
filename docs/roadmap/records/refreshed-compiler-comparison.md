# Refreshed v9 and v10 compiler comparison

GI#789 and GI#263, 13 December 2026. Performance acceptance remains open.

## Where the time went

The default v9 compiler built the frozen source faster on the current
VM than on the pre-concurrency VM in all 18 uncached, cold and edited
comparisons. Median elapsed time fell by 8.56% to 10.83% and median
peak RSS fell by 4.71% to 6.92%.

The typed compiler also beat the historical v9 time in all six uncached
rounds and five of six cold rounds. After an edit it took longer in
every round, by 0.18 to 0.34 seconds. Complete hits took 0.04 seconds
throughout at the timer's resolution.

On the current VM, v10 took 8.53% longer than v9 uncached, 8.23%
longer cold and 13.88% longer after an edit. The edited gap was
0.80 seconds at the median. An edit retained about 70% of the cold
instruction difference (21.30 of 30.49 billion) while taking less
than half the cold elapsed time. This makes the edited path worth
investigating even though the absolute cold gap is larger.

The [previous assessment](concurrency-retained-vm-assessment.md)
measured 8.24%, 9.89% and 15.19% respectively. The compiler and VM
have both changed. Those separate runs cannot isolate the effect
of any one change.

The saved programs ran faster on both current paths than on historical
v9. The typed tree still used 8.01% more peak RSS than historical v9
and 16.06% more than current v9. These serial workloads do not measure
worker scaling.

## What was measured

The [cached writer change](balanced-cached-assembly.md) refreshed
the compiler at b5a4dfaf. The historical VM at d5bbd969 and the
current VM ran the same refreshed v9 compiler (1,789,539 bytes).
Only the current VM ran the refreshed typed compiler (1,904,554
bytes). All three built the same frozen source at 8cbacad6, with
247 files totalling 3,288,986 bytes in the input tree. Keeping the
input fixed lets us compare the cost of running each compiler.
Each emitted v9. This does not measure the cost of emitting v10.

The host was an Apple M5 Pro running macOS 26.5 with Apple Clang
21.0.0 and Node 26.14.0. Each of the six possible orders ran
once. Each build used a fresh process and fixed paths. No warmups,
exclusions or replacements were used. Other desktop activity was
uncontrolled.

```sh
/usr/bin/time -l ./vm run compiler.bc compile src/compiler/main.panack -o result.bc
/usr/bin/time -l ./vm run compiler.bc --local-compile-cache compile src/compiler/main.panack -o result.bc
/usr/bin/time -l ./vm run saved.bc
```

Each compiler first ran without caching, then with an empty private
cache, then with a complete hit. The last build changed the module
magic in src/compiler/module_cache.panack from PANACK-MODULE-2 to
PANACK-MODULE-3. The trace had to show 67 code module hits. Every
output had to match the appropriate frozen reference byte for byte.
The saved tree and array programs ran separately, with 10 and 50
repetitions per process respectively. Each had to print the expected
output. They use existing bytecode and exclude compilation.

## Measurements

Each cell is the median of six runs. CPU adds user and system time
within each run. The historical label denotes the earlier
VM running v9. The v9 and v10 labels denote the current VM running
each encoding. Percentages compare medians. Paired changes subtract
the second named arm from the first within each round.

| Workload | VM and compiler | Wall s | CPU s | Peak RSS MiB | Instructions bn | Cycles bn |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| uncached | historical | 14.595 | 14.275 | 519.758 | 337.400 | 62.272 |
| uncached | v9 | 13.015 | 12.730 | 489.359 | 303.364 | 55.535 |
| uncached | v10 | 14.125 | 13.850 | 508.180 | 327.936 | 60.167 |
| cold | historical | 15.885 | 15.825 | 559.180 | 382.678 | 69.068 |
| cold | v9 | 14.520 | 14.435 | 520.461 | 350.614 | 62.709 |
| cold | v10 | 15.715 | 15.655 | 548.969 | 381.099 | 67.965 |
| warm | historical | 0.040 | 0.030 | 59.133 | 0.601 | 0.181 |
| warm | v9 | 0.040 | 0.030 | 60.023 | 0.608 | 0.178 |
| warm | v10 | 0.040 | 0.040 | 57.008 | 0.706 | 0.201 |
| edited | historical | 6.305 | 6.285 | 234.477 | 159.121 | 27.411 |
| edited | v9 | 5.765 | 5.750 | 223.430 | 147.591 | 25.215 |
| edited | v10 | 6.565 | 6.550 | 224.547 | 168.888 | 28.528 |
| retention | historical | 1.735 | 1.725 | 54.320 | 43.219 | 7.550 |
| retention | v9 | 1.350 | 1.340 | 50.555 | 34.153 | 5.878 |
| retention | v10 | 1.575 | 1.555 | 58.672 | 41.854 | 6.779 |
| arrays | historical | 0.720 | 0.710 | 23.766 | 20.237 | 3.133 |
| arrays | v9 | 0.515 | 0.505 | 22.703 | 14.224 | 2.245 |
| arrays | v10 | 0.580 | 0.570 | 22.727 | 16.201 | 2.519 |

| Workload | Comparison | Wall | RSS | Instructions | Paired wall changes s |
| --- | --- | ---: | ---: | ---: | --- |
| uncached | v9 vs historical | -10.83% | -5.85% | -10.09% | -1.35, -1.58, -1.54, -1.95, -1.57, -1.47 |
| cold | v9 vs historical | -8.59% | -6.92% | -8.38% | -1.34, -1.49, -1.34, -1.53, -1.30, -1.18 |
| warm | v9 vs historical | 0.00% | 1.51% | 1.22% | 0.00, 0.00, 0.00, 0.00, 0.00, 0.00 |
| edited | v9 vs historical | -8.56% | -4.71% | -7.25% | -0.52, -0.54, -0.43, -0.52, -0.44, -0.68 |
| retention | v9 vs historical | -22.19% | -6.93% | -20.98% | -0.38, -0.38, -0.34, -0.37, -0.39, -0.44 |
| arrays | v9 vs historical | -28.47% | -4.47% | -29.71% | -0.20, -0.21, -0.18, -0.19, -0.20, -0.21 |
| uncached | v10 vs v9 | 8.53% | 3.85% | 8.10% | 1.33, 1.48, 0.74, 1.46, 0.97, 0.94 |
| cold | v10 vs v9 | 8.23% | 5.48% | 8.69% | 1.21, 1.32, 0.91, 1.05, 1.26, 1.23 |
| warm | v10 vs v9 | 0.00% | -5.02% | 16.10% | 0.00, 0.00, 0.00, 0.00, 0.00, 0.00 |
| edited | v10 vs v9 | 13.88% | 0.50% | 14.43% | 0.80, 0.88, 0.72, 0.75, 0.72, 0.86 |
| retention | v10 vs v9 | 16.67% | 16.06% | 22.55% | 0.23, 0.23, 0.28, 0.23, 0.21, 0.23 |
| arrays | v10 vs v9 | 12.62% | 0.10% | 13.90% | 0.07, 0.10, 0.02, 0.07, 0.05, 0.07 |
| uncached | v10 vs historical | -3.22% | -2.23% | -2.80% | -0.02, -0.10, -0.80, -0.49, -0.60, -0.53 |
| cold | v10 vs historical | -1.07% | -1.83% | -0.41% | -0.13, -0.17, -0.43, -0.48, -0.04, 0.05 |
| warm | v10 vs historical | 0.00% | -3.59% | 17.51% | 0.00, 0.00, 0.00, 0.00, 0.00, 0.00 |
| edited | v10 vs historical | 4.12% | -4.23% | 6.14% | 0.28, 0.34, 0.29, 0.23, 0.28, 0.18 |
| retention | v10 vs historical | -9.22% | 8.01% | -3.16% | -0.15, -0.15, -0.06, -0.14, -0.18, -0.21 |
| arrays | v10 vs historical | -19.44% | -4.37% | -19.94% | -0.13, -0.11, -0.16, -0.12, -0.15, -0.14 |

## Why the edited build stands out

A separate diagnostic VM sampled the instruction switch on cold
and edited builds, in v10, v9, v9, v10 order. Each pair shared
a sampling seed. The [sampling method](typed-compiler-cycle-profile.md)
uses adjacent counter reads and blank samples to estimate the cost
of measurement. Sampling probability was 1 in 4,096 per operation.
The first diagnostic setup put its cache inside the package. The
compiler disabled it, so the trace check stopped that attempt.
The completed comparison used a sibling directory.

The figures below estimate billions of additional native instructions
for v10. Each cell gives both pairs. The standard filter removes
intervals reaching 17,000 instructions or 8,000 cycles. The wider
filter doubles those limits. The last column keeps all samples.

| Build | Operation | Standard | Wider | All |
| --- | --- | ---: | ---: | ---: |
| Cold | Direct call | 15.37 / 15.64 | 15.77 / 16.12 | 16.82 / 17.23 |
| Cold | Record construction | 13.74 / 13.23 | 13.85 / 13.44 | 13.99 / 12.78 |
| Edited | Direct call | 3.04 / 3.22 | 3.04 / 3.22 | 3.44 / 3.28 |
| Edited | Record construction | 5.62 / 5.84 | 9.64 / 9.98 | 16.62 / 17.68 |

The usual cutoff hides expensive record constructions in the edited
build. The totals for sampled cycles changed sign between pairs.
Use these samples to locate work only. The uninstrumented runs
above provide the elapsed times and whole-process counters.

## Rechecking the string table

A second diagnostic build counted the change in the schema work
counter at each successful record field check. The counter measures
validation work units. It does not measure instructions or seconds.
One cold build accumulated 101,350,866 units across record fields.
One edited build accumulated 210,076,555. Both produced the expected
bytecode and the edit reused 67 code modules.

In the edited build, CacheReader.texts alone used 172,824,215 units
(82.27%). The reader carried the string array through 596,351 field
checks with a combined 171,035,162 array elements. The cold build
had no such checks. The [decoder](../../../src/compiler/body_cache_codec.panack)
passes the table through to the next reader as it advances its
offset. The VM checks the array again when constructing each reader.
The [schema implementation](../../../src/vm/schema.c) can check
a nominal record with an existing schema by its type identity.

## Trial with a shared string table

In an isolated copy at b5a4dfaf the generator and its support
template introduced a record called CacheTexts with one field,
entries of type `[Str]`. Each decoder wrapped its empty table and
the populated table at construction. New readers passed the record
through unchanged. String lookups used reader.texts.entries.
The wire format, bounds checks and VM were unchanged.

The current v9 compiler built both candidates. The same VM ran
the two baseline and two candidate compilers in four rotated
orders. Each occupied every position once. Each cold, warm and
edited build used the same checks as above. All 48 outputs
matched. Arrows show separate medians before and after the change.
Paired changes subtract the baseline from the candidate.

| Compiler | Cache | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall changes s | Paired RSS changes MiB |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v9 | cold | 14.455 → 14.405 | 14.405 → 14.360 | 531.242 → 531.047 | 350.892 → 350.780 | -0.100, -0.090, 0.120, -0.060 | 0.891, -1.063, 18.594, -29.859 |
| v9 | edited | 5.830 → 5.815 | 5.800 → 5.795 | 223.398 → 223.211 | 147.929 → 148.067 | 0.010, 0.080, 0.020, -0.040 | 0.156, -0.516, -0.359, 0.313 |
| v9 | warm | 0.040 → 0.040 | 0.030 → 0.030 | 60.070 → 60.055 | 0.644 → 0.643 | 0.000, 0.000, 0.000, 0.000 | 0.219, -0.094, -0.031, 0.000 |
| v10 | cold | 15.805 → 15.655 | 15.750 → 15.595 | 536.859 → 535.781 | 381.678 → 381.378 | 0.040, -0.290, -0.040, -0.130 | -26.688, 1.047, 0.953, 23.063 |
| v10 | edited | 6.595 → 6.270 | 6.580 → 6.255 | 224.547 → 225.352 | 169.216 → 158.317 | -0.210, -0.370, -0.360, -0.410 | -0.328, 1.219, -0.219, 1.844 |
| v10 | warm | 0.040 → 0.040 | 0.040 → 0.040 | 56.992 → 57.094 | 0.737 → 0.740 | -0.010, 0.000, 0.000, 0.010 | 0.063, 0.141, 0.141, -0.141 |

The median typed edit took 6.270 seconds, down from 6.595.
The gap to v9 within this trial fell from 13.12% to 7.82%.
All four typed edits improved. The median paired saving was
0.365 seconds and 10.85 billion instructions. Typed peak RSS
rose by 0.50 MiB at the paired median. Three v9 edits slowed
by 0.01 to 0.08 seconds. The median paired increase was 0.015
seconds and 0.17 billion instructions. The small v9 median
improvement across separate samples obscures that trade-off.

Repeating the field count with the candidate reduced total edited
record work from 210,076,555 to 38,460,094 units. CacheReader.texts
used 1,192,702 units. CacheTexts.entries used 15,052 across 272
checks involving 14,236 elements. Cold record work was unchanged.

## Decision

The [implementation follow-up](shared-cache-texts.md) records the
wider edit comparison and seed refresh after this trial.

The compiler maintainer should take the shared table forward under
GI#789 and GI#263. Check the v9 cost on a wider set of edits and
exercise malformed tables, large tables near the validation work
limit, source positions and spans. Update the reader fixtures in
[the intrinsic tests](../../../tests/typed_cache_intrinsics.cjs)
and check regeneration, self-hosting and the full suite before
adopting the change. Keep the typed tree memory increase under
review separately.

Only the performance records changed in the development branch.
The trial compiler has not replaced the seed. No runtime, release
or website behaviour changes. Hosted integration remains pending.

## Local evidence

SHA-256 digests identify the local files under /tmp/refreshed-comparison.

~~~text
1a172c666bb7a63b49710fc268fc847924a2d9af84b4422fedcea1f94c49f59d  historical
43c0f639271737adc0b8835d06ce7326934a4777d3e6032b3ef3167158222d67  current
7b3c5aa00df74eba346330f5b9779ce7c4741b576c245de1379bbdd5aecfa817  v9.bc
555a78d46a8805f46ec7ef8c81c5065d909d2d8aa1adf53f1aa1652ee2cafe98  v10.bc
d09620eea953dfbd94b79adac7cf2502f08c5d70e26fce7175ccebae1b458020  run.cjs
69803758146fda6bc5d32620a39bffd61978e577f88103c884beddce68649237  report.json
d4dde766f90798e7f77438bd48de8ef1ddfe3cd0f43392170b974022911edce9  saved.cjs
647667c7f215ed32c584c05804488477b7882fabbe316f83fc9e09149a0fcd73  saved.json
ba1e785b5c48edf431e8cfad4f22e39481395dcb577df3f53e4e357d2185fece  report.cjs
c7ba02a891a345ac59fcc779b49193557ad961ac2473267be30ca8a3004f4624  op-cost-execute.c
eae13fe0f31d763323ccb5cefae94ce89129791359a9ea96852a35814b0f11ab  profile.cjs
3de7d3c7eb634ff5b5b76da6af3fa8e79cd7881e400a5f06255785284cbeba35  analyse.cjs
c67bb3c790b94f628e95ede57f8e81d6b5896a708dd45fb0999c8c5bba819c52  cold/report.json
1367c3b27688b68c93aebd481aa14f9c5b0ea2ddb55fe6806e746fbcc5d90a91  edited/report.json
e0be11dd6e0d8f69ace09750ff13a022af3a8ddbc080675f329b03050ffbe799  fields/op-cost-schema.c
fc3a5c877cc2b8d475c8220207dffff7d17e52bb7590e0dfc8d15496a3e37792  fields/profile.cjs
e2ca095c6c9ebaa7e601e7fc53282586991ccc1b0dd85328c635fa3742c29407  fields/cold/0.txt
e7935a3b04878b7eebb1d50259b224b5409c631504bfdf9f91f4db0ce32e24ad  fields/edited/0.txt
8ef91f9edf4a2a027eb9aa27e3891879aab97df639e7a0e54132814aa9fa279e  trial/change.patch
73cf1a652f77647e8da832f6d95439a5d17a903ebc1c827a45addb7d37320dfa  trial/new9.bc
f44a5d95df6f913d0d88f55c0a45b508d7a734d49e07a6d1f48b77d0671caf7b  trial/new10.bc
28691fbeda7b39ff5654b9bb380807acc7ac435f2692b1749acf3e180fc9b39c  trial/run.cjs
13491028693f7a76f60ded0e98878e6ab984665f28e69c9c5f72cad156027632  trial/report.json
1ef5bfdca23c244910c05532d960d3ad025f5be7971f3b71823f4b9e0d8d75e7  trial/report.cjs
da42614952c2242b9265ab80951b40df85c4c9fd86a6c288d70b5a71a03eaff3  candidate.cjs
ec48b1678052c498b3b25d475076e241c40b8248f956404266d6c69492f5e444  candidate/cold/0.txt
13b53a0dabc57b4917f4c1e430ea4b3ff60f86ed8a35a661ebb4acae89b1263c  candidate/edited/0.txt
~~~
