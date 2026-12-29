# Release validation evidence

The release tools capture validation inputs and retrieve evidence from authenticated
GitHub metadata. Manual releases can reuse matching complete-validation evidence
and original native archives. Fresh validation and builds remain the defaults.
A local receipt file on its own is never permission to publish.

The separate [runtime/editor preparation profile](../../docs/releases/RUNTIME_RELEASE_EVIDENCE.md)
binds reviewed component runs and fresh seed checks to a frozen product baseline.
It is explicitly selected as `runtime-editor-v1`, never as complete validation.
Its manual producer cannot publish; missing or mismatched evidence fails without
falling back to a full run. The complete-validation rules below are unchanged.

The policy and metadata interpretation are written in Panackelty. Shell adapters
handle Git, operating-system inventory, the GitHub CLI and archive operations.
Use a trusted installed alpha.17 toolchain for acquisition and focused tests.

## Capture

For a manual release on `main`, the release workflow uses
`scripts/release_evidence_capture.sh` around its existing complete `make check`.
It requires a pristine checkout matching the workflow commit, on Ubuntu 22.04
x86_64. The browser-bundle preflight removes its generated bundle first.

The wrapper records a canonical environment manifest and inventory: runner image
version, OS package versions/architectures, selected executable paths and digests,
compiler/tool versions, bootstrap seed, command and worker settings. Validation
runs with an explicitly constructed environment, an empty temporary home and
`VALIDATION_JOBS=2`; inherited compiler flags, Make overrides and credentials are
not passed through. The same isolation applies to the record serializer.

After success, the wrapper verifies that tracked source and the environment did
not change. It emits `capture.json`, `environment.txt` and `inventory.txt`. The
workflow uploads them as `release-validation-RUN-ATTEMPT`, retained for seven days.
A failed validation or capture cannot upload evidence. Tag-triggered releases
retain their existing validation path and do not produce this v1 evidence.

To inspect the intended environment without executing validation, the coordinator
can use `--snapshot` on the intended clean runner. This produces the environment
and inventory only, with no success claim or capture record.

## Acquire

On the intended clean Ubuntu GitHub runner, before deciding whether validation
can be reused:

```sh
sh scripts/release_evidence_capture.sh --snapshot "$RUNNER_TEMP/intended"
PANACK_RELEASE_PANACK=/absolute/path/to/trusted/panack \
  sh scripts/release_evidence_fetch.sh RUN ATTEMPT \
  "$RUNNER_TEMP/intended/environment.txt" "$RUNNER_TEMP/verified-evidence"
```

Replace `RUN` and `ATTEMPT` with positive decimal identifiers. The output directory
must not exist. The GitHub CLI must already have read access to the repository.
The script fixes the GitHub host and repository; it neither changes accounts nor
uses receipt-supplied URLs. Local operators must use their workspace's approved
authentication mechanism. Tokens are never copied into the evidence.

The **expected** environment must come from the intended runner/configuration,
not from the downloaded artifact being judged. It must have the supported format
and match the current checkout's seed. A changed image, package, executable,
command, source revision or validation option prevents reuse.

Acquisition checks the exact run attempt, repository and source repository,
workflow path, manual event and `main` branch, source commit, named `validate` job,
runner labels, ordered successful steps, and a unique unexpired artifact bound
to that run and commit. V1 accepts a single bounded page of at most 100 jobs and
100 artifacts; declared totals must match the complete returned lists. Larger or
incomplete lists are refused rather than fetched without a limit. A later
packaging/publication failure is allowed only when the validation job itself
completed successfully; cancelled/running workflows and unsuccessful validation
are rejected.

Downloaded bytes must match GitHub's artifact digest. Only the three expected
root entries are read; unexpected/duplicate names fail, paths are not extracted,
and archive/expanded sizes are bounded. The inventory digest, expected environment,
producer record and eligibility rules must all agree. GitHub metadata is refreshed
after download to catch deletion or expiry races. Output is created only after
verification, with the receipt made visible last; a failed write removes the
output owned by that invocation. No check failure becomes a successful fallback.

The resulting directory retains the request, receipt, environment, inventory and
API responses for audit. It is evidence for a later coordinator, not a signed
standalone certificate. A consumer must use this authenticated acquisition path,
not accept arbitrary copies of those JSON files.

