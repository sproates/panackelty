# Panackelty release policy

Alpha.18 is an explicitly scoped native maintenance release. Its
[acceptance record](ALPHA18_RELEASE_ACCEPTANCE.md) defines the pinned evidence
carry-forward and focused archive checks in place of repeated whole-project
validation. The compiler/browser implementation remains at alpha.17; the browser
does not need redeployment for this release. Other releases retain the rules below.

Follow the [end-to-end release checklist](RELEASE_CHECKLIST.md) for the complete
rollout across core, installer, browser and website. Website publication is the
final delivery step, after the packages, installer and updated playground are
verified. The gates below describe individual parts, not overall completion.

Panackelty `0.1.0-alpha.17` is the latest published native developer preview.
Its installer, browser and website rollout remains in progress; see the
[acceptance record](ALPHA17_RELEASE_ACCEPTANCE.md). It is intended for learning,
experimentation, feedback, and non-critical terminal programs. It is not yet
recommended for production systems or irreplaceable data.

## Supported systems

The initial preview targets:

- Ubuntu 22.04 or newer on x86-64
- Apple silicon (arm64) running macOS 15 or newer for alpha.15, alpha.16 and alpha.17. Alpha.14 supports macOS 14 or newer.

Each supported release archive must pass the exact-artifact smoke test on its
target system. Other POSIX-like systems may work from source but are best effort.
Windows and other processor architectures are not supported by the initial
preview.

Downloaded toolchains require the operating system, a terminal, `tar`, and
the platform's standard SHA-256 utility for download verification. Alpha.15,
alpha.16 and alpha.17 Linux archives require `libcurl4`, `zlib1g`, `libssl3` and
`ca-certificates` on Ubuntu 22.04. macOS archives use system curl/zlib and bundle
OpenSSL crypto into the VM; users do not need Homebrew. Source builds require
the development headers and `curl-config` described in the installation guide. The archive
includes the compiler, VM, and standard library needed to build and run programs.

## Release gate

Merging to `main` runs checks and creates CI artifacts; it does not publish a
release. Prepare version and changelog updates in a release PR. Keep verified download
links and installer defaults on the published version until the new archives
pass public-artifact verification, then promote them in a follow-up.

Coverage reporting is independent of release readiness. See the
[coverage publication guide](../../tests/README.md#public-coverage-publication)
for collection schedules, manual runs and report selection. Report freshness and
coverage amounts do not block promotion or publication. Fast coverage-policy
checks and full product, sanitizer and native package validation remain required.

After its required checks pass and it is merged, use either release entry point:

- Push an annotated version tag on the merged commit. Its message supplies the
  public release notes.
- In GitHub Actions, select **Release → Run workflow**, select `main`, and confirm
  the exact `VERSION` value and full 40-character commit SHA currently on `main`.
  The workflow rejects branch, version or commit mismatches before building.
  If `main` advances before dispatch, refresh the SHA and review the new commit.
  Manual releases take their notes from the matching nonempty changelog section.

Both paths pin every checkout to the event's commit. A release tag must exactly
match `v` followed by `VERSION`. The workflow runs the complete development suite,
then independently builds and smoke-tests Linux x86-64 and macOS arm64 archives.
Only after both matrix jobs succeed does the final job download their retained
archives and verify SHA-256 checksums and source-commit provenance.

The Linux package job also builds the platform-independent `panackelty-browser-runtime-<version>.tar.gz` dependency bundle and checksum. The publish gate verifies it alongside the native archives; downstream browser releases can pin this immutable core asset instead of cloning the core repository.

Only the final publish job has repository write permission. For a manual release it
creates an annotated tag at the validated commit, then publishes the prerelease
in the same run: tags created using the workflow token do not start another
release workflow. No personal access token or terminal credentials are needed.
Existing tags are accepted only if annotated and pointing to that exact commit;
they are never moved. Existing releases are never edited or overwritten. A failed
publication can be retried with the same commit and matching tag if no release
was created. If GitHub created a partial release, inspect it before recovery;
the workflow will not overwrite it. Release runs are serialized and never cancel
an in-progress publication.

## Compatibility during the preview

Panackelty uses semantic versions with prerelease identifiers. While the project
is in alpha:

- Source syntax, type-checking behavior, and standard-library APIs may change
  between preview releases. Changes will be described in `CHANGELOG.md`.
- The command names `check`, `compile`, `run`, and `disasm` form the preview CLI
  surface. Incompatible CLI changes require release notes and a new preview
  version.
- Bytecode is an exchange format within one toolchain release, not a durable
  distribution format. Published alpha.16 uses v9. Alpha.17 emits
  and accepts only v10; its loader rejects older formats. Recompile older
  artifacts from source, or run them with their original retained toolchain.
  Even matching bytecode format numbers do not promise compatibility between
  different releases. Use the matching compiler, VM and standard library together.
- Patch releases in the same preview series should correct defects without
  deliberately changing accepted source programs.

The language specification remains authoritative for accepted behavior. Items
listed under its deliberately postponed section are not part of the preview
contract.

## Support lifetime

Only the latest developer-preview release receives fixes. A newer preview
supersedes earlier preview artifacts. Security handling is described in
`SECURITY.md`.

## Optional installer maintenance

The optional `scripts/install.sh` has an explicit default release version; it
never guesses GitHub's latest release (which may omit prereleases). After a new
release's supported archives and checksums are public and verified, update that
default, README installer examples, and `tests/release_installer.sh`'s explicit
repeat-version check together. Run the published-release acceptance on both
supported platforms before promoting the new default or website guidance.
Preserve manual installation as an alternative. Changes to archive layout,
platform baselines or installer ownership markers require corresponding safety
and upgrade tests; never overwrite existing release assets to repair them.

## Website release history

`CHANGELOG.md` remains the canonical core release-note record. Keep a first
`## Unreleased` section followed by descending dated alpha headings, plain
paragraphs, `###` categories, hyphen bullets and inline backtick code.

Creating a core release does not publish it on the website. The [website repository](https://github.com/sproates/panackelty-website)
owns reviewed release-note snapshots, native archive/version checksums, installer
source/version pins, browser pins and displayed claims. A separate website PR
promotes an existing release after archive/example validation and preview review.
Core release preparation records any website follow-up through the
[website impact process](../roadmap/ROADMAP_PROCESS.md#website-impact-and-follow-ups).
Publishing a core release does not automate that promotion. The release owner
must complete it in the order defined by the end-to-end checklist before
declaring the overall release complete.
