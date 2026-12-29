#!/bin/sh
# Verify the exact asset set before signing or publication. No acquisition.
set -eu
fail() { printf 'release assets: %s\n' "$*" >&2; exit 1; }
[ "$#" = 4 ] || fail 'expected directory, version, source commit and mode'
directory=$1 version=$2 source_commit=$3 mode=$4
case "$version" in *[!0-9a-z.-]*|'') fail 'invalid version' ;; esac
printf '%s\n' "$version" | grep -Eq '^[0-9]+\.[0-9]+\.[0-9]+-alpha\.[0-9]+$' || fail 'invalid version'
case "$source_commit" in *[!0-9a-f]*|'') fail 'invalid source commit' ;; esac
printf '%s\n' "$source_commit" | grep -Eq '^[0-9a-f]{40}$' || fail 'invalid source commit'
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
cd "$directory"
digest() {
    if command -v sha256sum >/dev/null 2>&1; then sum=$(sha256sum "$1") || fail "cannot hash $1";
    else sum=$(shasum -a 256 "$1") || fail "cannot hash $1"; fi
    printf '%s\n' "${sum%% *}"
}
regular() { [ -f "$1" ] && [ ! -L "$1" ] || fail "missing regular asset: $1"; }
check_digest() {
    regular "$1"; regular "$1.sha256"
    actual=$(digest "$1")
    printf '%s  %s\n' "$actual" "$1" | cmp -s - "$1.sha256" || fail "checksum mismatch: $1"
}
expect_field() {
    awk -F= -v key="$2" -v wanted="$2=$3" '$1==key {count++; if ($0!=wanted) bad=1} END {exit count!=1 || bad}' "$1" || fail "wrong or duplicate provenance field: $2"
}
check_provenance() {
    regular "$1.provenance"
    expect_field "$1.provenance" archive "$1"
    expect_field "$1.provenance" sha256 "$(digest "$1")"
    actual_source=$(awk -F= '$1=="source_commit" {print $2}' "$1.provenance")
    if [ "$actual_source" != "$source_commit" ] && [ "$version" = 0.1.0-alpha.20 ]; then
        expect_field "$1.provenance" source_commit c7da7b75fce308b51c7941ad02074f7af0143ad6
        # Keep original provenance. Only this reviewed release may use these bytes.
        case "$1" in
          panackelty-0.1.0-alpha.20-linux-x86_64.tar.gz) expected=2423b33de59404b41d2e07cf70496f8890a597e438c5063d620df42422e519f3 ;;
          panackelty-0.1.0-alpha.20-macos-arm64.tar.gz) expected=6bd764f2cb35e7683cd855e831bbf86dd7859748bf7e071e06f3547a9422d856 ;;
          *) fail 'unreviewed promoted asset' ;;
        esac
        [ "$(digest "$1")" = "$expected" ] || fail 'promoted archive differs from accepted bytes'
        sh "$root/scripts/alpha20_promotion_scope.sh" "$source_commit" || fail 'unreviewed promotion inputs'
    else
        expect_field "$1.provenance" source_commit "$source_commit"
    fi
}
case "$mode" in
    native-macos) targets=macos-arm64; count=3 ;;
    native-linux) targets=linux-x86_64; count=5 ;;
    complete) targets='linux-x86_64 macos-arm64'; count=11 ;;
    *) fail 'unknown mode' ;;
esac
for target in $targets; do
    archive=panackelty-$version-$target.tar.gz
    check_digest "$archive"
    check_provenance "$archive"
done
if [ "$mode" = complete ] || [ "$mode" = native-linux ]; then
    check_digest "panackelty-browser-runtime-$version.tar.gz"
    if [ "$version" = 0.1.0-alpha.20 ]; then
        [ "$(digest "panackelty-browser-runtime-$version.tar.gz")" = a0863f6470deb69d02b75f87760961e687d77e15a1ad22fa95050e3b0cfe6794 ] || fail 'browser bundle differs from accepted bytes'
    fi
fi
if [ "$mode" = complete ]; then
    package=panackelty-$version-macos-arm64.pkg
    check_digest "$package"
    check_provenance "$package"
    for fact in notarization=accepted stapled=true gatekeeper=accepted "runtime_archive_sha256=$(digest "panackelty-$version-macos-arm64.tar.gz")"; do
        expect_field "$package.provenance" "${fact%%=*}" "${fact#*=}"
    done
fi
# Refuse stray files/directories and symlinks as well as missing assets.
[ "$(find . -mindepth 1 -maxdepth 1 | wc -l | tr -d ' ')" = "$count" ] || fail 'unexpected asset count'
printf 'Verified %s release assets for %s at %s\n' "$mode" "$version" "$source_commit"
