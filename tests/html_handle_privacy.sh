#!/bin/sh
# Public HTML privacy acceptance; independently scheduled by the shared pool.
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
mkdir -p build
work=$(mktemp -d "$PWD/build/html-handle-privacy.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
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
printf '%s\n' 'HTML handles: privacy checks passed.'
