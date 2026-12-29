# Alpha.20 promotion

This prepares approval to promote the accepted candidate to `main`. It does not
publish a release, create a tag, change the stable installation or access signing
credentials. Main promotion and release publication require separate approval.

## Reuse the accepted bytes

The native producer is run **52592928089**, attempt **1**, at
`c7da7b75fce308b51c7941ad02074f7af0143ad6`, from the explicit candidate-package
workflow on `release/alpha20-packages`. It is not a Release/main producer.
Acquisition authenticates its repository, workflow, branch, revision, attempt,
completed hosted job and ordered build/acceptance/upload steps, then the artifact
identity and digest. It rechecks metadata after acquisition and rejects expired,
missing, changed or unexpected assets. The existing seven-day evidence limit
still applies; expiry requires a deliberate decision, never a fresh full-run fallback.

The native archive provenance stays byte-for-byte unchanged. The acquisition audit
separately records the consumer release commit. Asset verification binds the two
native archives and browser runtime bundle to their accepted SHA-256 values from
[#999](https://github.com/sproates/panackelty/pull/999). This explicit alpha.20
exception does not admit arbitrary development artifacts or chained reuse jobs.

Validation reuses **52573270382/1**, candidate
`0a8cb29f64dc2b4ef84a0a25658edad25d76648b`, and authenticates the accepted native
producer plus editor run **52597601019/1**. `alpha20_promotion_scope.sh` rejects any
change outside the exact reviewed release-tooling, test and informational-document
paths since the accepted candidate. Compiler, runtime, libraries, seed, manifests,
Makefile, installer and packaged native documents remain identical. The promotion
is never described as new complete validation.

The VS Code artifact and its upgrade acceptance are recorded in the
[editor release guide](../../editors/vscode/RELEASE.md#version-030-preparation-29-december-2026).
The browser artifact and native acceptance are recorded in the
[candidate record](ALPHA20_RELEASE_CANDIDATE.md). Neither is repackaged by this work.

## Approval and delivery sequence

1. Review the promotion PR and its read-only hosted acceptance. Approve merging
   to `main` separately; no main merge is performed during preparation.
2. After promotion, record the actual resulting main commit. Dispatch **Release**
   with that exact commit and the inputs below only after release publication is
   approved. The workflow reuses native archives, signs/notarises the installer
   once, verifies its signature and complete assets, then publishes. The signing
   environment retains its main/tag restrictions.
3. Verify public downloads and installation. Original native archive bytes and
   provenance remain unchanged. Signing failure stops publication.
4. Publish the accepted browser and VS Code artifacts after the native release is
   publicly verified. Promote installer defaults and reviewed website changes last.

| Input | Value |
|---|---|
| version | `0.1.0-alpha.20` |
| commit | Exact approved main merge SHA, recorded after merge |
| validation_profile | `runtime-editor-v1` |
| validation_run / validation_attempt | `52573270382` / `1` |
| linux_package_run / linux_package_attempt | `52592928089` / `1` |
| macos_package_run / macos_package_attempt | `52592928089` / `1` |
| rehearsal | `false` only after explicit publication approval |

For alpha.20, the release preflight refuses other producer inputs, tag-triggered
fresh builds and the complete-validation default. The scope guard also refuses
product changes. Failed or unavailable reuse stops the release rather than falling
back to rebuilding or full verification.

An optional `rehearsal=true` run can check signing without publishing if requested.
It retains a signed package, but the existing publishing workflow signs again; it
does not reuse that installer. It is not a prerequisite proposed here. The normal
approved release signs and verifies once before publication.

## Existing main-branch gates

Main requires GitHub Actions checks named `test`, `Package (linux-x86_64)` and
`Package (macos-arm64)`. Manual acceptance alone does not satisfy their PR context.
The Check workflow recognises only this repository's `release/alpha20-promotion`
PR targeting main, runs the product-input guard and selects an explicit promotion
route. Guard failure stops classification; it never falls back to a full run.
Both existing gate jobs require the read-only Linux/macOS acceptance to succeed.
All ordinary PR routes remain unchanged. No branch protection or required check
name is removed, and focused evidence is not labelled complete validation.

The separately triggered native filesystem, value-depth, bytecode-fuzz, installed
toolchain and HTTP suites also exclude this exact main-promotion PR. Their accepted
product evidence is reused through the guarded Check route. Ordinary PRs and manual
workflows retain their existing selection; action-pin checks still run. The native
suite exclusions cannot make the required gates pass if the input guard or either
platform's evidence/artifact acquisition fails.
