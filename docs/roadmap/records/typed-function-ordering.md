# Ordering functions for v10 output

GI#789 and GI#263. The [cumulative comparison](cumulative-v10-performance.md)
found that an uncached v10 output build retired about 806 billion
instructions. The compiler spent roughly half of them ordering
functions. This change removes most of that work.

## What changed

The [typed writer](../../../src/bytecode/typed_body_codec.panack)
used to rebuild an ordered prefix for every function. Insertion
compared names by repeatedly passing the whole name table to
`typed_function_name`. Comparisons and copying could both grow
quadratically.

After reachability and the existing function and binder limits,
the writer now pairs each selected body with its emitted name once
for sorting. It uses the [standard stable merge sort](../../../src/stdlib/core.panack)
with the same strict string comparison, then extracts the bodies.
Equal names retain discovery order. Both mapped and unmapped
output use the same ordered list. The name comes from the existing
identity table, including module prefixes and generated closure
names. Neither dependency traversal nor the wire format changes.

## Locating the cost

Two separate diagnostic runs compiled the frozen source without
caching. An isolated VM sampled process CPU time and retired
instructions at boundaries in the disassembly of
`compile_typed_modules_mode`. Each row includes called functions.
Ranges include the first PC and exclude the second. The entry
and exit rows include the rest of the process. Probes affect
instruction counts, so the measurements below are for attribution.
Both diagnostic runs reproduced the reference output.

| Phase | Original PCs | New PCs | CPU s before | CPU s after | Instructions bn before | Instructions bn after |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| Startup through writer entry | start–0 | start–0 | 3.736 | 3.785 | 92.312 | 92.289 |
| Graph, signatures and guards | 0–345 | 0–345 | 0.722 | 0.721 | 18.711 | 18.703 |
| Body checks and anonymous functions | 345–438 | 345–438 | 6.439 | 6.494 | 150.918 | 150.876 |
| Effect checks | 438–460 | 438–460 | 0.350 | 0.364 | 7.081 | 7.110 |
| Reachability and limits | 460–638 | 460–638 | 0.652 | 0.692 | 15.373 | 15.375 |
| Function ordering | 638–688 | 638–667 | 14.729 | 0.055 | 412.694 | 1.271 |
| Declarations and schema setup | 688–1503 | 667–1482 | 0.117 | 0.117 | 3.168 | 3.160 |
| Function lowering and encoding | 1503–2054 | 1482–2033 | 4.763 | 4.595 | 114.195 | 113.788 |
| Assembly, return and write | 2054–exit | 2033–exit | 0.206 | 0.177 | 1.977 | 1.840 |

## Uninstrumented comparison

