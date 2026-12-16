#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-foreign.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
printf '%s\n' '2d2624a819c323661e396d864ac23440053127b5ea7adb44a5904f5ceee5fa64  tests/fixtures/html_tree/tests10.dat' '276190e2a7b97e8fcf3bd863a4b4b5346b555a8336c00143cb1d0e8956b94a07  tests/fixtures/html_tree/tests11.dat' '318fbc9926eddf5863524f1503c711ddaea93b55bcbd1eaab71b7e354ddfeb09  tests/fixtures/html_tree/namespace-sensitivity.dat' | shasum -a 256 -c - > /dev/null
for entry in html_foreign html_foreign_corpus; do
  "$panack" "tests/$entry.panack" > "$work/source.out"
  "$panack" compile "tests/$entry.panack" -o "$work/$entry.bc" > /dev/null
  "$vm" check "$work/$entry.bc" > /dev/null
  "$panack" run "$work/$entry.bc" > "$work/bytecode.out"
  cmp "$work/source.out" "$work/bytecode.out"
  case "$entry" in
    html_foreign) grep -qx 'tests: 15, failures: 0' "$work/source.out" ;;
    html_foreign_corpus) grep -qx 'HTML foreign trees: 66 selected, 2 frameset exclusions' "$work/source.out" ;;
  esac
done
for mode in source bytecode; do
  if [ "$mode" = source ]; then set -- tests/html_foreign_corpus.panack; else set -- run "$work/html_foreign_corpus.bc"; fi
  if "$panack" "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated tree oracle unexpectedly passed' >&2
    exit 1
  fi
  grep -qx 'tests10: Tree oracle mismatches: 1' "$work/wrong.err"
done
printf '%s\n' 'HTML foreign content: namespaces, recovery and pinned oracles passed in source and saved v10.'
