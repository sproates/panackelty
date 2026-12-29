# VS Code Marketplace release

## Candidate

- Extension: **Panackelty**, version **0.3.0** (published 30 December 2026, local time).
- Publisher and identifier: **sproates** / **sproates.panackelty**.
- Category: Programming Languages. Licence: MIT.
- Syntax baseline: Panackelty alpha.19; minimum VS Code: 1.96.
- Listing copy: [README.md](README.md). Release notes: [CHANGELOG.md](CHANGELOG.md).
- Repository, issue tracker and language homepage are declared in `package.json`.

Version 0.3.0 adds the existing Run with source diagnostics command. It requires
alpha.20 or another toolchain exposing `--source-errors`; alpha.19 is refused
before execution. Packaging and upgrade checks do not authorise publication.

The owner approved 0.2.0 publication on 28 December 2026. The exact package was
uploaded under publisher sproates; public listing, installation and explicit
upgrade acceptance passed. See [the diagnostic contract](DIAGNOSTICS.md).

The earlier approved 0.1.0 package was published on 27 December 2026 under the verified
publisher owner. Marketplace verification, the public listing and installation
by identifier have passed the focused acceptance described below.

The extension can be released independently of the language toolchain. Grammar
and language-configuration changes follow the core syntax and editor acceptance
checks; listing-only changes reuse unchanged editor evidence.

## Build the reviewed artifact

Follow [the maintenance guide](DEVELOPING.md), then:

```sh
npm run package
PANACKELTY_EDITOR_UPGRADE_FIXTURE=sproates.panackelty@0.2.0 \
PANACKELTY_EDITOR_UPGRADE_VERSION=0.2.0 npm run test:editor
shasum -a 256 panackelty-0.3.0.vsix
```

These commands run from `editors/vscode`. The VSIX must contain only its manifest,
language configuration, grammar, `src/extension.cjs`, `src/check.cjs`,
`src/runtime.cjs`, `src/runtime-command.cjs`, README, changelog, compiler and runtime
diagnostic contracts and licence, plus the VSIX container metadata. Development instructions, tests and dependencies are
excluded. Record the source commit and SHA-256 with the publication approval.
Use that exact VSIX for upload; rebuilding invalidates the artifact hash.

## Installation and update acceptance

`test:release` uses a disposable editor profile and a temporary, explicitly
synthetic version 0.0.0. It never publishes that fixture or modifies the real
manifest. It checks:

1. Fresh installation of the candidate and its reported identifier/version.
2. Removal, installation of the older fixture, then normal upgrade to the candidate version.
3. Actual editor behaviour after upgrade and byte equality of the installed
   grammar/configuration and compiler adapter with the candidate source, before any reinstall.
4. Explicit same-version reinstall without a duplicate active extension.
5. Preservation of a user-set four-space indentation preference throughout.
6. Final uninstall and absence from the installed-extension list.

The fixture has deliberately different grammar/configuration, so a stale upgrade
cannot pass simply by retaining the old payload. It is not a previously released
version, and these checks do not claim Marketplace auto-update acceptance.
Existing Linux/macOS grammar and editor acceptance from PR #983 is reusable when
those shipped files are unchanged. Windows remains unverified.

## Publication boundary

After approval, use the authenticated publisher management page to upload the
reviewed VSIX under the verified publisher. Stop if the publisher differs from
the proposed identity; update metadata and repeat the affected checks first.
Do not create a token or add publishing permissions as part of merely checking
access. Manual upload is sufficient for the first release; automated trusted
publishing can be configured separately if needed.

After Marketplace processing completes, verify the public listing's publisher,
identifier, version, description, links and licence. Then install by identifier
into a disposable profile and exercise file recognition and editing. Keep the
published version unchanged until those checks pass.

For subsequent releases, increment the extension version, update the changelog,
run the affected checks and publish the approved artifact under the same
publisher/name. Verify the actual Marketplace update from the previous published
version before claiming that delivery path works. Do not attempt to replace a
published version with different bytes.

See Microsoft's [publishing guide](https://code.visualstudio.com/api/working-with-extensions/publishing-extension)
for publisher management and supported authentication methods.

## Preparation evidence, 27 December 2026

The lifecycle checks passed on macOS arm64 in VS Code 1.96.4 and 1.147.0,
including actual editor checks after upgrade and before reinstall. The shipped
grammar and language configuration are byte-identical to PR #983, whose focused
Linux/macOS editor acceptance is reused. Package inventory and documentation
checks pass. No full verification ran.

## Publication evidence, 27 December 2026

Publisher ownership was verified in Marketplace management as Ian Sproates,
publisher ID `sproates`, using the owner's personal Microsoft account. The owner
approved publication and the required publisher agreement. No publishing token
or automated publishing credentials were created.

The exact package prepared at source commit
`8fb5f51a3c64caa1a671609a611e6d3bf837d484` was uploaded as public version 0.1.0.
Marketplace reports its SHA-256 as
`23c4a9a9cb8d706512319363a35cebba2906bf3b3464ff14b460f9a938266e65`,
matching the validated local artifact.

Marketplace verification completed on 27 December 2026. The public listing
returns HTTP 200 and shows the expected publisher, description, installation
instructions, scope and project links. Marketplace metadata reports version
0.1.0 and the exact artifact hash above.

Installation by `sproates.panackelty` passed in an isolated VS Code 1.147.0
profile on macOS arm64. The existing editor acceptance runner used the
Marketplace identifier instead of a local VSIX, with all other assertions
unchanged. It verified the installed version and exact grammar/configuration
bytes, `.panack` recognition, comment toggling, bracket/quote pairing, suppression
inside comments and strings, interpolation, indentation and preservation of the
user's four-space preference. The editor and runner exited successfully and the
temporary profile was removed. Earlier 404/not-found responses occurred while
Marketplace verification was still pending and are resolved.

