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
for entry in html_attributes html_attribute_corpus; do
  "$panack" "tests/$entry.panack" > "$work/source.out"
  "$panack" compile "tests/$entry.panack" -o "$work/$entry.bc" > /dev/null
  "$vm" check "$work/$entry.bc" > /dev/null
  "$panack" run "$work/$entry.bc" > "$work/bytecode.out"
  cmp "$work/source.out" "$work/bytecode.out"
  case "$entry" in
    html_attributes) grep -qx 'tests: 22, failures: 0' "$work/source.out" ;;
    html_attribute_corpus) grep -qx 'HTML attributes: 270 accepted, 20 explicit unsupported, 1316 outside scope, failures: 0' "$work/source.out" ;;
  esac
done
for mode in source bytecode; do
  if [ "$mode" = source ]; then set -- tests/html_attribute_corpus.panack; else set -- run "$work/html_attribute_corpus.bc"; fi
  if "$panack" "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated attribute oracle unexpectedly passed' >&2
    exit 1
  fi
  grep -qx 'HTML attributes: 270 accepted, 20 explicit unsupported, 1316 outside scope, failures: 1' "$work/wrong.out"
  test ! -s "$work/wrong.err"
done
printf '%s\n' 'HTML attributes: focused and upstream assertions passed in source and saved v10.'
