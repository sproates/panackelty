# Balanced assembly of cached function records

GI#789 and GI#263. The [cold build investigation](cold-compiler-memory.md)
measured 1.54 GB of copying to assemble a 1.79 MB artifact. The compiler
now merge sorts the retained function names and assembles the header
and records by joining adjacent ranges in a balanced tree.

## Scope

The changes apply to serialize_encoded_functions in the
[bytecode codec](../../../src/bytecode/codec.panack). It still computes
the transitive set of reachable core functions and looks up each
record by name after sorting. Equal names take the left branch first.
The header still contains the v9 identifier and retained record count.
The empty case emits just the header. Sorting visits each level once.
Each payload byte is copied at most once per level during assembly.

The [source map implementation](../../../src/compiler/source_maps.panack)
already used balanced joins. The range helper now lives in the codec,
which source maps already import. The existing source map entry point
delegates to it. This avoids a dependency cycle. Neither the uncached
writer nor the cache format changed.

## Comparison

Both series used the VM from e2721ba2. The baseline compilers and
frozen source and standard library were the same ones used in the
cold build study. Each round ran four compiler artifacts in a rotated
order, alternating which member of each pair ran first across rounds.
Each compiler occupied each position once. Each cell used a fresh
process, with fixed compiler, output and cache paths. Cold used an
empty cache, warm reused the complete result and edited changed one
module and reused 67 code modules. The next compiler started with
its own empty cache. Both v9 and v10 here describe the compiler being
run. Each emitted v9.

Tables give separate medians of four runs per cell, followed by
within-round changes. CPU is user plus system time. Desktop activity
was uncontrolled. No warmups, exclusions or replacements were used.

### Balanced joins alone

| Compiler | Cache | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall changes s | Paired RSS changes MiB |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v9 | cold | 14.595 → 14.510 | 14.520 → 14.425 | 519.891 → 517.609 | 353.816 → 353.512 | -0.250, -0.060, -0.010, -0.130 | -21.578, -2.516, -0.266, 13.438 |
| v9 | edited | 5.950 → 5.950 | 5.925 → 5.915 | 223.305 → 209.242 | 150.590 → 150.502 | -0.030, 0.030, -0.020, -0.020 | 0.328, -14.453, -14.297, -13.906 |
| v9 | warm | 0.040 → 0.040 | 0.030 → 0.030 | 59.984 → 60.016 | 0.603 → 0.603 | 0.000, 0.000, 0.000, 0.000 | 0.141, 4.547, -0.063, 0.000 |
| v10 | cold | 15.925 → 16.045 | 15.865 → 15.895 | 516.891 → 522.961 | 383.231 → 384.118 | -0.130, 0.270, -0.160, 0.360 | 6.234, 5.906, 23.828, 5.859 |
| v10 | edited | 6.695 → 6.715 | 6.680 → 6.690 | 225.305 → 224.422 | 171.192 → 171.202 | -0.110, 0.010, -0.140, 0.250 | -1.297, 5.078, -0.219, -2.938 |
| v10 | warm | 0.040 → 0.040 | 0.040 → 0.040 | 56.953 → 57.023 | 0.699 → 0.701 | 0.000, 0.010, 0.000, 0.000 | 0.094, 0.094, 0.094, 0.016 |

The first trial kept the insertion loop. It substantially reduced
allocation volume but still rebuilt the sorted prefix for every
retained function. The cold typed compiler retired more instructions
and split its elapsed time wins two to two.

### Balanced joins and merge sort

| Compiler | Cache | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall changes s | Paired RSS changes MiB |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v9 | cold | 14.510 → 14.385 | 14.460 → 14.330 | 507.555 → 513.719 | 353.941 → 351.060 | 0.240, -0.090, -0.380, -0.160 | 31.281, -29.563, 8.656, 3.672 |
| v9 | edited | 6.025 → 5.870 | 6.000 → 5.855 | 216.141 → 223.133 | 151.037 → 147.942 | -0.230, -0.110, -0.060, -0.060 | 14.328, 1.516, 14.391, -1.766 |
| v9 | warm | 0.040 → 0.040 | 0.030 → 0.030 | 60.055 → 60.047 | 0.641 → 0.640 | 0.000, 0.000, 0.000, 0.000 | 0.141, -0.031, -0.031, -0.016 |
| v10 | cold | 15.870 → 15.795 | 15.820 → 15.710 | 537.953 → 527.508 | 383.676 → 381.817 | -0.050, -0.020, -0.140, -0.110 | -16.828, -19.375, -1.516, -1.172 |
| v10 | edited | 6.720 → 6.675 | 6.700 → 6.630 | 224.523 → 224.211 | 171.648 → 169.177 | -0.080, -0.030, -0.030, -0.110 | -1.594, -0.313, -0.500, -0.125 |
| v10 | warm | 0.040 → 0.045 | 0.040 → 0.040 | 57.000 → 56.992 | 0.737 → 0.737 | 0.000, 0.010, 0.000, 0.000 | -0.016, 0.031, -0.125, 0.109 |

