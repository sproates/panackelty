#!/bin/sh
# Opt-in acceptance profile, not a wall-clock CI gate. Run from repository root.
set -eu
export PANACKELTY_BOOTSTRAP_ROOT="$PWD"
work=$(mktemp -d "$PWD/build/html-extraction-scale.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/cache"
export PANACKELTY_COMPILE_CACHE_DIR=${PANACKELTY_COMPILE_CACHE_DIR:-$work/cache}
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
"$panack" compile tests/html_extraction_profile.panack -o "$work/profile.bc" > /dev/null
"$vm" check "$work/profile.bc" > /dev/null
for count in 128 512 1024; do "$panack" run "$work/profile.bc" check "$count"; done
if "$panack" run "$work/profile.bc" check 128 --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
  echo 'Wrong extraction oracle unexpectedly passed' >&2; exit 1
fi
grep -qx 'extraction oracle mismatch' "$work/wrong.err"
