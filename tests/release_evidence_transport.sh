#!/bin/sh
# Exercise the real acquisition path. Only GitHub's network boundary is replaced;
# JSON validation, Git identities, archive hashing/extraction and expiry are real.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
panack=${PANACK_RELEASE_PANACK:?set PANACK_RELEASE_PANACK}
work=$(mktemp -d "${TMPDIR:-/tmp}/release-transport-test.XXXXXX")
trap 'rm -r "$work"' EXIT
trap 'exit 1' HUP INT TERM
mkdir -p "$work/repo/scripts" "$work/repo/tools/release-evidence/src" "$work/repo/bootstrap" "$work/api" "$work/bin" "$work/archive"
cp "$root/scripts/release_evidence_fetch.sh" "$work/repo/scripts/"
cp "$root/scripts/release_evidence_capture.sh" "$work/repo/scripts/"
cp "$root/scripts/release_validation_select.sh" "$work/repo/scripts/"
cp "$root/tools/release-evidence/src/"*.panack "$work/repo/tools/release-evidence/src/"
printf 'fixture seed' > "$work/repo/bootstrap/compiler-v10.bc"
git -C "$work/repo" init -q
git -C "$work/repo" -c user.name=sproates -c user.email=218187+sproates@users.noreply.github.com add .
git -C "$work/repo" -c user.name=sproates -c user.email=218187+sproates@users.noreply.github.com commit -qm fixture
commit=$(git -C "$work/repo" rev-parse HEAD)
tree=$(git -C "$work/repo" rev-parse HEAD^{tree})
digest() { if command -v sha256sum >/dev/null 2>&1; then sha256sum "$1"; else shasum -a 256 "$1"; fi | awk '{print $1}'; }
printf 'fixture inventory\n' > "$work/archive/inventory.txt"
cat > "$work/archive/environment.txt" <<ENV
schema=release-environment-v1
runner=ubuntu-22.04
architecture=x86_64
image=ubuntu22
image_version=20261215.1.0
command=make check
VALIDATION_JOBS=2
LC_ALL=C
TZ=UTC
HOME=isolated-empty
TMPDIR=isolated-empty
environment=env-i
seed_sha256=$(digest "$work/repo/bootstrap/compiler-v10.bc")
inventory_sha256=$(digest "$work/archive/inventory.txt")
ENV
"$panack" compile "$root/tools/release-evidence/src/transport.panack" -o "$work/transport.bc" >/dev/null
"$panack" run "$work/transport.bc" capture "$commit" "$tree" "$(digest "$work/archive/environment.txt")" 123 1 > "$work/archive/capture.json"
cp "$work/archive/environment.txt" "$work/expected"
(cd "$work/archive" && zip -q "$work/api/evidence.zip" capture.json environment.txt inventory.txt)
cat > "$work/api/run.json" <<JSON
{"id":123,"run_attempt":1,"path":".github/workflows/release.yml","event":"workflow_dispatch","head_branch":"main","head_sha":"$commit","status":"completed","conclusion":"success","repository":{"full_name":"sproates/panackelty"},"head_repository":{"full_name":"sproates/panackelty"}}
JSON
cat > "$work/api/jobs.json" <<JSON
[{"total_count":1,"jobs":[{"name":"validate","run_id":123,"run_attempt":1,"head_sha":"$commit","status":"completed","conclusion":"success","labels":["ubuntu-22.04"],"completed_at":"$(date -u '+%Y-%m-%dT%H:%M:%SZ')","steps":[{"name":"Require confirmed release identity","number":3,"status":"completed","conclusion":"success"},{"name":"Check browser-runtime bundle before expensive validation","number":4,"status":"completed","conclusion":"success"},{"name":"Run the complete project validation","number":6,"status":"completed","conclusion":"success"},{"name":"Retain validation evidence","number":7,"status":"completed","conclusion":"success"}]}]}]
JSON
cat > "$work/api/artifacts.json" <<JSON
[{"total_count":1,"artifacts":[{"id":456,"name":"release-validation-123-1","expired":false,"size_in_bytes":2048,"digest":"sha256:$(digest "$work/api/evidence.zip")","workflow_run":{"id":123,"head_sha":"$commit","head_branch":"main"}}]}]
JSON
cat > "$work/bin/gh" <<'STUB'
#!/bin/sh
set -eu
[ "${GH_HOST:-}" = github.com ] || exit 93
[ "${NETWORK_FAILURE:-0}" != 1 ] || exit 92
case "$*" in
 'api repos/sproates/panackelty/actions/runs/123/attempts/1') cat "$FIXTURE_API/run.json" ;;
 'api repos/sproates/panackelty/actions/runs/123/attempts/1/jobs?per_page=100 --jq [.]') cat "$FIXTURE_API/jobs.json" ;;
 'api repos/sproates/panackelty/actions/runs/123/artifacts?per_page=100 --jq [.]') cat "$FIXTURE_API/artifacts.json" ;;
 'api repos/sproates/panackelty/actions/artifacts/456/zip')
   cat "$FIXTURE_API/evidence.zip"
   if [ "${EXPIRE_AFTER_DOWNLOAD:-0}" = 1 ]; then
     sed 's/"expired":false/"expired":true/' "$FIXTURE_API/artifacts.json" > "$FIXTURE_API/changed"
     mv "$FIXTURE_API/changed" "$FIXTURE_API/artifacts.json"
   fi ;;
 *) echo "unexpected GitHub operation: $*" >&2; exit 94 ;;
