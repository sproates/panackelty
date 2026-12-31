#!/bin/sh
# B3 public examples: complete input/publication workflows, not full verification.
set -eu
make native package-tool
root=$(pwd -P)
work=$(mktemp -d "$root/build/b3-io.XXXXXX")
phase=setup
cleanup() {
  code=$?
  if [ "$code" != 0 ]; then
    printf 'B3 failed: %s\n' "$phase" >&2
    for log in "$work"/*.err "$work"/*.out; do [ ! -f "$log" ] || { printf '%s\n' "$log" >&2; tail -20 "$log" >&2; }; done
  fi
  rm -r "$work"
  return "$code"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
export PANACKELTY_COMPILE_CACHE_DIR="$root/build/b3-example-cache"
# Ensure the absent-variable scenario is independent of the developer's shell.
unset TEXT_REPORT_LABEL
panack="$root/bin/panack"
project="$root/examples/io/text_report/panack.json"
phase=compile
"$panack" compile --project "$project" -o "$work/report.bc" > "$work/compile.out" 2> "$work/compile.err"
./panack-vm check "$work/report.bc" > /dev/null
mkdir "$work/input root" "$work/publications"
printf 'Aλ🙂' > "$work/input root/message.txt"
printf '\377' > "$work/input root/invalid.txt"
printf '%4096s' '' | tr ' ' a > "$work/input root/limit.txt"
cp "$work/input root/limit.txt" "$work/input root/large.txt"
printf a >> "$work/input root/large.txt"
printf '%511sλ' '' | tr ' ' a > "$work/input root/split.txt"
printf outside > "$work/outside.txt"
ln -s "$work/outside.txt" "$work/input root/link.txt"
expect() {
  wanted=$1; shift
  code=0
  if [ "$mode" = source ]; then
    "$panack" run --project "$project" "$@" > "$work/report.out" 2> "$work/report.err" || code=$?
  else
    "$panack" run "$work/report.bc" "$@" > "$work/report.out" 2> "$work/report.err" || code=$?
  fi
  test "$code" = "$wanted"
  if [ "$wanted" = 0 ]; then test ! -s "$work/report.err"; else test ! -s "$work/report.out"; test -s "$work/report.err"; fi
}
report_is() { printf '%s\n' "$1" > "$work/expected.out"; cmp "$work/expected.out" "$work/report.out"; }
for mode in source saved; do
  phase="$mode-input"
  expect 0 stdin < "$work/input root/message.txt"
  report_is '{"label":"input","bytes":7,"characters":3}'
  expect 0 stdin < /dev/null
  report_is '{"label":"input","bytes":0,"characters":0}'
  expect 0 stdin < "$work/input root/split.txt"
  report_is '{"label":"input","bytes":513,"characters":512}'
  expect 0 stdin < "$work/input root/limit.txt"
  report_is '{"label":"input","bytes":4096,"characters":4096}'
  expect 1 stdin < "$work/input root/large.txt"
  grep -qx 'Input exceeds 4096 bytes.' "$work/report.err"
  expect 1 stdin < "$work/input root/invalid.txt"
  grep -qx 'Input must be UTF-8.' "$work/report.err"
  expect 0 file "$work/input root" message.txt
  report_is '{"label":"input","bytes":7,"characters":3}'
  for file in invalid.txt large.txt missing.txt link.txt ../outside.txt "$work/outside.txt"; do
    expect 1 file "$work/input root" "$file"
  done
  phase="$mode-environment-and-arguments"
  export TEXT_REPORT_LABEL=''
  expect 0 stdin < /dev/null
  report_is '{"label":"","bytes":0,"characters":0}'
  export TEXT_REPORT_LABEL='A"label'
  expect 0 stdin < /dev/null
  report_is '{"label":"A\"label","bytes":0,"characters":0}'
  TEXT_REPORT_LABEL=$(printf '%129s' '' | tr ' ' a); export TEXT_REPORT_LABEL
  expect 2 stdin < /dev/null
  unset TEXT_REPORT_LABEL
  expect 2
  expect 2 unknown
  expect 2 file
  expect 2 stdin --publish
  expect 2 stdin --unknown
  expect 0 --help
  grep -qx 'Usage: text-report stdin | file ROOT RELATIVE \[--publish PARENT NAME\]' "$work/report.out"
  phase="$mode-publication"
  expect 0 file "$work/input root" message.txt --publish "$work/publications" "$mode"
  cmp "$work/report.out" "$work/publications/$mode/report.json"
  cp "$work/report.out" "$work/published-before.out"
  ls -A "$work/publications" > "$work/before.out"
  expect 3 stdin --publish "$work/publications" "$mode" < /dev/null
  cmp "$work/published-before.out" "$work/publications/$mode/report.json"
  expect 3 stdin --publish "$work/publications" ../escape < /dev/null
  expect 3 stdin --publish "$work/missing-parent" child < /dev/null
  expect 1 file "$work/input root" invalid.txt --publish "$work/publications" invalid
  ls -A "$work/publications" > "$work/after.out"
  cmp "$work/before.out" "$work/after.out"
  test ! -e "$work/escape"
  printf 'B3 text report: %s input, confinement, publication and failure paths passed\n' "$mode"
done
if [ -e /dev/full ]; then
  phase=committed-publication-output-failure
  code=0
  "$panack" run "$work/report.bc" stdin --publish "$work/publications" committed < /dev/null > /dev/full 2> "$work/report.err" || code=$?
  test "$code" = 4
  printf '%s\n' '{"label":"input","bytes":0,"characters":0}' > "$work/expected.out"
  cmp "$work/expected.out" "$work/publications/committed/report.json"
fi
phase=retained-resource-examples
for name in async_console_input async_temporary_note async_publish_note; do
  sh tests/run_probe.sh tests/runner/main.panack --example "$name" > "$work/retained.out" 2> "$work/retained.err"
  printf 'B3 retained %s: source/saved transcript passed\n' "$name"
done
phase=public-html-examples
sh tests/html_example_contracts.sh > "$work/html.out" 2> "$work/html.err"
cat "$work/html.out"
grep -q '^HTML documents:' "$work/html.out"
grep -q '^HTML queries:' "$work/html.out"
grep -q '^HTML fragment extraction:' "$work/html.out"
printf 'B3 practical I/O and public HTML examples passed.\n'
