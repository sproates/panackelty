#!/bin/sh
set -eu
work=$(mktemp -d tests/encoding-values.XXXXXX)
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
panack() {
  if [ -n "${PANACK_TEST_COMPILER:-}" ]; then
    PANACKELTY_BOOTSTRAP_ROOT="$PWD" PANACKELTY_STDLIB_PATH="$PWD/src/stdlib" ./panack-vm run "$PANACK_TEST_COMPILER" "$@"
  else "${PANACK_TEST_COMMAND:-./bin/panack}" "$@"; fi
}
cp tests/fixtures/stdlib/encoding_values.panack "$work/main.panack"
cat > "$work/expected" <<'OUTPUT'
Cannot decode UTF-8 at byte offset 2 (counting from zero): a UTF-8 continuation byte was required.
encoding and value methods passed
OUTPUT
panack run "$work/main.panack" > "$work/source.out"
cmp "$work/expected" "$work/source.out"
panack compile "$work/main.panack" -o "$work/main.bc" > /dev/null
panack run "$work/main.bc" > "$work/bytecode.out"
cmp "$work/expected" "$work/bytecode.out"
panack disasm "$work/main.bc" > /dev/null
for expr in '"abc".encode_utf8().slice(2,1)' '"abc".encode_utf8().slice(0,4)' 'byte_buffer.empty().push(255).decode_utf8()'; do
  printf 'import stdlib/bytes as byte_buffer\nmain(): Unit { print(%s); () }\n' "$expr" > "$work/trap.panack"
  panack compile "$work/trap.panack" -o "$work/trap.bc" > /dev/null
  if panack run "$work/trap.bc" > "$work/trap.out" 2>&1; then echo 'expected byte bounds/decoding trap' >&2; exit 1; fi
  grep -q 'VM trap:' "$work/trap.out"
done
printf '%s\n' 'Checked UTF-8, structured errors, byte/path methods and compatibility traps passed in source/bytecode modes.'
