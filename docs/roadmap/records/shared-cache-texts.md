# Sharing the cache reader string table

GI#789 and GI#263, 13 December 2026. This implements the
[shared table trial](refreshed-compiler-comparison.md#trial-with-a-shared-string-table).
The generated decoder matches the measured candidate byte for byte.
The generator, its support template and the generated module change
together. The [cache design](../../internals/COMPILER_PERSISTENT_REUSE.md)
describes the in-memory table and the existing invalidation rules.

## Why this change

The edited build previously passed the string array through 596,351
reader field checks. The trial reduced the number of array checks
to 272 by wrapping each table in a record. Every typed edit in the
four paired rounds improved, saving 0.21 to 0.41 seconds. The median
gap to v9 fell from 13.12% to 7.82% within that trial. Three of
the four v9 edits took slightly longer, prompting a wider comparison.

## Wider v9 comparison

The same Apple M5 Pro ran the VM and compiler artifacts from the
trial against the same frozen compiler source at 8cbacad6. Each
edit appended one character inside a string literal. The parser
edit changed a diagnostic, the source map edit changed a replay
label and the codec edit changed a body format marker. These were
temporary inputs. None of the edited compilers was run.

Each edit had its own uncached reference from the baseline compiler.
Each compiler populated a separate empty cache. Each measured process
started with a fresh copy of its compiler's populated cache at the
same path. The runner used the same command as the trial with
compile cache tracing enabled. It checked each output against the
uncached reference. Each pair ran in both orders twice. Other
desktop load was uncontrolled.

The first cold attempt did not report the required cache miss.
The runner then used the canonical VM path. The first parser edit
showed zero code hits and stopped the initial reuse check. The
comparison restarted with separate reporting for zero hits and
partial reuse. All 24 edits matched their respective references.

Wall and CPU times are in seconds. Arrows compare medians. The
paired columns give candidate minus baseline within each round.
CPU includes user and system time. RSS is in MiB.

| Edited module | Code hits | Wall | CPU | Paired wall changes | Paired peak RSS changes |
| --- | ---: | --- | --- | --- | --- |
| Parser | 0 | 15.595 → 15.335 | 15.470 → 15.205 | +0.35, -0.56, -0.33, -0.14 | -25.06, +20.05, +2.80, +11.17 |
| Source maps | 0 | 15.140 → 15.265 | 15.090 → 15.200 | +0.33, -0.08, -0.11, +0.14 | -13.34, -2.16, +19.31, +0.22 |
| Cache codec | 66 | 6.935 → 6.820 | 6.860 → 6.800 | -0.25, -0.05, +0.10, -0.38 | +11.11, +14.80, +0.72, +11.33 |

The parser and source map cases both reused 69 source summaries but
rebuilt all modules. Only the codec case directly exercises extensive
code reuse. It improved in three pairs and took 0.10 seconds longer
in one. The paired median instruction difference for that case was
-0.011 billion on a baseline of 171.067 billion. This small series
shows no consistent v9 elapsed time penalty.

Peak RSS increased in all four codec pairs. The paired median increase
was 11.22 MiB. The separate macOS peak memory footprint counter
fell in two pairs and rose in two. Neither counter measures live
objects directly.

## Live memory follow-up

Two further codec pairs ran in opposite orders with the
[allocation probe](cold-compiler-memory.md). They reused 66 code
modules and matched the reference. The probe sampled live heap
every 500,000 dispatches and at phase boundaries. Short peaks
can fall between samples. The diagnostic overlapped validation
and contributes no timings.

| Sampled measure in bytes | Baseline | Shared table | Change |
| --- | ---: | ---: | ---: |
| Peak live heap during module cache read | 172,976,640 | 173,018,416 | +41,776 |
| Peak live heap across the build | 221,725,104 | 221,729,056 | +3,952 |
| Cumulative requests in the instrumented files | 7,516,957,953 | 7,517,002,719 | +44,766 |

Both pairs gave the same figures. The largest live sample was
during serialisation and cache checking. The probe found no
comparable increase in live heap. It cannot establish why the
ordinary runs used more resident memory. The compiler maintainer
should retain the shared table for the typed improvement and
repeat the resident comparison on the integration build before
performance acceptance under GI#789 and GI#263. The typed tree
memory finding also remains open.

## Verification

The [codec fixture](../../../tests/typed_cache_intrinsics.cjs)
runs the generated decoder under both encodings after deleting
the input source. It checks retained state, a 65,530-entry table,
source positions and spans, invalid indices and a truncated table.
The native oracle checked unchanged-program artifacts. The typed
compiler reproduced both candidate encodings. Stages 2–4 matched the v9 candidate and reproduced the standard-library
artifact and transcript. The v9 candidate is 284 bytes larger
and the v10 candidate is 223 bytes larger. Neither the VM nor the cache format changed. The change
is internal and has no website impact.

Full local `make check` passed in 1,088 seconds against the
120-second advisory budget. Unit took 689 seconds, bootstrap 92
and functional 264. Release smoke and quick start passed. The
validation maintainer should keep the existing timing investigation
open. Hosted integration remains pending.

## Local evidence

SHA-256 digests identify files under /tmp/refreshed-comparison/trial.

~~~text
43c0f639271737adc0b8835d06ce7326934a4777d3e6032b3ef3167158222d67  vm
7b3c5aa00df74eba346330f5b9779ce7c4741b576c245de1379bbdd5aecfa817  base9.bc
73cf1a652f77647e8da832f6d95439a5d17a903ebc1c827a45addb7d37320dfa  new9.bc
f44a5d95df6f913d0d88f55c0a45b508d7a734d49e07a6d1f48b77d0671caf7b  new10.bc
acf204631e55b0d2b2238f49bbb0eb8affa775abcd71b9a342a6affad515c9d8  wider/first/run.cjs
146ad4c8687ae9639228e318a7021c305e44d87d20dded6d9cd086aaeecccd71  wider/run.cjs
49598e6aedd921eb23dbe6b852187c3bc9d476c3f8088a84675cf3e4a88362d2  wider/report.json
8d9bf60457974adc3b0e8be99aaed9e9b46aec274db24dc0ae77dc38291762a0  wider/summary.cjs
8d228ca0b37298cb92c59293f7e8da32227202c24806a99cae2b97de5e1ae682  memory/vm
e8dad24c5832fcbeb59823a9de3ac065c8a4963cab2ac777eb61b9e7866cd240  memory/run.cjs
8025da331d56f6493b1241a368744933ea65f60eca1e1334debfdee555d002af  memory/report.json
a811f7e51eb58a7801db0529f3175425fd0ee4bee76f2777e982a4e181c96ec5  memory/analyse.cjs
~~~
