#!/bin/sh
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-open.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
export PANACKELTY_BOOTSTRAP_ROOT=$PWD
"$panack" tests/html_open_corpus.panack > "$work/source.out"
grep -qx 'HTML opening corpus: 4 accepted, 65 outside selected states, failures: 0' "$work/source.out"
"$panack" compile tests/html_open_corpus.panack -o "$work/corpus.bc" > /dev/null
"$vm" check "$work/corpus.bc" > /dev/null
"$panack" run "$work/corpus.bc" > "$work/bytecode.out"
cmp "$work/source.out" "$work/bytecode.out"
if "$panack" run "$work/corpus.bc" --wrong > "$work/wrong.out"; then
  echo 'Opening corpus accepted a deliberately wrong expectation' >&2
  exit 1
fi
grep -qx 'HTML opening corpus: 4 accepted, 65 outside selected states, failures: 1' "$work/wrong.out"
cat "$work/source.out"
