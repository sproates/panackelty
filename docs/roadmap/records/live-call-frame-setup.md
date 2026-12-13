# Live calls and frame setup

GI#789 and GI#263. The [previous trials](typed-call-arguments-and-reuse.md)
left the VM with 16 contract slots. On 3171c7e5 we measured what a
typed call still costs when the contract is already available.

## Where the work goes

A recursive call can borrow a live contract. A later call can take an
idle one after the last frame returns. Both still check the arguments
and set up a new frame. The tree made almost no fresh contracts.

| v10 workload | Fresh non-generic | Idle | Live | Generic |
| --- | ---: | ---: | ---: | ---: |
| Retention tree | 4 | 47 | 10,485,680 | 0 |
| Cold compile | 3,340,805 | 13,839,191 | 4,363,839 | 35,322 |
| Edited compile | 809,560 | 5,813,090 | 165,818 | 13,734 |

Estimated native instructions per entry, rounded for each of two runs.

| Workload and contract | Acquire | Identity | Arguments | Frame | Release | Whole |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Tree, live | 76 / 76 | 34 / 34 | 112 / 112 | 391 / 391 | 19 / 19 | 676 / 675 |
| Cold, live | 76 / 76 | 34 / 34 | 880 / 903 | 492 / 492 | 19 / 19 | 1,535 / 1,518 |
| Cold, idle | 71 / 71 | 34 / 34 | 234 / 238 | 395 / 393 | 19 / 19 | 802 / 799 |
| Edited, idle | 71 / 72 | 34 / 34 | 173 / 173 | 397 / 395 | 19 / 19 | 739 / 736 |

Frame setup accounted for over half of tree entry and roughly half
of idle compiler entry. Retaining the contract inside frame setup
took about 12 instructions. The cold compiler's live calls stood out
for argument checks. Including long samples raised those estimates
to 1,171 and 1,228 instructions. The edited compiler had only about
300 samples per live interval, so we focus on its frequent idle calls.

An isolated diagnostic VM counted acquisitions after the indexed
call preconditions. A xorshift32 draw per entry (seeds 93829 and
715234) selected at most one interval, each with probability 1/512.
The whole interval ran from contract acquisition through release of
the caller's temporary reference. It included the probes. Independent
samples need not add up to the whole.

We used process counters from `proc_pid_rusage`, subtracting the mean
of adjacent controls and the average corrected blank interval for
that group. The table excludes samples where any of the three reads
of interval cost reached 17,000 instructions or 8,000 cycles. Short
cycle differences were noisy enough to go negative. We use these
counts to choose experiments and measure elapsed time separately.
Both seeds gave identical call counts and the expected outputs.

## VM trials

Both trials leave contract reuse and argument validation alone.
The first lets a returning frame give its storage to another call
within the same advance. Each execution has one spare pointer for
each indexed local count from one to eight. The VM releases all
values before saving a block, clears locals on reuse and writes
stack entries before reading them. A larger stack, a second block
of the same size or an unwinding frame goes straight to free.
Zero-local and named frames keep their existing behaviour.

On a 64-bit build the pointers add 64 bytes per execution. At most
164 pointer slots (1,312 bytes before allocator overhead) can sit
idle across the eight sizes, including 16 operand slots per block.
Every advance drops its spares before yielding, waiting, completing
or reporting failure.

The second trial also binds parameters directly into distinct empty
indexed slots and skips empty entries when discarding spares. Each
argument still passes the null check and is retained once.

## Comparisons

