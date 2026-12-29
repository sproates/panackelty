#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-attributes.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
. tests/html_validation.sh
for entry in html_attributes html_attribute_corpus; do
  html_test_source "$entry" > "$work/source.out"
  html_test_compile "$entry" "$work/$entry.bc" > /dev/null
  "$vm" check "$work/$entry.bc" > /dev/null
  html_test_saved "$entry" "$work/$entry.bc" > "$work/bytecode.out"
  cmp "$work/source.out" "$work/bytecode.out"
  case "$entry" in
    html_attributes) grep -qx 'tests: 22, failures: 0' "$work/source.out" ;;
    html_attribute_corpus) grep -qx 'HTML attributes: 290 accepted, 0 explicit unsupported, 1316 outside scope, failures: 0' "$work/source.out" ;;
  esac
done
for mode in source bytecode; do
  if [ "$mode" = source ]; then set -- source html_attribute_corpus; else set -- saved html_attribute_corpus "$work/html_attribute_corpus.bc"; fi
  if html_test "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated attribute oracle unexpectedly passed' >&2
    exit 1
  fi
  grep -qx 'HTML attributes: 290 accepted, 0 explicit unsupported, 1316 outside scope, failures: 1' "$work/wrong.out"
  test ! -s "$work/wrong.err"
done
printf '%s\n' 'HTML attributes: focused and upstream assertions passed in source and saved v10.'
