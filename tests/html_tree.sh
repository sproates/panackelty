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
. tests/html_validation.sh
printf '%s\n' '8438d7948b366c77821cff1fc71826a8090759a78ac8a691a5c82a51fc7e5d57  tests/fixtures/html_tree/tests1.dat' | shasum -a 256 -c - > /dev/null
printf '%s\n' '9cf76b5f4890065c04fc82ae828379a55b85cbe76f584fb1ef23dcef0a77b86b  tests/fixtures/html_tree/tests2.dat' 'be16c74d2a9862283262968439c95b9bfce6182ea61055a3c886c28d14f3e01a  tests/fixtures/html_tree/tests6.dat' | shasum -a 256 -c - > /dev/null
for entry in html_structure html_tree_corpus html_extended_corpus; do
  html_test_source "$entry" > "$work/source.out"
  html_test_compile "$entry" "$work/$entry.bc" > /dev/null
  "$vm" check "$work/$entry.bc" > /dev/null
  html_test_saved "$entry" "$work/$entry.bc" > "$work/bytecode.out"
  cmp "$work/source.out" "$work/bytecode.out"
  case "$entry" in
    html_structure) grep -qx 'tests: 25, failures: 0' "$work/source.out" ;;
    html_tree_corpus) grep -qx 'HTML trees: 109 selected, 3 historical instruction cases excluded' "$work/source.out" ;;
    html_extended_corpus) grep -qx 'HTML extended trees: 115 cases, both scripting modes' "$work/source.out" ;;
  esac
done
for mode in source bytecode; do
  if [ "$mode" = source ]; then set -- source html_tree_corpus; else set -- saved html_tree_corpus "$work/html_tree_corpus.bc"; fi
  if html_test "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated tree oracle unexpectedly passed' >&2
    exit 1
  fi
  grep -qx 'Tree oracle mismatches: 1' "$work/wrong.err"
done
for mode in source bytecode; do
  if [ "$mode" = source ]; then set -- source html_extended_corpus; else set -- saved html_extended_corpus "$work/html_extended_corpus.bc"; fi
  if html_test "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated extended tree oracle unexpectedly passed' >&2
    exit 1
  fi
  grep -qx 'tests2: Tree oracle mismatches: 1' "$work/wrong.err"
  if html_test "$@" --wrong-fragment > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated fragment tree oracle unexpectedly passed' >&2
    exit 1
  fi
  grep -qx 'tests6: Tree oracle mismatches: 1' "$work/wrong.err"
done
printf '%s\n' 'HTML trees: structure, generated boundaries and pinned oracle passed in source and saved v10.'

# Production response snapshots remain an offline HTML acceptance check.
sh tests/html_real_sites.sh

# Complete the pinned files whose frameset cases have a separate adapter.
sh tests/html_additional.sh
