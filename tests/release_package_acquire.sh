#!/bin/sh
# Real acquisition/asset verification; only GitHub's network is replaced.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
panack=${PANACK_RELEASE_PANACK:?set PANACK_RELEASE_PANACK}
work=$(mktemp -d "${TMPDIR:-/tmp}/package-acquisition-test.XXXXXX")
trap 'rm -r "$work"' EXIT
trap 'exit 1' HUP INT TERM
mkdir -p "$work/repo/scripts" "$work/repo/tools/release-evidence/src" "$work/bin" "$work/api" "$work/assets"
cp "$root/scripts/release_package_acquire.sh" "$root/scripts/release_assets.sh" "$work/repo/scripts/"
cp "$root/tools/release-evidence/src/"*.panack "$work/repo/tools/release-evidence/src/"
version=0.1.0-alpha.17
printf '%s\n' "$version" > "$work/repo/VERSION"
git -C "$work/repo" init -q
git -C "$work/repo" add .
git -C "$work/repo" -c user.name=sproates -c user.email=218187+sproates@users.noreply.github.com commit -qm fixture
commit=$(git -C "$work/repo" rev-parse HEAD)
digest() { if command -v sha256sum >/dev/null 2>&1; then sha256sum "$1"; else shasum -a 256 "$1"; fi | awk '{print $1}'; }
cat > "$work/bin/gh" <<'STUB'
#!/bin/sh
set -eu
[ "${GH_HOST:-}" = github.com ]
[ "${NETWORK_FAILURE:-0}" != 1 ] || exit 92
case "$*" in
 'api repos/sproates/panackelty/actions/runs/123/attempts/1') cat "$FIXTURE_API/run.json" ;;
 'api repos/sproates/panackelty/actions/runs/123/attempts/1/jobs?per_page=100 --jq [.]') cat "$FIXTURE_API/jobs.json" ;;
 'api repos/sproates/panackelty/actions/runs/123/artifacts?per_page=100 --jq [.]') cat "$FIXTURE_API/artifacts.json" ;;
 'api repos/sproates/panackelty/actions/artifacts/456/zip')
   cat "$FIXTURE_API/assets.zip"
   if [ "${EXPIRE_AFTER_DOWNLOAD:-0}" = 1 ]; then
     sed 's/"expired":false/"expired":true/' "$FIXTURE_API/artifacts.json" > "$FIXTURE_API/changed"
     mv "$FIXTURE_API/changed" "$FIXTURE_API/artifacts.json"
   fi ;;
 *) echo "unexpected API operation: $*" >&2; exit 94 ;;
esac
STUB
chmod +x "$work/bin/gh"
export FIXTURE_API="$work/api" PATH="$work/bin:$PATH" PANACK_RELEASE_PANACK="$panack"
acquire() {
    env GITHUB_REPOSITORY=sproates/panackelty GITHUB_EVENT_NAME="${SELECT_EVENT:-workflow_dispatch}" \
      GITHUB_REF="${SELECT_REF:-refs/heads/main}" GITHUB_SHA="$commit" \
      sh "$work/repo/scripts/release_package_acquire.sh" "${SELECT_RUN-123}" "${SELECT_ATTEMPT-1}" "$target" \
      "${RESULT_DIRECTORY:-$work/result}" "$work/audit" > "$work/out" 2> "$work/error"
}
reject() {
    if acquire; then echo "accepted invalid package: $1" >&2; exit 1; fi
    test ! -s "$work/out"
    test ! -e "$work/result"
    test ! -e "$work/audit"
    grep -F "$1" "$work/error" >/dev/null || { cat "$work/error" >&2; exit 1; }
}
asset() {
    printf 'fixture bytes %s\n' "$1" > "$work/assets/$1"
    checksum=$(digest "$work/assets/$1")
    printf '%s  %s\n' "$checksum" "$1" > "$work/assets/$1.sha256"
}
repack() {
    rm -f "$work/api/assets.zip"
    (cd "$work/assets" && zip -qr "$work/api/assets.zip" .)
    cat > "$work/api/artifacts.json" <<JSON
[{"total_count":1,"artifacts":[{"id":456,"name":"release-package-$target-123-1","expired":false,"size_in_bytes":4096,"digest":"sha256:$(digest "$work/api/assets.zip")","workflow_run":{"id":123,"head_sha":"$commit","head_branch":"main"}}]}]
JSON
}
for target in linux-x86_64 macos-arm64; do
    rm -f "$work/assets/"*
    archive=panackelty-$version-$target.tar.gz
    asset "$archive"
    printf 'archive=%s\nsha256=%s\nsource_commit=%s\n' "$archive" "$(digest "$work/assets/$archive")" "$commit" > "$work/assets/$archive.provenance"
    runner=macos-15
    if [ "$target" = linux-x86_64 ]; then
        runner=ubuntu-22.04
        asset "panackelty-browser-runtime-$version.tar.gz"
    fi
    cat > "$work/api/run.json" <<JSON
{"id":123,"run_attempt":1,"path":".github/workflows/release.yml","event":"workflow_dispatch","head_branch":"main","head_sha":"$commit","status":"completed","conclusion":"failure","repository":{"full_name":"sproates/panackelty"},"head_repository":{"full_name":"sproates/panackelty"}}
JSON
    cat > "$work/api/jobs.json" <<JSON
