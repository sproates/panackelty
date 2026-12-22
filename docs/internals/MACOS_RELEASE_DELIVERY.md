# macOS installer release delivery

The alpha.17 release must include a signed, notarised macOS arm64 Installer
package alongside its native archives. The existing package builder already
performs signing, notarisation, stapling and Gatekeeper assessment; this batch
connects it to the release workflow and makes the package a publication gate.

## Signing provisioning, 21 December 2026

The initial inspection found no accessible Developer ID identities or GitHub
signing environment. Provisioning has since completed with owner authorisation:

- Apple issued Developer ID Application and Developer ID Installer certificates,
  both expiring on 20 January 2028. Each certificate matches its prepared private
  key, and macOS recognises both identities as valid.
- A password-protected PKCS#12 bundle containing both identities and the Developer
  ID G2 intermediate was exported and successfully reimported.
- Timestamped signing and verification passed for a test executable and a test
  Installer package. These probes establish credential usability, not acceptance
  of the full Panackelty installer.
- The existing team API credentials authenticated successfully with Apple's
  notarisation service. All seven required secrets are configured in the
  repository's `macos-release` environment, restricted to branch `main` and tags
  matching `v*`.

Private keys, passwords and API credentials remain outside the repository and
are not included in evidence. Temporary keychains were removed and the original
user keychain configuration restored. No certificate was revoked and no release
was published.

## Signed package rehearsal, 21 December 2026

The package builder completed a real signing/notarisation rehearsal from source
revision `2b1aa98221b079ad485a984a9e5ab95e14c7d8e2`. The source still reports
`0.1.0-alpha.16`; this is an unpublished development rehearsal, not an alpha.16
release replacement or the final alpha.17 artifact. `make package-checksum`
rebuilt the native archive and passed its relocated release smoke checks. The
smoke took 205 seconds and emitted a warning against its historical 15-second
budget; this rehearsal does not claim validation-speed acceptance. The input
archive SHA-256 is
`0cd13e5afa9ff0d3641805599833a1bb562efaf97b253d7be2d4f05b8c93ea5c`.

Apple accepted submission `24aa57ed-2620-4821-8eb6-ff2c85975fc4`. The builder
stapled the ticket, verified it, checked the Installer signature and passed
Gatekeeper's installation assessment. Independent checks of the completed copy
also passed, with Gatekeeper reporting `source=Notarized Developer ID`.

The completed package SHA-256 is
`0960167b25172f9c03471fcfd5fd67be64d76d5fc31b0afb732d8c25bed7fd1c`.
The signed archive extracted from that package installed into two isolated user
homes. The first ran a source program successfully; the second ran the bundled
HTTP tool's help. Existing macOS installer fixtures also passed for package
structure, conflicts, repeated activation, protocol refusal, user isolation and
system removal preserving user data.

Those initial signing and isolated-payload checks did not establish hosted
release-job execution, Finder/administrator interaction, real system PATH setup,
clean-Mac installation, or compatibility with the final published artifacts.
The subsequent clean-VM checks are recorded below. The stable local installation
was not changed. Final alpha.17 bytes must repeat
the signing/notarisation checks through the release workflow.

## Clean macOS VM rehearsal, 21 December 2026

The same signed package passed installation and lifecycle checks in a fresh
Apple macOS 15.6.1 (24G90), arm64 virtual machine. Before installation there was
no Panackelty command, package receipt, system payload or Command Line Tools
installation. Gatekeeper remained enabled and accepted the package as
`Notarized Developer ID`; its checksum matched the rehearsal digest above.

The graphical Installer completed its standard all-users installation after
the disposable administrator authenticated. A newly opened Terminal window
found `/usr/local/bin/panack` without PATH edits. Version discovery, source
execution, compilation and saved-bytecode execution passed, as did named
`panack http-server --help` dispatch.

A second actual macOS account, with a distinct UID and owned home directory,
independently prepared its toolchain and passed those checks through a login
shell. This was OS-user execution, not another HOME value under the first UID;
a second graphical desktop login was not tested. Reinstalling identical package
bytes preserved both users' installed file hashes, selection links and test
data. System-only removal removed the owned system command, PATH entry and
current link while preserving both users and the immutable system payload.
Reinstallation restored the command and both users passed the smoke checks again.
After a guest reboot and administrator login, command discovery and the complete
source/saved-bytecode/named-tool smoke passed again.

These results cover the unpublished rehearsal bytes. They do not establish a
cross-version upgrade or rollback, migration from an existing installation,
hosted release-job execution or acceptance of the final alpha.17 package.
The host's stable installation was unchanged. No security protection was
disabled and no release or website content was published.

## Published alpha.17 package acceptance, 22 December 2026

The published `panackelty-0.1.0-alpha.17-macos-arm64.pkg`, SHA-256
`64da1c9b700656e5f5038a78c381847338d55f2d68e6ebbb0a45ebc6ccb06b71`,
passed the final graphical and lifecycle checks on macOS 15.6.1 (24G90), arm64.
The package comes from release source `03e7a0208a8f8343dc55307b12aeb79ad582e1cc`.
Signature verification and Gatekeeper assessment passed with
`Notarized Developer ID`; Gatekeeper remained enabled throughout.

The test used a clone of the successful 21 December rehearsal VM. An initial
clone selected an older, inaccessible setup VM; no installation evidence is
attributed to that clone. On the working clone, graphical installation first
preserved the two users' existing rehearsal toolchain selections. The documented
system-only uninstaller then removed the active system entry points. Remaining
system payloads and both users' managed installation directories were moved to
backups, and the package receipt was forgotten. A baseline check confirmed no
Panackelty command, active system payload, receipt or Command Line Tools before
the second graphical installation. This is a cleared application baseline on
the earlier rehearsal OS, not a newly restored operating system.

The graphical Installer completed with administrator authentication. A fresh
login shell found `/usr/local/bin/panack` without PATH edits and activated
`panack 0.1.0-alpha.17 (bytecode 10)`. Source execution, compilation, saved-bytecode
execution and `panack http-server --help` passed. Two actual OS users, UIDs 501
and 502, independently passed these checks with user-owned installation state.
The second account was exercised through a login shell, not a graphical login.

Repeated installation preserved both users' file hashes, selection links and
test data. System-only removal removed the command, PATH entry and system
current link while retaining user state and the immutable payload. Reinstallation
restored the command; both users passed the smoke checks again. The complete
lifecycle script exited zero. After a guest reboot and administrator login, the
same source, saved-bytecode and named-tool smoke passed again.

These results complete the final-package graphical/lifecycle checks alongside
the pristine-OS rehearsal above. They do not establish a second published
manager-compatible version's upgrade or rollback behaviour. Test VM originals,
backups and local lifecycle/reboot transcripts are retained for inspection.
Future repetitions should record the source VM and verify its login before
cloning, then capture script output directly through the shared evidence folder.

## Required release configuration

The supported-Mac installation evidence is recorded above.
The configured GitHub environment is named `macos-release`; restrict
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

Credential import, full-package signing/notarisation and clean-VM installation
and lifecycle acceptance passed for the rehearsal bytes as recorded above.
Repeat the applicable checks for the final downloaded release. Cross-version
upgrades/rollback, existing-installation coexistence and hosted release-job
execution remain unverified by this rehearsal. No release was dispatched or
published.

Website impact: the existing alpha.17 installer handover already covers the new
package download and usage guidance. This batch changes release orchestration,
not public commands or live pages; website publication remains gated on release.
