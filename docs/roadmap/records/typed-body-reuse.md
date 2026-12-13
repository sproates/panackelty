# Reusing checked bodies for v10 output

GI#789 and GI#263. Two isolated compiler prototypes at b075494f
tested whether storing checked bodies would speed up the next edit.
Both reused 67 of 70 modules. Neither justified its cold build and
memory costs. The compiler still uses whole-artifact hits for v10.

## Why the current cache is insufficient

The [writer profile](typed-function-ordering.md) measured 6.49 CPU
seconds for body checking and anonymous function discovery. The
[existing body cache](../../internals/COMPILER_PERSISTENT_REUSE.md)
can reuse plain bodies, but the
[schema](../../../scripts/body_cache_schema.json) drops call and
assignment evidence, callback contracts and expression type checks.
The [v10 writer](../../../src/bytecode/typed_body_codec.panack)
reads those fields when lowering native and indirect calls, assignments,
collection callbacks and print arguments. Its checker also enables
typed guard retention. A plain cache hit cannot be treated as a typed
check.

With the plain body fallback selected and source summaries disabled,
a diagnostic run of the current v10 compiler emitting default output
took 5.72 CPU seconds to save bodies cold and 4.42 to read 67 modules
after an edit. Both outputs matched the frozen references. This
measured the cost of the existing codec before adding typed data.

## Two experiments

Both prototypes ran in separate source archives. They used a distinct
module key prefix and filenames, keeping the existing module identity,
source, global declaration, implicit core, root and transitive import
inputs. The whole-artifact check remained first. On a miss, the
driver loaded complete sources and decoded matching private entries.
Only body checking could be skipped. Signatures, guards, global effects,
reachability, function ordering, type tables and lowering still ran.
Successful builds saved freshly checked modules.

1. **Body** extended the generated codec with function check status,
   expected types and acceptance for call arguments and assignments,
   callback operation, type and acceptance, and the context, span,
   actual type and acceptance for body type checks.
2. **Sparse** kept the same checker and cache policy. It omitted
   argument evidence for direct non-intrinsic declarations, kept
   type checks only for print and eprint arguments and used a single
   byte when both callback and print evidence were empty.

The 70 module files after the edit totalled 17,219,840 bytes in the
first experiment and 11,829,067 in the second, excluding whole-artifact
and input files. These are disposable experimental formats. Neither
compiler is a seed or a release candidate.

## Timings

