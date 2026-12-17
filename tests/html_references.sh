#!/bin/sh
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-references.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
PANACKELTY_BOOTSTRAP_ROOT=$PWD "$panack" scripts/generate_html_entities.panack --check
PANACKELTY_BOOTSTRAP_ROOT=$PWD "$panack" compile scripts/generate_html_entities.panack -o "$work/generate.bc" > /dev/null
"$vm" check "$work/generate.bc" > /dev/null
"$panack" run "$work/generate.bc" --check
cp packages/html/src/references.panack packages/html/src/entities.panack packages/html/src/diagnostics.panack "$work/"
cp tests/fixtures/html_references/runner.panack "$work/main.panack"
PANACKELTY_BOOTSTRAP_ROOT=$PWD "$panack" tests/html_references_generate.panack > "$work/cases.panack"
PANACKELTY_BOOTSTRAP_ROOT=$PWD "$panack" compile tests/html_references_generate.panack -o "$work/oracle.bc" > /dev/null
"$vm" check "$work/oracle.bc" > /dev/null
"$panack" run "$work/oracle.bc" > "$work/cases-bytecode.out"
cmp "$work/cases.panack" "$work/cases-bytecode.out"
"$panack" "$work/main.panack" > "$work/source.out"
grep -qx 'HTML reference corpus: 4462, failures: 0' "$work/source.out"
"$panack" compile "$work/main.panack" -o "$work/corpus.bc" > /dev/null
"$vm" check "$work/corpus.bc" > /dev/null
"$panack" run "$work/corpus.bc" > "$work/bytecode.out"
cmp "$work/source.out" "$work/bytecode.out"
# Expected characters derive from codepoints, independently of the generated table.
"$panack" run "$work/oracle.bc" --wrong > "$work/cases.panack"
if "$panack" "$work/main.panack" > "$work/wrong.out"; then
  echo 'Reference oracle accepted a deliberately wrong expected value' >&2
  exit 1
fi
grep -qx 'HTML reference corpus: 4462, failures: 2' "$work/wrong.out"
printf '%s\n' 'HTML references: 2231 names in text and attribute contexts passed in source and saved v10.'
