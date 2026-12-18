#!/bin/sh
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-json.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
"$panack" tests/runner/json_unit.panack > "$work/unit-source.out"
grep -qx 'tests: 88, failures: 0' "$work/unit-source.out"
"$panack" compile tests/runner/json_unit.panack -o "$work/unit.bc" > /dev/null
"$vm" check "$work/unit.bc" > /dev/null
"$panack" run "$work/unit.bc" > "$work/unit-bytecode.out"
cmp "$work/unit-source.out" "$work/unit-bytecode.out"
"$panack" tests/runner/json_encode_unit.panack > "$work/encode-source.out"
grep -qx 'tests: 32, failures: 0' "$work/encode-source.out"
"$panack" compile tests/runner/json_encode_unit.panack -o "$work/encode.bc" > /dev/null
"$vm" check "$work/encode.bc" > /dev/null
"$panack" run "$work/encode.bc" > "$work/encode-bytecode.out"
cmp "$work/encode-source.out" "$work/encode-bytecode.out"
"$panack" tests/json_corpus.panack > "$work/corpus-source.out"
grep -qx 'JSON corpus: 318, failures: 0' "$work/corpus-source.out"
"$panack" compile tests/json_corpus.panack -o "$work/corpus.bc" > /dev/null
"$vm" check "$work/corpus.bc" > /dev/null
"$panack" run "$work/corpus.bc" > "$work/corpus-bytecode.out"
cmp "$work/corpus-source.out" "$work/corpus-bytecode.out"
if "$panack" run "$work/corpus.bc" --wrong > "$work/wrong.out"; then
  echo 'JSON corpus accepted a deliberately wrong expectation' >&2
  exit 1
fi
grep -qx 'JSON corpus: 318, failures: 1' "$work/wrong.out"
example=tests/fixtures/json/inspect.panack
"$panack" "$example" tests/fixtures/json/example.json > "$work/example-source.out"
cmp tests/fixtures/json/example.stdout "$work/example-source.out"
"$panack" compile "$example" -o "$work/example.bc" > /dev/null
"$vm" check "$work/example.bc" > /dev/null
"$panack" run "$work/example.bc" tests/fixtures/json/example.json > "$work/example-bytecode.out"
cmp "$work/example-source.out" "$work/example-bytecode.out"
for mode in source bytecode; do
  for input in tests/fixtures/json/corpus/n_object_trailing_comma.json tests/fixtures/json/corpus/i_string_invalid_utf-8.json; do
    if [ "$mode" = source ]; then set -- "$example" "$input"; else set -- run "$work/example.bc" "$input"; fi
    if "$panack" "$@" > "$work/error.out" 2> "$work/error.err"; then
      echo "JSON inspection unexpectedly accepted $input in $mode" >&2
      exit 1
    fi
    test ! -s "$work/error.out"
    test -s "$work/error.err"
  done
done
printf '%s\n' 'JSON: 120 focused checks, 318 pinned corpus cases and file inspection passed in source and saved v10.'