Public listing: [Panackelty](https://marketplace.visualstudio.com/items?itemName=sproates.panackelty).
Windows editor acceptance and an update from a previously published Marketplace
version remain unverified.

## Version 0.2.0 publication, 28 December 2026

Source commit: `44d843de54ea2e96e7347b7c67e9c0b25922a69e`.
Uploaded VSIX SHA-256:
`3bffe2f816707460d548fd96538541d804b91ade61c705e029a5c23e45c41a3b`.

The adapter, grammar, language configuration and manifest match the implementation
accepted by PR #987, with all four hosted minimum/stable Linux/macOS editor jobs
passing at `7b7a2dfc730a6bfe8015a89ffb02f5c91f6eac42`. Those results are reused.
The publication changes finalise the changelog and extend the isolated acceptance
runner to select a real prior Marketplace version and the public installation
source. No compiler/runtime changes or full verification are involved.

Before uploading, installation of Marketplace `sproates.panackelty@0.1.0`
followed by an upgrade to the exact local 0.2.0 VSIX passed in VS Code 1.151.1
on macOS arm64. The runner verified exact installed adapter/grammar bytes,
Check project and imported diagnostics, Unicode navigation, stale-diagnostic
clearing, dirty-file refusal, normal editing, preference preservation, reinstall
and uninstall. The package inventory contains only the documented 11 files.

Safari publisher management confirmed the personal publisher owner and accepted
the upload. Marketplace verification completed on 28 December. The public listing
returns HTTP 200 and shows 0.2.0, Check project and the expected publisher and
repository links. Registry metadata reports the exact SHA-256 above.

Fresh installation by identifier passed. Installing the explicitly pinned
Marketplace 0.1.0, then installing the unversioned identifier, retained 0.1.0
despite the CLI reporting 0.2.0 installed. The version assertion caught this;
that upgrade attempt did not pass. Explicitly requesting
`sproates.panackelty@0.2.0` passed the complete Marketplace-sourced lifecycle:
fresh install, 0.1.0 upgrade, installed editor/diagnostic checks, exact payload
bytes, preference preservation, reinstall and uninstall, in VS Code 1.151.1 on
macOS arm64. Background automatic updates and Windows remain unverified.

## Version 0.3.0 preparation, 29 December 2026

The candidate is packaged and locally accepted, but **not published**. The retained
`panackelty-0.3.0.vsix` SHA-256 is:

`2d9a214ad8b4f9d86ef4efef0718ab098e25014abbaa0124ab7244e202451c63`

The VSIX has 14 files, including container metadata, both runtime adapters and
`RUNTIME_DIAGNOSTICS.md`. Tests, dependencies and release/development instructions
are excluded. Keep these exact bytes for eventual approved upload; do not rebuild
them merely to publish.

On macOS arm64, fresh installation and the explicit upgrade from actual Marketplace
`sproates.panackelty@0.2.0` to this local VSIX passed in VS Code **1.96.4** and
**1.151.1** (stable at acceptance). Both runs checked the installed version and
exact payload before reinstall, language/editing behaviour, Check project and
Unicode navigation, runtime terminal input/Ctrl+C, retained failure output,
preference preservation, same-version reinstall and uninstall. Disposable profiles
were removed. The user's editor profile and stable toolchain were not changed.

All 21 extension contracts passed without skips, including real compiler checks
against published alpha.19 and real runtime locations against the accepted alpha.20
macOS archive from [#999](https://github.com/sproates/panackelty/pull/999). The
alpha.20 archive hash is
`6bd764f2cb35e7683cd855e831bbf86dd7859748bf7e071e06f3547a9422d856`.
A direct capability check accepted that candidate and refused the actual installed
alpha.19 toolchain. Real-runtime source locations and Unicode columns are checked
through the adapter; the installed editor terminal test uses the established
controlled process fixture. These are complementary checks, not a claim that a
real compiler was driven through every terminal-link gesture.

Shipped JavaScript, grammar/configuration, manifest, dependency lock and test drivers
are byte-identical to the implementation accepted at
`21857212a0c150c13205da02b9a08101cfc1f6b2`, whose four Linux/macOS minimum/stable
jobs passed in [run 52480793042](https://github.com/sproates/panackelty/actions/runs/52480793042).
That platform evidence is reused. This batch changes listing/release documentation
and the explicit informational-file allowance in the native release scope guard.
No compiler, runtime, extension implementation or full verification changes.

Public 0.3.0 installation, Marketplace processing and delivery of updates remain
pending publication approval and a publicly verified supporting toolchain.
Background automatic updates and Windows acceptance remain unverified.

## Version 0.3.0 publication, 30 December 2026

The accepted VSIX was uploaded through Safari under the verified personal
`sproates` publisher. Marketplace verification completed, and public metadata
reports SHA-256 `2d9a214ad8b4f9d86ef4efef0718ab098e25014abbaa0124ab7244e202451c63`.
The initial installation attempt while processing was pending returned not found;
that is not counted as acceptance.

After verification, installation of public `sproates.panackelty@0.3.0` and an
explicit upgrade from actual Marketplace 0.2.0 passed in VS Code 1.151.1 on macOS
arm64. The unchanged lifecycle runner checked exact installed payload bytes,
language/editing behaviour, Check project and Unicode navigation, runtime command
arguments, interactive input, retained failure output and Ctrl+C, preference
preservation, reinstall and uninstall. Disposable profiles were removed.
Original minimum/stable Linux/macOS implementation evidence is reused. Windows
and background automatic updates remain unverified. No VSIX rebuild or full
verification ran.
