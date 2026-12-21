#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-document.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
"$panack" packages/html/src/document_test.panack > "$work/unit-source.out"
grep -qx 'tests: 148, failures: 0' "$work/unit-source.out"
"$panack" compile packages/html/src/document_test.panack -o "$work/unit.bc" > /dev/null
"$vm" check "$work/unit.bc" > /dev/null
"$panack" run "$work/unit.bc" > "$work/unit-bytecode.out"
cmp "$work/unit-source.out" "$work/unit-bytecode.out"
example=examples/html/extract_saved_page/main.panack
"$panack" "$example" tests/fixtures/html_document/page.html > "$work/source.out"
cmp tests/fixtures/html_document/page.stdout "$work/source.out"
"$panack" compile "$example" -o "$work/extract.bc" > /dev/null
"$vm" check "$work/extract.bc" > /dev/null
"$panack" run "$work/extract.bc" tests/fixtures/html_document/page.html > "$work/bytecode.out"
cmp "$work/source.out" "$work/bytecode.out"
for fixture in ordinary text-elements scripts malformed-openings attributes semantic-page recovered-endings recovered-body definition-list inline-elements tree-order formatting adoption markers tables foster forms select body-families generic-text head-recovery wrapper-recovery legacy-doctype noscript instructions foreign templates framesets input-recovery; do
  "$panack" "$example" "tests/fixtures/html_document/$fixture.html" > "$work/ordinary-source.out"
  "$panack" run "$work/extract.bc" "tests/fixtures/html_document/$fixture.html" > "$work/ordinary-bytecode.out"
  cmp "tests/fixtures/html_document/$fixture.stdout" "$work/ordinary-source.out"
  cmp "$work/ordinary-source.out" "$work/ordinary-bytecode.out"
done
printf '<!doctype html><html><head></head><body><table><template for=target></table></body></html>' > "$work/unsupported.html"
printf '\377' > "$work/invalid.html"
for mode in source bytecode; do
  for input in unsupported invalid missing; do
    if [ "$mode" = source ]; then
      set -- "$example" "$work/$input.html"
    else
      set -- run "$work/extract.bc" "$work/$input.html"
    fi
    if "$panack" "$@" > "$work/error.out" 2> "$work/error.err"; then
      echo "HTML extraction unexpectedly accepted $input in $mode" >&2
      exit 1
    fi
    test ! -s "$work/error.out"
    test -s "$work/error.err"
    case "$input" in
      unsupported) grep -q 'template DOM patching is not implemented' "$work/error.err" ;;
      invalid) grep -qx 'Input must be UTF-8' "$work/error.err" ;;
    esac
  done
done
if "$panack" "$example" > "$work/usage.out" 2> "$work/usage.err"; then exit 1; fi
grep -qx 'Usage: extract_saved_page FILE' "$work/usage.err"
printf '%s\n' 'HTML documents: focused checks and saved-page extraction passed in source and saved v10.'

sh tests/html_doctypes.sh
sh tests/html_instructions.sh

sh tests/html_foreign.sh
sh tests/html_templates.sh
sh tests/html_framesets.sh

sh tests/html_fragments.sh

sh tests/html_input.sh

sh tests/html_queries.sh

sh tests/html_handles.sh
sh tests/html_identifiers.sh
