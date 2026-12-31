#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-queries.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
. tests/html_validation.sh
html_test_source html_queries > "$work/source.out" || { cat "$work/source.out"; exit 1; }
grep -qx 'tests: 19, failures: 0' "$work/source.out"
html_test_compile html_queries "$work/tests.bc" > /dev/null
"$vm" check "$work/tests.bc" > /dev/null
html_test_saved html_queries "$work/tests.bc" > "$work/bytecode.out"
cmp "$work/source.out" "$work/bytecode.out"
HTML_EXAMPLE_SOURCE_MATRIX=1 sh tests/html_example_contracts.sh query
