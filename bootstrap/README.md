# Bootstrap seed

`compiler-v10.bc` is the stage-1 compiler. Its SHA-256 is recorded in
[compiler-v10.bc.sha256](compiler-v10.bc.sha256). The previous v9 seed
produced a v10 compiler that reproduced its own bytes across three builds
and rebuilt the exact original v9 seed. The repository now carries one
v10 seed. Bootstrap and seed refresh explicitly request v10. Refresh checks the format of
every verified input and output before publication.

The seed passes through the bounded native loader and verifier like every other
bytecode artifact. Normal bootstrap uses it to produce stage 2, then stage 3.
Stage 2 uses the content-checked probe cache described in
[the testing guide](../tests/README.md); its output is verified on each use.
The independent seed-refresh transaction below always builds fresh stages.
`make bootstrap-check` requires identical stage-2/stage-3 compiler artifacts and
stage-1/stage-2/stage-3 standard-library artifacts. It also tests a complete seed
refresh in a temporary directory with an allowlisted `PATH`.

The bootstrap check also runs the checked-in seed directly against the current
namespace-emission fixture, including explicit `project/` imports, source and
saved-v10 execution after source removal. This guards the seed capability needed
to migrate the self-hosted compiler sources; it does not by itself complete the
coordinated source/stdlib cutover or platform acceptance.

Compiler imports use repository-root `project/src/...` identities during seed
refresh, regular stage builds and compiler probes. Standard-library imports use
`stdlib/...` independently of the project's entry directory.

## Refreshing the seed

From the repository root, run:

```sh
make regenerate-seed
# Run the focused compiler/runtime and consumer checks for the changed features.
```

Refresh requires a C11 toolchain, Make, POSIX shell utilities and `sha256sum`
(Linux) or `shasum` (macOS). The existing seed compiles each successive stage.
`SEED_COMPILER` may select another seed; `SEED_DIGEST` defaults to that path plus
`.sha256`. The two files must share a directory. The digest file must contain
exactly one SHA-256 line with two spaces and the seed's basename, followed by a
newline, as in the checked-in manifest.

`regenerate-seed.sh` takes a per-seed lock and snapshots the seed and digest.
It verifies the recorded digest before asking the native VM to verify or run
that snapshot. It uses fresh, isolated artifacts, ignoring cached `build/`
outputs. The input compiles stage 2; stage 2 compiles stage 3; stage 3 compiles
stage 4. Each artifact must pass the native verifier, and all three compiler
artifacts must be byte-identical. Each then compiles the standard-library
conformance program. Those artifacts and their runtime output must agree, and
the output must match the checked-in `expected.stdout`.

Only after these checks, and a check that neither input file changed during the
run, does refresh replace the seed and its digest. It prints the input, compiler,
and conformance SHA-256 values for review. An unchanged seed is left untouched.
Review any binary and digest change together with the compiler source changes;
commit them only after the applicable validation passes. Do not regenerate independent
oracle goldens merely to match a new compiler.

Each file is published with a rename on the same filesystem. The pair is not
an atomic filesystem transaction: interruption between the two renames leaves
a digest mismatch and a subsequent refresh fails closed. Restore both files
from the last reviewed revision before retrying. Ordinary failures and handled
signals remove staging files and the lock; a forced termination may leave
`<seed>.refresh-lock`. Inspect it and ensure no refresh is running before removing
it. Restore inputs rather than blessing an unexpected digest mismatch.

This process requires a seed that can compile the current compiler source and
a native VM that can load its bytecode. A future incompatible format or language
transition needs an explicit, reviewed bridge from the existing seed.

## Implicit core transition

The v9 seed used for this transition loaded the canonical Option/Result core and standard methods.
The previous v9 seed compiled a temporary source copy with an explicit core
import in compiler/types.panack; that bridge compiled the final import-free
compiler. The final seed is verified through the ordinary compiler and stdlib
fixed-point checks. No bridge source or compatibility aliases are retained.

## Public worker seed acceptance

The current seed compiles scoped worker programs to v11. Its own artifact remains
v10 because it contains no scoped capability descriptors. Three fresh compiler
stages and their standard-library artifacts agree. See the [PW1 acceptance record](../docs/roadmap/records/public-worker-seed-browser.md)
for hashes, cache checks and browser evidence. This does not change the installed
stable toolchain or publish a release.