esac
STUB
chmod +x "$work/bin/gh"
export FIXTURE_API="$work/api" PATH="$work/bin:$PATH" PANACK_RELEASE_PANACK="$panack"
fetch() { sh "$work/repo/scripts/release_evidence_fetch.sh" 123 1 "$work/expected" "$work/result" > "$work/log" 2>&1; }
fetch || { cat "$work/log" >&2; exit 1; }
"$panack" run "$root/tools/release-evidence/src/main.panack" "$work/result/request.json" "$work/result/receipt.json" >/dev/null
rm -r "$work/result"
reject() {
    if fetch; then echo "accepted invalid evidence: $1" >&2; exit 1; fi
    [ ! -e "$work/result" ] || { echo 'failed acquisition left accepted output' >&2; exit 1; }
    grep -F "$1" "$work/log" >/dev/null || { cat "$work/log" >&2; exit 1; }
}
for file in run jobs artifacts; do cp "$work/api/$file.json" "$work/$file-original"; done
# Complete validation remains valid when a downstream package job failed.
sed 's/"conclusion":"success"/"conclusion":"failure"/' "$work/run-original" > "$work/api/run.json"
fetch || { cat "$work/log" >&2; exit 1; }; rm -r "$work/result"
cp "$work/run-original" "$work/api/run.json"
for change in '"run_attempt":1|"run_attempt":2' '"event":"workflow_dispatch"|"event":"pull_request"' '"head_branch":"main"|"head_branch":"next"' '"status":"completed"|"status":"in_progress"' '"conclusion":"success"|"conclusion":"cancelled"' 'sproates/panackelty|another/repo'; do
    before=${change%|*}; after=${change#*|}
    sed "s~$before~$after~g" "$work/run-original" > "$work/api/run.json"
    case "$change" in *cancelled*) reject 'unsupported run conclusion' ;; *) reject 'metadata' ;; esac
    cp "$work/run-original" "$work/api/run.json"
