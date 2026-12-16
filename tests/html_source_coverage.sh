#!/bin/sh
# A focused, non-publishable collection; preserve the complete session evidence.
set -eu
if [ "$#" -ne 1 ]; then echo 'Usage: sh tests/html_source_coverage.sh NEW_OUTPUT_DIRECTORY' >&2; exit 2; fi
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
output=$1
if [ -e "$output" ] || [ -L "$output" ]; then echo 'Output destination must not exist' >&2; exit 2; fi
mkdir -p "$output"
entry=tests/runner/html_coverage_unit.panack
"$panack" compile "$entry" -o "$output/html.bc" > "$output/compile.out"
"$vm" check "$output/html.bc" > "$output/verify.out"
"$panack" inventory "$entry" -o "$output/html.inv" > "$output/inventory.out"
"$panack" coverage-session "$output/session" "$output/html.bc" "$output/html.inv" -- > "$output/assertions.out"
grep -qx 'tests: 340, failures: 0' "$output/assertions.out"
"$panack" coverage-aggregate --source "$entry" "$output/html.inv" --session "$output/session" > "$output/coverage.tsv"
printf '%s\n' 'HTML focused coverage: verified session and source observations retained.'
