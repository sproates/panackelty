# Alpha.18: independent HTTP support

## Scope and status

Prepared on 23 December 2026 at the owner's request to unblock independent HTTP
publication. This is a small native toolchain maintenance release, not a new
allocation of the future language roadmap. Published as [v0.1.0-alpha.18](https://github.com/sproates/panackelty/releases/tag/v0.1.0-alpha.18) on 23 December 2026.

It promotes the launcher, package-tool ownership and recovery support already
integrated into `next`, and the independent HTTP publication workflow. The bundled
HTTP server remains the default. There is no independent HTTP release yet.

The compiler, VM, bytecode, runtime, standard library, package libraries and HTTP
server implementation are identical to alpha.17. Bundled project manifests target
alpha.18 and their lockfiles are regenerated with `panack deps update`; these are
version and manifest-digest changes only. Existing bytecode v10 and source programs
remain compatible, while projects with an exact alpha.17 pin still require that
toolchain until their pin is updated. The browser remains on alpha.17; no browser code or
language change needs promotion. Existing download pins stay on the published
release until new artifacts pass acceptance. Website changes follow publication.

## Reused evidence

This is explicit, bounded carry-forward of unchanged code, not an identical-tree
validation receipt. No full verification is requested or represented as newly run.

| Evidence | Exact source | Original successful run, attempt 1 |
| --- | --- | --- |
| Alpha.17 release and core validation | `03e7a0208a8f8343dc55307b12aeb79ad582e1cc` | [Release](https://github.com/sproates/panackelty/actions/runs/51101352685) |
| HTTP command ownership and migration | `1ae3f884a98c2ffbd6a0cec79a6c1f5c3484212b` | [Installed toolchains](https://github.com/sproates/panackelty/actions/runs/51418955912) |
| Lost-copy reconstruction | `6547711b408f6b202b41874fa2014dae0397f341` | [Installed toolchains](https://github.com/sproates/panackelty/actions/runs/51427506433) |
| Publication integration | `2d9fdf7b2571bbeba3bce474732f184fa31d7bf6` | [Check](https://github.com/sproates/panackelty/actions/runs/51442949536), [Linux/macOS publication contracts](https://github.com/sproates/panackelty/actions/runs/51442949690) |

The tested integration tree is fixed at
`2ee06c567cf9296a93495b16e3f6781c25ed2eab`. The maintenance selector compares the
**entire candidate tree** with it. Only the explicit release notes, version,
status records, validation wiring and exact manifest version/digest substitutions
may change. Other product changes, unknown paths,
file deletions and unexpected modes invalidate the exception. Core equivalence
with the released baseline is also checked directly. Hosted checks authenticate
the original run attempt, workflow, repository, source and successful conclusion.
An unavailable or changed receipt fails the focused gate, rather than launching
full verification. Remove this one-release exception when alpha.18 is reconciled
and later product work begins; it does not apply to alpha.19.

## Fresh checks and remaining delivery

The PR checks routing and rejection cases, workflow structure, release asset
contracts, documentation, and the published-runtime HTTP pilot. Existing HTTP
publication contracts also run on Linux and macOS. These results are not new
native archive acceptance.

After merge approval, the release workflow builds new Linux and macOS archives
through `make quick-start`, retaining archive smoke and quick-start assertions
without repeating `native-check` or `make check`. It exercises HTTP ownership,
migration and reconstruction plus transport against that version on both targets.
The normal browser dependency bundle remains in the native release asset set,
but no browser deployment is required. macOS signing, notarisation, stapling,
checksum/provenance checks and the complete publication gate remain unchanged.

After toolchain publication: verify published installation and migration from
alpha.17, update the local stable installation, then run the independent HTTP
workflow with publication disabled against the published alpha.18 runtime.
Allocate and publish the independent HTTP version only with reviewed notes and
owner approval. Record final release/installer/rehearsal evidence here. The generic
exact-tree validation-reuse live rehearsal remains separate: this maintenance
release deliberately produces no fresh whole-project receipt. GI#106 remains open.

## Publication evidence

PR [#969](https://github.com/sproates/panackelty/pull/969) merged as
`e119656fdc12b7af5deb4772b8043e52f73fcaa6`; its tree exactly matches the checked
head `c8991be4f4125902db27d1d995e31c7201e91720`. The
[release run](https://github.com/sproates/panackelty/actions/runs/51454221886)
succeeded. Its complete-project validation step was skipped, and the pinned
maintenance evidence check passed. Both fresh native archives passed quick-start,
relocated archive, HTTP ownership/recovery and transport checks. The macOS archive
smoke took 329 seconds on the hosted runner (165 seconds locally). Those are archive
acceptance timings, not whole-project validation timings.

The signed/notarised macOS installer and all eleven assets are public. Downloaded
checksums and provenance match the released source. Local `pkgutil`, stapler and
Gatekeeper checks accepted the published installer. The downloaded macOS archive
passed source checking, compilation, saved-bytecode execution, HTTP serving and
ownership-capability checks. An isolated installation upgraded from published
alpha.17 to alpha.18. The development Mac's stable link now selects alpha.18;
alpha.17 remains available for rollback.

The [independent HTTP rehearsal](https://github.com/sproates/panackelty/actions/runs/51456026726)
uses the published alpha.18 toolchain and source `e119656f`, with `publish=false`.
Its `0.1.0` version input is for rehearsal only and does not allocate or publish an
HTTP release. Preparation and acceptance passed on Ubuntu 22.04 and macOS 15; the publication job was skipped. Independent HTTP publication is now technically unblocked.

24 December: HTTP 0.1.0 was published with owner approval. Real consumer acceptance
then found that stock alpha.18 rejects GitHub's signed asset redirect. A candidate
package-manager correction passes the public-asset lifecycle; see the
[HTTP publication record](HTTP_0_1_0_ACCEPTANCE.md). The original alpha.18 assets
remain unchanged and this limitation does not erase the recorded archive checks.

Remaining work is separate from this native publication: deliver the manager
correction and accept installation with released distributions; promote native download
and shell-installer default pins after public acceptance; reconcile main into next
using this release evidence; and remove the one-release maintenance exception
before later product work. The browser remains on alpha.17. Generic validation-reuse
live acceptance and GI#106 remain open; this release did not manufacture a new
whole-project validation receipt.
