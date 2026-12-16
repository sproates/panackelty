#!/bin/sh
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-text.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
export PANACKELTY_BOOTSTRAP_ROOT=$PWD
"$panack" tests/html_text_corpus.panack > "$work/source.out"
grep -qx 'HTML text corpus: 14 accepted, 0 explicit unsupported, 10 inapplicable states, failures: 0' "$work/source.out"
"$panack" compile tests/html_text_corpus.panack -o "$work/corpus.bc" > /dev/null
"$vm" check "$work/corpus.bc" > /dev/null
"$panack" run "$work/corpus.bc" > "$work/bytecode.out"
cmp "$work/source.out" "$work/bytecode.out"
if "$panack" run "$work/corpus.bc" --wrong > "$work/wrong.out"; then
  echo 'Text corpus accepted a deliberately wrong expectation' >&2
  exit 1
fi
grep -qx 'HTML text corpus: 14 accepted, 0 explicit unsupported, 10 inapplicable states, failures: 1' "$work/wrong.out"
cat "$work/source.out"
