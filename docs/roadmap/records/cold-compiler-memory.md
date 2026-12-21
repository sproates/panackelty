# Cold typed compiler memory and bytecode assembly

GI#789 and GI#263. The [frame storage study](frame-storage.md)
found a paired median increase of 8.34 MiB in peak resident memory
on three cold typed builds. The increase did not repeat consistently.
Keep the frame layout and investigate repeated copies during serialisation.

## Six balanced rounds

Base is 8f409336, reuse is eaa15130 and packed is e2721ba2 with both
changes. Every round ran all three uninstrumented VMs. The six rounds
covered every ordering once. Each fresh process ran the same saved v10
compiler against the frozen 8cbacad6 source and standard library with
fixed executable, output and cache paths. Each cache started empty.
The VM binary changes with the treatment and participates in cache
identity. Cold refers to the compiler cache only.

The table gives macOS time -l medians. CPU combines user and system
time. The final column lists peak RSS for each round in MiB.

| VM | Wall s | CPU s | Instructions bn | Peak RSS MiB | RSS by round |
| --- | ---: | ---: | ---: | ---: | --- |
| Base | 16.745 | 16.430 | 406.056 | 538.313 | 531.125, 523.094, 549.578, 549.859, 545.500, 515.125 |
| Reuse | 16.565 | 16.235 | 392.779 | 519.906 | 520.250, 514.469, 522.422, 527.656, 515.391, 519.563 |
| Packed | 15.945 | 15.615 | 383.902 | 521.797 | 523.016, 518.859, 518.406, 521.813, 521.781, 548.797 |

Packed beat base on elapsed time in every round. The paired median
saving was 0.755 seconds. Peak RSS fell in five pairs and rose by
33.672 MiB in the sixth. The paired median change was −15.914 MiB.
Against reuse alone, packing saved 0.635 seconds at the paired median
but increased peak RSS in four rounds, with a median change of +3.578 MiB.
Medians of differences can differ from differences of medians.
No warmups, exclusions or replacements were used. Desktop activity
was uncontrolled. These results do not establish a stable RSS saving
or rule out a smaller cost from packing.

## Where memory peaks

A separate series rotated the three instrumented VMs through three
orders. It sampled macOS malloc zone statistics and task resident
memory every 500,000 dispatches and at transitions identified by the
first matching compiler function entry in sequence. All nine runs
matched at 2,636 sample positions over 1,306,433,165 dispatches.
The intervals include callees and intervening work. The last interval
includes shutdown. Sampling can miss short peaks.

Each cell lists base / reuse / packed medians. Live is allocator
size in use. Resident includes memory outside live allocations.
Request counts and cumulative requested sizes cover direct malloc,
calloc and realloc calls in execute.c, schema.c, value.c and bigint.c.
A resize counts the entire new request. These totals measure churn
and exclude allocation inside other translation units and libraries.

| Interval starting at | Peak live MiB | Peak resident MiB | Allocation requests, millions | Requested MiB |
| --- | ---: | ---: | ---: | ---: |
| Load sources | 201.378 / 201.379 / 201.397 | 234.250 / 234.609 / 234.688 | 77.477 / 74.565 / 70.032 | 3394.345 / 3189.061 / 3189.061 |
| Cache lookup | 199.801 / 199.802 / 199.802 | 263.453 / 263.844 / 263.984 | 1.669 / 1.401 / 1.258 | 200.053 / 182.756 / 182.756 |
| Read module cache | 186.519 / 186.521 / 186.521 | 263.000 / 263.844 / 263.984 | 0.602 / 0.598 / 0.593 | 17.565 / 17.290 / 17.290 |
| Prepare project | 186.815 / 186.816 / 186.816 | 263.484 / 264.094 / 264.125 | 1.586 / 1.531 / 1.483 | 102.998 / 99.542 / 99.542 |
| Signatures and guards | 191.760 / 191.762 / 191.762 | 267.359 / 268.438 / 268.047 | 7.390 / 6.976 / 6.650 | 355.359 / 329.547 / 329.547 |
| Bodies and effects | 448.651 / 448.652 / 448.653 | 486.688 / 462.453 / 472.188 | 82.395 / 77.252 / 69.447 | 6744.146 / 6419.197 / 6419.197 |
| Generate code | 477.948 / 477.949 / 477.949 | 512.094 / 489.969 / 502.234 | 20.569 / 18.434 / 16.520 | 2027.583 / 1909.159 / 1909.159 |
| Serialise and recheck cache | 465.777 / 465.779 / 465.779 | 530.234 / 515.141 / 518.125 | 2.752 / 2.486 / 2.344 | 1715.767 / 1698.582 / 1698.582 |
| Save module code | 453.281 / 453.282 / 453.282 | 530.313 / 516.563 / 519.156 | 67.669 / 63.391 / 59.663 | 2161.252 / 1927.433 / 1927.433 |
| Save summaries | 453.070 / 453.071 / 453.071 | 527.844 / 517.031 / 518.422 | 17.150 / 16.263 / 15.353 | 668.844 / 619.291 / 619.291 |
| Save compilation | 452.395 / 452.397 / 452.397 | 508.313 / 514.422 / 518.422 | 0.082 / 0.078 / 0.076 | 71.990 / 71.780 / 71.780 |
| Write and exit | 188.459 / 188.461 / 188.461 | 516.703 / 518.516 / 518.359 | 0.000 / 0.000 / 0.000 | 0.001 / 0.001 / 0.001 |

