# Focused runtime/editor release evidence

This route combines reviewed component results with checks of the exact release
candidate. It is explicitly selected as `runtime-editor-v1`; it never represents
focused checks as complete project validation. The
[alpha.20 candidate record](ALPHA20_RELEASE_CANDIDATE.md) owns current scope,
acceptance and remaining delivery gates.

## Accepted product inputs

The original product baseline is `079d27a05758ed4588a555c5d3807b464dbcd60e`,
including #995. PR #997 refreshed the compiler seed, corrected the browser source
inventory and added this evidence route. Its Linux/macOS producer
[52567209527](https://github.com/sproates/panackelty/actions/runs/52567209527)
passed on `57ce91c1320fe9ec7ce4c71e4f219918805c314d`; its identical-tree merge is
`2e4c23a72c486060adf95e92b0f32092d1db8870`. Live read-only acquisition accepted
both revisions.

The seed SHA-256 is
`347602d137fb144fad403383dfe02121b7170d1d9c259b1cd54d3de028583acd`.
#997 verified four compiler stages, with stages two through four identical,
standard-library smoke output, 82 source-map unit checks and 57 CLI checks.
Alpha.20 reuses these results only while source, Makefile and seed inputs exactly
match that accepted merge. No compiler source or bytecode-version change is part
of this candidate preparation.

## Producer

Select `runtime_release_evidence=true` in the manual **Validation profile**
workflow. It calls **Runtime release evidence** with read-only permissions and
excludes every broader profile job. It cannot publish.

The scope job retrieves eight reviewed producer attempts from authenticated GitHub
metadata: HTTPS reporting, crawler pacing, process launch, native capture, project
replay, runtime coordination, editor acceptance and #997's seed/runtime acceptance.
It checks exact heads, workflow identities, successful jobs and hosted platform
labels. Editor evidence includes minimum and stable VS Code on both platforms.
The failed historical nightly is not a successful producer.

`runtime_release_scope.sh` rejects changes outside the reviewed release paths and
existing project manifests/locks. The alpha.20 metadata check permits only the
alpha.19-to-alpha.20 version substitution in those manifests and validates their
regenerated locks with Panackelty. Unintended package-version, dependency, export
or source changes fail. This is a release-specific scope, not a general bypass.

After scope succeeds, Linux and macOS build the native launcher/package tool and
check alpha.20 metadata, release identity/notes, real source/saved/project runtime
diagnostics, project stdin and browser inventory. The inventory correction adds
`failure_report.c` and `.h`; inventory success is not WASI/browser acceptance.

## Consumer

The Release workflow requires explicit `validation_profile=runtime-editor-v1`
and a producer run/attempt pair. It verifies repository/workflow identity,
successful scope and platform steps, hosted runner labels, timestamps and complete
job metadata, then rereads the metadata before accepting it. Evidence expires
after seven days. Network failure, missing evidence or any mismatch stops the
job; there is no fallback to a full run.

The producer's entire Git tree must equal the declared manual `main` release
checkout, including metadata, seed and workflows. An identical-tree promotion
merge can reuse it. Any changed bytes need fresh focused evidence. Uncommitted
tracked changes fail. Retained JSON and receipts are an audit trail, not
independently trusted credentials.

The ordinary complete-validation route remains the default, with its original
receipt and producer rules. The existing unpublished archive rehearsal still
accepts only complete-validation reuse. Neither route proves native archive
installation, signing, notarisation, browser compatibility, editor upgrades or
public delivery. Do not dispatch the publishing Release workflow to test a
candidate preparation.

## Focused coverage

Real parser/policy and Git tests replace only the GitHub network boundary. They
cover valid acquisition and identical-tree promotion, wrong repositories,
attempts/revisions/trees, incomplete or duplicate jobs, skipped required steps,
self-hosted labels, stale/future timestamps, malformed metadata, changes during
recheck, network errors and wrong consumer context. Scope tests reject new product
inputs. Workflow tests require explicit selection, exclude unrelated work and
retain the source-identity and versioned-execution checks. Existing complete-route
eligibility and transport results are reused for unchanged code.

Final alpha.20 hosted acceptance is recorded in its delivery PR. No full
verification or release publication is selected by this preparation.
