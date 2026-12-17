#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-input.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
for entry in html_input; do
  "$panack" "tests/$entry.panack" > "$work/source.out" || { cat "$work/source.out"; exit 1; }
  "$panack" compile "tests/$entry.panack" -o "$work/$entry.bc" > /dev/null
  "$vm" check "$work/$entry.bc" > /dev/null
  "$panack" run "$work/$entry.bc" > "$work/bytecode.out"
  cmp "$work/source.out" "$work/bytecode.out"
  case "$entry" in
    html_input) grep -qx 'tests: 11, failures: 0' "$work/source.out" ;;
  esac
done
printf '%s\n' 'HTML input characters: ranges, recovery, contexts and bounds passed in source and saved v10.'
