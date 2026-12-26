# HTTP server 0.1.0 publication and installation

24 December 2026. The owner authorised independent HTTP publication with existing
validation reused and additional checks kept focused. No full verification ran.

**Current status:** published installation is accepted on Linux and macOS using
the alpha.19 manager with the archive's retained alpha.18 runtime. The original
failure and recovery history below explains why alpha.18 alone is insufficient.

## Published artifact

[HTTP server 0.1.0](https://github.com/sproates/panackelty/releases/tag/http-server-v0.1.0)
contains the existing server implementation, packaged independently against
published alpha.18. Source and tag target:
`e119656fdc12b7af5deb4772b8043e52f73fcaa6`.

- Archive: `panack-http-server-0.1.0.tar.gz`.
- SHA-256: `603ac64ca5386a0d527ac486a5f6a6eecc77fd7dfdb28d28632eee5cb46f9746`.
- GitHub release ID: `495477289`; archive asset ID: `931608971`.
- Checksum asset ID: `931609042`; provenance asset ID: `931609174`.
- [Rehearsal](https://github.com/sproates/panackelty/actions/runs/51456026726): passed.
- [Publication run](https://github.com/sproates/panackelty/actions/runs/51483107222):
  both Linux/macOS acceptance jobs passed; publication job failed on draft URL
  validation. This run remains failed, not retrospectively successful.

## Draft recovery

GitHub assigned the draft archive a temporary `untagged-<hex>` URL. The publisher
expected the final tag URL and stopped before making the draft public. Recovery
verified the original run attempt, source/tag target, successful platform jobs,
release/asset IDs, original artifact checksum, provenance and every uploaded asset
digest. Only the predicted public URL and draft flag were normalised for the
receipt parser. The existing draft was then published, with `make_latest=false`;
its actual public receipt exactly matched the prediction. No tag or asset was
recreated, replaced or retargeted. The publisher correction covers temporary and
canonical draft URLs and rejects wrong repository, path, filename or tag forms.

## Installation limitation and correction

Real installation with stock alpha.18 failed with `PKG_REDIRECT`: GitHub redirects
archive downloads to a signed query on `release-assets.githubusercontent.com`.
The generic package downloader deliberately rejects URL queries. The release
notes initially stated this limitation and public installation was not accepted
until the correction and published-consumer checks below passed.

The candidate correction permits a signed redirect only for checksum-verified
official HTTP acquisition beginning at the exact official versioned archive URL.
The destination must use HTTPS and the exact GitHub asset hostname. Generic
package query policy, redirect count, extraction/body limits and checksum checks
remain unchanged. Signed destinations are not included in diagnostics.

Focused local checks passed: package-tool build and bytecode checking, package
diagnostic tests (including host lookalikes, credentials, fragments, controls,
downgrade and excess/ambiguous redirects), publisher contracts, official local
TLS extraction and generic HTTPS package regressions.

An isolated test distribution containing published alpha.18 plus the candidate
package-tool bytecode successfully used the actual public asset: explicit and
latest update, inspection, file serving, offline reuse/repair, loss of both local
payload copies, offline refusal, online reconstruction preserving the complete
revision pin, rollback, offline reselection and uninstall to the bundled server.
This is candidate acceptance on macOS, not evidence that stock alpha.18 works.
The real user's HTTP selection and stable installation were not changed.

## Completed correction and public acceptance

The fixes merged through [PR #971](https://github.com/sproates/panackelty/pull/971)
after focused hosted checks on `aed275be4e9ce8df77eacf8e78284985e707a104`.
Owner-approved [alpha.19](ALPHA19_RELEASE_ACCEPTANCE.md) then published the corrected
manager. [Stock published consumer acceptance](https://github.com/sproates/panackelty/actions/runs/51562398386)
passed on Ubuntu 22.04 and macOS 15: explicit/latest installation, serving,
offline reuse/repair, loss of both payload copies, offline refusal, exact online
reconstruction, rollback, offline reselection and uninstall. It uses the actual
public HTTP archive with unmodified alpha.19 and retained alpha.18 distributions.
The local equivalent took 26 seconds. The HTTP release notes now give the accepted
installation commands. No HTTP 0.1.0 or alpha.18 assets were overwritten.

Website/default-pin promotion is complete through core PR #974 and website PR #97,
with live publication verified on 24 December. The independent HTTP tool is
functionally delivered. The [matched startup comparison](../roadmap/records/http-startup-comparison.md)
is complete as a bounded local investigation, with measurable managed-launch
overhead and no performance acceptance claim. Generic validation-reuse live
acceptance and GI#106 remain separate open work.
