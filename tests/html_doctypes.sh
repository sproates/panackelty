#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-doctypes.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
. tests/html_validation.sh
actual=$(shasum -a 256 tests/fixtures/html_attributes/test3.test | cut -d ' ' -f 1)
test "$actual" = 8353ddf5dcdf41586af14863904ff6c11082e63ff5c6d71e890deb6fdf795605
for entry in html_doctypes html_doctype_corpus; do
  html_test_source "$entry" > "$work/source.out"
  html_test_compile "$entry" "$work/$entry.bc" > /dev/null
  "$vm" check "$work/$entry.bc" > /dev/null
  html_test_saved "$entry" "$work/$entry.bc" > "$work/saved.out"
  cmp "$work/source.out" "$work/saved.out"
  case "$entry" in
    html_doctypes) grep -qx 'tests: 9, failures: 0' "$work/source.out" ;;
    html_doctype_corpus) grep -qx 'HTML doctypes: 824 accepted, 0 explicit unsupported, 782 outside scope, failures: 0' "$work/source.out" ;;
  esac
done
for mode in source saved; do
  if [ "$mode" = source ]; then set -- source html_doctype_corpus; else set -- saved html_doctype_corpus "$work/html_doctype_corpus.bc"; fi
  if html_test "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated doctype oracle unexpectedly passed' >&2; exit 1
  fi
  grep -qx 'HTML doctypes: 824 accepted, 0 explicit unsupported, 782 outside scope, failures: 1' "$work/wrong.out"
  test ! -s "$work/wrong.err"
done
printf '%s\n' 'HTML doctypes: focused and upstream assertions passed in source and saved v10.'
