#!/bin/sh
# Deterministic offline checks of preserved live responses. No network requests.
set -eu
export PANACKELTY_BOOTSTRAP_ROOT="$PWD"
work=$(mktemp -d "$PWD/build/html-real-sites.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/cache"
export PANACKELTY_COMPILE_CACHE_DIR=${PANACKELTY_COMPILE_CACHE_DIR:-$work/cache}
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
project=tests/fixtures/html_real_sites/panack.json
shasum -a 256 -c tests/fixtures/html_real_sites/SHA256SUMS > /dev/null
"$panack" run --project "$project" check > "$work/source.out"
"$panack" compile --project "$project" -o "$work/check.bc" > /dev/null
"$vm" check "$work/check.bc" > /dev/null
"$panack" run "$work/check.bc" check > "$work/saved.out"
cmp "$work/source.out" "$work/saved.out"
grep -qx 'Real sites: 4 pinned pages, extraction, URL resolution and input caps passed.' "$work/source.out"
for mode in source saved; do
  if [ "$mode" = source ]; then set -- run --project "$project"; else set -- run "$work/check.bc"; fi
  if "$panack" "$@" check --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Wrong real-site extraction oracle unexpectedly passed' >&2; exit 1
  fi
  grep -qx 'real-site extraction mismatch' "$work/wrong.err"
done
printf '%s\n' 'Real-site snapshots: exact extraction, URL resolution, limits and oracle sensitivity passed in source/saved v10.'
