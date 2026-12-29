#!/bin/sh
# Public HTML products acceptance; independently scheduled by the shared pool.
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
mkdir -p build
work=$(mktemp -d "$PWD/build/html-handle-products.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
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
printf '%s\n' 'HTML handles: products checks passed.'