## Reuse on a release retry

The manual Release workflow accepts optional `validation_run` and
`validation_attempt` strings. Leave both blank to run fresh complete validation.
For an unchanged release retry, supply the exact completed producer run and
attempt. The workflow acquires the published alpha.17 evidence reader outside the
checkout without changing PATH, snapshots the intended runner after dependency
installation, and uses the authenticated acquisition above. Release identity and
the cheap browser-bundle preflight still run on every attempt.

Only successful acquisition skips the complete-check step. An incomplete request,
network failure, changed source/environment, expired artifact or unsuccessful
producer stops the release before packaging. There is no automatic expensive
fallback: retry with both evidence inputs blank if fresh checks are required.
Tag-triggered releases continue to run fresh checks.

The reused receipt and supporting metadata are retained as
`validation-reuse-audit-RUN-ATTEMPT`. This is deliberately not a new producer
artifact. The complete-check and capture-upload steps are skipped on reuse, so
such a run cannot itself qualify as a producer or renew the original seven-day
expiry. Continue to reference the original successful validation run and attempt.
The final route gate rejects an absent or unknown selection; package, signing,
asset verification and publication dependencies are unchanged.

This implementation awaits live acceptance with the first ordinary required
release-validation capture. It does not authorise a release, and historical runs
without the capture artifact remain unusable. No production release is dispatched
merely to test this option.

## Reuse original native archives

Manual Release dispatch has independent `linux_package_run` /
`linux_package_attempt` and `macos_package_run` / `macos_package_attempt` pairs.
Leave a pair blank to build that platform afresh. Supply both to reuse an original
successful package job on the **same source commit**, including the workflow and
all packaging inputs. A successful Linux build can therefore be retained while
macOS is rebuilt, or vice versa. Input shape is checked before complete validation;
authenticated archive acquisition happens after the validation gate.

The package adapter checks the exact run attempt, repository, manual `main` event,
source, hosted runner, successful original build/provenance/verification/upload
steps, and Linux browser-bundle build. A completed workflow may have failed later,
but a failed, skipped or cancelled package job cannot supply evidence. Artifact
names include target, run and attempt. The original successful job must be no more
than seven days old. A changed workflow or documentation-only commit still requires
fresh builds under this first contract.

Acquisition verifies the service artifact digest before reading the exact flat
asset set. Linux contains the native archive, checksum and provenance plus the
browser bundle and checksum; macOS contains its native archive, checksum and
provenance. Unexpected or duplicate ZIP entries fail. Each archive and its ZIP
download is bounded to 1 GiB; metadata/checksum/provenance files have smaller
limits. Native source provenance and all checksums are checked, then GitHub metadata
is refreshed before assets become available. Failed acquisition produces no
successful selection and removes any output owned by the invocation.

```sh
PANACK_RELEASE_PANACK=/absolute/path/to/trusted/panack \
  sh scripts/release_package_acquire.sh RUN ATTEMPT linux-x86_64 \
  NEW_ASSETS_DIRECTORY NEW_AUDIT_DIRECTORY
```

This command requires the intended pristine checkout and manual-release GitHub
context. Like validation acquisition, it uses authenticated GitHub CLI access and
never trusts an arbitrary local receipt. It emits `mode=reused` only after every
check succeeds. The audit retains producer metadata and artifact identity.

Reused bytes keep their original build provenance, including its runner details.
The consumer's runner need not reproduce the build environment because it does
not rebuild the archive. It does independently verify the retained bytes and
source identity. Reuse skips the original build steps, so a copied archive cannot
qualify as a new producer or extend the original expiry.

Signing/notarisation and complete-asset verification still run. Downloads for
signing and publication select only the current run and attempt, preventing
artifacts from different attempts being combined. Use a **new manual dispatch**
with explicit original producer inputs for a partial retry. GitHub's “re-run
failed jobs” may leave successful jobs in the earlier attempt; those assets are
deliberately not selected implicitly.

Live acceptance still needs an ordinary real producer followed by an authorised
unpublished rehearsal. Fixture checks do not establish real archive promotion,
signing acceptance or release timings. No such build or publication is started
as part of developing this integration.

## Unpublished rehearsal

