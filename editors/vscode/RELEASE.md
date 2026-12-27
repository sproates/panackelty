# VS Code Marketplace release preparation

## Candidate

- Extension: **Panackelty**, version **0.1.0**.
- Proposed publisher and identifier: **sproates** / **sproates.panackelty**.
- Category: Programming Languages. Licence: MIT.
- Syntax baseline: Panackelty alpha.19; minimum VS Code: 1.96.
- Listing copy: [README.md](README.md). Release notes: [CHANGELOG.md](CHANGELOG.md).
- Repository, issue tracker and language homepage are declared in `package.json`.

This is preparation, not a publication record. The listing describes the intended
Marketplace installation flow; that flow is not available until publication.
Publisher ownership/access must be verified in Marketplace management before
upload. A manifest publisher name alone does not establish permission or reserve
an extension identifier.

The extension can be released independently of the language toolchain. Grammar
and language-configuration changes follow the core syntax and editor acceptance
checks; listing-only changes reuse unchanged editor evidence.

## Build the reviewed artifact

Follow [the maintenance guide](DEVELOPING.md), then:

```sh
npm run package
npm run test:release
shasum -a 256 panackelty-0.1.0.vsix
```

These commands run from `editors/vscode`. The VSIX must contain only its manifest,
language configuration, grammar, README, changelog and licence, plus the two VSIX
container metadata files. Development instructions, tests and dependencies are
excluded. Record the source commit and SHA-256 with the publication approval.
Use that exact VSIX for upload; rebuilding invalidates the artifact hash.

## Installation and update acceptance

`test:release` uses a disposable editor profile and a temporary, explicitly
synthetic version 0.0.0. It never publishes that fixture or modifies the real
manifest. It checks:

1. Fresh installation of the candidate and its reported identifier/version.
2. Removal, installation of the older fixture, then normal upgrade to 0.1.0.
3. Actual editor behaviour after upgrade and byte equality of the installed
   grammar/configuration with the candidate source, before any reinstall.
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
checks pass. No full verification or publication has run. Publisher access and
post-publication Marketplace delivery remain unverified.
