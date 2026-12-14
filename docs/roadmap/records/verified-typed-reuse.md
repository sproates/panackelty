# Verifying reused v10 functions

GI#789 and GI#263. Can we keep the [compiled function saving](typed-code-reuse.md)
when the compiler verifies the assembled program and recovers from
invalid cache entries? Two local prototypes checked this with the
existing VM. The answer depends on how much the edit invalidates.

## What changed

Both experiments retained fresh body, effect and reachability checks.
On a function hit the compiler passed the assembled bytes to the
[VM](../../../src/vm/main.c) through standard input before writing
either cache. The existing `disasm -` command decodes and verifies
the complete program without running it. This checks references
against the current tables, including instructions that came from
unchanged modules. The prototype used an absolute VM path from the
test harness, an isolated environment, a 30 s timeout and a 16 MiB
output limit. A failed process, empty listing or failed replay led
to one retry without any saved functions. Input files and the cache
key were checked again before publishing the function file.

1. The first version (**guard**) retried the whole typed compilation.
   This also repeated work after three genuine source errors.
2. The second version (**scoped**) checked the source and sorted the
   reachable functions once. Only emission could be retried. It kept
   cache data separate from the public mapped artifact. Source errors
   returned immediately with the same diagnostics as a fresh build.

The VM checks whether a program is valid. It cannot establish that
the program means what the source said. Correct reuse still depends on
the module keys, ordered identities, names and type prefixes. The
[private cache trust model](../../internals/COMPILER_PERSISTENT_REUSE.md#implementation)
still applies. Neither prototype executed the result to validate it.

## Repeated comparison

Each trial used the [same frozen edit](cumulative-v10-performance.md#method)
to `module_cache.panack` on the 247-file input. A fixed VM ran the
b075494f control and the candidate as v10 compilers producing v10
artifacts. Candidate first in round one, control first in round two.
Each cell shows round one and round two. Each build ran in a separate
process on an M5 Pro with macOS 26.5 under ordinary desktop load.
CPU adds user and system time. RSS is peak resident memory reported
by `/usr/bin/time -l`. Its process figures do not measure the combined
peak of the compiler and the verifier. Wall time includes the wait
for verification.

| Trial | Compiler | Cache | Wall s | CPU s | Peak RSS MiB | Instructions bn |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| guard | Control | cold | 16.93 / 16.80 | 16.50 / 16.49 | 592.53 / 605.06 | 397.13 / 396.77 |
| guard | Control | warm | 0.04 / 0.04 | 0.04 / 0.04 | 57.11 / 57.00 | 0.74 / 0.75 |
| guard | Control | edited | 17.07 / 16.49 | 16.80 / 16.45 | 594.78 / 618.39 | 397.79 / 397.07 |
| guard | Candidate | cold | 17.32 / 17.51 | 16.78 / 17.17 | 607.67 / 617.86 | 406.95 / 406.59 |
| guard | Candidate | warm | 0.04 / 0.04 | 0.04 / 0.04 | 57.17 / 57.23 | 0.74 / 0.74 |
| guard | Candidate | edited | 13.09 / 13.11 | 13.02 / 13.06 | 606.34 / 626.98 | 310.93 / 310.56 |
| scoped | Control | cold | 16.91 / 17.21 | 16.62 / 16.80 | 622.30 / 595.44 | 397.25 / 397.07 |
| scoped | Control | warm | 0.04 / 0.05 | 0.04 / 0.04 | 57.06 / 56.95 | 0.73 / 0.74 |
| scoped | Control | edited | 16.52 / 16.44 | 16.43 / 16.39 | 596.56 / 618.95 | 397.36 / 397.28 |
| scoped | Candidate | cold | 17.18 / 18.00 | 16.89 / 17.49 | 609.94 / 605.11 | 407.79 / 408.28 |
| scoped | Candidate | warm | 0.05 / 0.04 | 0.04 / 0.04 | 57.20 / 57.02 | 0.74 / 0.74 |
| scoped | Candidate | edited | 13.36 / 13.48 | 13.29 / 13.43 | 606.30 / 626.88 | 310.99 / 310.85 |

The scoped version saved 2.96–3.16 s (19.1% and 18.0%) per edited
build. Cold builds cost 0.27–0.79 s more. All four candidate
edits reused 1,231 of 1,283 functions. All 24 outputs matched the
[pinned v10 hashes](cumulative-v10-performance.md#v10-output).
A separate check rehashed the outputs and compared the raw logs
with the recorded timings and expected cache traces. Two pairs
per candidate support a saving for this edit. They do not isolate
the exact cost of verification relative to the earlier trials.

## Where reuse fell short

Two additional comparisons used independent copies of the first
trial's edited cache for each compiler. The parser edit added a
newline to `src/compiler/parser.panack`. The helper edit moved the
body of `module_magic` to a new reachable function. Both started
from the same edited sources. The harness used a smaller process
environment than the repeated comparison. Compare each row with
its own control. There was one pair per edit.

| Edit | Control s | Guard s | Hits | Extra wall time |
| --- | ---: | ---: | ---: | ---: |
| Shared parser | 15.80 | 15.98 | 152 of 1,283 | 0.18 s |
| New helper | 15.88 | 16.33 | 0 of 1,284 | 0.45 s |

Both pairs produced identical bytes and passed the VM check.
The parser's consumers lost their module keys. Adding the helper
changed the ordered list of functions, disabling reuse everywhere.
The timings give little evidence about the size of a slowdown,
but the hit counts explain why neither edit saw the earlier saving.

## Recovery checks

Both versions passed all [23 previous cases](typed-code-reuse.md#invalidation-checks)
against fresh output. Three further cases changed a stored type to
a duplicate, replaced an opcode with an invalid value or increased
an instruction count. Each test recomputed the file digest so that
the inner checks had to catch the problem.

For each fault, the trace showed one discarded attempt and a fresh
result with zero hits. The unchanged repeat used the whole artifact.
The next entry edit reused five of six functions. All nine steps
matched fresh output byte for byte and ran with the expected stdout.

The scoped compiler also ran through a temporary copy of the
launcher with a local package dependency. Two concurrent processes
compiled the same entry edit, each reused two of three functions
and both outputs matched a fresh compile. The next build was a
whole hit. A manifest version edit produced `PKG_LOCK_STALE`.
After updating the lock, no functions were reused. Editing the
library and updating the lock reused one function and changed the
first output line from 41 to 42 as expected. This covers one
concurrent publication case with identical inputs. Writers seeing
different source revisions still need testing.

## Decision

Keep the checks. Next, measure whether an added helper can retain
reuse by matching functions by identity and emitted name while
rebuilding binder indices and requiring identical type prefixes.
Compare with fresh output on insertions, removals, reordered generic
functions and closures. Keep the conservative fallback whenever a
reference cannot be resolved. Separately, measure whether skipping
cache work on edits with very few matching modules is worthwhile.

The experiment uses the existing source-map inspection route.
Producing several megabytes of listing solely to check a program is
unnecessary work. Before adoption, evaluate a verification-only
stream, confirm the executable comes from the trusted toolchain,
and test verification failure and publication races. These results
leave performance acceptance open. No product compiler, seed, VM,
bytecode format or website changed.

The [function matching trial](typed-function-matching.md) followed up on
the helper insertion and tested removal and reordered declarations.

## Local evidence

SHA-256 digests identify the experimental artifacts, transformations,
harnesses and results. The two builds start from the Replay sources
in the [previous experiment](typed-code-reuse.md#local-evidence).

~~~
58be02658c1bd2762d74ab8ddd2d604c594171d080fa9ee940f1b05303c1b623  control.bc
8df4fb375366fa1abc054692dd395cdb8bd5771699c359a55b3127b86501e431  guard.bc
1e005a0f9fa282198da12a5e83a9c5818cc4558d09334eec7ff068381e4c80eb  scoped.bc
eb4fd2ca7acc5cfe4e5a16afea6cda05836340a8eb689a281e1ca160124c6dbe  guard.cjs
c526c43fc8bc716661a4e356e7d20334cce4b396cce7eb5f07140ed3ad23d062  scoped.cjs
3928e5eecfd41b687f8a2e46d395d6f439baeb0099e726ee9549fe2ff2e66c68  guarded/run.cjs
1ba2b7bac309ba577ccb208561b519d5046a331ee403f4c7101cf16f7c73584d  guarded/report.json
1277bf6db87ec86d488d6c5700267e05225b861885d2dd0c28501e92db1319d8  final/report.json
313b87793b12d738cb2bc472dd9c0cd4bf2eeaa72f92a7a266c11994dd662273  guarded/wider.cjs
f9c5168fcb3269591b9be51889d53e468a940eb93fc95cd7fa7fc05fd56bf341  guarded/wider.json
fc8295775a4a1ebd1a1dfae8292edd2d98da589d93f8ba6a6908b46ddc307227  extended.cjs
53830a7497ac1c59068b21920d4cbe1f8cfda6e78e86a3cc234ca61e3d5afca6  extra.cjs
78783cf38bd473a72f26330cbd2a34b1494d302e4d2e09e8bf29e5f1e9886428  faults.cjs
64093f5c0bd0003b3373d28702363bca14a347601d8d251fa565f4188404363a  scoped.cases
1016271a3ebae8dd44a20faf0f861401b67f09d46ab1fa8c67f2a25e160ae0d9  scoped.extra
fbd31eaa8d00d953fb5e90127d9fa721878d8bdffa38efe71dd960273940e269  scoped.faults
bad1e4c0abade65e017db42b2f21254b24f26c71e5687f3036e5c81baa2f305b  pkg.sh
d3696346d2d056fcb0dd541072b5c7bb9ab38dca29e455f334f4f3e4c17f8539  pkg.log
41718a341dcbf410609a3c2e3f67f7a50adfd14d541e6be964fee7b12f3deee9  confirm.cjs
~~~
