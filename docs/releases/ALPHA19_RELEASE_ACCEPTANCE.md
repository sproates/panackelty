# Alpha.19 HTTP acquisition correction

24 December 2026. Prepared for owner approval, not published.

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

## Approval and completion gates

The main-targeting PR requires specific owner approval before merge/publication.
After publication, verify downloaded native archives and the signed package,
update the development Mac's stable installation with rollback preserved, and
accept HTTP 0.1.0 using unmodified published distributions on Linux and macOS.
Confirm that the alpha.19 manager prepares it with retained alpha.18, and exercise
update, serving, reconstruction, rollback and uninstall. Remove the installation
limitation from HTTP release notes only after that acceptance succeeds.

Default installer/website pins and main-to-next reconciliation remain explicit
follow-ups. The browser stays on alpha.17. Remove this release-specific exception
before later product work. Generic validation-reuse acceptance and GI#106 remain
open; this correction does not allocate unrelated future language work.
