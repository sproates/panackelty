# Workflow dependencies

External actions in core workflows and local composite actions use full commit
SHAs. The comment beside each reference names the intended release series.
Local actions remain local. Run `sh tests/workflow_yaml.sh` to check syntax,
all direct references and the maintenance configuration; the output inventories
the current pins.

## Updating actions

Dependabot checks weekly on Monday at 09:00 UTC, grouping GitHub Actions updates
with at most one open version-update PR. Its configuration includes the workflow
root and both local action directories. Updates target main because it owns the
scheduled and release workflows. Changes still need applicable CI and the
owner's approval; there is no auto-merge. Bring accepted workflow changes into
next as well. The repository maintainer owns this review.

Review each update's upstream release notes and verify that its full commit SHA
belongs to the named upstream repository/release. Include composite action
references in the same review. The offline checker verifies the pin format and
maintenance coverage; it cannot establish upstream identity by itself.

The focused Check workflow validates configuration and contracts. TLS and native
filesystem workflows use the same fail-closed selector: pin-only/configuration
changes do not rebuild the compiler, while product changes retain their fixtures.
**Pinned action contracts** exercises checkout, Node setup, github-script,
artifact upload/download and cache save/restore using tiny temporary fixtures.
It has read-only repository permissions and publishes no release or website.
The existing upload-recovery workflow tests the composite uploader on both
platforms. Release publication and Pages deployment are checked through their
pins, existing guard contracts and review of unchanged inputs/permissions; a
non-publishing smoke run is not evidence that a deployment was performed.

This pins the direct action code, not hosted runner images or everything an action
may download at runtime. It adds no token scopes or publication permissions.

[GitHub's Actions update guidance](https://docs.github.com/en/code-security/how-tos/secure-your-supply-chain/secure-your-dependencies/auto-update-actions)
and [Dependabot options](https://docs.github.com/en/code-security/reference/supply-chain-security/dependabot-options-reference)
describe the maintenance configuration. Composite directories are explicitly
listed because the [upstream file fetcher](https://github.com/dependabot/dependabot-core/blob/main/github_actions/lib/dependabot/github_actions/file_fetcher.rb)
scans the selected directory.

## Initial verification: 29 November 2026

Each tag below was resolved through its upstream Git reference and the resulting
commit was verified through that repository's commit API. Existing versions were
preserved; this was not a dependency upgrade. This table records initial evidence,
not a second live pin configuration. Future reviewed pins live in the YAML.

| Repository | Release series | Verified upstream commit |
| --- | --- | --- |
| actions/checkout | v6 | [d23441a48e516b6c34aea4fa41551a30e30af803](https://github.com/actions/checkout/commit/d23441a48e516b6c34aea4fa41551a30e30af803) |
| actions/setup-node | v6 | [249970729cb0ef3589644e2896645e5dc5ba9c38](https://github.com/actions/setup-node/commit/249970729cb0ef3589644e2896645e5dc5ba9c38) |
| actions/upload-artifact | v6 | [b7c566a772e6b6bfb58ed0dc250532a479d7789f](https://github.com/actions/upload-artifact/commit/b7c566a772e6b6bfb58ed0dc250532a479d7789f) |
| actions/upload-artifact | v7 | [cf430e030ddbb5b0abf93d22962f4752f3646cd9](https://github.com/actions/upload-artifact/commit/cf430e030ddbb5b0abf93d22962f4752f3646cd9) |
| actions/github-script | v8 | [ed597411d8f924073f98dfc5c65a23a2325f34cd](https://github.com/actions/github-script/commit/ed597411d8f924073f98dfc5c65a23a2325f34cd) |
| actions/deploy-pages | v5 | [368f82528645a54fb793d4d04e342629a3f51346](https://github.com/actions/deploy-pages/commit/368f82528645a54fb793d4d04e342629a3f51346) |
| actions/download-artifact | v7 | [37930b1c2abaa49bbe596cd826c3c89aef350131](https://github.com/actions/download-artifact/commit/37930b1c2abaa49bbe596cd826c3c89aef350131) |
| actions/download-artifact | v8 | [9000827ccba6bdab643e8b6fd33ac0654aef8333](https://github.com/actions/download-artifact/commit/9000827ccba6bdab643e8b6fd33ac0654aef8333) |
| actions/cache | v4 | [0057852bfaa89a56745cba8c7296529d2fc39830](https://github.com/actions/cache/commit/0057852bfaa89a56745cba8c7296529d2fc39830) |

The initial inventory contains 67 external references in ten workflows and two
local action definitions. The three composite upload references already used the
verified v6 commit and were preserved.
