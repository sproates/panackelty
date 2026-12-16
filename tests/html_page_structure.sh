#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-page.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
"$panack" tests/html_page_structure.panack > "$work/source.out"
"$panack" compile tests/html_page_structure.panack -o "$work/page.bc" > /dev/null
"$vm" check "$work/page.bc" > /dev/null
"$panack" run "$work/page.bc" > "$work/bytecode.out"
cmp "$work/source.out" "$work/bytecode.out"
grep -qx 'tests: 6, failures: 0' "$work/source.out"
printf '%s\n' 'HTML page structure: generated complete-tree matrix passed in source and saved v10.'