The combined change reduced elapsed time in 15 of 16 cold and edited
pairs. One cold v9 build took 0.24 seconds longer. Warm hits skipped
assembly. Peak resident memory rose in six of eight substantial v9
pairs and fell in all eight v10 pairs. These are separate comparisons
against the baseline. Timing differences between the two series do
not isolate sorting.

## Allocation measurements

We repeated one round per series with the same instrumented VM as
the cold study. This interval begins at serialisation and includes
the cache recheck up to saving module code. Requests cover direct
allocator calls in execute.c, schema.c, value.c and bigint.c. Totals
include the full size of each resize. They measure cumulative demand,
not peak live memory. Each row compares a cold build with its own
series baseline.

| Change | Compiler | VM instructions dispatched | Allocation requests | Requested MiB |
| --- | --- | ---: | ---: | ---: |
| Join | v9 | 44,033,806 → 44,094,067 | 2,200,566 → 2,273,938 | 1,691.662 → 241.071 |
| Join | v10 | 35,061,780 → 35,122,041 | 2,245,845 → 2,336,157 | 1,695.930 → 246.470 |
| Join and sort | v9 | 44,154,056 → 25,410,372 | 2,252,354 → 1,461,500 | 1,693.059 → 157.616 |
| Join and sort | v10 | 35,168,562 → 20,712,578 | 2,297,633 → 1,506,994 | 1,697.327 → 161.899 |

The combined version removed about 90% of requested bytes in this
interval on both encodings. The interval accounts for only part of
a build. Keep the change and reassess the remaining typed overhead
with the new compiler pair. Performance acceptance and integration
remain open.

## Validation

All 96 timed outputs and 24 diagnostic outputs matched their original
or edited references byte for byte. All cache traces matched. The
first focused test invocation inherited the compiler bootstrap root,
which changed fixture identities. Clearing it for execution as the
project runner does restored all 4,074 module-binding checks and
72 source-map checks. Both suites passed on the final candidate too.
Tests cover empty assembly, transitive core reachability, unused
records, sorted output and uneven partitions. The artifact oracle
passed for unchanged programs.

The first direct self-build invocation lacked the standard library
root and stopped before compiling. With both roots set, the saved
v10 compiler reproduced the v9 and v10 candidates byte for byte.
Regeneration produced identical stage 2, 3 and 4 compiler bytes
and reproduced the standard library artifact and transcript.
The checked-in compiler stays v9. There is no website impact or
change to published syntax or bytecode.

Full local make check passed in 1,091 seconds, exceeding the advisory
120-second target. The refreshed seed matched the measured v9 candidate.
Hosted integration remains pending.

The [follow-up comparison](refreshed-compiler-comparison.md) measures
both refreshed compilers against the pre-concurrency VM.

## Local evidence

SHA-256 digests identify files under `/tmp/balanced-assembly`.

```text
43c0f639271737adc0b8835d06ce7326934a4777d3e6032b3ef3167158222d67  vm
a5e96feaa24fbc1707dcbb797eda93e30a431f1e583822e1dc197dc2c9f3fb16  base9.bc
a72df122ddf9052c9bc6c7617854e5632bed7453d143e5c2553d5116b411ad93  base10.bc
056a9b2331a6abe9aab08d8da98a12f243fb588233fd0a5a5bb9e45fbf2ea214  new9.bc
94975561a00f997900e672a88fa90955b640469ab673e334be18390cf9a7fad0  new10.bc
2fcdab35f87692f78f5425ca06a8a5908e76e36e1497372d172adc0ce7605815  run.cjs
573d67593c8be16f09430fe3f924b44f829ed70853f8bc9c47f61660e1d0f092  report.json
fe36b1f7844e12fbd336fe2de5e47b6ef969f21fa33554c06005f4ff46cebf78  probe/report.json
7b3c5aa00df74eba346330f5b9779ce7c4741b576c245de1379bbdd5aecfa817  sorted/new9.bc
555a78d46a8805f46ec7ef8c81c5065d909d2d8aa1adf53f1aa1652ee2cafe98  sorted/new10.bc
2fcdab35f87692f78f5425ca06a8a5908e76e36e1497372d172adc0ce7605815  sorted/run.cjs
b9d866ad309b4bf976a91908af8289d5cbf06dbf53814d1cff3f3e15b496958b  sorted/report.json
5e2deecf2fdfedc1ce80be216db317b8d7da3081ed14111ebc27c84208abac41  sorted/probe/report.json
e78e19fc0fc87aa11f00efd81991cc91c65a93ed30e67c68a40e1b37cf512fef  sorted/seed.log
fa76955dc4a573b7e8740f6ec5d724ac82bb602ab69d316f72aae4ded724b551  verify.cjs
```
