# Alpha.19 HTTP acquisition correction

24 December 2026. Published and accepted with the owner's approval.

## Scope

The smallest corrective native release for the installation blocker found after
[HTTP server 0.1.0 publication](HTTP_0_1_0_ACCEPTANCE.md). It carries the official
signed-asset download fix and the publisher's temporary draft-URL correction.
No language, compiler, VM, bytecode, standard-library or HTTP-server implementation
changes are included. Bundled project pins advance mechanically to alpha.19.
The independently published HTTP archive remains unchanged and requires alpha.18;
the corrected manager must retain or acquire that exact runtime before selection.

## Reused and fresh evidence

The whole-tree guard compares against fix candidate
`aed275be4e9ce8df77eacf8e78284985e707a104`. Only explicit release metadata and
validation wiring may differ, plus mechanically checked manifest/lock pins.
The compiler/runtime/library/server trees must independently match released
alpha.18 (`e119656fdc12b7af5deb4772b8043e52f73fcaa6`). Changed product inputs
fail the guard rather than silently falling back to full verification.

The evidence verifier requires successful original attempt 1 for alpha.17's
release, alpha.18's release and the candidate's Check, installed-toolchain,
HTTP-publication and TLS workflows. It does not create a new full-validation
receipt. Candidate local diagnostic, HTTPS and real-public-asset lifecycle
acceptance is recorded in the HTTP release record. All four hosted candidate
workflows passed on that exact head. [PR #971](https://github.com/sproates/panackelty/pull/971)
merged into `next` as `d8797e58500573a83c48ab625a8cc37569088360`; its tree matches
the checked candidate. The release gate rechecks those original run identities.

Fresh checks cover the scope/rejection rules and CI routing/workflow contracts.
Release packaging checks quick-start, relocation, HTTP ownership/recovery and
TLS extraction on both platforms, then signs/notarises the macOS package and
verifies all asset digests/provenance. No full verification is selected.

## Publication and public consumer acceptance

Owner-approved [PR #972](https://github.com/sproates/panackelty/pull/972) merged as
`3171592913cde0a6b2bee05e1e23411602441d21`, with the exact tree of checked head
`c8da48e0a94e0b3660e779e2126916d55b4ae5a2`. The
[release workflow](https://github.com/sproates/panackelty/actions/runs/51560468886)
passed. It skipped complete-project validation, verified the original evidence,
accepted both fresh native archives and signed/notarised the macOS installer.
[Alpha.19](https://github.com/sproates/panackelty/releases/tag/v0.1.0-alpha.19)
became public at 10:07:50 UTC on 24 December.

All eleven downloaded assets passed checksum/provenance verification against that
source. The public macOS installer passed `pkgutil`, stapler and Gatekeeper checks.
The public macOS archive passed the documented source/check/compile/saved-bytecode
and relocated-installation quick start. This Mac's stable link now selects
alpha.19, with alpha.18 and older releases retained for rollback. Compiler and
HTTP-tool version checks passed after activation.

[Published HTTP lifecycle acceptance](https://github.com/sproates/panackelty/actions/runs/51562398386)
passed on Ubuntu 22.04 and macOS 15 using unmodified published distributions.
The alpha.19 manager retains alpha.18 for HTTP 0.1.0, downloads the actual public
asset and passes explicit/latest update, inspection, file serving, offline reuse,
repair, loss of both payload copies, offline refusal, online reconstruction with
the original complete pin, rollback, offline reselection and uninstall to the
bundle. Hosted totals were 19 seconds on Linux (4 acquisition, 15 lifecycle) and
37 seconds on macOS (5 acquisition, 32 lifecycle), excluding job setup and artifact
upload. The same local test took 26 seconds (6 acquisition, 20 lifecycle).
No compiler rebuild or full verification ran in this consumer workflow. HTTP
release notes now contain the accepted alpha.19/retained-alpha.18 instructions.

The reusable manual `http_release` mode of Installed toolchain checks records
logs and timings and excludes the other installation suites. Its routing and
workflow contracts passed locally; integration of this harness/record update
is separate from the already completed public consumer run.

## Separate follow-ups

Generic validation-reuse acceptance, matched startup measurements and GI#106 remain
open. The browser stays on alpha.17; this correction does not allocate unrelated
future language work. Default promotion and development reconciliation are recorded below.

## Installer and website default promotion

The follow-up promotes the standalone installer's default to alpha.19, updates
its installation guide and repeat/discovery/migration acceptance, and dates both
maintenance-release changelog entries. The installer implementation is unchanged
apart from its selected version. The scope guard accepts only that exact default
substitution and corresponding version-only installer-test edits; other installer
changes still fail closed. Published installation checks run on supported Linux
and macOS hosts. Existing archive, signing and HTTP-consumer evidence is reused.
Website promotion updates downloads and release history separately, retaining the
alpha.17 playground because its language/runtime implementation did not change.
This is a promotion of existing releases, not a new toolchain release.

Promotion completed on 24 December through core PR #974 (`e598528b`) and website
PR #97 (`3cf47894`). Both merged trees match their checked heads. Website
[publication run 51573494464](https://github.com/sproates/panackelty-website/actions/runs/51573494464)
reused the validated artifact from run 51570163791 and passed live-byte/provenance
verification. Live homepage, downloads, installer default and both dated release
notes were checked. No full verification ran.

## Development branch reconciliation

The reconciliation merges released `main` at `e598528b` into `next` at `819e9979`,
preserving ancestry and the later public-HTTP lifecycle harness. Product sources,
compiler seed, packaged manifests/locks, installer and installation fixtures match
the released main baseline exactly. The retained alpha.17 pilot manifest adjustment
also comes unchanged from main.

Development CI/release controls remain byte-identical to the previously validated
next baseline. This retires main's one-off alpha.19 maintenance route and its three
helper/test files; future product work cannot inherit that release exception.
The public-HTTP harness and its manual route remain intact. Documentation retains
the completed public consumer evidence rather than the older candidate-only notes.

Acceptance reuses alpha.19 release run 51560468886, public consumer run 51562398386,
PR #973 checks and PR #974 installer/default checks. Focused documentation, workflow,
layout and routing checks cover the reconciliation. No compiler rebuild or full
verification is required. Reconciliation takes effect when this merge reaches next.
