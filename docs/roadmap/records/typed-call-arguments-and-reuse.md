# Typed call arguments and contract reuse

GI#789 and GI#263. This follows the [native lookup change](native-value-lookup.md)
at 5c308af1. The trials ran outside the checkout. Performance
acceptance remains open.

## Repeated arguments

A diagnostic VM counted the work charged by the runtime checker for
each function's arguments and returns. Each check began with its own
zero counter, as in production. One cold and one edited compilation
ran the refreshed typed compiler. All outputs matched the reference.
These counts describe validation work, not time or instructions.

The recursive byte join accounted for the most argument work.
The join passed the original array to each recursive call. The
name sort did the same. Checking whether local names shadow
imports repeatedly passed a set down the expression tree.

We tried two changes. The first wrapped the chunk and name arrays
in separate records before recursion. The second also put each set
of reserved import names in a record. The original array or set is
checked at record construction. The recursive calls can check the
record by type identity. This moves some work from arguments into
construction. The byte join also retains the original array-taking
entry point, adding one call per top-level join.

| Argument work | Cold baseline | Cold combined | Edited baseline | Edited combined |
| --- | ---: | ---: | ---: | ---: |
| Byte join including wrapper | 24,087,673 | 956,155 | 4,929,335 | 60,561 |
| Name sort | 4,329,138 | 11,748 | 4,329,138 | 11,748 |
| Import expression walk | 17,224,383 | 1,201,476 | 468,286 | 40,404 |
| All arguments | 166,991,265 | 120,569,202 | 26,967,208 | 17,287,823 |

Cold builds made 21,579,157 calls before the changes and 21,604,937
afterwards. The corresponding edited counts were 6,802,202 and
6,803,471. The argument work reduction was 27.80% cold and 35.89%
edited. The elapsed time savings were much smaller.

## Compiler comparisons

