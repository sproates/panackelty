#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-noscript.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
. tests/html_validation.sh
printf '%s\n' 'e82449304a6371c14ed490384b6d814b7b1eeb1022dbc5caa2045fc8400655d7  tests/fixtures/html_tree/noscript01.dat' | shasum -a 256 -c - > /dev/null
for entry in html_noscript html_noscript_corpus; do
  html_test_source "$entry" > "$work/source.out"
  html_test_compile "$entry" "$work/$entry.bc" > /dev/null
  "$vm" check "$work/$entry.bc" > /dev/null
  html_test_saved "$entry" "$work/$entry.bc" > "$work/bytecode.out"
  cmp "$work/source.out" "$work/bytecode.out"
  case "$entry" in
    html_noscript) grep -qx 'tests: 11, failures: 0' "$work/source.out" ;;
    html_noscript_corpus) grep -qx 'HTML noscript trees: 18 selected, 0 excluded' "$work/source.out" ;;
  esac
done
for mode in source bytecode; do
  if [ "$mode" = source ]; then set -- source html_noscript_corpus; else set -- saved html_noscript_corpus "$work/html_noscript_corpus.bc"; fi
  if html_test "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated tree oracle unexpectedly passed' >&2
    exit 1
  fi
  grep -qx 'Tree oracle mismatches: 1' "$work/wrong.err"
done
printf '%s\n' 'HTML noscript: policies, recovery and pinned oracle passed in source and saved v10.'
