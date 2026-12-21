#!/bin/sh
set -eu
work=$(mktemp -d tests/stdlib-support.XXXXXX)
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
panack() {
  if [ -n "${PANACK_TEST_COMPILER:-}" ]; then
    PANACKELTY_STDLIB_PATH="$PWD/src/stdlib" ./panack-vm run "$PANACK_TEST_COMPILER" "$@"
  else "${PANACK_TEST_COMMAND:-./bin/panack}" "$@"; fi
}
sh tests/fixtures/stdlib/testing_support/prepare.sh "$work"
printf 'PASS first\nFAIL second: expected failure\ntests: 2, failures: 1\ntests: 0, failures: 0\n' > "$work/expected"
for mode in ordinary async; do
  panack run "$work/$mode.panack" "$work" > "$work/output"
  cmp "$work/expected" "$work/output"
  panack compile "$work/$mode.panack" -o "$work/$mode.bc" > /dev/null
  panack disasm "$work/$mode.bc" > "$work/disassembly"
  panack run "$work/$mode.bc" "$work" > "$work/output"
  cmp "$work/expected" "$work/output"
done
cat > "$work/closed.panack" <<'SOURCE'
import stdlib/testing/reporting/async as testing
import stdlib/process/async as process
async main(): Unit {
  result = await testing.report([testing.expect("write", true, "")])
  match result { Error(_) => (), Ok(_) => await process.exit(1) }
}
SOURCE
sed 's|stdlib/testing/reporting/async|stdlib/testing/reporting|;s|stdlib/process/async|stdlib/process|;s/async main/main/;s/await //g' "$work/closed.panack" > "$work/closed-ordinary.panack"
for closed in closed closed-ordinary; do
  panack compile "$work/$closed.panack" -o "$work/$closed.bc" > /dev/null
  panack run "$work/$closed.panack" >&-
  panack run "$work/$closed.bc" >&-
done
cat > "$work/child.panack" <<'SOURCE'
import stdlib/host as host
main(): Void { args = host.arguments(); print(args[0]) }
SOURCE
panack compile "$work/child.panack" -o "$work/child.bc" > /dev/null
cat > "$work/nested.panack" <<'SOURCE'
import stdlib/runtime/bytecode as runtime
import stdlib/host as host
import stdlib/filesystem/legacy as files
import stdlib/path as path
main(): Unit {
  args = host.arguments()
  file = path.from_text(args[0]).value_or(path.current())
  match files.read(file, 1048576) { Ok(data) => { runtime.run(data, ["nested: ok"]); () }, Error(_) => { host.exit(1); () } }
}
SOURCE
printf 'nested: ok\n' > "$work/expected-nested"
panack run "$work/nested.panack" "$work/child.bc" > "$work/output"
cmp "$work/expected-nested" "$work/output"
panack compile "$work/nested.panack" -o "$work/nested.bc" > /dev/null
panack run "$work/nested.bc" "$work/child.bc" > "$work/output"
cmp "$work/expected-nested" "$work/output"
reject() {
  printf '%s\n' "$1" > "$work/invalid.panack"
  if panack check "$work/invalid.panack" > "$work/stdout" 2> "$work/stderr"; then
    echo 'invalid support API use accepted' >&2; exit 1
  fi
  grep -F "$2" "$work/stderr" > /dev/null || { cat "$work/stderr" >&2; exit 1; }
}
reject 'import stdlib/runtime/bytecode as runtime
async main(): Unit { runtime.run("".encode_utf8(), []); () }' 'async function cannot call blocking function'
reject 'import stdlib/testing/filesystem/async as files
import stdlib/path as path
async main(): Unit { workspace = files.create_workspace(path.current()); () }' 'async call requires await'
printf '%s\n' 'Stdlib testing and nested-runtime modules: ordinary/async, source/bytecode, failures and effects passed.'
# Direct wrapper contract: exit returns the requested status and never resumes.
cat > "$work/exit.panack" <<'SOURCE'
import stdlib/process as process
main(): Unit { process.exit(7); print("unexpected continuation"); () }
SOURCE
panack compile "$work/exit.panack" -o "$work/exit.bc" > /dev/null
for entry in "$work/exit.panack" "$work/exit.bc"; do
  status=0
  panack run "$entry" > "$work/stdout" 2> "$work/stderr" || status=$?
  test "$status" = 7
  test ! -s "$work/stdout"
  test ! -s "$work/stderr"
done
printf '%s\n' 'Ordinary process.exit preserves status and stops source/bytecode execution.'
