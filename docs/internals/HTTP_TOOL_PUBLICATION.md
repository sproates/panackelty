# Independent HTTP publication

The [Independent HTTP release workflow](../../.github/workflows/http-tool-release.yml)
packages the official server as a source application. It uses an already published,
ownership-capable toolchain and does not rebuild the language, native archives or
macOS installer. The public command remains `panack http-server`; users opt in
through the [official update route](INDEPENDENT_HTTP_TOOL.md).

HTTP server 0.1.0 is public. Stock alpha.18 rejects GitHub's signed asset redirect,
so installation is not yet accepted. The focused correction and publication
evidence are in the [first-release record](../releases/HTTP_0_1_0_ACCEPTANCE.md).
A corrected package-manager release is needed; do not rerun full language
validation solely to clear this prerequisite.

## Inputs and acceptance

Dispatch from `main`, confirming the full commit selected for the run. Supply an
independent HTTP version and an exact published toolchain version. The versions
are separate. The workflow defaults to `publish=false`, which prepares and tests
artifacts without creating tags or releases. Publication requires an explicit
`publish=true` dispatch and reviewed release notes. Initial HTTP releases are
marked prerelease and never replace GitHub's latest language release.

The source assembler reads tracked server, static-HTTP and HTTP package files from
that exact commit. It builds a contained vendor closure, writes an official-command
manifest and locks dependencies with the selected toolchain. It rewrites only the
packaged toolchain pins; repository manifests are unchanged. Generic application
packing still refuses reserved commands. The internal official extractor validates
this archive through the existing scoped admission operations.

One archive is prepared on Linux. Linux and macOS download that same artifact,
check its producer digest, extract it, verify the manifest and restore dependencies
offline, then compile using the declared published toolchain. Saved execution is
checked after moving the source tree. Acceptance exercises version/help output,
file and binary serving, headers, missing files, symlink confinement, traversal
refusal and shutdown. Neither platform publishes or changes a user's HTTP selection.
The final publication job depends on both platform results.

PR checks are different from release jobs: they prepare candidate tooling to test
the integration before an ownership-capable release exists. They test real source
assembly and serving, with mocked GitHub writes. They are not evidence that a
published runtime already supports the route. Full verification is not selected.

## Release identity and assets

The namespace matches the installed manager's receipt reader:

- Tag: `http-server-vVERSION`, pointing to the confirmed source commit.
- Archive: `panack-http-server-VERSION.tar.gz`.
- Checksum: `panack-http-server-VERSION.tar.gz.sha256`.
- `provenance.txt`: schema, source commit, application version, toolchain version,
  archive name and archive digest.

The workflow retains attempt-specific artifacts and passes the producer's digest
to acceptance and publication. The manifest, checksum and provenance must agree.
Re-running only a failed downstream job cannot borrow a previous attempt's
artifact; rerun the whole unpublished workflow when fresh preparation is needed.
No source dependency, compiler or native input change can be represented as reuse
of an older application archive.

Only the final job has repository write permission. It requires both tag and
release to be absent. An API error other than a confirmed 404 stops publication.
An authenticated release-list scan also refuses drafts without a Git tag; this
scan is bounded to 80 pages. Tag creation is atomic and fails if another writer wins the name. The draft is
created with all three assets, with no overwrite option. Each uploaded asset's
GitHub digest must match its local bytes. The manager's receipt reader validates
the future public archive identity before the draft becomes public; the returned
public receipt must then match that same release/asset identity and digest.
The tag is rechecked immediately before publication.
Draft operations use the ID returned by creation, consistent with GitHub's
[release API](https://docs.github.com/en/rest/releases/releases); the published-tag
endpoint is used only for preflight and final public verification.

The `http-server-v` namespace does not match the language release workflow's `v*`
tag trigger. No compiler release, installer signing or website publication follows
from this workflow.

## Failures and recovery

Preparation and acceptance failures leave no remote release. Publication failures
may leave a tag or draft. The script never deletes, overwrites, retargets or silently
adopts that partial state. Inspect the run and retained assets before deciding how
to resolve it. A retry refuses an existing tag/release, including an existing draft.
A failure after the public-state change can mean publication succeeded but final
verification did not; inspect the exact release and receipt before taking action.

The bounded contract tests cover existing tags/releases, ambiguous API failures,
changed tag targets, mismatched uploaded digests, invalid publication context,
artifact/provenance mismatch and successful create-only publication. Real GitHub
rehearsal and publication are recorded separately from installed-consumer
acceptance. Owner approval of an integration is not approval to publish a version.

GitHub draft assets can have temporary `untagged-<hex>` download paths. Before
publication, the publisher accepts only that exact repository/path shape and
archive filename (or the final canonical URL), then predicts the public URL for
receipt validation. Release and asset IDs and uploaded digests are preserved.
The actual public receipt must match the prediction after publication.
