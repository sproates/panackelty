# macOS installer release delivery

The alpha.17 release must include a signed, notarised macOS arm64 Installer
package alongside its native archives. The existing package builder already
performs signing, notarisation, stapling and Gatekeeper assessment; this batch
connects it to the release workflow and makes the package a publication gate.

## Prerequisite inspection, 21 December 2026

The selected Mac has `codesign`, `pkgbuild`, `productbuild`, `pkgutil`, `security`,
`notarytool` and `stapler`. Its available keychain identities contain no valid
Developer ID Application or Developer ID Installer identity. The documented
`panackelty-release` notary profile metadata was not found; Apple authentication
was not attempted. This describes the accessible configuration, not every account
or certificate the owner might have elsewhere.

The verified repository account reports no Actions repository secrets and only
the existing `github-pages` environment. There is no `macos-release` signing
environment. No credentials were printed, exported, installed or changed by
this inspection. Real signed/notarised delivery remains blocked on provisioning.

## Required release configuration

The owner must provide Apple Developer signing access and a supported clean Mac
for final acceptance. Create a GitHub environment named `macos-release`, restrict
it to approved release sources (`main` and version tags), and apply the owner's
chosen deployment approvals. Store the following environment secrets through
GitHub's secret-entry interface, never in source files or chat:

| Secret | Required value |
| --- | --- |
| `MACOS_SIGNING_P12_BASE64` | Base64 of a password-protected PKCS#12 export containing both Developer ID Application and Developer ID Installer certificates with their private keys |
| `MACOS_SIGNING_P12_PASSWORD` | Export password |
| `MACOS_APPLICATION_IDENTITY` | Full 40-hex certificate fingerprint for the Application identity |
| `MACOS_INSTALLER_IDENTITY` | Full 40-hex certificate fingerprint for the Installer identity |
| `MACOS_NOTARY_KEY_BASE64` | Base64 of the App Store Connect team API private key (`.p8`) authorised for notarisation |
| `MACOS_NOTARY_KEY_ID` | That API key's identifier |
| `MACOS_NOTARY_ISSUER_ID` | The team API issuer identifier |

Use team API credentials for this integration; individual keys and Apple ID
passwords are not alternative configured routes. Certificate fingerprints select
identities; they are not private keys. Configure the matching signing certificates
and required certificate chain. Apple's [notarisation workflow](https://developer.apple.com/documentation/security/customizing-the-notarization-workflow)
and [signing diagnostics](https://developer.apple.com/documentation/security/resolving-common-notarization-issues)
describe the platform requirements.

The initial workflow gate checks presence and fingerprint shape before full
validation starts. It does not claim the certificates are valid. The later macOS
job imports the selected identities and validates notarisation credentials before
building the package. Missing or invalid credentials fail the release; there is
no unsigned fallback and no installer-optional publication mode.

## Delivery flow

1. Require signing configuration and retain the existing exact-source/version
   confirmation. Run the existing release validation and native package gates.
2. Download only the macOS runtime artifact from that workflow's successful
   package job. Verify its exact three-file set, checksum and source provenance
   before extraction; check its embedded VERSION.
3. On the macOS arm64 runner, use `scripts/release_macos_package.sh` to create a
   private temporary keychain, import the identities and create a notary profile.
   The adapter temporarily selects that keychain for the existing builder, which
   signs the copied Mach-O files and Installer package, submits it to Apple,
   staples the ticket and verifies the result. It never installs the package.
4. Restore the original keychain settings and remove credentials. An `always()`
   cleanup step also handles retained temporary material when the runner remains
   available after interruption. Abrupt runner destruction relies on the hosted
   runner's disposable storage; no cleanup guarantee is claimed after host loss.
5. Record the completed package's checksum, source commit, input runtime archive
   digest, runner image and successful notarisation/stapling/Gatekeeper outcomes.
   Upload those three files only after all preceding steps succeed.
6. Require both native archives, the browser bundle and the `.pkg`, with their
   expected checksums/provenance: eleven files in total. Reject missing, extra,
   symlinked, altered or wrong-source assets before the existing tag/publication
   step. Publication depends explicitly on the installer job.

The recorded provenance is workflow evidence, not a separate cryptographic
attestation. Linux publication verifies byte digests and source/evidence fields;
Apple signature and Gatekeeper verification happen on the macOS signing runner.
The signed runtime inside the `.pkg` differs from the native archive because
signatures are added to copied executables. Provenance links back to the validated
input archive; it does not claim those archives have identical bytes.

Secrets are restricted to the prerequisite/signing steps. The adapter disables
shell tracing, writes private files under the runner's temporary directory,
limits key access to signing tools and removes raw key material before invoking
the builder. Apple's `security` import/unlock interfaces receive passwords in
process arguments within that isolated release runner; do not run this hosted
adapter on a shared interactive machine. Neither those arguments nor private
command logs are published. No user installation or global GitHub credentials
are changed.

## Validation and remaining acceptance

Focused fixtures execute the actual asset verifier and prerequisite block.
They reject the old eight-file release set, absent notarisation evidence, altered
packages, redirected checksums, wrong source/input digests, symlinks and extras.
The signing adapter runs against disposable Apple-command stubs to exercise
success, import/identity/notary/build failures, restoration and cleanup without
real credentials. These tests establish orchestration, not valid Apple signing.
Workflow contracts preserve exact-source checkout, dependencies, cleanup and
success-only evidence/upload. Existing publication tests retain annotated-tag,
wrong-source and retry safeguards. No compiler/runtime semantics change and no
whole-project validation is needed for this integration batch.

Real credential import, Apple acceptance, final downloaded-package signature and
staple verification, Finder installation, administrator interaction, fresh-shell
PATH, two-user isolation, upgrades/removal and clean-Mac Gatekeeper acceptance
remain release gates. No release is dispatched or published by this batch.

Website impact: the existing alpha.17 installer handover already covers the new
package download and usage guidance. This batch changes release orchestration,
not public commands or live pages; website publication remains gated on release.