[{"total_count":1,"jobs":[{"name":"Package ($target)","run_id":123,"run_attempt":1,"head_sha":"$commit","status":"completed","conclusion":"success","labels":["$runner"],"completed_at":"$(date -u '+%Y-%m-%dT%H:%M:%SZ')","steps":[{"name":"Build and verify the native release package","number":5,"status":"completed","conclusion":"success"},{"name":"Record build provenance","number":6,"status":"completed","conclusion":"success"},{"name":"Build versioned browser-runtime dependency bundle","number":7,"status":"completed","conclusion":"success"},{"name":"Verify native release asset set","number":8,"status":"completed","conclusion":"success"},{"name":"Retain validated release assets","number":10,"status":"completed","conclusion":"success"}]}]}]
JSON
    repack
    for file in run jobs artifacts; do cp "$work/api/$file.json" "$work/$file-original"; done
    acquire || { cat "$work/error" >&2; exit 1; }
    grep -Fx 'mode=reused' "$work/out" >/dev/null
    test "$(wc -l < "$work/out" | tr -d ' ')" = 1
    diff -r "$work/assets" "$work/result"
    test -f "$work/audit/acquisition.txt"
    rm -r "$work/result" "$work/audit"
    (SELECT_RUN='' SELECT_ATTEMPT='' acquire)
    grep -Fx 'mode=fresh' "$work/out" >/dev/null
    test ! -e "$work/result"
    (SELECT_EVENT=push SELECT_REF=refs/tags/v1 SELECT_RUN='' SELECT_ATTEMPT='' acquire)
    grep -Fx 'mode=fresh' "$work/out" >/dev/null
    (SELECT_ATTEMPT='' reject 'supply both')
    (SELECT_RUN=0123 reject 'supply both')
    (SELECT_EVENT=push reject 'manual main release')
    (SELECT_REF=refs/heads/next reject 'manual main release')
    for change in '"run_attempt":1|"run_attempt":2' '"head_branch":"main"|"head_branch":"next"' '"status":"completed"|"status":"in_progress"' 'sproates/panackelty|someone/else'; do
        sed "s~${change%|*}~${change#*|}~g" "$work/run-original" > "$work/api/run.json"
        reject 'metadata'
    done
    sed 's/"conclusion":"failure"/"conclusion":"cancelled"/' "$work/run-original" > "$work/api/run.json"
    reject 'unsupported package run conclusion'
    cp "$work/run-original" "$work/api/run.json"
    # Copied/reused artifacts must never qualify as original successful builds.
    sed 's/"number":5,"status":"completed","conclusion":"success"/"number":5,"status":"completed","conclusion":"skipped"/' "$work/jobs-original" > "$work/api/jobs.json"
    reject 'metadata mismatch: conclusion'
    sed 's/"number":8/"number":4/' "$work/jobs-original" > "$work/api/jobs.json"
    reject 'package steps out of order'
    sed 's/"total_count":1/"total_count":2/' "$work/jobs-original" > "$work/api/jobs.json"
    reject 'incomplete pagination'
    sed "s/$runner/self-hosted/" "$work/jobs-original" > "$work/api/jobs.json"
    reject 'self-hosted package producer'
    sed 's/"completed_at":"[^"]*"/"completed_at":"2000-01-01T00:00:00Z"/' "$work/jobs-original" > "$work/api/jobs.json"
    reject 'expired or future package evidence'
    sed 's/"completed_at":"[^"]*"/"completed_at":"2099-01-01T00:00:00Z"/' "$work/jobs-original" > "$work/api/jobs.json"
    reject 'expired or future package evidence'
    if [ "$target" = linux-x86_64 ]; then
        sed 's/Build versioned browser-runtime dependency bundle/Other step/' "$work/jobs-original" > "$work/api/jobs.json"
        reject 'missing metadata entry'
    fi
    cp "$work/jobs-original" "$work/api/jobs.json"
    sed 's/"expired":false/"expired":true/' "$work/artifacts-original" > "$work/api/artifacts.json"
    reject 'expired package artifact'
    sed 's/-123-1/-123-2/' "$work/artifacts-original" > "$work/api/artifacts.json"
    reject 'missing metadata entry'
    sed 's/"size_in_bytes":4096/"size_in_bytes":1073741825/' "$work/artifacts-original" > "$work/api/artifacts.json"
    reject 'package artifact size limit'
    sed 's/sha256:[0-9a-f]*/sha256:0000000000000000000000000000000000000000000000000000000000000000/' "$work/artifacts-original" > "$work/api/artifacts.json"
    reject 'artifact digest mismatch'
    cp "$work/artifacts-original" "$work/api/artifacts.json"
    (EXPIRE_AFTER_DOWNLOAD=1 reject 'expired package artifact')
    cp "$work/artifacts-original" "$work/api/artifacts.json"
    NETWORK_FAILURE=1
    export NETWORK_FAILURE
    if acquire; then echo 'accepted network failure' >&2; exit 1; fi
    test ! -s "$work/out" && test ! -e "$work/result" && test ! -e "$work/audit"
    unset NETWORK_FAILURE
    # Failure after creating the audit must remove it and leave no selected mode.
    if (RESULT_DIRECTORY="$work/nonexistent/result" acquire); then echo 'accepted failed output write' >&2; exit 1; fi
    test ! -s "$work/out" && test ! -e "$work/audit"
    mkdir "$work/result"
    printf preserve > "$work/result/owned"
    if acquire; then echo 'overwrote existing output' >&2; exit 1; fi
    test "$(cat "$work/result/owned")" = preserve
    test ! -e "$work/audit"
    rm -r "$work/result"
    # Re-hashing a malformed or mismatched asset set cannot legitimise it.
    cp "$work/assets/$archive.provenance" "$work/provenance"
    sed "s/$commit/0000000000000000000000000000000000000000/" "$work/provenance" > "$work/assets/$archive.provenance"
    repack
    reject 'wrong or duplicate provenance field: source_commit'
    cp "$work/provenance" "$work/assets/$archive.provenance"
    printf 'tampered' >> "$work/assets/$archive"
    repack
    reject 'checksum mismatch'
    asset "$archive"
    mkdir "$work/assets/nested"
    printf extra > "$work/assets/nested/file"
    repack
    reject 'unexpected package inventory'
    rm -r "$work/assets/nested"
    repack
    printf '\nmodified\n' >> "$work/repo/VERSION"
    reject 'pristine checkout'
    git -C "$work/repo" checkout -- VERSION
    printf 'PASS %s package acquisition, exact bytes, attempts, failures and no chaining\n' "$target"
done
