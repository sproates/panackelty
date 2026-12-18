#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-tree.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
printf '%s\n' '8438d7948b366c77821cff1fc71826a8090759a78ac8a691a5c82a51fc7e5d57  tests/fixtures/html_tree/tests1.dat' | shasum -a 256 -c - > /dev/null
for entry in html_structure html_tree_corpus; do
  "$panack" "tests/$entry.panack" > "$work/source.out"
  "$panack" compile "tests/$entry.panack" -o "$work/$entry.bc" > /dev/null
  "$vm" check "$work/$entry.bc" > /dev/null
  "$panack" run "$work/$entry.bc" > "$work/bytecode.out"
  cmp "$work/source.out" "$work/bytecode.out"
  case "$entry" in
    html_structure) grep -qx 'tests: 25, failures: 0' "$work/source.out" ;;
    html_tree_corpus) grep -qx 'HTML trees: 109 selected, 3 historical instruction cases excluded' "$work/source.out" ;;
  esac
done
for mode in source bytecode; do
  if [ "$mode" = source ]; then set -- tests/html_tree_corpus.panack; else set -- run "$work/html_tree_corpus.bc"; fi
  if "$panack" "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated tree oracle unexpectedly passed' >&2
    exit 1
  fi
  grep -qx 'Tree oracle mismatches: 1' "$work/wrong.err"
done
printf '%s\n' 'HTML trees: structure, generated boundaries and pinned oracle passed in source and saved v10.'
