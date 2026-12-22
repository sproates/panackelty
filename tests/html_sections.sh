#!/bin/sh
# Complete public-API application acceptance; compile once for the error matrix.
set -eu
export PANACKELTY_BOOTSTRAP_ROOT="$PWD"
mkdir -p build
work=$(mktemp -d "$PWD/build/html-sections.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
export PANACKELTY_COMPILE_CACHE_DIR="$work/cache"
mkdir "$work/cache" "$work/fixtures"
project=examples/html/extract_sections/panack.json
"$panack" tests/fixtures/html_sections/generate.panack "$work/fixtures"
printf '\377' > "$work/fixtures/invalid-utf8.html"
"$panack" compile --project "$project" -o "$work/example.bc" > "$work/compile.out"
"$vm" check "$work/example.bc" > /dev/null
# Source execution checks real project loading, argument passing and the same
# complete positive/negative path. The remaining fixture matrix reuses bytecode.
"$panack" run --project "$project" tests/fixtures/html_sections/handbook.html > "$work/source.out" 2> "$work/source.err"
cmp tests/fixtures/html_sections/handbook.jsonl "$work/source.out"
test ! -s "$work/source.err"
status=0
"$panack" run --project "$project" "$work/fixtures/late-error.html" > "$work/source-bad.out" 2> "$work/source-bad.err" || status=$?
test "$status" = 1
test ! -s "$work/source-bad.out"
grep -qx 'Section 2: expected one owned heading' "$work/source-bad.err"
for fixture in handbook recovered ruby; do
  "$panack" run "$work/example.bc" "tests/fixtures/html_sections/$fixture.html" > "$work/actual.out" 2> "$work/actual.err"
  cmp "tests/fixtures/html_sections/$fixture.jsonl" "$work/actual.out"
  test ! -s "$work/actual.err"
done
for fixture in root-decoys ignored-introduction sections-64 levels-16 field-4096 unicode-field record-16384 output-65536 input-65536; do
  "$panack" run "$work/example.bc" "$work/fixtures/$fixture.html" > "$work/actual.out" 2> "$work/actual.err"
  cmp "$work/fixtures/$fixture.jsonl" "$work/actual.out"
  test ! -s "$work/actual.err"
done
# Exact expected failures also prove that valid earlier sections were not printed.
while IFS='|' read -r fixture expected; do
  status=0
  "$panack" run "$work/example.bc" "$work/fixtures/$fixture.html" > "$work/error.out" 2> "$work/error.err" || status=$?
  test "$status" = 1 || { cat "$work/error.err" >&2; echo "Unexpected status for $fixture: $status" >&2; exit 1; }
  test ! -s "$work/error.out"
  grep -Fx "$expected" "$work/error.err" > /dev/null || { cat "$work/error.err" >&2; echo "Unexpected error for $fixture" >&2; exit 1; }
done <<'CASES'
missing-root|Expected one HTML main#handbook container
wrong-root|Expected one HTML main#handbook container
duplicate-root|Expected one HTML main#handbook container
inert-root|Expected one HTML main#handbook container
empty|Handbook has no sections
missing-title|Section 1: expected one owned heading
ambiguous-title|Section 1: expected one owned heading
blank-title|Section 1: heading is blank
late-error|Section 2: expected one owned heading
nested-heading|heading or paragraph nested inside a field
nested-paragraph|heading or paragraph nested inside a field
field-section|section inside a heading or paragraph
sections-65|Handbook exceeds 64 sections
levels-17|Handbook exceeds 16 section levels
field-4097|heading or paragraph exceeds 4096 UTF-8 bytes
unicode-over|heading or paragraph exceeds 4096 UTF-8 bytes
output-65537|JSON Lines output exceeds 65536 bytes
invalid-utf8|Input must be UTF-8
CASES
for fixture in record-16385 nodes-over depth-over input-65537 absent; do
  status=0
  "$panack" run "$work/example.bc" "$work/fixtures/$fixture.html" > "$work/error.out" 2> "$work/error.err" || status=$?
  test "$status" = 1
  test ! -s "$work/error.out"
  test -s "$work/error.err"
  case "$fixture" in
    record-16385) grep -q '^JSON encoding at output byte .*: output byte limit$' "$work/error.err" ;;
    nodes-over) grep -qi 'node.*limit' "$work/error.err" ;;
    depth-over) grep -qi 'depth.*limit' "$work/error.err" ;;
  esac
done
status=0
"$panack" run "$work/example.bc" > "$work/usage.out" 2> "$work/usage.err" || status=$?
test "$status" = 2
test ! -s "$work/usage.out"
grep -qx 'Usage: extract_sections FILE' "$work/usage.err"
printf '%s\n' 'Nested sections: exact hierarchy/ownership, inert content, errors and byte/count/depth bounds passed; source/saved agreement checked.'
