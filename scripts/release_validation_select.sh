#!/bin/sh
# Select fresh validation or acquire proof for one explicitly requested producer.
# Only a successful authenticated acquisition may emit mode=reused.
set -eu
[ "$#" = 3 ] || { echo 'usage: release_validation_select.sh RUN ATTEMPT NEW_OUTPUT_DIRECTORY' >&2; exit 2; }
fail() { echo "release validation: $*" >&2; exit 1; }
run=$1 attempt=$2 output=$3
if [ -z "$run" ] && [ -z "$attempt" ]; then
    printf 'mode=fresh\n'
    exit 0
fi
for identifier in "$run" "$attempt"; do
    case "$identifier" in ''|0|0*|*[!0-9]*) fail 'supply both positive run and attempt identifiers' ;; esac
    [ "${#identifier}" -le 16 ] || fail 'run identity too long'
done
[ "${GITHUB_EVENT_NAME:-}" = workflow_dispatch ] && [ "${GITHUB_REF:-}" = refs/heads/main ] || fail 'reuse requires a manual main release'
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
[ ! -e "$output" ] && [ ! -L "$output" ] || fail 'output already exists'
work=$(mktemp -d "${RUNNER_TEMP:?}/release-selection.XXXXXX")
trap 'rm -r "$work"' EXIT
trap 'exit 1' HUP INT TERM
# Snapshot the intended environment independently of the downloaded producer.
sh "$root/scripts/release_evidence_capture.sh" --snapshot "$work/intended" >&2
sh "$root/scripts/release_evidence_fetch.sh" "$run" "$attempt" \
    "$work/intended/environment.txt" "$output" >&2
printf 'mode=reused\n'
