#!/bin/sh
# Real installed-command acceptance; no compiler/VM aggregate suites.
set -eu
root=$(pwd -P)
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-colours.XXXXXX")
trap 'rc=$?; if [ "$rc" != 0 ]; then cat "$work/error" 2>/dev/null >&2 || :; fi; rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
prefix="$work/tool with spaces"
mkdir -p "$prefix/bin" "$prefix/libexec/panackelty" "$prefix/share/panackelty"
cp bin/panack "$prefix/bin/"
cp panack-vm "$prefix/libexec/panackelty/"
cp VERSION "$prefix/share/panackelty/"
cp "${PANACK_TEST_COMPILER:-build/compiler/candidate.bc}" "$prefix/share/panackelty/compiler-v10.bc"
cp build/tools/panack-packages.bc "$prefix/share/panackelty/panack-packages-v1.bc"
cp -R src/stdlib "$prefix/share/panackelty/"
panack="$prefix/bin/panack"
export TERM=xterm-256color
unset NO_COLOR PANACKELTY_BOOTSTRAP_ROOT
# A stale parent verdict must not make a redirected child emit colour.
export PANACKELTY_STDOUT_TTY=1 PANACKELTY_STDERR_TTY=1
printf 'main(): Void { value: Nat = "bad" }\n' > "$work/bad.panack"
esc=$(printf '\033')
strip() { LC_ALL=C sed "s/${esc}\[[0-9;]*m//g" "$1"; }
plain() { ! grep -Fq "$esc[" "$1"; }
coloured() { grep -Fq "$esc[" "$1"; }
check_error() {
 status=0
 "$panack" check "$@" "$work/bad.panack" > "$work/output" 2> "$work/error" || status=$?
 test "$status" = 1
 test ! -s "$work/output"
}
check_error --color=never
cp "$work/error" "$work/plain"
check_error
plain "$work/error"; cmp "$work/plain" "$work/error"
check_error --color=always
coloured "$work/error"; strip "$work/error" > "$work/stripped"; cmp "$work/plain" "$work/stripped"
(NO_COLOR=1 TERM=dumb check_error --color=always)
coloured "$work/error"
check_error --color=always --color=never
plain "$work/error"; cmp "$work/plain" "$work/error"
"$panack" --help > "$work/help"
grep -q -- '--color=auto|always|never' "$work/help"
plain "$work/help"
status=0
"$panack" check --color=invalid "$work/bad.panack" > "$work/output" 2> "$work/error" || status=$?
test "$status" = 2
plain "$work/error"
grep -q 'must be auto, always or never' "$work/error"
printf 'PASS diagnostic policy, exact plain equivalence and invalid options\n'
booking="$root/tools/explain/samples/booking.panack"
for mode in never always; do
 status=0
 "$panack" explain "--color=$mode" --text "$booking" --function book_pair > "$work/explain-$mode.out" 2> "$work/explain-$mode.err" || status=$?
 test "$status" = 1
 done
plain "$work/explain-never.out"; plain "$work/explain-never.err"
coloured "$work/explain-always.out"; coloured "$work/explain-always.err"
strip "$work/explain-always.out" > "$work/stripped"; cmp "$work/explain-never.out" "$work/stripped"
strip "$work/explain-always.err" > "$work/stripped"; cmp "$work/explain-never.err" "$work/stripped"
printf 'PASS exact explanation and diagnostic text after removing presentation codes\n'
cat > "$work/program.panack" <<'PANACK'
import stdlib/host as host
main(): Void {
  print("{\"ok\":true}")
  print("error: user output")
  print(host.arguments())
  host.stderr("user stderr")
}
PANACK
for mode in never always; do
 "$panack" run "--color=$mode" "$work/program.panack" --color=never > "$work/program-$mode.out" 2> "$work/program-$mode.err"
done
cmp "$work/program-never.out" "$work/program-always.out"
cmp "$work/program-never.err" "$work/program-always.err"
plain "$work/program-always.out"; plain "$work/program-always.err"
grep -q -- '--color=never' "$work/program-always.out"
grep -q '{"ok":true}' "$work/program-always.out"
"$panack" compile --color=always "$work/program.panack" -o "$work/program.bc" > "$work/compiled"
"$panack" compile --color=never "$work/program.panack" -o "$work/plain.bc" > "$work/compiled-plain"
cmp "$work/program.bc" "$work/plain.bc"
"$panack" run --color=always "$work/program.bc" --color=never > "$work/saved.out" 2> "$work/saved.err"
cmp "$work/program-never.out" "$work/saved.out"; cmp "$work/program-never.err" "$work/saved.err"
printf 'PASS source/saved program arguments, JSON and user stdout/stderr are untouched\n'
expect tests/diagnostic_colours.exp "$panack" "$work/bad.panack" "$booking" "$work"
for suite in cli_diagnostic_display cli_explanations; do
  (cd "$prefix"; unset PANACK_TEST_COMPILER; PANACKELTY_STDLIB_PATH="$prefix/share/panackelty/stdlib" "$prefix/libexec/panackelty/panack-vm" run "$root/build/diagnostic-colours/$suite.bc") > "$work/$suite.out"
  cmp "$root/tests/functional/cases/$suite/expected.stdout" "$work/$suite.out"
done
printf 'PASS existing diagnostic-display and explanation contracts through installed candidate\n'
# Existing real-compiler editor contracts exercise manifest preparation as well
# as type/syntax/import errors and Unicode location conversion through pipes.
PANACK_EDITOR_COMPILER="$panack" node --test editors/vscode/test/check.test.cjs
node --test editors/vscode/test/runtime-command.test.cjs editors/vscode/test/runtime.test.cjs
printf 'PASS installed project diagnostics remain compatible with VS Code\n'