Set `rehearsal=true` on a manual Release dispatch on `main`, confirming the
version and exact commit as usual. Supply all three producer run/attempt pairs:
complete validation, Linux package and macOS package. Missing or malformed pairs
fail before validation. The rehearsal explicitly disables complete validation and
native builds, and refuses a fresh-work selection even if one is returned.
Unusable evidence stops the run; there is no expensive fallback.

The remaining work is real: authenticated acquisition, staging, macOS signing
and notarisation, and complete asset verification. The final rehearsal job has
read-only repository permissions and downloads only the current attempt's assets.
It records a successful verification summary. The separate publication job is
excluded, so the rehearsal creates neither a tag nor a GitHub release. Ordinary
manual releases and tag-triggered releases retain their publication behaviour.

On 23 December, the latest real Release run was alpha.17
([51101352685](https://github.com/sproates/panackelty/actions/runs/51101352685),
source `03e7a020`), before the new producer contracts. The newer focused CI and
nightly runs are not qualifying substitutes. Live rehearsal therefore remains
blocked until these changes reach `main` through normal release preparation and
an ordinary required producer creates matching evidence. No full run is started
solely to manufacture that prerequisite. The maintainer should run the authorised
rehearsal promptly after that producer, before advancing `main` and within the
seven-day lifetime, and record
wall time, runner work and exact artifact identities before accepting live reuse.

## Version 1 rules

The [request](../../tests/fixtures/release_evidence/request.json) and
[receipt](../../tests/fixtures/release_evidence/receipt.json) fixtures show the
schema with deliberately fictitious identities and times. Standalone policy:

```sh
panack run tools/release-evidence/src/main.panack REQUEST.json RECEIPT.json
```

Both sides must match `release-evidence-v1`, `sproates/panackelty`, the full Git
commit and tree, `.github/workflows/release.yml`, `complete-native-linux-v1`,
`ubuntu-22.04`, the environment digest and run/attempt identifiers. The request
supplies the coordinator's trusted Unix time. The receipt's completion time comes
from the successful validation job and must be no later than now or more than
seven days old. Decimal identifiers/times are canonical strings of at most 16
digits. The three receipt checks are `release-identity`, `browser-inventory` and
`make-check`; each must be present exactly once and successful.

The policy rejects unknown fields, missing fields, wrong types, duplicate JSON
keys, invalid UTF-8 and oversized inputs. API metadata has separate bounded
parsing. PR refs, smoke/split suites, tags, different commits with equal trees and
documentation-only revision differences remain unsupported. Any relaxation needs
its own coverage/input proof, not a renamed profile.

## Retained coverage and limits

| Existing work | Treatment |
| --- | --- |
| Release identity and browser preflight | Required successful steps; retain current cheap publication preflight |
| Complete `make check` | Run fresh by default, or require the original successful job step on the exact source/environment |
| Promotion compiler/runtime/bootstrap/conformance suites | Keep platform/profile obligations; no substitution through v1 |
| Sanitizers, coverage, source-policy and workflow contracts | Keep applicable integration checks |
| Platform archive builds and smoke tests | Fresh by default, or retain the original successful package job and exact archive bytes |
| Signing, notarisation, provenance and asset verification | Still run; validation evidence proves none of these |
| Installed-tool, browser and site acceptance | Still apply to their respective inputs |

Focused tests replace only the GitHub network boundary and the producer's actual
`make check`/platform-inventory boundary. Git identities, JSON policy, archives,
digests, expiry and isolated execution are real. They assert that fake validation
is never uploaded. Run:

```sh
PANACK_RELEASE_PANACK=/absolute/path/to/panack sh tests/release_evidence.sh
PANACK_RELEASE_PANACK=/absolute/path/to/panack sh tests/release_evidence_transport.sh
PANACK_RELEASE_PANACK=/absolute/path/to/panack sh tests/release_package_acquire.sh
```

The focused CI route runs these contracts on published alpha.17. No full run was
started to implement this tooling. **Live positive acceptance remains pending**
until an ordinary required release-validation job emits its first real record.
Historical runs without a capture artifact cannot be retroactively certified.
Live validation and archive reuse acceptance remain open in the
[release plan](../../docs/roadmap/records/release-boundaries-and-validation-reuse.md).
