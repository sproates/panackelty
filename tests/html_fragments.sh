#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-fragment.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
. tests/html_validation.sh
printf '%s\n' 'acb9f835119e302d33204f437d54637a84ae26608ccb7bc961c6f7f44202a44c  tests/fixtures/html_tree/tests_innerHTML_1.dat' | shasum -a 256 -c - > /dev/null
printf '%s\n' '73e1785753c66420c067e5b29f89b17e7ebe1079687a512040ef19c6d42ac2c2  tests/fixtures/html_tree/foreign-fragment.dat' | shasum -a 256 -c - > /dev/null
printf '%s\n' '74bc8308e673589d81b63eb71411a6f8ecea6fd6af649b5802c22615b7102a03  tests/fixtures/html_tree/template.dat' | shasum -a 256 -c - > /dev/null
for entry in html_fragments html_fragment_corpus; do
  html_test_source "$entry" > "$work/source.out" || { cat "$work/source.out"; exit 1; }
  html_test_compile "$entry" "$work/$entry.bc" > /dev/null
  "$vm" check "$work/$entry.bc" > /dev/null
  html_test_saved "$entry" "$work/$entry.bc" > "$work/bytecode.out"
  cmp "$work/source.out" "$work/bytecode.out"
  case "$entry" in
    html_fragments) grep -qx 'tests: 15, failures: 0' "$work/source.out" ;;
    html_fragment_corpus) grep -qx 'HTML fragment trees: 148 selected' "$work/source.out" ;;
  esac
done
for mode in source bytecode; do
  if [ "$mode" = source ]; then set -- source html_fragment_corpus; else set -- saved html_fragment_corpus "$work/html_fragment_corpus.bc"; fi
  if html_test "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated tree oracle unexpectedly passed' >&2
    exit 1
  fi
  grep -qx 'tests_innerHTML_1: Tree oracle mismatches: 1' "$work/wrong.err" || { cat "$work/wrong.err" >&2; exit 1; }
done
printf '%s\n' 'HTML fragments: contexts, recovery, limits and pinned oracles passed in source and saved v10.'

HTML_EXAMPLE_SOURCE_MATRIX=1 sh tests/html_example_contracts.sh fragment
