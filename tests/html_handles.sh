#!/bin/sh
# Public facade acceptance: source, saved artifacts, privacy and native ownership.
set -eu
case "${1:-all}" in all|facade) ;; *) echo 'expected all or facade' >&2; exit 2 ;; esac
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
mkdir -p build
work=$(mktemp -d "$PWD/build/html-handles.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
. tests/html_validation.sh
html_test_source html_handles > "$work/source.out" || { cat "$work/source.out"; exit 1; }
grep -qx 'tests: 17, failures: 0' "$work/source.out"
html_test_compile html_handles "$work/tests.bc" > /dev/null
"$vm" check "$work/tests.bc" > /dev/null
html_test_saved html_handles "$work/tests.bc" > "$work/saved.out"
cmp "$work/source.out" "$work/saved.out"
make build/vm/test_html_handles > "$work/native-build.out" 2>&1 || { cat "$work/native-build.out"; exit 1; }
"$panack" compile tests/html_handle_ownership.panack -o "$work/ownership.bc" > /dev/null
"$vm" check "$work/ownership.bc" > /dev/null
build/vm/test_html_handles "$work/ownership.bc"
example=examples/html/extract_products/panack.json
"$panack" run --project "$example" tests/fixtures/html_document/products.html > "$work/products.out"
cmp tests/fixtures/html_document/products.stdout "$work/products.out"
"$panack" compile --project "$example" -o "$work/products.bc" > /dev/null
"$vm" check "$work/products.bc" > /dev/null
"$panack" run "$work/products.bc" tests/fixtures/html_document/products.html > "$work/products-saved.out"
cmp "$work/products.out" "$work/products-saved.out"
printf '\377' > "$work/invalid.html"
printf '%s\n' '<!doctype html><main id=products><article><h2>Incomplete</h2></article></main>' > "$work/incomplete.html"
# Retain a source error as well as the successful complete source example above.
if "$panack" run --project "$example" "$work/invalid.html" > "$work/source-error.out" 2> "$work/source-error.err"; then exit 1; fi
test ! -s "$work/source-error.out"
grep -qx 'Input must be UTF-8' "$work/source-error.err"
for case in invalid missing incomplete usage; do
  set -- run "$work/products.bc"
  if [ "$case" != usage ]; then set -- "$@" "$work/$case.html"; fi
  if "$panack" "$@" > "$work/error.out" 2> "$work/error.err"; then exit 1; fi
  test ! -s "$work/error.out"
  test -s "$work/error.err"
  case "$case" in
    invalid) grep -qx 'Input must be UTF-8' "$work/error.err" ;;
    incomplete) grep -qx 'Product card is missing field: .price' "$work/error.err" ;;
    usage) grep -qx 'Usage: extract_products FILE' "$work/error.err" ;;
  esac
done
for operation in field constructor; do
  printf '%s\n' 'import project/packages/html/src/html as html' > "$work/private.panack"
  if [ "$operation" = field ]; then
    printf '%s\n' 'pure leak(value: html.Element): Nat { value.index }' 'main(): Void {}' >> "$work/private.panack"
  else
    printf '%s\n' 'main(): Void { value: html.Element = {} }' >> "$work/private.panack"
  fi
  if "$panack" compile "$work/private.panack" -o "$work/private.bc" > "$work/private.out" 2> "$work/private.err"; then exit 1; fi
  grep -q 'opaque record .* is private' "$work/private.err"
  test ! -e "$work/private.bc"
done
printf '%s\n' 'HTML public handles: source/saved values, privacy, ownership, complete saved product extraction and errors passed; source success and failure checked.'

if [ "${1:-all}" = all ]; then
  sh tests/html_recovered_preparation.sh
  # Complete nested-section consumer of the same public facade.
  sh tests/html_sections.sh
fi
