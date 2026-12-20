# Application publishing and source installation

This RM#163 batch lets authors package a tool and users install it from an archive,
a directory or HTTPS Git. The publisher owns the manifest, command declarations
and lock. Users continue to invoke the tool through `panack NAME`.
Delivery takes effect on the validated merge of [PR #925](https://github.com/sproates/panackelty/pull/925) into `next`.

## Source contract

`application_sources.panack` selects `panack.json`, the optional lock, the declared
source directory and additive manifest `files` paths. It rejects links, special
files, case collisions and noncanonical paths, excludes managed/Git records, and
bounds a selected tree to 16,384 entries and 256 MiB. Copies use bounded no-follow
reads. Inventory and content are checked again after copying; this detects changes
but is not a filesystem-wide atomic snapshot guarantee.

`pack --list` shows selection. `pack --output` verifies the existing locked graph
without downloads or lock writes, checks local dependencies are selected, compiles
all commands and compares the extracted archive with the selected tree. Existing
POSIX tar supplies gzip/ustar encoding; archive parsing and policy remain in
Panackelty. Ustar path-length limits may reject trees that directory installation
can represent. The archive and checksum use exclusive output creation. Publication
is not an atomic pair: interruption may leave partial output, which is reported
and must be inspected before retrying. No upload or release occurs.

Directory installs retain an immutable snapshot. Updates read the recorded absolute
directory again. Git uses the existing isolated HTTPS transport, resolves the
requested selector and records object format, full commit, repository tree digest,
subdirectory and selected source digest. Source records are covered by the revision
receipt. Existing archive revisions without a source-kind record remain readable.

Online Git updates resolve the recorded selector or an explicit `--ref`. Offline
updates retain the recorded commit; explicit offline refs must be full cached
commits. Cache reuse requires a verified retained revision for the same URL,
subdirectory and commit. Cleanup may remove these revisions. This is not a general
Git mirror or offline branch resolver. `--source` replaces archive locations only;
updates preserve source kind and package identity.

Runtime acquisition, command compilation, collision checks and generation
publication reuse the existing application lifecycle. Errors before publication
leave the active application unchanged. Installation runs no application hooks.

## Validation and boundaries

Focused local evidence:

- Package-tool compilation and bytecode verification.
- 60 manifest unit assertions, including valid and invalid `files` fields.
- Six publishing integration groups covering inventory exclusions, archive
  roundtrip, immutable directory installs and updates, selected symlink and
  compile failures, required publisher locks and explicit vendored dependencies.
- A real local HTTPS Git peer covers subdirectory acquisition, recorded commits,
  branch movement, wrong-package update refusal, cached full-commit selection,
  offline misses and no-network invocation. The fixture uses existing Node test
  infrastructure; product selection and acquisition remain in Panackelty.
- Two relocated installation groups include installed `pack`, directory install
  and consumption of the generated archive.

Independent review found no correctness blockers. Its documentation finding
was addressed by accurately naming the Git metadata exclusion. Existing archive,
HTTPS and lifecycle regressions, coverage inventory/policy checks, workflow
contracts and documentation checks also pass. Hosted Ubuntu/macOS checks remain an integration gate. No compiler,
VM or language semantics change; whole-project validation is not required solely
because the application driver and manifest have changed.

Subsequent integrated batches provide application repair/rollback, invocation
recovery, built-in HTTP registration and project creation. The current
[offline HTTPS batch](APPLICATION_OFFLINE_HTTPS.md) adds exact cached root reuse.
Signing/notarisation, clean-Mac installation and published-version interoperability
remain release gates. Website publication waits for alpha.17.
