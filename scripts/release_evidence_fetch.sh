#!/bin/sh
# Read-only authenticated acquisition. The caller supplies the intended validation
# environment; neither a downloaded receipt nor a successful HTTP response is trust.
set -eu
umask 077
[ "$#" = 4 ] || { echo 'usage: release_evidence_fetch.sh RUN ATTEMPT EXPECTED_ENVIRONMENT NEW_OUTPUT_DIRECTORY' >&2; exit 2; }
fail() { echo "release evidence: $*" >&2; exit 1; }
run=$1 attempt=$2 expected=$3 output=$4
for identifier in "$run" "$attempt"; do
    case "$identifier" in ''|0|0*|*[!0-9]*) fail 'invalid run identity' ;; esac
    [ "${#identifier}" -le 16 ] || fail 'run identity too long'
done
[ -f "$expected" ] && [ ! -L "$expected" ] || fail 'missing regular expected environment'
[ ! -e "$output" ] && [ ! -L "$output" ] || fail 'output already exists'
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
commit=$(git -C "$root" rev-parse HEAD)
tree=$(git -C "$root" rev-parse HEAD^{tree})
git -C "$root" diff --exit-code HEAD -- >/dev/null || fail 'tracked inputs are modified'
work=$(mktemp -d "${TMPDIR:-/tmp}/release-acquisition.XXXXXX")
chmod 700 "$work"
created_output=false
accepted=false
cleanup() {
    if "$created_output" && ! "$accepted"; then rm -r "$output"; fi
    rm -r "$work"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
digest() {
    if command -v sha256sum >/dev/null 2>&1; then sum=$(sha256sum "$1") || fail 'cannot hash input';
    else sum=$(shasum -a 256 "$1") || fail 'cannot hash input'; fi
    printf '%s\n' "${sum%% *}"
}
panack=${PANACK_RELEASE_PANACK:?set PANACK_RELEASE_PANACK to a trusted installed panack}
mkdir "$work/home" "$work/tmp"
observer() { env -i PATH="$PATH" HOME="$work/home" TMPDIR="$work/tmp" LC_ALL=C TZ=UTC "$panack" "$@"; }
observer compile "$root/tools/release-evidence/src/transport.panack" -o "$work/transport.bc" > "$work/compile.log" || {
    cat "$work/compile.log" >&2; exit 1;
}
transport() { observer run "$work/transport.bc" "$@"; }
checked_output() {
    destination=$1; shift
    transport "$@" > "$destination" || { cat "$destination" >&2; return 1; }
}
checked_output "$work/expected-inventory" environment "$expected"
grep -Fx "seed_sha256=$(digest "$root/bootstrap/compiler-v10.bc")" "$expected" >/dev/null || fail 'expected seed mismatch'
transport request "$commit" "$tree" "$(digest "$expected")" "$run" "$attempt" "$(date +%s)" > "$work/request.json"
# Fix the host/repository. Attempts and bounded lists are fetched independently;
# HTTP/authentication failures propagate. Never read local gh caches as evidence.
export GH_HOST=github.com GH_PAGER=cat
base=repos/sproates/panackelty/actions
metadata_api() { (ulimit -f 2048; gh api "$@"); }
# The total_count checks reject incomplete lists. A single bounded page is ample
# for this release profile; larger runs fail rather than paginate without a limit.
metadata_api "$base/runs/$run/attempts/$attempt" > "$work/run.json"
metadata_api "$base/runs/$run/attempts/$attempt/jobs?per_page=100" --jq '[.]' > "$work/jobs.json"
metadata_api "$base/runs/$run/artifacts?per_page=100" --jq '[.]' > "$work/artifacts.json"
checked_output "$work/selection" select "$work/request.json" "$work/run.json" "$work/jobs.json" "$work/artifacts.json"
artifact=$(sed -n '1p' "$work/selection")
archive_digest=$(sed -n '2p' "$work/selection")
completed=$(sed -n '3p' "$work/selection")
printf '%s\n' "$completed" | grep -Eq '^[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}Z$' || fail 'invalid completion timestamp'
case "$(uname -s)" in
    Darwin) completion_epoch=$(TZ=UTC date -j -f '%Y-%m-%dT%H:%M:%SZ' "$completed" +%s) ;;
    Linux) completion_epoch=$(date -u -d "$completed" +%s) ;;
    *) fail 'unsupported date conversion' ;;
esac
(ulimit -f 16384; gh api "$base/artifacts/$artifact/zip" > "$work/artifact.zip")
[ "$(wc -c < "$work/artifact.zip" | tr -d ' ')" -le 8388608 ] || fail 'download exceeds size limit'
[ "$(digest "$work/artifact.zip")" = "$archive_digest" ] || fail 'artifact digest mismatch'
# Do not extract arbitrary paths. Read only the exact three root entries, into
# our private directory; duplicate names, directories and extra entries fail.
printf 'capture.json\nenvironment.txt\ninventory.txt\n' > "$work/expected-files"
unzip -Z1 "$work/artifact.zip" > "$work/raw-files"
LC_ALL=C sort "$work/raw-files" > "$work/files"
cmp "$work/expected-files" "$work/files" || fail 'unexpected artifact inventory'
for name in capture.json environment.txt inventory.txt; do
    (ulimit -f 2048; unzip -p "$work/artifact.zip" "$name" > "$work/$name")
    [ "$(wc -c < "$work/$name" | tr -d ' ')" -le 1048576 ] || fail 'expanded evidence exceeds size limit'
done
cmp "$expected" "$work/environment.txt" || fail 'environment manifest mismatch'
inventory_digest=$(digest "$work/inventory.txt")
[ "$(grep -c '^inventory_sha256=' "$work/environment.txt")" = 1 ] || fail 'invalid environment inventory'
grep -Fx "inventory_sha256=$inventory_digest" "$work/environment.txt" >/dev/null || fail 'environment inventory digest mismatch'
checked_output "$work/receipt.json" finish "$work/request.json" "$work/run.json" "$work/jobs.json" "$work/artifacts.json" \
    "$work/capture.json" "$completion_epoch"
# Refresh metadata after the download to catch deletion/expiry races.
metadata_api "$base/runs/$run/attempts/$attempt" > "$work/run-again.json"
metadata_api "$base/runs/$run/attempts/$attempt/jobs?per_page=100" --jq '[.]' > "$work/jobs-again.json"
metadata_api "$base/runs/$run/artifacts?per_page=100" --jq '[.]' > "$work/artifacts-again.json"
checked_output "$work/selection-again" select "$work/request.json" "$work/run-again.json" "$work/jobs-again.json" "$work/artifacts-again.json"
cmp "$work/selection" "$work/selection-again" || fail 'producer metadata changed'
mkdir "$output"
created_output=true
cp "$work/environment.txt" "$work/inventory.txt" "$work/request.json" "$work/run.json" "$work/jobs.json" "$work/artifacts.json" "$output/"
cp "$work/receipt.json" "$output/.receipt.tmp"
mv "$output/.receipt.tmp" "$output/receipt.json"
accepted=true
printf 'Verified validation evidence from run %s attempt %s; no publication authorised.\n' "$run" "$attempt"
