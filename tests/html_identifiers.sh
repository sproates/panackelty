#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-identifiers.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
. tests/html_validation.sh
expected=c9b59f27795c4ffe4a665a83df3ff6e3e108a1c26dfc4fd567add7490d3b60ff
test "$(shasum -a 256 tests/fixtures/html_identifiers/wpt-escape.html | cut -d ' ' -f 1)" = "$expected"
html_test_source html_identifiers > "$work/source.out" || { cat "$work/source.out"; exit 1; }
grep -qx 'tests: 17, failures: 0' "$work/source.out"
html_test_compile html_identifiers "$work/tests.bc" > /dev/null
"$vm" check "$work/tests.bc" > /dev/null
html_test_saved html_identifiers "$work/tests.bc" > "$work/saved.out"
cmp "$work/source.out" "$work/saved.out"
if html_test_saved html_identifiers "$work/tests.bc" wrong-oracle > "$work/wrong.out"; then exit 1; fi
grep -qx 'tests: 1, failures: 1' "$work/wrong.out"
example=examples/html/extract_by_id/panack.json
fixture=tests/fixtures/html_identifiers/orders.html
"$panack" compile --project "$example" -o "$work/example.bc" > /dev/null
"$vm" check "$work/example.bc" > /dev/null
printf '\377' > "$work/invalid.html"
# Source coverage checks real package loading, literal arguments and an error.
# The complete identifier/input matrix reuses the verified artifact below.
"$panack" run --project "$example" "$fixture" 'order:1042' > "$work/source.out"
printf '%s\n' 'Notebook: dispatched' > "$work/expected"
cmp "$work/source.out" "$work/expected"
if "$panack" run --project "$example" "$fixture" '' > "$work/source-error.out" 2> "$work/source-error.err"; then exit 1; fi
test ! -s "$work/source-error.out"
grep -qx 'ID at byte 0: identifier must not be empty' "$work/source-error.err"
set -- run "$work/example.bc"
"$panack" "$@" "$fixture" 'order:1042' > "$work/result"
printf '%s\n' 'Notebook: dispatched' > "$work/expected"
cmp "$work/result" "$work/expected"
"$panack" "$@" "$fixture" 'order:1042,p' > "$work/result"
printf '%s\n' 'Literal comma ID' > "$work/expected"
cmp "$work/result" "$work/expected"
for failure in missing-id empty-id invalid missing-file usage; do
  set -- run "$work/example.bc"
  case "$failure" in
    missing-id) set -- "$@" "$fixture" missing ;;
    empty-id) set -- "$@" "$fixture" '' ;;
    invalid) set -- "$@" "$work/invalid.html" id ;;
    missing-file) set -- "$@" "$work/missing.html" id ;;
  esac
  if "$panack" "$@" > "$work/out" 2> "$work/err"; then exit 1; fi
  test ! -s "$work/out"
  test -s "$work/err"
  case "$failure" in
    missing-id) grep -qx 'No element has that ID' "$work/err" ;;
    empty-id) grep -qx 'ID at byte 0: identifier must not be empty' "$work/err" ;;
    invalid) grep -qx 'Input must be UTF-8' "$work/err" ;;
    usage) grep -qx 'Usage: extract_by_id FILE ID' "$work/err" ;;
  esac
done
printf '%s\n' 'HTML identifiers: pinned/golden cases, generated round trips, budgets and complete saved dynamic-ID extraction passed; source success and failure checked.'