Both series compare an uninstrumented candidate with the original
VM on an Apple M5 Pro running macOS 26.5. Each uses the same refreshed
v9 and v10 compilers and frozen inputs as the
[16-slot control](typed-call-arguments-and-reuse.md#fixed-64-slot-vm).
The compiler encoding varies. Both emit the same v9 reference for
each source state.

Each round rotates the order of baseline v9, candidate v9, baseline
v10 and candidate v10 (0132, 1203, 2310, 3021). Each starts with an
empty cache, repeats unchanged, then edits `module_cache.panack`.
Each invocation uses a fresh process. Saved programs run separately
in the same order. We check input hashes, output bytes, cache traces
and saved program output. All timings are included.

Arrows compare separate medians from `/usr/bin/time -l`. CPU sums
user and system time. Paired changes subtract the baseline in the
same round. Desktop load was uncontrolled.

### Reuse only

| Compiler | Cache | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall changes s | Paired RSS changes MiB |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v9 | cold | 14.395 → 14.265 | 14.070 → 13.930 | 522.711 → 529.953 | 341.077 → 337.377 | -0.150, -0.680, -0.240, 0.530 | 12.016, 7.797, -0.297, -12.516 |
| v9 | edited | 5.700 → 5.715 | 5.680 → 5.680 | 223.414 → 223.430 | 145.051 → 143.405 | -0.080, -0.030, -0.040, 0.100 | 0.016, 2.234, -0.078, 0.078 |
| v9 | warm | 0.040 → 0.040 | 0.030 → 0.030 | 60.086 → 59.844 | 0.631 → 0.631 | 0.000, 0.000, 0.000, 0.000 | -0.203, -0.156, -0.672, -0.266 |
| v10 | cold | 15.415 → 15.490 | 15.120 → 15.185 | 533.188 → 526.711 | 365.957 → 362.040 | 0.200, 0.020, -0.230, 0.180 | -26.656, 6.594, 5.281, -4.203 |
| v10 | edited | 6.150 → 6.085 | 6.135 → 6.065 | 224.547 → 224.055 | 153.980 → 152.465 | -0.010, 0.020, 0.030, -0.200 | -16.281, -0.109, 2.656, -4.078 |
| v10 | warm | 0.045 → 0.045 | 0.040 → 0.040 | 57.055 → 56.805 | 0.726 → 0.725 | 0.000, 0.000, 0.000, 0.000 | -0.188, -0.219, -0.328, -0.203 |

| Encoding | Program | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall changes s |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| v9 | retention | 1.360 → 1.320 | 1.345 → 1.295 | 50.570 → 50.563 | 34.240 → 32.303 | -0.070, -0.030, 0.000, -0.090 |
| v9 | arrays | 0.525 → 0.515 | 0.510 → 0.505 | 23.523 → 22.813 | 14.230 → 14.223 | 0.000, -0.030, -0.020, 0.020 |
| v10 | retention | 1.565 → 1.555 | 1.550 → 1.540 | 58.648 → 58.656 | 41.766 → 39.924 | -0.010, -0.050, -0.010, 0.010 |
| v10 | arrays | 0.575 → 0.570 | 0.570 → 0.560 | 22.797 → 22.844 | 16.202 → 16.198 | 0.000, -0.020, 0.000, 0.000 |

Reuse alone reduced the median instruction counts on cold and edited
builds. The median paired wall changes were −0.195 s cold and −0.035 s
edited on v9, +0.100 s and +0.005 s on v10.

### Reuse and direct parameter binding

| Compiler | Cache | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall changes s | Paired RSS changes MiB |
| --- | --- | ---: | ---: | ---: | ---: | --- | --- |
| v9 | cold | 14.515 → 14.155 | 14.165 → 13.830 | 523.859 → 518.555 | 340.868 → 335.325 | -0.130, -0.450, -0.490, -0.260 | 18.813, -32.078, 24.219, -29.422 |
| v9 | edited | 5.795 → 5.665 | 5.750 → 5.645 | 223.242 → 223.336 | 145.145 → 143.121 | -0.850, -0.140, -0.020, -0.070 | -0.016, 10.266, -0.234, -0.125 |
| v9 | warm | 0.040 → 0.040 | 0.030 → 0.030 | 60.078 → 59.836 | 0.636 → 0.634 | 0.000, 0.000, 0.000, 0.000 | -0.094, -0.203, -0.438, -0.281 |
| v10 | cold | 15.495 → 15.515 | 15.180 → 15.180 | 548.914 → 523.758 | 365.587 → 361.108 | -0.130, 0.120, 0.100, 0.020 | -3.672, -8.078, -27.969, -31.063 |
| v10 | edited | 6.165 → 6.160 | 6.110 → 6.145 | 224.445 → 226.227 | 154.016 → 152.265 | -0.040, 0.060, -0.060, 0.090 | -0.406, 8.484, 3.125, 0.391 |
| v10 | warm | 0.040 → 0.040 | 0.040 → 0.040 | 57.031 → 56.711 | 0.734 → 0.728 | -0.010, 0.000, 0.010, 0.000 | -4.484, -0.391, -0.016, -0.344 |

| Encoding | Program | Wall s | CPU s | Peak RSS MiB | Instructions bn | Paired wall changes s |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| v9 | retention | 1.330 → 1.285 | 1.325 → 1.275 | 50.594 → 50.570 | 34.329 → 32.036 | 0.000, -0.040, -0.070, -0.020 |
| v9 | arrays | 0.505 → 0.505 | 0.500 → 0.495 | 22.703 → 22.797 | 14.223 → 14.223 | -0.010, 0.010, 0.000, 0.010 |
| v10 | retention | 1.560 → 1.515 | 1.550 → 1.510 | 58.656 → 58.672 | 41.764 → 39.819 | -0.040, -0.040, -0.050, -0.020 |
| v10 | arrays | 0.575 → 0.585 | 0.565 → 0.580 | 23.281 → 23.055 | 16.201 → 16.199 | 0.010, 0.020, 0.000, 0.000 |

The second trial improved all four v9 cold and edited pairs and
all four v10 tree pairs. The slow 6.48 s v9 baseline edit contributed
the largest saving. Median paired changes were −0.355 s cold and
−0.105 s edited on v9 and +0.060 s cold and +0.010 s edited on v10.
The v10 array median rose 0.010 s with almost unchanged instructions.
Peak RSS varied by tens of MiB on cold runs. We cannot attribute
those swings to the small storage bound.

### Storage use

A separate build of the second trial counted blocks taken from
spares and allocations for indexed frames with at least one local.
The large column is the subset of allocations above eight locals.
Both compiler runs produced the reference bytes, including after
the edit. The tree returned the expected output in both formats.

| Workload | Allocated | Large | Reused | Peak spare slots | Spare slots at exit |
| --- | ---: | ---: | ---: | ---: | ---: |
| Tree, either encoding | 5,242,844 | 0 | 5,242,887 | 74 | 0 |
| v9 cold | 8,833,399 | 5,424,318 | 10,794,208 | 164 | 0 |
| v9 edited | 1,900,824 | 672,810 | 4,332,136 | 164 | 0 |
| v10 cold | 9,790,874 | 6,463,636 | 9,836,793 | 164 | 0 |
| v10 edited | 2,196,460 | 991,393 | 4,036,584 | 164 | 0 |

### Repeat on edits

Each VM and compiler combination populated its own cache once.
We copied that state before each subsequent edit. Eight rounds
used 0132, 2310, 1023 and 3201 twice. Each edited run had 67
code module hits. The four initial cold runs only seed this series.

| Compiler | Metric | Baseline | Candidate | Paired median change | Changes by round |
| --- | --- | ---: | ---: | ---: | --- |
| v9 | Wall s | 6.010 | 5.970 | -0.060 | -0.160, -0.020, -0.010, -0.180, -0.060, -0.060, 0.080, -0.260 |
| v9 | CPU s | 5.775 | 5.695 | -0.085 | -0.150, -0.020, -0.100, -0.150, -0.070, -0.030, -0.030, -0.120 |
| v9 | RSS MiB | 223.555 | 224.680 | 0.438 | -0.688, -2.016, 0.734, 1.578, 3.172, 0.141, 3.219, -2.516 |
| v9 | Instructions bn | 145.491 | 143.491 | -1.978 | -1.971, -2.061, -2.016, -1.984, -2.054, -1.947, -1.963, -1.906 |
| v10 | Wall s | 6.425 | 6.335 | -0.055 | -0.400, -0.050, -0.200, -0.060, -0.050, -0.280, 0.080, -0.050 |
| v10 | CPU s | 6.200 | 6.080 | -0.065 | -0.400, -0.060, -0.170, -0.050, -0.030, -0.170, 0.050, -0.070 |
| v10 | RSS MiB | 224.148 | 225.383 | 1.680 | -0.688, 13.875, 2.875, -0.344, 0.516, 13.266, -16.891, 2.844 |
| v10 | Instructions bn | 154.478 | 152.523 | -1.897 | -1.864, -1.981, -1.737, -1.797, -2.113, -1.930, -1.674, -2.018 |

## Decision

Keep reuse with direct binding. The v10 tree median fell from 1.560 s
to 1.515 s. All four pairs improved. Seven of eight repeated v10
edits finished sooner, with a median paired saving of 55 ms and
1.897 billion fewer native instructions. That modest result varies
between series. The first four edits were mixed and the cold runs
showed no convincing time saving. There is no claim of a memory win.

The v9 comparisons help distinguish shared frame costs from typed
checks. The runtime maintainer should use v10 for routine timing
and bring back the v9 control when it answers a specific question.
The next experiment should identify which argument types and
functions account for the long validation intervals on live v10
calls. Compare their contribution on cold and edited builds before
changing the checker. Keep generic checks and work limits intact.

Performance acceptance remains open. The VM change has no effect
on bytecode layout, the language or the website. Hosted checks
remain for integration into next.

The [argument profile](scalar-array-validation.md) identified repeated scalar
arrays in the byte join and name sort.

## Checks

Two calls in one advance save one allocation compared with a yield
between calls. The test checks live allocation and reference counts
at each stop. A skipped store in the next callee still leaves an
unbound local. The allocation failure sweep grows a reused block
twice with live values. Focused runs covered local bindings, stack
growth, fault injection, snapshots and typed execution, including
AddressSanitizer and UndefinedBehaviorSanitizer runs.

Canonical `make check` passed in 1,053 s. Unit took 672 s and bootstrap
89 s in parallel. Functional took 256 s, release smoke 11 s and quick
start 1 s. The historical 120 s comparison still produced a warning.


## Local evidence

SHA-256 digests identify the local probes, inputs, candidates and
reports. No diagnostic code is linked into the measured VMs.

~~~text
7705448084c161dfdf5173e1d58c1e042579c33b80d66748f718f05b86db1e87  setup.cjs
69cdb6383604c7a250fa2b7999c390f1e029596925b6f0195477bb309685a0ff  op-cost-execute.c
26d1cc96a44ef59b3beaa6e84e8fc34b91839f1c44085353427db75682337c13  schema.c
17d3b88a1028d29ff0286a63c38db86314e298d125902ebbe8abee860d81e5ac  run.cjs
9749b4528a235ef9c32c0db63f91aeee0175b7be5cda5703481448d941a46eda  summary.cjs
aaa0d1d2eee31aec2e93660c0f3b864f2aa6a8d1c701016c8bf486ef9d5a5d21  results
1548090bc164b1f8c3fb810efbe9159fec79b3f7070725e456abac8f489ef667  base9.bc
fc4394aa9c72b87bcfec5e22aa8892da8b9ec694b2dcc4dca2d90de571f3bf33  base10.bc
43c0f639271737adc0b8835d06ce7326934a4777d3e6032b3ef3167158222d67  trial/before
7d2115277eef3f2864683902e5a6b8a3e75460d492ceb4cd06f5cef39861fb61  trial/after
0142bcaa6b10d388ed779623c4dd678bff4de006e009336cb7b9365c9e2deccd  trial/execute.c
6afbe780bb79682dd99985c1801e3bb2665fbdff356c2abe8cc9120719339bda  trial/run.cjs
0c69bfbf7e51d4adf2dd80f586ff06fde99e8f72c6428029e6251f356bb6bc80  trial/report.json
dddb2577f82b032bec42be071eebda3c98d0d3f9afdcbfa41fa6a742c2e645b8  trial/saved.json
1ef5bfdca23c244910c05532d960d3ad025f5be7971f3b71823f4b9e0d8d75e7  trial/report.cjs
0450433f3b5c864fcb90c77e0d8a815f2841cf6ce80f2abfac5f0cf8f451472d  trial/saved.cjs
1595b472d70054529ad66baeeed20fe90fee212d62df684ee500d0128ceb4c00  trial/saved-report.cjs
43c0f639271737adc0b8835d06ce7326934a4777d3e6032b3ef3167158222d67  direct/before
d56bf711e74733223e85203f89aebae3addf2ef98358dc02a73056c488283b11  direct/after
742d52a76c5d76401e8539be1855d4865ae4a64f568b6fe208246ca51e79218e  direct/execute.c
6afbe780bb79682dd99985c1801e3bb2665fbdff356c2abe8cc9120719339bda  direct/run.cjs
de14c978a9a5d1dd91ccf294103c7a43f189fc05d90ddb9988544bce26c9c88f  direct/report.json
3d8c2b4a3a991af3a42eaef9edc0b889ba503b5feb78d0c9958295bd28fbc85e  direct/saved.json
1ef5bfdca23c244910c05532d960d3ad025f5be7971f3b71823f4b9e0d8d75e7  direct/report.cjs
0450433f3b5c864fcb90c77e0d8a815f2841cf6ce80f2abfac5f0cf8f451472d  direct/saved.cjs
1595b472d70054529ad66baeeed20fe90fee212d62df684ee500d0128ceb4c00  direct/saved-report.cjs
e8599d7d9e901b9e2c8878f49a0fb8197865889a38ed647d0c2ffabb8468b361  usage/prepare.cjs
f3c9b2cdbbd2789c74a951f2d8c2e222a2c45e21a5504ae3b7cec93a08847e01  usage/run.cjs
8ab62ad6321067a78d319d8168a2a8e73b40b84402955c19d6a0da4e98496b42  usage/op-cost-execute.c
5557487703f9cba7c6154d25c6fb2dfdfd00cb94a98a787b2bedbad3260adf7a  usage/cold/report.json
bd224b949ecef5a61628d1ad66c27e38f66cdc405462b77bd151b0048f5c8376  usage/edited/report.json
679a2352dcca87536b95befb89a8820ae5a4b8d19c557de5f7d1240f21f2e994  direct/repeat/run.cjs
e7db98e89bbb387a480dd363841e19a3b860afc56133d11d6d4d2d4dc4a96638  direct/repeat/summary.cjs
951f74e1a9aceec050e26878a439cf536ff130c6030775097cc839754312c92b  direct/repeat/report.json
~~~
