#!/bin/sh
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-script.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
. tests/html_validation.sh
export PANACKELTY_BOOTSTRAP_ROOT=$PWD
html_test_source html_script_corpus > "$work/source.out"
grep -qx 'HTML script corpus: 22 accepted, 0 explicit unsupported, 18 inapplicable cases, failures: 0' "$work/source.out"
html_test_compile html_script_corpus "$work/corpus.bc" > /dev/null
"$vm" check "$work/corpus.bc" > /dev/null
html_test_saved html_script_corpus "$work/corpus.bc" > "$work/bytecode.out"
cmp "$work/source.out" "$work/bytecode.out"
if html_test_saved html_script_corpus "$work/corpus.bc" --wrong > "$work/wrong.out"; then
  echo 'Script corpus accepted a deliberately wrong expectation' >&2
  exit 1
fi
grep -qx 'HTML script corpus: 22 accepted, 0 explicit unsupported, 18 inapplicable cases, failures: 1' "$work/wrong.out"
cat "$work/source.out"
