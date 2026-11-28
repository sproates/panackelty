#!/bin/sh
set -eu
work=$(mktemp -d tests/filesystem-errors.XXXXXX)
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
panack() {
  if [ -n "${PANACK_TEST_COMPILER:-}" ]; then
    PANACKELTY_STDLIB_PATH="$PWD/src/stdlib" ./panack-vm run "$PANACK_TEST_COMPILER" "$@"
  else "${PANACK_TEST_COMMAND:-./bin/panack}" "$@"; fi
}
sh tests/fixtures/stdlib/filesystem_errors/prepare.sh "$work"
printf 'filesystem errors passed\n' > "$work/expected"
for mode in ordinary async; do
  cp "$work/$mode.panack" "$work/main.panack"
  panack run "$work/main.panack" "$work/root" > "$work/output"
  cmp "$work/expected" "$work/output"
  panack compile "$work/main.panack" -o "$work/main.bc" > /dev/null
  panack run "$work/main.bc" "$work/root" > "$work/output"
  cmp "$work/expected" "$work/output"
  panack disasm "$work/main.bc" > /dev/null
done
printf '%s\n' 'Filesystem errors: ordinary/async paths, confinement, bounds, staging lifecycle, native preservation, exact rendering and compatibility passed.'