The largest sampled live heap in all nine runs occurred during code
generation. Base reached 501,165,008 bytes, reuse 501,166,112 and
packed 501,166,352. The difference between base and packed was
1,344 bytes. Sampled resident memory peaked later, in the module
save interval in three runs and during final output or exit in six.
These probes cannot identify the cause of the resident fluctuations
in the uninstrumented processes.

Call reuse removed 16,365,468 schema allocation requests. Packing
removed 19,553,965 interpreter requests. Across all four files the
combined reduction was 35,919,433 requests and 996.27 MiB of
cumulative requested bytes. Packing alone left cumulative requested
bytes unchanged. There is little evidence here for reducing the
initial operand stack to address live memory.

## Bytecode assembly

The packed VM requested 1,698.58 MiB in the interval from
serialize_encoded_functions to save_module_code. A separate probe
logged byte concatenations with a bytecode prefix in one cold run
per compiler encoding. Prefix matching alone also picked up 20
joins while reading artifacts. The analysis selected the unique
chain beginning at the 13-byte header, checked the function count,
verified every cumulative length and checked the final size.

Both v9 and v10 joined 1,469 records to produce 1,788,840 bytes.
[The serialiser](../../../src/bytecode/codec.panack) appends each
record to the entire preceding output. [The VM](../../../src/vm/value.c)
copies both inputs on each join. Those joins copied 1,541,231,710
payload bytes per build, excluding terminators and headers of VM values.

An offline replay split the reference artifact at the measured
boundaries. Joining the header and records by midpoint, as in
[source_map_join](../../../src/compiler/source_maps.panack), reproduced
the artifact byte for byte with 18,932,387 payload bytes copied.
This models only the joins. It excludes chunk collection, recursion,
sorting and other VM work. The ratio of 81.4 to one is specific to
bytes copied and gives no elapsed time or peak memory prediction.

All 29 builds produced the reference v9 seed and reported zero module
hits. No compiler, seed, VM or website changes were made. Next,
benchmark balanced assembly in the cached serialiser with identical
record order and byte output, including edited builds, before changing
the seed. Performance acceptance and integration remain open.

The [assembly comparison](balanced-cached-assembly.md) records the implementation and measurements.

## Local evidence

SHA-256 digests identify files under `/tmp/cold-recheck`.

```text
1d2d193c7f90c75f121d109dae83e2dfdbe666ed45cecb4a09be24cf91a0a740  base
9f5bc703070b1e9060b8c53ec5e10ffbf20834a4afe8e1b55b007fa03565927c  reuse
43c0f639271737adc0b8835d06ce7326934a4777d3e6032b3ef3167158222d67  packed
c91cc13a0c2104beab5f97d2deb0edeaaf061411a9603d52c0a63b9bdf9147d6  run.cjs
3f342cca93dcaa287fc19366c852339d69c74acacded6b63e4ed79cb46e4053c  report.json
7197eb615bcf8be562fd8b59a8b67070cc5caa9065f85093bcb1054dcbc4af81  gen.cjs
c3c9d980c23f1e74e99429168b526d7ad0a18378dec5fef870c19aa7461544ee  probe.h
9e3cc919b0b6ecbaca8a0598f75461f8a8796e4459ff69d0137e8f0ce2fc589c  meter.c
6c9d39d408a29b7fa1259696a391d215b56582d7557df2628a253559ece37424  test.mk
b091b4ab369e8d4522d78c4f67bce3af309d26fb3db7e89f19792823b8d4b30c  sample/run.cjs
6dc1fca11f90594e93bf5331b72063ef42b3b596369003a3922971e9b00de02e  sample/report.json
4df56d369bc3d8e91dfa5fd8debd146cb99db0cfd6120c0ff91618072ce23a97  phase.cjs
6332e19838d0ef6b6a569fa6ce2fd8388100da4ff2ee0ac8216830acd5872e86  phase.json
684710cda5aad6d11eacc320b09666e8c416cef78ebd1be2db82d39bbdc9748e  report.cjs
422832eba8f96b3b2d378d944ca0d9956441008d62821469953238bc8ea9f63a  join/gen.cjs
ee48ff8aea798861a567dc1cf978e20fb8f6d87b9b7300fec20df65a5abd38c8  join/run.cjs
b9dacbe4748f9bcf6c49ce03a2ba27c5d11c73fae950c8ec2ae02d7f96be3438  join/vmv9.txt
0559521d72f7b984dd94e60d3566f84c16e5418addaaf709fd318eb34a4160b0  join/vmv10.txt
25ccfee20753b5fecd9b3ab0f2db51ab20254b41c9c464f27a70c6c8ad4f603a  join/analyse.cjs
2c7cc0dbd87f0c9e3cca088606669d785fcd3b3e3196b2c118b23d6416dc46d5  join/model.cjs
```
