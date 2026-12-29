#!/bin/sh
# Instrument the actual native entry point using precompiled tiny programs.
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-native-report.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
umask 077
vm=${1:?instrumented runner required}
compiler=${PANACK_TEST_COMPILER:?candidate compiler required}
export PANACKELTY_STDLIB_PATH="$PWD/src/stdlib"
./panack-vm run "$compiler" compile tests/experiments/source_mapping/fixtures/nested.panack -o "$work/failure.bc" > /dev/null
printf 'main(): Void { print("ok") }\n' > "$work/success.panack"
./panack-vm run "$compiler" compile "$work/success.panack" -o "$work/success.bc" > /dev/null
: > "$work/report"
status=0
"$vm" --failure-report 3 run "$work/failure.bc" 3<> "$work/report" > "$work/out" 2> "$work/error" || status=$?
[ "$status" = 1 ]
grep -q 'error: VM trap: index is out of bounds' "$work/error"
[ "$(wc -c < "$work/report" | tr -d ' ')" = 58 ]
: > "$work/report"
"$vm" --failure-report 3 run "$work/success.bc" 3<> "$work/report" > "$work/out" 2> "$work/error"
[ ! -s "$work/report" ] && [ ! -s "$work/error" ]
grep -qx ok "$work/out"
echo 'Instrumented native entry: successful and failed capture ownership passed.'