The two series used the [same method](native-value-lookup.md#comparison)
on an Apple M5 Pro running macOS 26.5. Each used its own control
runs. Four rounds rotated both compiler encodings and both revisions
through every position. Each compiler built the frozen 8cbacad6
source in fresh processes with an empty cache, a complete hit and
an edit to module_cache.panack. Every edit reused 67 code modules.
All 96 outputs matched the reference bytes. Other desktop activity
was uncontrolled. No warmups, exclusions or replacements were used.

Arrows compare separate medians. CPU adds user and system time.
Paired changes subtract the baseline within the same round.

### Byte join and sort

| Compiler | Cache | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall changes s | Paired RSS changes MiB |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v9 | cold | 14.100 → 14.070 | 14.020 → 14.005 | 514.594 → 531.438 | 340.802 → 340.820 | 0.170, 0.020, 0.190, -0.250 | 48.266, 0.359, -34.078, 33.328 |
| v9 | edited | 5.690 → 5.810 | 5.675 → 5.750 | 223.344 → 223.359 | 144.748 → 144.732 | 0.220, 0.010, -0.030, 0.390 | -14.875, -4.234, 0.594, -0.438 |
| v9 | warm | 0.040 → 0.040 | 0.030 → 0.030 | 60.078 → 60.086 | 0.597 → 0.600 | 0.000, 0.000, 0.000, 0.000 | 0.016, 0.156, 0.031, -0.047 |
| v10 | cold | 15.185 → 15.215 | 15.120 → 15.130 | 539.172 → 548.094 | 365.127 → 364.048 | -0.050, 0.220, -0.160, -0.090 | -3.000, -0.859, 20.359, 29.281 |
| v10 | edited | 6.135 → 6.050 | 6.115 → 6.035 | 224.430 → 224.383 | 153.658 → 152.966 | -0.060, 0.080, -0.080, -0.230 | -0.422, -1.250, 0.328, 0.203 |
| v10 | warm | 0.040 → 0.040 | 0.040 → 0.040 | 57.000 → 57.016 | 0.693 → 0.693 | 0.000, 0.000, 0.000, 0.000 | -0.063, 0.203, -0.016, 0.031 |

### Byte join, sort and import checks

| Compiler | Cache | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall changes s | Paired RSS changes MiB |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v9 | cold | 14.000 → 14.090 | 13.925 → 14.025 | 531.531 → 512.742 | 340.932 → 340.938 | -0.250, 0.240, 0.130, 0.100 | -35.063, -23.547, -8.031, 1.375 |
| v9 | edited | 5.695 → 5.755 | 5.680 → 5.725 | 223.211 → 223.195 | 145.218 → 145.283 | 0.040, -0.030, -0.020, 0.250 | -0.250, 0.234, 0.141, 0.203 |
| v9 | warm | 0.040 → 0.040 | 0.030 → 0.030 | 60.016 → 60.109 | 0.639 → 0.634 | 0.000, 0.000, 0.000, 0.000 | 0.156, 0.031, 0.063, 0.063 |
| v10 | cold | 15.105 → 14.945 | 15.050 → 14.880 | 543.914 → 538.422 | 365.775 → 363.231 | -0.040, -0.160, -0.290, -0.030 | -1.344, -19.406, 22.797, -9.641 |
| v10 | edited | 6.055 → 6.035 | 6.045 → 6.020 | 226.438 → 225.703 | 154.117 → 153.376 | -0.020, -0.040, 0.050, -0.030 | -0.047, 1.734, 0.563, -2.516 |
| v10 | warm | 0.040 → 0.040 | 0.040 → 0.040 | 57.031 → 56.984 | 0.735 → 0.733 | 0.000, 0.000, -0.010, 0.000 | -0.047, -0.078, 0.016, 0.000 |

### Decision on compiler changes

Leave both changes out. With the bytecode changes alone, six of
eight substantial v9 builds slowed. The combined change improved
seven of eight typed builds but slowed five of eight v9 builds.
Its paired median cold saving of 0.100 seconds on v10 came with
an increase of 0.115 seconds on v9. The combined edited saving
on v10 was only 0.025 seconds. The evidence does not justify extra
records and helper calls in the default compiler.

## Call reuse

A separate diagnostic kept the unmodified typed compiler and
varied the number of idle contracts retained during an execution
step. The [existing implementation](scoped-call-reuse.md) holds
16. The diagnostic used the same binary and storage for 256
pointers in all modes. A runtime mask selected 16, 64 or 256
slots. Cleanup visited only the selected slots. Ownership,
budget checks, eviction and argument checks stayed in place.

Each of the six possible orders ran once. Each mode used a
fresh empty cache followed by the same edit. All 36 outputs
had to match the reference, with 67 code hits on every edit.
The measurements include diagnostic overhead and should only
be compared within this series. Peak charge is the highest
observed schema budget use. It excludes the slot array itself.
Compared with 16 pointers, a fixed table of 64 would cost
384 extra bytes per budget and 256 would cost 1,920 extra bytes.

| Build | Slots | Fresh calls | Idle hits | Peak charge B | Wall s | CPU s | RSS MiB | Instructions bn | Wall changes vs 16 s |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| cold | 16 | 3376127 | 13839191 | 156258490 | 15.230 | 15.090 | 530.852 | 366.176 | baseline |
| cold | 64 | 1137042 | 16078276 | 156264042 | 14.990 | 14.880 | 537.750 | 363.819 | -0.75, -0.31, -0.10, -0.07, -0.27, -0.05 |
| cold | 256 | 152908 | 17062410 | 156281314 | 14.975 | 14.905 | 547.078 | 362.620 | -0.66, -0.39, -0.22, -0.09, -0.47, -0.13 |
| edited | 16 | 823294 | 5813090 | 59340410 | 6.195 | 6.175 | 226.008 | 154.385 | baseline |
| edited | 64 | 103576 | 6532808 | 59345962 | 6.085 | 6.065 | 225.039 | 153.707 | -0.02, -0.09, 0.16, -0.10, -0.11, -0.31 |
| edited | 256 | 19397 | 6616987 | 59363522 | 6.145 | 6.120 | 227.000 | 153.680 | 0.03, -0.04, -0.25, 0.01, 0.15, -0.30 |

The 64-slot mode avoided 2,239,085 fresh allocations cold and
719,718 after the edit. Peak charge increased by 5,552 bytes in
both cases. All six cold and five of six edited runs were faster
than 16 slots. Moving from 64 to 256 saved only another 0.015
seconds on the cold median and increased the edited median by
0.060 seconds. We took 64 forward for comparison without counters.

## Fixed 64-slot VM

The next series changed only the slot count in schema.c and rebuilt
the ordinary VM. Both VMs ran the unchanged compilers from 5c308af1.
The four-round method and outputs were the same as in the compiler
comparisons above. Arrows now compare the 16-slot VM with 64 slots.
All 48 output files matched. The modified collision test filled
each slot before introducing one additional contract. Focused
schema, allocation failure, snapshot and typed execution checks
passed. Address and undefined behaviour sanitiser runs passed for
the schema, snapshot and typed execution checks.

| Compiler | Cache | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall changes s | Paired RSS changes MiB |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v9 | cold | 14.430 → 14.455 | 14.020 → 14.155 | 532.555 → 525.234 | 340.999 → 340.844 | -0.320, -0.020, 0.120, 0.130 | -14.094, -0.891, -3.109, 3.656 |
| v9 | edited | 5.720 → 5.765 | 5.695 → 5.755 | 223.367 → 223.438 | 145.070 → 145.139 | 0.010, 0.440, 0.060, 0.020 | -0.063, 0.203, -0.344, -0.063 |
| v9 | warm | 0.040 → 0.040 | 0.030 → 0.030 | 60.039 → 59.703 | 0.634 → 0.632 | 0.000, 0.000, 0.000, 0.000 | -0.344, -0.250, -0.266, -0.344 |
| v10 | cold | 15.385 → 15.260 | 15.050 → 14.985 | 543.273 → 548.328 | 365.838 → 363.478 | -0.260, -0.270, -0.210, 0.220 | 26.516, 13.328, -5.984, -1.375 |
| v10 | edited | 6.165 → 6.135 | 6.140 → 6.120 | 225.875 → 226.297 | 154.013 → 153.427 | -0.140, -0.010, 0.440, -0.020 | 16.984, -0.844, -6.063, 1.688 |
| v10 | warm | 0.040 → 0.050 | 0.040 → 0.040 | 56.992 → 56.789 | 0.729 → 0.732 | 0.010, 0.000, 0.000, 0.010 | -0.266, -0.156, -0.328, 0.500 |

The typed cold builds saved 0.235 seconds at the paired median.
Three of four were faster. All four v9 edits took longer, including
one 0.440 second increase. An increase of the same size occurred
in a different round for a typed edit.

### Saved programs

The [saved workloads](refreshed-compiler-comparison.md#what-was-measured)
ran in the same four orders using the existing bytecode. Each
process ran ten tree or fifty array repetitions. All 32 outputs
matched. Each typed tree run took 0.01 to 0.03 seconds longer
with 64 slots.

| Encoding | Program | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall changes s |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| v9 | retention | 1.360 → 1.355 | 1.350 → 1.340 | 50.578 → 50.602 | 34.331 → 34.327 | 0.100, 0.010, -0.040, 0.010 |
| v9 | arrays | 0.510 → 0.510 | 0.500 → 0.500 | 22.758 → 22.688 | 14.224 → 14.225 | 0.000, 0.000, -0.010, 0.090 |
| v10 | retention | 1.550 → 1.565 | 1.540 → 1.560 | 58.656 → 58.695 | 41.763 → 41.988 | 0.020, 0.010, 0.030, 0.010 |
| v10 | arrays | 0.585 → 0.580 | 0.575 → 0.570 | 22.797 → 27.383 | 16.202 → 16.245 | 0.000, -0.010, -0.010, 0.020 |

### Repeat on edits

A further eight pairs per encoding used the same module edit.
Each VM and compiler combination first populated its own empty
cache. Later rounds copied that cache back to the same path before
each build. Within each encoding the VMs alternated which ran first,
and each combination occupied each of the four positions twice.
All 32 edits reused 67 code modules and matched the edited reference.
The four initial builds matched the clean reference. No timing
observations were discarded.

| Compiler | Metric | 16 | 64 | Paired median change | Changes by round |
| --- | --- | ---: | ---: | ---: | --- |
| v9 | Wall s | 6.010 | 6.040 | 0.060 | -0.420, 0.100, 0.090, 0.040, -0.100, 0.010, 0.080, 0.090 |
| v9 | CPU s | 5.735 | 5.760 | 0.015 | -0.390, 0.090, 0.060, 0.020, 0.010, -0.030, 0.020, -0.090 |
| v9 | RSS MiB | 223.414 | 223.008 | 0.688 | 11.938, 1.563, 21.656, 1.594, -0.250, -11.859, -0.188, -12.078 |
| v9 | Instructions bn | 145.418 | 145.604 | 0.159 | 0.128, 0.043, 0.256, 0.207, -0.002, 0.203, 0.023, 0.190 |
| v10 | Wall s | 6.375 | 6.390 | 0.015 | 0.050, -0.040, -0.020, 0.100, 0.110, 0.140, -0.090, -0.110 |
| v10 | CPU s | 6.120 | 6.130 | -0.015 | 0.040, -0.040, -0.030, -0.050, 0.060, 0.030, -0.120, 0.000 |
| v10 | RSS MiB | 226.625 | 226.453 | -0.250 | -1.031, 0.984, -4.953, -9.672, 2.188, 0.531, -1.094, 2.031 |
| v10 | Instructions bn | 154.380 | 153.843 | -0.535 | -0.574, -0.509, -0.539, -0.531, -0.708, -0.733, -0.469, -0.446 |

The typed repeat used fewer native instructions in all eight pairs
but split wall time wins four to four. Six v9 edits took longer.
The v9 compiler does not use typed call contracts, so these runs
cannot establish that the extra slots caused the timing differences.
Binary layout, cache identity and desktop load can all affect results.

A separate count on the saved typed programs found exactly four
fresh allocations each at all three capacities. The tree recorded
47 idle hits and 10,485,680 live contract reuses. Arrays recorded
5,397 idle hits and no live reuses. Neither workload evicted an
idle contract. Enlarging the table has no allocation benefit here.

## Decision

Keep 16 slots. The cold typed compiler benefits from more reuse,
but the fixed VM did not repeat the diagnostic edit gains. It also
increased the space required by every schema budget and slowed all
four typed tree runs. Neither compiler experiment justified its
cost on v9. The original VM and test sources were restored. Only
records changed, with no release, runtime or website effect.

The runtime maintainer should next measure the cost per live
contract reuse, separating frame entry, argument validation and
reference management on the tree and compiler. The tree provides
a control with many calls and almost no fresh allocations. Keep
the existing ownership, work limits and validation semantics.
Performance acceptance and hosted integration remain open.

The [follow-up measurements](live-call-frame-setup.md) separated those
costs and tested reuse of frame storage.

## Local evidence

SHA-256 digests identify files under /tmp/direct-cost.

~~~text

263ab11006be95f25584ac41fc2f120f312b3df9e5479dd28a42117388fc2bfe  op-cost-execute.c
9015255f884f65c4f4cfff61f1dabdf85b9b03f366721e1020571f598b4e6077  profile.cjs
c5a2aca0d3756e21e6c3135c7bba2f916a1465580b3309e2b28395306054b317  after/profile.cjs
464f1ac1c0bd0913dff8c20f84810ff7e3d9473a492786244ebe9f564ab0cb1b  compare.cjs
9abc79c9e6492503a59a46ab534ca9b47baff3fd52aecf99014ddd6a5086e06a  counts.log
43c0f639271737adc0b8835d06ce7326934a4777d3e6032b3ef3167158222d67  vm
1548090bc164b1f8c3fb810efbe9159fec79b3f7070725e456abac8f489ef667  base9.bc
fc4394aa9c72b87bcfec5e22aa8892da8b9ec694b2dcc4dca2d90de571f3bf33  base10.bc
6a5c6645176d05d8e437f51cc8eeb7b49bb459945ac3395d25aa4650462629f0  new9.bc
2128aa537fcc1dfdb00f3874ea033e56582fd17b1dac0d36469064177586066f  new10.bc
1bdb28c7d26a746ea913eb68e8cc65a8d5491d4bf89178a0b18451998c5133e1  run.cjs
a01c209518ce5a158a1ccde550f6610d35f2a3ddf07196008dba74a76339c094  report.json
1ef5bfdca23c244910c05532d960d3ad025f5be7971f3b71823f4b9e0d8d75e7  report.cjs
4c4e5d38a0243faf5864c2ce1cb8e78da56d1beb57de6789340cfec1ca434e99  combined/new9.bc
5953dbf5c3f65ade54d5ecde07a0c167f6c719012d29c295b289c5ef6b5ae066  combined/new10.bc
a6feb90b127d9dece6a88b713114bba356fcaba17eaf47b174f829c4ce5f51c2  combined/report.json
43bc3229a340f4388fe49d9e07de64011e033a16c58e80fe651cc6644e820233  slots/op-cost-schema.c
f5afc2019c7eccfa956bfeb92fda13e54b3dc71860e79507d2d728866857cca4  slots/run.cjs
f90ef54e3cdca02158bcd94f1a2456f28d384adf37d9ab574d10962e07c21747  slots/analyse.cjs
1ff33fe79f89b4f82f16616a69bb0888b94a152c77444b88b1d3238a803fab3d  slots/cold/report.json
e64002490c1b8e974f13f0c2f59be42804ced2c344b9e239a41b7fa8be906fe9  slots/edited/report.json
590984b0bd64645ffbfc38276a476744f6abd1b4cb5ce728b161837b3e9b5828  slots/saved.cjs
d1f3690fadf7973644988d0fda7341fb7a900b56bff6d195475d5bd77270bb25  slots/saved.log
e01c8f30ad92a78bd16665426c9a0afb48c0d9b8470706db5c0a5c37b718df76  fixed/change.patch
43c0f639271737adc0b8835d06ce7326934a4777d3e6032b3ef3167158222d67  fixed/before
393506091d4430609e67e9c08152392afc554f294ca191af40a0a34d4ab48525  fixed/after
6afbe780bb79682dd99985c1801e3bb2665fbdff356c2abe8cc9120719339bda  fixed/run.cjs
015da217853d5e5dea11d7b439070b4732e8ce54681643801b6c964d63e0e996  fixed/report.json
0450433f3b5c864fcb90c77e0d8a815f2841cf6ce80f2abfac5f0cf8f451472d  fixed/saved.cjs
b6fd048dde66692962875a482c700ca23dbb5722f9e0c6bb9672f5af908dd35b  fixed/saved.json
1595b472d70054529ad66baeeed20fe90fee212d62df684ee500d0128ceb4c00  fixed/saved-report.cjs
679a2352dcca87536b95befb89a8820ae5a4b8d19c557de5f7d1240f21f2e994  fixed/repeat/run.cjs
72c47a5891daaab065179182a1d26c1f747673c21fae188882006ac37158ffdb  fixed/repeat/report.json
1b7deb94ff4f82f524d079ee2969b97648292dacb3a76c08dbe8e81916d3edb9  fixed/repeat/summary.cjs
~~~
