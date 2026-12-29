#!/bin/sh
# Select a fresh build, or authenticate and stage original native package bytes.
set -eu
umask 077
[ "$#" = 5 ] || { echo 'usage: release_package_acquire.sh RUN ATTEMPT TARGET NEW_ASSETS_DIRECTORY NEW_AUDIT_DIRECTORY' >&2; exit 2; }
fail() { echo "release package: $*" >&2; exit 1; }
run=$1 attempt=$2 target=$3 output=$4 audit=$5
case "$target" in linux-x86_64) mode=native-linux ;; macos-arm64) mode=native-macos ;; *) fail 'unsupported target' ;; esac
if [ -z "$run" ] && [ -z "$attempt" ]; then printf 'mode=fresh\n'; exit 0; fi
for identifier in "$run" "$attempt"; do
    case "$identifier" in ''|0|0*|*[!0-9]*) fail 'supply both positive run and attempt identifiers' ;; esac
    [ "${#identifier}" -le 16 ] || fail 'run identity too long'
done
[ "${GITHUB_EVENT_NAME:-}" = workflow_dispatch ] && [ "${GITHUB_REF:-}" = refs/heads/main ] || fail 'reuse requires a manual main release'
[ "${GITHUB_REPOSITORY:-}" = sproates/panackelty ] || fail 'wrong repository'
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
commit=$(git -C "$root" rev-parse HEAD)
[ "$commit" = "${GITHUB_SHA:-}" ] || fail 'checkout identity mismatch'
[ -z "$(git -C "$root" status --porcelain --untracked-files=all --ignored)" ] || fail 'reuse requires a pristine checkout'
for destination in "$output" "$audit"; do
    [ ! -e "$destination" ] && [ ! -L "$destination" ] || fail 'output already exists'
