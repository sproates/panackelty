#!/bin/sh
# Called against a relocated development installation, outside the checkout.
set -eu
toolchain=$(CDPATH= cd -- "$1" && pwd -P)
root=$(CDPATH= cd -- "$2" && pwd -P)
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-package.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
unset PANACKELTY_BOOTSTRAP_ROOT PANACKELTY_STDLIB_PATH PANACK_BIN PANACK_VM
panack=$toolchain/bin/panack
vm=$toolchain/libexec/panackelty/panack-vm
mkdir -m 700 "$work/cache"
PANACKELTY_COMPILE_CACHE_DIR=$work/cache
export PANACKELTY_COMPILE_CACHE_DIR
cd "$work"
diff -r "$root/packages/html" "$toolchain/packages/html" >inventory.diff || {
  # API.md is installed from the canonical reference, rather than duplicated.
  printf '%s\n' "Only in $toolchain/packages/html: API.md" >inventory.expected
  cmp inventory.expected inventory.diff
}
cmp "$root/docs/reference/html.md" "$toolchain/packages/html/API.md"
for name in extract_products extract_by_id; do
  manifest=$toolchain/examples/html/$name/panack.json
  cp "${manifest%panack.json}panack.lock.json" original.lock
  "$panack" deps lock --project "$manifest" >lock.out
  cmp original.lock "${manifest%panack.json}panack.lock.json"
  "$panack" compile --project "$manifest" -o "$name.bc" >compile.out
  "$vm" check "$name.bc" >verify.out
  if [ "$name" = extract_products ]; then
    set -- "$root/tests/fixtures/html_document/products.html"
    cp "$root/tests/fixtures/html_document/products.stdout" expected
  else
    set -- "$root/tests/fixtures/html_identifiers/orders.html" 'order:1042,p'
    printf '%s\n' 'Literal comma ID' >expected
  fi
  "$panack" run --project "$manifest" "$@" >source.out
  "$panack" run "$name.bc" "$@" >saved.out
  cmp expected source.out
  cmp expected saved.out
done
# A separate consumer has no access to unexported modules or opaque storage.
mkdir -p app/src
cat >app/panack.json <<EOF
{"schema":1,"package":"test.html_consumer","version":"0.1.0","language":"modules-v1","toolchain":"$(cat "$toolchain/share/panackelty/VERSION")","source":"src","entry":"main.panack","exports":{},"dependencies":{"html":{"path":"$toolchain/packages/html"}}}
EOF
"$panack" deps lock --project app/panack.json >lock.out
for operation in internal field constructor; do
  case "$operation" in
    internal) printf '%s\n' 'import html/query as query' 'main(): Void {}' >app/src/main.panack ;;
    field) printf '%s\n' 'import html/document as html' 'pure leak(value: html.Element): Nat { value.index }' 'main(): Void {}' >app/src/main.panack ;;
    constructor) printf '%s\n' 'import html/document as html' 'main(): Void { value: html.Element = {} }' >app/src/main.panack ;;
  esac
  if "$panack" compile --project app/panack.json -o private.bc >private.out 2>private.err; then
    echo "HTML package exposed $operation" >&2
    exit 1
  fi
  test ! -e private.bc
  if [ "$operation" = internal ]; then
    grep -F 'module is not exported: html/query' private.err >/dev/null
  else
    grep 'opaque record .* is private' private.err >/dev/null
  fi
done
printf '%s\n' 'HTML package: relocated inventory, locks, source/saved examples and consumer privacy passed.'
