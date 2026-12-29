# Alpha.20 release candidate

29 December 2026. Candidate preparation only. Alpha.19 remains the published
release and installer default. No tag, release, website or Marketplace publication
is authorised by this record.

## Scope and version

The candidate is `0.1.0-alpha.20`, paired with the separately delivered VS Code
extension 0.3.0. The [changelog](../../CHANGELOG.md) describes opt-in source-aware
runtime diagnostics, editor integration, HTTPS trust diagnostics, process-launch
ordering and the smaller startup/validation improvements. Exhaustive `HttpError`
matches need `TlsVerificationFailure`. Bytecode stays v10.

Repository project manifests now select alpha.20. Their package versions, exports,
dependencies and source remain unchanged. Panackelty regenerated their existing
lockfiles; the focused metadata check verifies the version-only manifest delta and
validates every existing lock without changing its bytes. Published HTTP server
0.1.0 and its alpha.18 runtime pin remain unchanged; these are separate release
inputs from the bundled tool's development manifest.

Installer defaults, download URLs, browser pins and website references continue to
select published artifacts. They must change only after public bytes are verified.

## Reused and fresh evidence

[PR #997](https://github.com/sproates/panackelty/pull/997) merged at
`2e4c23a72c486060adf95e92b0f32092d1db8870`.
[Run 52567209527](https://github.com/sproates/panackelty/actions/runs/52567209527),
attempt 1, passed scope, Linux and macOS on
`57ce91c1320fe9ec7ce4c71e4f219918805c314d`. Live read-only acquisition passed
against both the producer and identical-tree merge. This supersedes the older
preparation records' pending hosted status.

Its four-stage seed fixed point, 82 source-map unit checks and 57 CLI checks are
reused. The final profile authenticates this eighth producer alongside the seven
original component runs and rejects changes to compiler/VM/library sources,
Makefile or the seed relative to #997. There is no compiler-source or seed change
in this candidate batch.

Fresh focused checks cover version-only manifests, regenerated locks, release
identity/notes, source/saved/project diagnostics using the candidate version,
project stdin and browser bundle inventory. New final-tree evidence is required:
the previous successful run does not match this candidate's changed metadata.
No full verification or repeated fixed-point run is selected.

## Bounded browser assessment

Browser checkout `cc95d6a` is the published alpha.17 pairing. Its builder already
excludes native adapters and implements explicit unsupported responses in
`host_capabilities.c`. The new `failure_report.c` similarly depends on OpenSSL and
native descriptor operations, but is not excluded by that builder. It needs the
same browser adapter treatment: refuse the private failure descriptor, return
failure from identity/report operations, and retain ordinary browser execution.
This does not require enabling native reporting in the playground or changing
native compiler/runtime semantics.

A local build attempt stopped at SDK validation: the cached WASI SDK 34.0 has a
broken `bin/clang -> clang-23` link. Therefore this is a source/dependency
assessment, not a successful WASI build or browser acceptance. Browser build,
compiler execution and capability-refusal checks remain required in the browser
repository with a working SDK. Keep that work separate from this metadata batch;
do not silently defer browser pairing or call the rollout complete.

## Remaining delivery gates

1. Obtain focused Linux/macOS evidence for the final candidate tree.
2. Build and verify fresh native archives and installed upgrade/rollback/retained
   HTTP dispatch. Check signing prerequisites and the signed/notarised package.
3. Apply the bounded browser adapter update, verify the matched compiler/runtime
   bundle and playground, and prepare its versioned artifact.
4. Package VS Code 0.3.0 and verify the explicit 0.2.0 upgrade with the candidate
   toolchain, retaining older-toolchain refusal.
5. Obtain explicit main/release publication approval, publish and verify artifacts,
   then promote installer defaults and the reviewed website last.

The candidate is prepared for these focused acceptance steps; it is not yet a
release-ready or published artifact. Any browser assessment requiring native source
changes invalidates the source-identity reuse gate and must be reviewed explicitly.

## Local preparation evidence

The candidate passes version-only checks for 34 manifests, deterministic validation
of 28 regenerated locks, and a mutation check rejecting an unintended package
version. Release identity/notes and publication-boundary contracts, 18 runtime
scenarios, project stdin, browser inventory, evidence rejection/identical-tree
fixtures, workflow contracts and documentation links pass. Read-only acquisition
verified all eight historical producer identities. Final hosted acceptance is
recorded in [PR #998](https://github.com/sproates/panackelty/pull/998); the local results do not claim hosted completion.