done
[ "$output" != "$audit" ] || fail 'assets and audit must be separate'
work=$(mktemp -d "${TMPDIR:-/tmp}/release-package.XXXXXX")
created_output=false created_audit=false accepted=false
cleanup() {
    if ! "$accepted"; then
        if "$created_output"; then rm -r "$output"; fi
        if "$created_audit"; then rm -r "$audit"; fi
    fi
    rm -r "$work"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
mkdir "$work/home" "$work/tmp" "$work/assets"
digest() {
    if command -v sha256sum >/dev/null 2>&1; then sum=$(sha256sum "$1") || fail 'cannot hash input';
    else sum=$(shasum -a 256 "$1") || fail 'cannot hash input'; fi
    printf '%s\n' "${sum%% *}"
}
panack=${PANACK_RELEASE_PANACK:?set PANACK_RELEASE_PANACK to a trusted installed panack}
observer() { env -i PATH="$PATH" HOME="$work/home" TMPDIR="$work/tmp" LC_ALL=C TZ=UTC "$panack" "$@"; }
observer compile "$root/tools/release-evidence/src/transport.panack" -o "$work/transport.bc" > "$work/compile.log" || {
    cat "$work/compile.log" >&2; exit 1;
}
package_commit=$commit
selector=package-select
if [ "$run" = 52592928089 ]; then
    [ "$attempt" = 1 ] || fail 'unreviewed candidate attempt'
    sh "$root/scripts/alpha20_promotion_scope.sh" "$commit"
    package_commit=c7da7b75fce308b51c7941ad02074f7af0143ad6
    selector=candidate-package-select
fi
export GH_HOST=github.com GH_PAGER=cat
base=repos/sproates/panackelty/actions
metadata_api() { (ulimit -f 2048; gh api "$@"); }
acquire_metadata() {
    metadata_api "$base/runs/$run/attempts/$attempt" > "$work/run.json"
    metadata_api "$base/runs/$run/attempts/$attempt/jobs?per_page=100" --jq '[.]' > "$work/jobs.json"
    metadata_api "$base/runs/$run/artifacts?per_page=100" --jq '[.]' > "$work/artifacts.json"
}
select_package() {
    observer run "$work/transport.bc" "$selector" "$run" "$attempt" "$package_commit" "$target" \
        "$work/run.json" "$work/jobs.json" "$work/artifacts.json" > "$1" || { cat "$1" >&2; exit 1; }
}
check_age() {
    completed=$(sed -n '3p' "$work/selection")
    printf '%s\n' "$completed" | grep -Eq '^[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}Z$' || fail 'invalid completion timestamp'
    case "$(uname -s)" in
        Darwin) epoch=$(TZ=UTC date -j -f '%Y-%m-%dT%H:%M:%SZ' "$completed" +%s) ;;
        Linux) epoch=$(date -u -d "$completed" +%s) ;;
        *) fail 'unsupported platform' ;;
    esac
    now=$(date +%s)
    [ "$epoch" -gt 0 ] && [ "$epoch" -le "$now" ] && [ "$((now-epoch))" -le 604800 ] || fail 'expired or future package evidence'
}
acquire_metadata
select_package "$work/selection"
check_age
artifact=$(sed -n '1p' "$work/selection")
archive_digest=$(sed -n '2p' "$work/selection")
(ulimit -f 2097152; gh api "$base/artifacts/$artifact/zip" > "$work/artifact.zip")
[ "$(wc -c < "$work/artifact.zip" | tr -d ' ')" -le 1073741824 ] || fail 'package download limit'
[ "$(digest "$work/artifact.zip")" = "$archive_digest" ] || fail 'artifact digest mismatch'
version=$(cat "$root/VERSION")
printf '%s\n' "$version" | grep -Eq '^[0-9]+\.[0-9]+\.[0-9]+-alpha\.[0-9]+$' || fail 'invalid version'
archive=panackelty-$version-$target.tar.gz
{
    printf '%s\n' "$archive" "$archive.sha256" "$archive.provenance"
    if [ "$target" = linux-x86_64 ]; then
        printf '%s\n' "panackelty-browser-runtime-$version.tar.gz" "panackelty-browser-runtime-$version.tar.gz.sha256"
    fi
} | LC_ALL=C sort > "$work/expected-files"
# Never extract paths from the archive. Even a service-authenticated ZIP must
# contain only the exact flat asset set, without duplicates or extra entries.
(ulimit -f 128; unzip -Z1 "$work/artifact.zip" > "$work/raw-files")
LC_ALL=C sort "$work/raw-files" > "$work/files"
cmp "$work/expected-files" "$work/files" >&2 || fail 'unexpected package inventory'
while IFS= read -r name; do
    case "$name" in *.tar.gz) limit=1073741824; blocks=2097152 ;; *) limit=65536; blocks=128 ;; esac
    (ulimit -f "$blocks"; unzip -p "$work/artifact.zip" "$name" > "$work/assets/$name")
    [ "$(wc -c < "$work/assets/$name" | tr -d ' ')" -le "$limit" ] || fail 'expanded asset limit'
done < "$work/expected-files"
sh "$root/scripts/release_assets.sh" "$work/assets" "$version" "$commit" "$mode" >&2
# Refresh the authenticated metadata after downloading and checking the assets.
acquire_metadata
select_package "$work/selection-again"
cmp "$work/selection" "$work/selection-again" >&2 || fail 'package metadata changed'
check_age
git -C "$root" diff --exit-code HEAD -- >/dev/null || fail 'source changed during acquisition'
[ "$(git -C "$root" rev-parse HEAD)" = "$commit" ] || fail 'source changed during acquisition'
mkdir "$audit"
created_audit=true
cp "$work/run.json" "$work/jobs.json" "$work/artifacts.json" "$work/selection" "$audit/"
printf 'source_commit=%s\nrun_id=%s\nattempt=%s\ntarget=%s\nartifact_sha256=%s\n' \
    "$commit" "$run" "$attempt" "$target" "$archive_digest" > "$audit/acquisition.txt"
mkdir "$output"
created_output=true
cp "$work/assets/"* "$output/"
sh "$root/scripts/release_assets.sh" "$output" "$version" "$commit" "$mode" >&2
accepted=true
printf 'mode=reused\n'
