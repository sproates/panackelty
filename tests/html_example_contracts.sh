#!/bin/sh
# Public example acceptance only; parser/query conformance belongs to its own suites.
set -eu
root=$(pwd -P)
mkdir -p "$root/build"
work=$(mktemp -d "$root/build/b3-html.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
export PANACKELTY_COMPILE_CACHE_DIR="${PANACKELTY_COMPILE_CACHE_DIR:-$root/build/b3-example-cache}"
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
mode=${1:-all}
case "$mode" in all|document|query|fragment) ;; *) echo 'Unknown HTML example group' >&2; exit 2 ;; esac
execution_modes=bytecode
if [ "${HTML_EXAMPLE_SOURCE_MATRIX:-0}" = 1 ]; then execution_modes='source bytecode'; fi

if [ "$mode" = all ] || [ "$mode" = document ]; then
example=examples/html/extract_saved_page/panack.json
"$panack" run --project "$example" tests/fixtures/html_document/page.html > "$work/source.out"
cmp tests/fixtures/html_document/page.stdout "$work/source.out"
"$panack" compile --project "$example" -o "$work/extract.bc" > /dev/null
"$vm" check "$work/extract.bc" > /dev/null
"$panack" run "$work/extract.bc" tests/fixtures/html_document/page.html > "$work/bytecode.out"
cmp "$work/source.out" "$work/bytecode.out"
for fixture in ordinary text-elements scripts malformed-openings attributes semantic-page recovered-endings recovered-body definition-list inline-elements tree-order formatting adoption markers tables foster forms select body-families generic-text head-recovery wrapper-recovery legacy-doctype noscript instructions foreign templates framesets input-recovery; do
  if [ "${HTML_EXAMPLE_SOURCE_MATRIX:-0}" = 1 ]; then
    "$panack" run --project "$example" "tests/fixtures/html_document/$fixture.html" > "$work/ordinary-source.out"
  fi
  "$panack" run "$work/extract.bc" "tests/fixtures/html_document/$fixture.html" > "$work/ordinary-bytecode.out"
  cmp "tests/fixtures/html_document/$fixture.stdout" "$work/ordinary-bytecode.out"
  if [ "${HTML_EXAMPLE_SOURCE_MATRIX:-0}" = 1 ]; then
    cmp "$work/ordinary-source.out" "$work/ordinary-bytecode.out"
  fi
done
printf '<!doctype html><html><head></head><body><table><template for=target></table></body></html>' > "$work/unsupported.html"
printf '\377' > "$work/invalid.html"
for execution in $execution_modes; do
  for input in unsupported invalid missing; do
    if [ "$execution" = source ]; then
      set -- run --project "$example" "$work/$input.html"
    else
      set -- run "$work/extract.bc" "$work/$input.html"
    fi
    if "$panack" "$@" > "$work/error.out" 2> "$work/error.err"; then
      echo "HTML extraction unexpectedly accepted $input in $execution" >&2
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
if [ "${HTML_EXAMPLE_SOURCE_MATRIX:-0}" = 1 ]; then
  if "$panack" run --project "$example" > "$work/usage.out" 2> "$work/usage.err"; then exit 1; fi
else
  if "$panack" run "$work/extract.bc" > "$work/usage.out" 2> "$work/usage.err"; then exit 1; fi
fi
grep -qx 'Usage: extract_saved_page FILE' "$work/usage.err"
printf '%s\n' 'HTML documents: focused checks and saved-page extraction passed in source and saved v10.'
fi

if [ "$mode" = all ] || [ "$mode" = query ]; then
example=examples/html/query_saved_page/panack.json
selector='nav > a[href], .notice'
"$panack" run --project "$example" tests/fixtures/html_document/query.html "$selector" > "$work/example-source.out"
cmp tests/fixtures/html_document/query.stdout "$work/example-source.out"
"$panack" compile --project "$example" -o "$work/example.bc" > /dev/null
"$vm" check "$work/example.bc" > /dev/null
"$panack" run "$work/example.bc" tests/fixtures/html_document/query.html "$selector" > "$work/example-bytecode.out"
cmp "$work/example-source.out" "$work/example-bytecode.out"
printf '\377' > "$work/invalid.html"
for execution in $execution_modes; do
  for input in invalid missing selector usage; do
    if [ "$execution" = source ]; then set -- run --project "$example"; else set -- run "$work/example.bc"; fi
    case "$input" in
      invalid|missing) set -- "$@" "$work/$input.html" a ;;
      selector) set -- "$@" tests/fixtures/html_document/query.html 'a, p:hover' ;;
    esac
    code=0
    "$panack" "$@" > "$work/error.out" 2> "$work/error.err" || code=$?
    expected=1; if [ "$input" = usage ]; then expected=2; fi
    test "$code" = "$expected"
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
fi

if [ "$mode" = all ] || [ "$mode" = fragment ]; then
example=examples/html/extract_fragment/panack.json
"$panack" run --project "$example" tests/fixtures/html_document/fragment.html tr > "$work/example-source.out"
cmp tests/fixtures/html_document/fragment.stdout "$work/example-source.out"
"$panack" compile --project "$example" -o "$work/example.bc" > /dev/null
"$vm" check "$work/example.bc" > /dev/null
"$panack" run "$work/example.bc" tests/fixtures/html_document/fragment.html tr > "$work/example-bytecode.out"
cmp "$work/example-source.out" "$work/example-bytecode.out"
printf '\377' > "$work/invalid.html"
for execution in $execution_modes; do
  for input in invalid missing context usage; do
    if [ "$execution" = source ]; then set -- run --project "$example"; else set -- run "$work/example.bc"; fi
    case "$input" in
      invalid|missing) set -- "$@" "$work/$input.html" div ;;
      context) set -- "$@" tests/fixtures/html_document/fragment.html DIV ;;
    esac
    code=0
    "$panack" "$@" > "$work/error.out" 2> "$work/error.err" || code=$?
    expected=1; if [ "$input" = usage ]; then expected=2; fi
    test "$code" = "$expected"
    test ! -s "$work/error.out"
    test -s "$work/error.err"
    case "$input" in
      invalid) grep -qx 'Input must be UTF-8' "$work/error.err" ;;
      context) grep -q 'fragment context needs a canonical local name' "$work/error.err" ;;
      usage) grep -qx 'Usage: extract_fragment FILE HTML_CONTEXT' "$work/error.err" ;;
    esac
  done
done
printf '%s\n' 'HTML fragment extraction: complete example and error paths passed in source and saved v10.'
fi
