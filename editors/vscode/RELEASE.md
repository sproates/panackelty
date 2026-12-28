# VS Code Marketplace release

## Candidate

- Extension: **Panackelty**, version **0.2.0** (published and verified).
- Publisher and identifier: **sproates** / **sproates.panackelty**.
- Category: Programming Languages. Licence: MIT.
- Syntax baseline: Panackelty alpha.19; minimum VS Code: 1.96.
- Listing copy: [README.md](README.md). Release notes: [CHANGELOG.md](CHANGELOG.md).
- Repository, issue tracker and language homepage are declared in `package.json`.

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
npm run test:release
shasum -a 256 panackelty-0.2.0.vsix
```

These commands run from `editors/vscode`. The VSIX must contain only its manifest,
language configuration, grammar, src/extension.cjs, src/check.cjs, README,
changelog, diagnostic contract and licence, plus the VSIX container metadata. Development instructions, tests and dependencies are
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
