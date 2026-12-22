#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-queries.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
. tests/html_validation.sh
html_test_source html_queries > "$work/source.out" || { cat "$work/source.out"; exit 1; }
grep -qx 'tests: 19, failures: 0' "$work/source.out"
html_test_compile html_queries "$work/tests.bc" > /dev/null
"$vm" check "$work/tests.bc" > /dev/null
html_test_saved html_queries "$work/tests.bc" > "$work/bytecode.out"
cmp "$work/source.out" "$work/bytecode.out"
example=examples/html/query_saved_page/main.panack
selector='nav > a[href], .notice'
"$panack" "$example" tests/fixtures/html_document/query.html "$selector" > "$work/example-source.out"
cmp tests/fixtures/html_document/query.stdout "$work/example-source.out"
"$panack" compile "$example" -o "$work/example.bc" > /dev/null
"$vm" check "$work/example.bc" > /dev/null
"$panack" run "$work/example.bc" tests/fixtures/html_document/query.html "$selector" > "$work/example-bytecode.out"
cmp "$work/example-source.out" "$work/example-bytecode.out"
printf '\377' > "$work/invalid.html"
for mode in source bytecode; do
  for input in invalid missing selector usage; do
    if [ "$mode" = source ]; then set -- "$example"; else set -- run "$work/example.bc"; fi
    case "$input" in
      invalid|missing) set -- "$@" "$work/$input.html" a ;;
      selector) set -- "$@" tests/fixtures/html_document/query.html 'a, p:hover' ;;
    esac
    if "$panack" "$@" > "$work/error.out" 2> "$work/error.err"; then exit 1; fi
    test ! -s "$work/error.out"
    test -s "$work/error.err"
    case "$input" in
      invalid) grep -qx 'Input must be UTF-8' "$work/error.err" ;;
      selector) grep -qx 'Query at byte 4: unsupported selector syntax' "$work/error.err" ;;
      usage) grep -qx 'Usage: query_saved_page FILE SELECTOR' "$work/error.err" ;;
    esac
  done
done
printf '%s\n' 'HTML queries: selectors, navigation, bounds and complete example passed in source and saved v10.'