The VM was fixed at the build used at 3a6dd59a. A is the original
v10 compiler and C is the candidate v10 compiler. Both emitted v10
with `PANACKELTY_EXPERIMENTAL_TYPED=1`. Four rounds used AC, CA, CA,
AC on the same Apple M5 Pro running macOS 26.5. Each used the
[previous inputs and protocol](cumulative-v10-performance.md#method).
The harness checked 247 source files before each invocation. All
32 fresh processes produced the expected original or edited artifact.
The edit changed `module_cache.panack`. Cold and edited builds
missed and stored the artifact. All unchanged runs hit the cache.

Tables show separate medians and median paired changes. Negative
changes mean the candidate used less. CPU sums user and system
time. Peak RSS is the process high-water mark. All measurements
used `/usr/bin/time -l` with no exclusions. Desktop activity was
uncontrolled.

| Workload | Build | Wall s | CPU s | Peak RSS MiB | Instructions bn |
| --- | --- | ---: | ---: | ---: | ---: |
| uncached | A | 31.395 | 30.995 | 587.133 | 806.163 |
| uncached | C | 16.980 | 16.560 | 596.977 | 396.493 |
| cold | A | 31.160 | 31.005 | 599.539 | 806.338 |
| cold | C | 16.665 | 16.600 | 604.992 | 397.079 |
| warm | A | 0.040 | 0.040 | 57.031 | 0.723 |
| warm | C | 0.040 | 0.040 | 57.008 | 0.723 |
| edited | A | 31.070 | 30.910 | 595.766 | 806.736 |
| edited | C | 16.635 | 16.540 | 617.688 | 397.350 |

| Workload | Comparison | Wall s | CPU s | RSS MiB | Instructions bn | Wall changes by round, s |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| uncached | A → C | -14.700 | -14.690 | 14.531 | -409.767 | -15.720, -14.480, -14.920, -13.980 |
| cold | A → C | -14.430 | -14.390 | 5.836 | -409.305 | -14.370, -14.390, -14.470, -14.670 |
| warm | A → C | 0.000 | 0.000 | -0.023 | 0.000 | 0.000, 0.000, 0.000, 0.000 |
| edited | A → C | -14.470 | -14.390 | 13.820 | -409.422 | -14.490, -14.730, -14.450, -14.190 |

The candidate saved 13.98 to 15.72 seconds in every substantial
pair. Comparing separate medians gives a 45.91% reduction uncached,
46.52% cold and 46.46% after an edit. Complete hits stayed at 40 ms.
Median peak RSS rose 9.84 MiB uncached, 5.45 MiB cold and 21.92 MiB
edited. All four edited pairs used more peak memory. This includes
the cost of temporary pairs and sorting but does not isolate their
contribution or establish retained heap growth.

## Validation

The typed source origin test now checks that disassembled names
are unique and sorted across entry functions, imports and closures.
Mapped and unmapped bytes, PC coverage, span attribution and saved
execution passed. The focused core enum suite covered 1,025 and
2,046 functions and rejection above the binder limit. Native oracle
artifact checks passed with the candidate seed. The v10 candidate
recompiled its own source to identical v10 bytes.

Seed regeneration produced identical stages 2–4 and matched the
measured v9 candidate. The seed digest verified. Canonical `make check`
passed in 1,049 s with a warning against the historical 120 s figure.
Unit took 656 s and bootstrap 90 s in parallel. Functional took 258 s,
release smoke 11 s and quick start 1 s.


## Decision

Keep the stable sort. Leave the reachability loop alone for now.
The largest remaining measured phase is checking bodies. An edited
v10 output build still costs about as much as a cold one. The next
step for the compiler maintainer is to identify which typed body
checks can be reused after an edit, including the dependencies that
must invalidate them. Preserve diagnostics, source origins, effect
checking and exact artifact reproduction. Track peak memory alongside
time in the next comparison.

Performance acceptance remains open. This change does not alter
the release allocation or website. Hosted validation remains for
integration into next.

The [body reuse experiments](typed-body-reuse.md) measured restoration
costs and tested invalidation after edits.

## Local evidence

SHA-256 digests identify the local diagnostic builds, comparison
harness and outputs. The frozen original and edited references
are the two typed outputs from the cumulative comparison.

~~~text
25993a54d38059243e8ea942d0de9f39c403f68794e5bd3b5fb26a83ee9c86d5  gen.cjs
e244d6ff7f0419bbcedeb36604ee6e363e8b6ceed779ac4c6657316830a15957  op-cost-execute.c
10d23d5e1ddbde69d6339d7e43cd0d4064d6c6961f45395911eb4f5a3e2e1ffc  build.cjs
66481d6aeb0ff01d6f65bf223261e618f5edf7e2907249cfe6248429aba46336  profile.sh
abcaafeedbd463ed68fd05588c114557490fd71991a0a9cb2f0eebed9157eb2a  profile.log
156c712305b9371e64f1394a1bdbb97d5d654a78fab14a476cddbf2bc61c968f  mode
333cecc3473fba0d674a5f3f8ee89b4d1d61ce9fbf9244ee98149b9046850914  after/gen.cjs
d89d77a613bfa7377ca172a14e8eb5f3ee34425d76dcb72c09b8689935cc0361  after/op-cost-execute.c
2d2aed00f38d69b662a210b6a670e35d858aa127242e61f5377c69aba34edac0  after/profile.sh
0c18fda57d8cdcc595723de780d10fb153b7c0a9c805c359c2df4996bf0d5f23  after/profile.log
3557cccf7bcf0193868caeac35194f0b231b1aa08f8a5827f235f18eaa53f3f4  candidate-mode
b5ac5ec546cc4be2cb0bf9d5c50ff20544ec730bca8a454edca147223ca3ad10  pairs/early
fc4394aa9c72b87bcfec5e22aa8892da8b9ec694b2dcc4dca2d90de571f3bf33  pairs/early.bc
58be02658c1bd2762d74ab8ddd2d604c594171d080fa9ee940f1b05303c1b623  pairs/current.bc
bff95ccaaff9ff85c5bfd1cb1d597d74af1c6b768ea04b55d86371760f610021  pairs/run.cjs
b3f74ff60d2ea49914d12e1b222848c04367391c392596438ca79b65441bb000  pairs/report.json
2e2faf73c1f8005b3ced41705bcda530071e694e6ca02df8e2074f0f3ce9afed  pairs/summary.cjs
a72df122ddf9052c9bc6c7617854e5632bed7453d143e5c2553d5116b411ad93  pairs/0.bc
b9dac9c4c815ccedb3a1853395f429ac391c9c232240586d6625787a32e38d11  pairs/3.bc
566057802076dca97721e025ca53e3a07e09e2ec3df668b37451af961da9f678  candidate9.bc
58be02658c1bd2762d74ab8ddd2d604c594171d080fa9ee940f1b05303c1b623  self.bc
~~~
