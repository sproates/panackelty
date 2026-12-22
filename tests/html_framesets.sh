#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-frameset.XXXXXX")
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
printf '%s\n' '9cf76b5f4890065c04fc82ae828379a55b85cbe76f584fb1ef23dcef0a77b86b  tests/fixtures/html_tree/tests2.dat' | shasum -a 256 -c - > /dev/null
printf '%s\n' 'be16c74d2a9862283262968439c95b9bfce6182ea61055a3c886c28d14f3e01a  tests/fixtures/html_tree/tests6.dat' | shasum -a 256 -c - > /dev/null
printf '%s\n' '857820f088506a6d20ea6acefbf19c0a6c4de87a39b24988878066397516b36f  tests/fixtures/html_tree/tests9.dat' | shasum -a 256 -c - > /dev/null
printf '%s\n' '2d2624a819c323661e396d864ac23440053127b5ea7adb44a5904f5ceee5fa64  tests/fixtures/html_tree/tests10.dat' | shasum -a 256 -c - > /dev/null
printf '%s\n' 'ef784ece74cbd760da3a6947aaf4478810246b73c753f25a04be4d11dd806b2d  tests/fixtures/html_tree/tests15.dat' | shasum -a 256 -c - > /dev/null
printf '%s\n' '5d0019ae43bb4e0b0da9f2e1d57ac0618a607bd8a1324b163ec7a23a1dc120f3  tests/fixtures/html_tree/tests18.dat' | shasum -a 256 -c - > /dev/null
printf '%s\n' 'a9316b1eb4d2821a18e2c840394c6218bfcdb598857b92631490d9c3c1840ce4  tests/fixtures/html_tree/tests19.dat' | shasum -a 256 -c - > /dev/null
printf '%s\n' '74bc8308e673589d81b63eb71411a6f8ecea6fd6af649b5802c22615b7102a03  tests/fixtures/html_tree/template.dat' | shasum -a 256 -c - > /dev/null
printf '%s\n' '063ca232535a792fa238ae769eeb0ddcc9bd2ee961d3da327ca134612d35d93c  tests/fixtures/html_tree/webkit01.dat' | shasum -a 256 -c - > /dev/null
for entry in html_framesets html_frameset_corpus; do
  html_test_source "$entry" > "$work/source.out" || { cat "$work/source.out"; exit 1; }
  html_test_compile "$entry" "$work/$entry.bc" > /dev/null
  "$vm" check "$work/$entry.bc" > /dev/null
  html_test_saved "$entry" "$work/$entry.bc" > "$work/bytecode.out"
  cmp "$work/source.out" "$work/bytecode.out"
  case "$entry" in
    html_framesets) grep -qx 'tests: 12, failures: 0' "$work/source.out" ;;
    html_frameset_corpus) grep -qx 'HTML frameset trees: 82 selected' "$work/source.out" ;;
  esac
done
for mode in source bytecode; do
  if [ "$mode" = source ]; then set -- source html_frameset_corpus; else set -- saved html_frameset_corpus "$work/html_frameset_corpus.bc"; fi
  if html_test "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated tree oracle unexpectedly passed' >&2
    exit 1
  fi
  grep -qx 'tests19: Tree oracle mismatches: 1' "$work/wrong.err" || { cat "$work/wrong.err" >&2; exit 1; }
done
printf '%s\n' 'HTML framesets: replacement, nesting, fallback, limits and pinned oracles passed in source and saved v10.'