done
# Each selected step must succeed, and missing pages cannot hide duplicates.
sed 's/"conclusion":"success"/"conclusion":"failure"/g' "$work/jobs-original" > "$work/api/jobs.json"; reject 'metadata mismatch: conclusion'
sed 's/"number":6/"number":2/' "$work/jobs-original" > "$work/api/jobs.json"; reject 'steps out of order'
sed 's/"number":6,"status":"completed","conclusion":"success"/"number":6,"status":"completed","conclusion":"skipped"/' "$work/jobs-original" > "$work/api/jobs.json"; reject 'metadata mismatch: conclusion'
sed 's/"total_count":1/"total_count":2/' "$work/jobs-original" > "$work/api/jobs.json"; reject 'incomplete pagination'
sed 's/"ubuntu-22.04"/"self-hosted"/' "$work/jobs-original" > "$work/api/jobs.json"; reject 'self-hosted producer'
sed 's/"name":"validate"/"name":"other"/' "$work/jobs-original" > "$work/api/jobs.json"; reject 'missing metadata entry: validate'
sed 's/"completed_at":"[^"]*"/"completed_at":"2000-01-01T00:00:00Z"/' "$work/jobs-original" > "$work/api/jobs.json"; reject 'expired evidence'
cp "$work/jobs-original" "$work/api/jobs.json"
sed 's/"expired":false/"expired":true/' "$work/artifacts-original" > "$work/api/artifacts.json"; reject 'expired artifact'
sed 's/release-validation-123-1/release-validation-123-2/' "$work/artifacts-original" > "$work/api/artifacts.json"; reject 'missing metadata entry'
sed 's/"size_in_bytes":2048/"size_in_bytes":8388609/' "$work/artifacts-original" > "$work/api/artifacts.json"; reject 'artifact size limit'
sed 's/sha256:[0-9a-f]*/sha256:0000000000000000000000000000000000000000000000000000000000000000/' "$work/artifacts-original" > "$work/api/artifacts.json"; reject 'artifact digest mismatch'
cp "$work/artifacts-original" "$work/api/artifacts.json"
EXPIRE_AFTER_DOWNLOAD=1; export EXPIRE_AFTER_DOWNLOAD
reject 'expired artifact'
unset EXPIRE_AFTER_DOWNLOAD
cp "$work/artifacts-original" "$work/api/artifacts.json"
# A valid service digest cannot legitimise a wrong archive inventory or content.
repack() {
    rm "$work/api/evidence.zip"
    (cd "$work/archive" && zip -q "$work/api/evidence.zip" ./*)
    sed "s/sha256:[0-9a-f]*/sha256:$(digest "$work/api/evidence.zip")/" "$work/artifacts-original" > "$work/api/artifacts.json"
}
printf 'unexpected' > "$work/archive/extra"
repack; reject 'unexpected artifact inventory'
rm "$work/archive/extra"
cp "$work/archive/capture.json" "$work/capture-original"
sed "s/$commit/0000000000000000000000000000000000000000/" "$work/capture-original" > "$work/archive/capture.json"
repack; reject 'identity mismatch: source_commit'
cp "$work/capture-original" "$work/archive/capture.json"
printf 'tampered inventory\n' > "$work/archive/inventory.txt"
repack; reject 'environment inventory digest mismatch'
printf 'fixture inventory\n' > "$work/archive/inventory.txt"
repack
NETWORK_FAILURE=1; export NETWORK_FAILURE
if fetch; then echo 'network failure accepted' >&2; exit 1; fi
[ ! -e "$work/result" ]
unset NETWORK_FAILURE
printf '\nunknown=value\n' >> "$work/expected"; reject 'invalid environment record'
printf 'PASS trusted evidence acquisition, downstream failure and refusal contracts\n'

# Producer contracts replace only the platform inventory and make boundary.
# No complete suite is run, and fixture capture is never uploaded to GitHub.
cat > "$work/bin/dpkg-query" <<'STUB'
#!/bin/sh
printf 'fixture-package\t1.0\tamd64\n'
STUB
cat > "$work/bin/make" <<'STUB'
#!/bin/sh
set -eu
if [ "$*" = --version ]; then echo 'fixture make 1'; exit 0; fi
[ "$*" = check ]
[ "${VALIDATION_JOBS:-}" = 2 ]
[ "${LC_ALL:-}" = C ] && [ "${TZ:-}" = UTC ]
[ -z "${MAKEFLAGS:-}" ] && [ -z "${PANACKELTY_EXPERIMENTAL_TYPED:-}" ]
[ -z "${FIXTURE_SECRET:-}" ]
[ -d "$HOME" ] && [ -d "$TMPDIR" ]
printf 'checked\n' > "$(dirname "$0")/make-check-ran"
STUB
chmod +x "$work/bin/dpkg-query" "$work/bin/make"
capture() {
    env GITHUB_REPOSITORY=sproates/panackelty GITHUB_EVENT_NAME=workflow_dispatch \
      GITHUB_REF=refs/heads/main GITHUB_SHA="$commit" GITHUB_RUN_ID=123 GITHUB_RUN_ATTEMPT=1 \
      RUNNER_OS=Linux RUNNER_ARCH=X64 ImageOS=ubuntu22 ImageVersion=20261215.1.0 RUNNER_TEMP="$work" \
      MAKEFLAGS=unwanted PANACKELTY_EXPERIMENTAL_TYPED=unwanted FIXTURE_SECRET=do-not-record \
      sh "$work/repo/scripts/release_evidence_capture.sh" "$@" > "$work/capture.log" 2>&1
}
capture --snapshot "$work/snapshot" || { cat "$work/capture.log" >&2; exit 1; }
test -f "$work/snapshot/environment.txt"
test ! -e "$work/snapshot/capture.json"
test ! -e "$work/bin/make-check-ran"
capture "$work/captured" || { cat "$work/capture.log" >&2; exit 1; }
test -f "$work/bin/make-check-ran"
test -f "$work/captured/capture.json"
"$panack" run "$work/transport.bc" environment "$work/captured/environment.txt" >/dev/null
if grep -F 'do-not-record' "$work/captured/"*; then echo 'secret captured' >&2; exit 1; fi
rm "$work/bin/make-check-ran"
# The production selector consumes the real snapshot and authenticated adapter.
# Only network, platform inventory and make remain fixture boundaries.
select_validation() {
    env GITHUB_REPOSITORY=sproates/panackelty GITHUB_EVENT_NAME="${SELECT_EVENT:-workflow_dispatch}" \
      GITHUB_REF="${SELECT_REF:-refs/heads/main}" GITHUB_SHA="$commit" GITHUB_RUN_ID=456 GITHUB_RUN_ATTEMPT=1 \
      RUNNER_OS=Linux RUNNER_ARCH=X64 ImageOS=ubuntu22 ImageVersion=20261215.1.0 RUNNER_TEMP="$work" \
      sh "$work/repo/scripts/release_validation_select.sh" "$@" > "$work/selection.out" 2> "$work/selection.err"
}
cp "$work/captured/"* "$work/archive/"
repack
select_validation 123 1 "$work/selected" || { cat "$work/selection.err" >&2; exit 1; }
grep -Fx 'mode=reused' "$work/selection.out"
test "$(wc -l < "$work/selection.out" | tr -d ' ')" = 1
test -f "$work/selected/receipt.json"
test ! -e "$work/selected/capture.json"
test ! -e "$work/bin/make-check-ran"
rm -r "$work/selected"
select_validation '' '' "$work/selected"
grep -Fx 'mode=fresh' "$work/selection.out"
test ! -e "$work/selected"
SELECT_EVENT=push SELECT_REF=refs/tags/v1 select_validation '' '' "$work/selected"
grep -Fx 'mode=fresh' "$work/selection.out"
reject_selection() {
    if select_validation "$@" "$work/selected"; then echo 'invalid reuse selected' >&2; exit 1; fi
    test ! -s "$work/selection.out"
    test ! -e "$work/selected"
    test ! -e "$work/bin/make-check-ran"
}
reject_selection 123 ''
reject_selection '' 1
reject_selection 0123 1
reject_selection 123 10000000000000000
SELECT_EVENT=push SELECT_REF=refs/tags/v1 reject_selection 123 1
SELECT_REF=refs/heads/next reject_selection 123 1
NETWORK_FAILURE=1 reject_selection 123 1
sed 's/"number":6,"status":"completed","conclusion":"success"/"number":6,"status":"completed","conclusion":"skipped"/' "$work/jobs-original" > "$work/api/jobs.json"
reject_selection 123 1
cp "$work/jobs-original" "$work/api/jobs.json"
sed 's/image_version=20261215.1.0/image_version=20261216.1.0/' "$work/captured/environment.txt" > "$work/archive/environment.txt"
repack
reject_selection 123 1
printf 'PASS release selector fresh/tag/reuse routes, no evidence chaining and failure refusal\n'
printf '\nchanged\n' >> "$work/repo/bootstrap/compiler-v10.bc"
if capture "$work/dirty"; then echo 'dirty capture accepted' >&2; exit 1; fi
test ! -e "$work/bin/make-check-ran"
git -C "$work/repo" checkout -- bootstrap/compiler-v10.bc
cat >> "$work/bin/make" <<'STUB'
exit 7
STUB
if capture "$work/failed"; then echo 'failed validation captured' >&2; exit 1; fi
test ! -e "$work/failed/capture.json"
printf 'PASS capture isolation, pristine inputs and failed-validation refusal\n'
