#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-preparation.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/cache"
PANACKELTY_COMPILE_CACHE_DIR=$work/cache
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
"$panack" tests/html_recovered_preparation.panack > "$work/source.out" || { cat "$work/source.out"; exit 1; }
grep -qx 'tests: 6, failures: 0' "$work/source.out"
"$panack" compile tests/html_recovered_preparation.panack -o "$work/tests.bc" > /dev/null
"$vm" check "$work/tests.bc" > /dev/null
"$panack" run "$work/tests.bc" > "$work/saved.out"
cmp "$work/source.out" "$work/saved.out"
printf '%s\n' 'Recovered HTML preparation: large pages, independent ordering, templates and exact limits passed in source and saved v10.'
