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

Installer defaults, download URLs and website references continue to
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

## Accepted candidate and browser pairing

Core #998 passed focused Linux/macOS run
[52573270382](https://github.com/sproates/panackelty/actions/runs/52573270382)
at `0a8cb29f64dc2b4ef84a0a25658edad25d76648b`; merge
`4ed17f6ef7d281099b6717c892cde40a910e3c3a` has the identical tree.
Read-only evidence acquisition passed. No native product inputs have changed since.

Browser [PR #22](https://github.com/sproates/panackelty-browser/pull/22)
merged at `3c324eee607cdbe0850f18608c6ee2b1032c4f4c`. Browser 0.6.0 pins this
core candidate and supplies explicit refusal adapters for native failure capture.
Required PR run
[52579351584](https://github.com/sproates/panackelty-browser/actions/runs/52579351584)
passed deterministic builds, 30 contracts and 33 browser-engine cases. Its retained
playground SHA-256 is
`1434501f640b6656969154d7069cbff9670c0add62f8602415a952815d81a581`.
Publication was disabled. The published playground remains 0.5.0.

Two initial local WebKit cases received HTTP 503 from the preview server before
loading the app. Both passed unchanged on a fresh server; the complete hosted run
passed. This records the local serving observation, not a browser execution failure
or a clean first local run. Details are retained in the browser PR.

## Unpublished native package acceptance

The manual profile input `candidate_packages=true` selects only Linux x86-64 and
macOS arm64 package jobs. It builds archives once from a clean checkout, rejects
unreviewed changes relative to the accepted #998 product tree and retains successful
archives, checksums and source/runner provenance for 30 days. It has read-only
permissions, no signing environment and no publication job.

Focused acceptance exercises relocated and fresh installations, shell discovery,
source/saved execution and source diagnostics, an actual published alpha.19 upgrade,
rollback and reselection, and retained independent HTTP 0.1.0 with its alpha.18
runtime, including serving a request. macOS also exercises the existing unsigned
package inventory and sandbox installer checks with the actual candidate payload.
Hosted repository API reads use the job's read-only token through a test-only
transport adapter, restricted to the repository API prefix with redirects disabled.
Artifact downloads and local serving requests receive no token.
These are test packages, not signed deliverables or clean-Mac Gatekeeper acceptance.

All seven `macos-release` secrets are configured, but that environment permits only
`main` and release tags. The local Mac has no usable Developer ID identities.
Signing/notarisation therefore remains pending approved promotion; environment
restrictions are unchanged. Secret presence does not prove signing validity.

The retained candidate artifacts are not automatically eligible for the existing
Release/main archive-acquisition policy. Approved promotion must explicitly establish
reuse of these exact bytes and their producer, or document why replacement bytes
need focused acceptance. Never relabel this development producer as a Release run.
The candidate route does not replace final authenticated release-evidence acquisition.

## Remaining delivery gates

1. Reuse #999’s accepted native artifacts and focused Linux/macOS installation evidence.
2. Complete signed/notarised macOS package acceptance after approved promotion.
   #999 already passed native archive, upgrade/rollback and retained HTTP dispatch
   in run [52592928089](https://github.com/sproates/panackelty/actions/runs/52592928089).
3. Reuse the accepted browser artifact above; public rollout remains pending.
4. Reuse the accepted VS Code 0.3.0 package and explicit 0.2.0 upgrade checks
   recorded in the [editor release guide](../../editors/vscode/RELEASE.md#version-030-preparation-29-december-2026).
   Marketplace delivery remains pending approval and native publication.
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

## Promotion preparation

The [alpha.20 promotion record](ALPHA20_PROMOTION.md) defines the reviewed producer
and exact-byte reuse path, rejection boundaries and proposed release inputs.
Main promotion and publication remain separately subject to approval. The accepted
native provenance, browser artifact and VSIX are preserved; no product rebuild or
full verification is proposed for this handover.
