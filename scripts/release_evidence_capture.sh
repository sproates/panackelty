#!/bin/sh
# Capture a clean, bounded Linux validation environment and run the exact profile.
# No receipt asserts success: acquisition derives success from GitHub job metadata.
set -eu
snapshot_only=false
if [ "${1:-}" = --snapshot ]; then snapshot_only=true; shift; fi
[ "$#" = 1 ] || { echo 'usage: release_evidence_capture.sh [--snapshot] NEW_OUTPUT_DIRECTORY' >&2; exit 2; }
fail() { echo "release evidence: $*" >&2; exit 1; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
cd "$root"
[ "${GITHUB_REPOSITORY:-}" = sproates/panackelty ] || fail 'wrong repository'
[ "${GITHUB_EVENT_NAME:-}" = workflow_dispatch ] || fail 'unsupported event'
[ "${GITHUB_REF:-}" = refs/heads/main ] || fail 'unsupported ref'
[ "${RUNNER_OS:-}" = Linux ] && [ "${RUNNER_ARCH:-}" = X64 ] || fail 'unsupported runner'
[ "${ImageOS:-}" = ubuntu22 ] && [ -n "${ImageVersion:-}" ] || fail 'missing or unsupported runner image'
printf '%s\n' "$ImageVersion" | grep -Eq '^[0-9]+(\.[0-9]+)*$' || fail 'invalid runner image version'
[ "$(git rev-parse HEAD)" = "${GITHUB_SHA:-}" ] || fail 'checkout identity mismatch'
[ -z "$(git status --porcelain --untracked-files=all --ignored)" ] || fail 'capture requires a pristine checkout'
for identifier in "${GITHUB_RUN_ID:-}" "${GITHUB_RUN_ATTEMPT:-}"; do
    case "$identifier" in ''|0|0*|*[!0-9]*) fail 'invalid run identity' ;; esac
    [ "${#identifier}" -le 16 ] || fail 'run identity too long'
done
[ ! -e "$1" ] && [ ! -L "$1" ] || fail 'output already exists'
mkdir "$1"
output=$(CDPATH= cd -- "$1" && pwd -P)
case "$output/" in "$root/"*) fail 'evidence must be outside the checkout' ;; esac
work=$(mktemp -d "${RUNNER_TEMP:?}/release-evidence.XXXXXX")
trap 'rm -r "$work"' EXIT
trap 'exit 1' HUP INT TERM
mkdir "$work/home" "$work/tmp"
commit=$(git rev-parse HEAD)
tree=$(git rev-parse HEAD^{tree})
digest() { sum=$(sha256sum "$1") || fail 'cannot hash input'; printf '%s\n' "${sum%% *}"; }
snapshot() {
    inventory=$1
    LC_ALL=C dpkg-query -W -f='${Package}\t${Version}\t${Architecture}\n' > "$work/packages"
    LC_ALL=C sort "$work/packages" > "$inventory"
    printf '\nPATH=%s\n' "$PATH" >> "$inventory"
    for tool in cc clang make bash sh git node ruby curl tar gzip unzip zip sha256sum awk sed sort find xargs; do
        executable=$(command -v "$tool") || fail "missing tool: $tool"
        printf 'tool=%s path=%s sha256=%s\n' "$tool" "$executable" "$(digest "$executable")" >> "$inventory"
    done
    cc --version >> "$inventory"
    clang --version >> "$inventory"
    make --version >> "$inventory"
    git --version >> "$inventory"
    node --version >> "$inventory"
    ruby --version >> "$inventory"
}
snapshot "$output/inventory.txt"
{
    printf 'schema=release-environment-v1\nrunner=ubuntu-22.04\narchitecture=x86_64\n'
    printf 'image=%s\nimage_version=%s\n' "$ImageOS" "$ImageVersion"
    printf 'command=make check\nVALIDATION_JOBS=2\nLC_ALL=C\nTZ=UTC\n'
    printf 'HOME=isolated-empty\nTMPDIR=isolated-empty\nenvironment=env-i\n'
    printf 'seed_sha256=%s\n' "$(digest bootstrap/compiler-v10.bc)"
    printf 'inventory_sha256=%s\n' "$(digest "$output/inventory.txt")"
} > "$output/environment.txt"
if "$snapshot_only"; then
    echo 'Captured intended environment only; no validation receipt was issued.'
    exit 0
fi
# An allowlisted environment prevents inherited MAKEFLAGS, compiler overrides,
# feature flags and profiling switches from silently changing the profile.
env -i PATH="$PATH" HOME="$work/home" TMPDIR="$work/tmp" LC_ALL=C TZ=UTC VALIDATION_JOBS=2 make check
[ "$(git rev-parse HEAD)" = "$commit" ] || fail 'checkout changed during validation'
git diff --exit-code HEAD -- >/dev/null || fail 'tracked inputs changed during validation'
snapshot "$work/inventory-after"
cmp "$output/inventory.txt" "$work/inventory-after" || fail 'environment changed during validation'
panack=${PANACK_RELEASE_PANACK:-$root/bin/panack}
env -i PATH="$PATH" HOME="$work/home" TMPDIR="$work/tmp" LC_ALL=C TZ=UTC \
    "$panack" run "$root/tools/release-evidence/src/transport.panack" capture "$commit" "$tree" \
    "$(digest "$output/environment.txt")" "$GITHUB_RUN_ID" "$GITHUB_RUN_ATTEMPT" > "$output/capture.json"
printf 'Captured validation inputs for %s, run %s attempt %s\n' "$commit" "$GITHUB_RUN_ID" "$GITHUB_RUN_ATTEMPT"
