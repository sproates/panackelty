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
. tests/html_validation.sh
html_test_source html_page_structure > "$work/source.out"
html_test_compile html_page_structure "$work/page.bc" > /dev/null
"$vm" check "$work/page.bc" > /dev/null
html_test_saved html_page_structure "$work/page.bc" > "$work/bytecode.out"
cmp "$work/source.out" "$work/bytecode.out"
grep -qx 'tests: 6, failures: 0' "$work/source.out"
printf '%s\n' 'HTML page structure: generated complete-tree matrix passed in source and saved v10.'
