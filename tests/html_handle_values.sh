#!/bin/sh
# Public HTML values acceptance; independently scheduled by the shared pool.
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
mkdir -p build
work=$(mktemp -d "$PWD/build/html-handles.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
. tests/html_validation.sh
html_test_source html_handles > "$work/source.out" || { cat "$work/source.out"; exit 1; }
grep -qx 'tests: 17, failures: 0' "$work/source.out"
html_test_compile html_handles "$work/tests.bc" > /dev/null
"$vm" check "$work/tests.bc" > /dev/null
html_test_saved html_handles "$work/tests.bc" > "$work/saved.out"
cmp "$work/source.out" "$work/saved.out"
make build/vm/test_html_handles > "$work/native-build.out" 2>&1 || { cat "$work/native-build.out"; exit 1; }
if [ -n "${PANACK_HTML_VALIDATION_BYTECODE:-}" ]; then
  cp "$PANACK_HTML_VALIDATION_BYTECODE" "$work/ownership.bc"
  set -- "$work/ownership.bc" html_ownership_evidence
else
  "$panack" compile tests/html_handle_ownership.panack -o "$work/ownership.bc" > /dev/null
  set -- "$work/ownership.bc"
fi
"$vm" check "$work/ownership.bc" > /dev/null
build/vm/test_html_handles "$@"
printf '%s\n' 'HTML handles: values checks passed.'
