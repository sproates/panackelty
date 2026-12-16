#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-template.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
printf '%s\n' '74bc8308e673589d81b63eb71411a6f8ecea6fd6af649b5802c22615b7102a03  tests/fixtures/html_tree/template.dat' | shasum -a 256 -c - > /dev/null
for entry in html_templates html_template_corpus; do
  "$panack" "tests/$entry.panack" > "$work/source.out"
  "$panack" compile "tests/$entry.panack" -o "$work/$entry.bc" > /dev/null
  "$vm" check "$work/$entry.bc" > /dev/null
  "$panack" run "$work/$entry.bc" > "$work/bytecode.out"
  cmp "$work/source.out" "$work/bytecode.out"
  case "$entry" in
    html_templates) grep -qx 'tests: 13, failures: 0' "$work/source.out" ;;
    html_template_corpus) grep -qx 'HTML template trees: 110 selected, 1 fragment and 1 frameset exclusion' "$work/source.out" ;;
  esac
done
for mode in source bytecode; do
  if [ "$mode" = source ]; then set -- tests/html_template_corpus.panack; else set -- run "$work/html_template_corpus.bc"; fi
  if "$panack" "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated tree oracle unexpectedly passed' >&2
    exit 1
  fi
  grep -qx 'Tree oracle mismatches: 1' "$work/wrong.err"
done
printf '%s\n' 'HTML template contents: ownership, extraction, recovery and pinned oracles passed in source and saved v10.'
