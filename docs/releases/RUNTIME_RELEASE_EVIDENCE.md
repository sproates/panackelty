# Focused runtime/editor release evidence

29 December 2026. This prepares the refreshed compiler seed and a bounded release
validation route. It does not allocate a version or authorise publication.

The accepted product baseline is `079d27a05758ed4588a555c5d3807b464dbcd60e`,
including #995. The [readiness record](RUNTIME_EDITOR_RELEASE_READINESS.md)
explains the component evidence, compatibility changes and remaining delivery
work. The separate `runtime-editor-v1` profile reuses those results without
representing them as complete project validation.

## Alpha.20 extension

The [alpha.20 candidate record](ALPHA20_RELEASE_CANDIDATE.md) supersedes the
preparation-time pending statuses below. PR #997 passed hosted Linux/macOS and
live read-only acquisition. Alpha.20 adds reviewed version-only project metadata
and regenerated locks to the scope. Its producer also authenticates #997's run,
reuses the unchanged seed/compiler checks and runs fresh metadata plus runtime
integration checks. The source/seed identity comparison rejects semantic drift.
Final-tree evidence remains required; previous metadata is not silently accepted.

## Compiler seed

`make regenerate-seed` rebuilds four compiler stages and exercises the standard
library smoke program. Stages two, three and four must be byte-identical. The
refreshed `bootstrap/compiler-v10.bc` has SHA-256
`347602d137fb144fad403383dfe02121b7170d1d9c259b1cd54d3de028583acd`.
No compiler source, bytecode version or stable installation changes in this batch.

The candidate check rebuilds the native launcher and package coordinator, verifies
that regeneration reproduces the committed seed, and uses that seed for source-map
unit/CLI probes, runtime-diagnostic source/saved/project cases, project stdin and
browser dependency inventory. This supplements the accepted capture, replay,
sanitisers and editor results; it does not repeat them all.

## Producer and consumer

Select `runtime_release_evidence=true` in the existing manual **Validation profile**
workflow. It calls **Runtime release evidence** with read-only permissions and no
release jobs; all broader profile jobs are excluded. Its scope job retrieves seven reviewed producer attempts from the
GitHub API: HTTPS reporting, crawler pacing, process launch, native capture,
project replay, runtime coordination and editor acceptance. Their exact heads,
workflow names, successful jobs and hosted platform labels are checked. The
editor producer must include both minimum and stable VS Code on both platforms.
The old failed nightly is not one of these successful producers.

`runtime_release_scope.sh` compares the candidate against the frozen product
baseline. Its explicit allowance covers this seed refresh, evidence implementation,
workflow contracts and release records. Any other changed input, including
`VERSION`, is rejected. A new version therefore needs a reviewed scope update;
this is not a permanently available bypass for future product changes.

The allowance also includes the browser-bundle inventory correction found during
this preparation: `failure_report.c` and `failure_report.h` were omitted from the
explicit list. The existing inventory test failed on the missing header. Adding
both files retains byte-for-byte source inventory and the host-adapter exclusion;
it does not establish WebAssembly compilation or browser acceptance.

After scope succeeds, Linux x86-64 and macOS arm64 each run the candidate check.
A successful producer is usable for seven days. The release consumer requires an
explicit `validation_profile=runtime-editor-v1` and run/attempt pair. It verifies
successful scope and candidate steps, repository and workflow identities, hosted
runner labels, timestamps and complete job metadata. It reads the metadata again
before accepting it. Network errors, missing evidence or mismatches stop the job;
they never select a fresh full run.

The producer's Git tree must equal the release checkout's tree, including the
seed, workflows and records. An identical-tree promotion merge can reuse the
result; changed bytes, even documentation or version changes, need a fresh
focused producer. The consumer must be the declared checkout of a manual `main`
release. Uncommitted tracked changes are rejected. Retained JSON and receipts are
an audit trail, not independently trusted credentials.

The ordinary complete-validation route remains the default. Its receipt format
and original-producer requirements are unchanged. The existing unpublished
rehearsal accepts only complete-validation reuse, not this new profile. Neither
route replaces fresh archive builds, archive installation, signing, notarisation,
browser assessment, extension upgrades or public delivery verification.

## Preparation checks and remaining acceptance

Focused local checks cover workflow contracts, scope rejection, real metadata
parsing and acquisition through a substituted network boundary. Negative cases
include wrong repositories, attempts, revisions and trees; incomplete job lists;
skipped steps; self-hosted runners; duplicate jobs; stale/future evidence; malformed
JSON; changed metadata on recheck; network failure; and an incorrect consumer
checkout. Existing complete-evidence and transport tests remain applicable.

Local preparation passed on 29 December:

- Four-stage seed regeneration, with stages two through four byte-identical;
  a second regeneration confirmed the committed fixed point.
- Actual-seed source-map unit checks (82), CLI checks (57), runtime-diagnostic
  scenarios (18), and project stdin/cache/failure controls.
- Browser inventory after correcting the missing failure-report files. The first
  combined candidate invocation failed here; its preceding successful checks are
  reused, and the corrected inventory check passed separately.
- Scope and acquisition fixtures, including identical-tree promotion, followed
  by a valid acquisition after all rejection cases. GitHub is substituted only
  at the network boundary; the Panackelty parser/policy and Git comparisons run.
- Existing complete-evidence eligibility and transport regressions, workflow
  contracts, shell syntax, Panackelty compilation and documentation/link checks.
- Authenticated, read-only retrieval of all seven real component producers using
  the verified `sproates` identity. All required platform/editor jobs passed.

Changes are prepared on `feature/runtime-release-evidence`, in PR #997. No release
has been published and no full verification ran. The Mac's stable installation
and release/default pins are unchanged.

The live component audit is read-only. New Linux/macOS candidate jobs and live
consumer acquisition remain pending. The existing profile entry point permits
branch validation without first promoting a new workflow to the default branch;
a local passing test is not a hosted producer. Do not dispatch the publishing
Release workflow to test this preparation.

Before release: select the version and pins, review the scope allowance for those
changes, obtain focused evidence for that exact final tree, then complete the
remaining artifact and delivery gates in the readiness record. Publication still
requires explicit approval. No full verification is required by this preparation.
