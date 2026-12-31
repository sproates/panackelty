#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-document.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
. tests/html_validation.sh
html_test_source html_document > "$work/unit-source.out"
grep -qx 'tests: 148, failures: 0' "$work/unit-source.out"
html_test_compile html_document "$work/unit.bc" > /dev/null
"$vm" check "$work/unit.bc" > /dev/null
html_test_saved html_document "$work/unit.bc" > "$work/unit-bytecode.out"
cmp "$work/unit-source.out" "$work/unit-bytecode.out"
HTML_EXAMPLE_SOURCE_MATRIX=1 sh tests/html_example_contracts.sh document