A fixed VM ran both compiler artifacts as v10 and emitted v10. Each
experiment ran the candidate then the current compiler in round one
and reversed that order in round two. Each side used a fresh cache
and separate processes for the initial build, unchanged hit and edit.
The [frozen comparison](cumulative-v10-performance.md#method) uses
247 files with one edit to `module_cache.panack`. All 24 builds matched
the [two pinned v10 outputs](cumulative-v10-performance.md#v10-output).
The harness checked cache traces, stdout, exit status and input hashes.

The two numbers in each cell follow round order. CPU adds user and
system time. Peak RSS is the process high-water mark. Instructions
are native instructions retired. Runs used `/usr/bin/time -l` on
an Apple M5 Pro with macOS 26.5 under ordinary desktop load. There
were no exclusions. Two pairs screen for cost, with limited evidence
about small timing differences.

| Trial | Compiler | Cache | Wall s | CPU s | Peak RSS MiB | Instructions bn |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| 1 | Current | cold | 16.83 / 16.76 | 16.52 / 16.46 | 599.06 / 597.97 | 396.75 / 397.11 |
| 1 | Current | warm | 0.04 / 0.04 | 0.04 / 0.04 | 57.02 / 57.02 | 0.73 / 0.73 |
| 1 | Current | edited | 16.71 / 16.72 | 16.59 / 16.67 | 601.13 / 615.39 | 397.20 / 397.04 |
| 1 | Body | cold | 28.38 / 28.04 | 27.66 / 27.52 | 598.22 / 606.22 | 668.66 / 667.67 |
| 1 | Body | warm | 0.04 / 0.04 | 0.04 / 0.04 | 57.28 / 57.27 | 0.73 / 0.73 |
| 1 | Body | edited | 18.81 / 18.81 | 18.55 / 18.64 | 810.19 / 812.63 | 442.29 / 442.16 |
| 2 | Current | cold | 17.12 / 16.91 | 16.80 / 16.43 | 617.08 / 621.08 | 397.05 / 396.79 |
| 2 | Current | warm | 0.05 / 0.04 | 0.04 / 0.04 | 57.17 / 56.88 | 0.75 / 0.74 |
| 2 | Current | edited | 16.72 / 16.69 | 16.53 / 16.60 | 590.30 / 608.16 | 397.44 / 397.29 |
| 2 | Sparse | cold | 24.96 / 24.25 | 24.13 / 23.85 | 612.89 / 605.88 | 571.90 / 571.73 |
| 2 | Sparse | warm | 0.04 / 0.04 | 0.04 / 0.04 | 57.17 / 57.16 | 0.74 / 0.74 |
| 2 | Sparse | edited | 16.43 / 16.47 | 16.29 / 16.34 | 642.94 / 663.69 | 385.18 / 385.14 |

Body slowed both edited builds by about 2.1 s. Sparse saved 0.29
and 0.22 s, at the cost of 7.84 and 7.34 s extra cold and 52.64
and 55.53 MiB more peak RSS after editing. At the mean observed
difference, recovering the initial cost would take about 30 similar
edits. That estimate assumes the same hit rate and saving each time.

## Where the time went

Separate diagnostic VMs sampled process CPU time on entry and return
from the named compiler functions. Each ran a cold build and the
same edit. The table includes child calls. The writer column covers
the complete typed module pass, including any fresh body checks.

| Prototype | Build | Module keys s | Read bodies s | Writer s | Save bodies s |
| --- | --- | ---: | ---: | ---: | ---: |
| Body | Cold | 0.133 | 0.000 | 12.541 | 9.728 |
| Body | Edited | 0.138 | 6.904 | 7.238 | 0.284 |
| Sparse | Cold | 0.154 | 0.000 | 12.517 | 6.198 |
| Sparse | Edited | 0.131 | 4.735 | 6.620 | 0.202 |

An initial diagnostic used an unresolved compiler path and produced
no cache trace. We corrected the path and verified the expected
miss, module hit count and store before using the readings above.
The uninstrumented timing series used canonical paths throughout.

## Invalidation checks

A separate project had an entry importing a bridge and an independent
helper. The bridge imported a leaf. Implicit core made five modules.
Both prototypes ran each case with the cache enabled and again with
the cache disabled. Successful pairs produced identical bytes and ran
with the expected output. The error case matched status and diagnostic.
Both prototypes gave identical case reports.

| Change | Module hits | Result |
| --- | ---: | --- |
| Empty cache | 0 | Fresh output |
| Unchanged | Whole hit | Same output |
| Entry body | 4 | Rechecked entry |
| Leaf body | 2 | Rechecked leaf, bridge and entry |
| Leaf result changed from Nat to Str | 2 | Bridge return type rejected |
| Added a record and repaired leaf | 0 | Global invalidation |
| Edited implicit core | 0 | Global invalidation |
| Truncated module files and changed entry | 0 | Fresh output |
| Helper with assignment, closure, indirect call and map | 3 | Rechecked helper and entry |
| Entry edit using cached helper | 4 | Same result as fresh checking |
| Helper with print | 3 | Rechecked helper and entry |
| Entry edit using cached print | 4 | Same output as fresh checking |

These checks cover dependency behaviour on the selected fixtures.
They do not establish complete handling of packages, concurrent
publication, all malformed inputs or every diagnostic. The prototypes
did not implement the production publication recheck. No experimental
cache reader or writer was added to the product.

## Decision

Keep the dependency model for the next experiment. Reconstructing
entire checked trees consumes most of the useful saving before
lowering starts. The compiler maintainer should next measure a
smaller unit of reuse, starting with the cost of recording typed
function code and its dependencies. A cached function needs its
effect facts, reachable calls, and a way to resolve references to
the current declaration and type tables. A change in sorted function
order or type discovery can shift indices even in an untouched
module. Test those shifts, fresh diagnostics and byte equality before
considering reuse of encoded output. Keep mapped output on its fresh
path during the experiment.

Performance acceptance remains open. This evidence changes no
compiler, cache format, bootstrap seed or website files. Hosted
validation remains for integration into next.

The [compiled function trial](typed-code-reuse.md) followed this up
by retaining fresh body checks and reusing instruction bytes.

## Local evidence

SHA-256 digests identify the local artifacts, modified prototype
sources, harnesses and reports.

~~~text
58be02658c1bd2762d74ab8ddd2d604c594171d080fa9ee940f1b05303c1b623  cc.bc
c220734a5b0d22d8e5b0f196c32299d9fde81b69e8a6168e54836b36df197abe  proto.bc
413661b7071cdd9b20f28299f7b78d0473e565e7aaaab98e71917c79b3ae4299  lean.bc
66a40f4588d3494ad8a68036d195018434650da443d8780ccd0c5b139c99f492  trial/src/compiler/driver.panack
87e88453dc4b9ed4f959fe8455c7f73e69d6939bba1f3e3681311ad7c4e79685  trial/src/compiler/module_cache.panack
e5496e5464536f277a168d144ec7625911d110b054cee5decc70e5a4cef15d18  trial/src/compiler/body_cache_codec.panack
70e0c368c81dcf51479620e0743b9794fd88d56e517255c7f7c9003bbd99bdf1  trial/src/bytecode/typed_body_codec.panack
17912810cf99ff7d4fbd7e7b2ef5481d855abfd737bea00b1f28a2d844e66642  lean/src/compiler/body_cache_codec.panack
761da7def2bee49ad7f4f4ec91cf6f0adbc44900e9cc73b92e019d46bc34ada3  fallback.cjs
2404991145ccbb925e1155c7f98c9f30d929af143e4eb499c1e6faaf2a0d6034  cold.log
1226b10883856d9a508e632240019850deeef1bddebbd43359dc793ad2f502b0  edited.log
b5ac5ec546cc4be2cb0bf9d5c50ff20544ec730bca8a454edca147223ca3ad10  test/current
3928e5eecfd41b687f8a2e46d395d6f439baeb0099e726ee9549fe2ff2e66c68  test/run.cjs
cd901dfe2f6c4e0679e870e8f71c0c16b137792a6f019d4eabd8f7e5b31ea44d  test/report.json
b5ac5ec546cc4be2cb0bf9d5c50ff20544ec730bca8a454edca147223ca3ad10  lean-test/current
3928e5eecfd41b687f8a2e46d395d6f439baeb0099e726ee9549fe2ff2e66c68  lean-test/run.cjs
f665aae356c727fd919274b82c3fc67f36a879e1884546a4f2e07a72f609cc54  lean-test/report.json
ab1a5bd997104d7e2ff9ba24ac840fb8c2fdf4fdd7c6443cbe0b7bd7add900de  cost/gen.cjs
1279f51efa8d03bc374fb48f4b79ab28ebf09250e775e505cd105d04eaa7a3f4  cost/probe.cjs
be76daa967c0de3f256e42bda23be43753f7a88b33b62b5ae329c0a851c7d2be  cost/all.log
ab1a5bd997104d7e2ff9ba24ac840fb8c2fdf4fdd7c6443cbe0b7bd7add900de  lean-cost/gen.cjs
68746d080cbeced4364a521afa0379a35c5ba03a29bf891e71d2f28f4ab04890  lean-cost/probe.cjs
83a33c065cf1c2382fbc5eb3bd99c6cd63310ea8d062e858e68eb720405cd4c7  lean-cost/all.log
b981a806d707aa1e761e558ebb5df2a8395dd66a0f3183468a14cb26d41486cd  verify.cjs
c800f75484b2bbf1bc9d443d01e8dcde77662f13bb84385dac2dede79ac56309  extended.cjs
1d677bb62c5f318034490ca16385287400197b753895be31f84a7a63814350f1  lean.cases
1d677bb62c5f318034490ca16385287400197b753895be31f84a7a63814350f1  proto.cases
~~~
