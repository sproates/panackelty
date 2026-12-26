#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-additional.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
. tests/html_validation.sh
printf '%s\n' \
  '857820f088506a6d20ea6acefbf19c0a6c4de87a39b24988878066397516b36f  tests/fixtures/html_tree/tests9.dat' \
  'ef784ece74cbd760da3a6947aaf4478810246b73c753f25a04be4d11dd806b2d  tests/fixtures/html_tree/tests15.dat' \
  '5d0019ae43bb4e0b0da9f2e1d57ac0618a607bd8a1324b163ec7a23a1dc120f3  tests/fixtures/html_tree/tests18.dat' \
  'a9316b1eb4d2821a18e2c840394c6218bfcdb598857b92631490d9c3c1840ce4  tests/fixtures/html_tree/tests19.dat' \
  '063ca232535a792fa238ae769eeb0ddcc9bd2ee961d3da327ca134612d35d93c  tests/fixtures/html_tree/webkit01.dat' | shasum -a 256 -c - > /dev/null
html_test_source html_additional_corpus > "$work/source.out"
html_test_compile html_additional_corpus "$work/additional.bc" > /dev/null
"$vm" check "$work/additional.bc" > /dev/null
html_test_saved html_additional_corpus "$work/additional.bc" > "$work/saved.out"
cmp "$work/source.out" "$work/saved.out"
grep -qx 'HTML additional trees: 174 cases, 347 comparisons' "$work/source.out"
for mode in source bytecode; do
  if [ "$mode" = source ]; then set -- source html_additional_corpus; else set -- saved html_additional_corpus "$work/additional.bc"; fi
  if html_test "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated additional tree oracle unexpectedly passed' >&2
    exit 1
  fi
  grep -qx 'tests9: Tree oracle mismatches: 1' "$work/wrong.err"
done
printf '%s\n' 'HTML additional trees: pinned cases and wrong-oracle checks passed in source and saved v10.'
