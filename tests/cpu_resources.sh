#!/bin/sh
set -eu
work=$(mktemp -d tests/cpu-resources.XXXXXX)
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
panack() {
  if [ -n "${PANACK_TEST_COMPILER:-}" ]; then
    PANACKELTY_BOOTSTRAP_ROOT="$PWD" PANACKELTY_STDLIB_PATH="$PWD/src/stdlib" ./panack-vm run "$PANACK_TEST_COMPILER" "$@"
  else "${PANACK_TEST_COMMAND:-./bin/panack}" "$@"; fi
}
sh tests/fixtures/stdlib/cpu_resources/prepare.sh "$work"
for effect in ordinary async; do
  panack run "$work/$effect.panack"
  panack compile "$work/$effect.panack" -o "$work/$effect.bc" > /dev/null
  panack run "$work/$effect.bc"
  panack disasm "$work/$effect.bc" > "$work/$effect.disasm"
done
cat > "$work/forged.panack" <<'SOURCE'
import stdlib/digest/sha256 as digest
import stdlib/compression/gzip as gzip
main(): Unit { digest.finish(1); gzip.close(1); () }
SOURCE
if panack check "$work/forged.panack" > "$work/error" 2>&1; then echo 'numeric resource handles accepted' >&2; exit 1; fi
grep -q 'Sha256Context' "$work/error"
grep -q 'GzipDecoder' "$work/error"
cat > "$work/pure.panack" <<'SOURCE'
import stdlib/digest/sha256 as digest
pure bad(context: Sha256Context): Result[Bytes,digest.Sha256Error] { digest.finish(context) }
main(): Unit { () }
SOURCE
if panack check "$work/pure.panack" > "$work/error" 2>&1; then echo 'pure mutation accepted' >&2; exit 1; fi
grep -q 'pure' "$work/error"
printf '%s\n' 'Digest/gzip ordinary and async source, bytecode, disassembly, resource ownership and effect checks passed.'
