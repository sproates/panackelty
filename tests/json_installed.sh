#!/bin/sh
# Exercise a supplied relocated installation without repository source imports.
set -eu
test "$#" = 1
prefix=$(CDPATH= cd -- "$1" && pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-json-installed.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
cp tests/runner/json_unit.panack "$work/unit.panack"
cp tests/runner/json_encode_unit.panack "$work/encode.panack"
cp tests/fixtures/json/inspect.panack tests/fixtures/json/example.json tests/fixtures/json/example.stdout "$work/"
panack=$prefix/bin/panack
vm=$prefix/libexec/panackelty/panack-vm
unset PANACKELTY_BOOTSTRAP_ROOT PANACKELTY_STDLIB_PATH PANACKELTY_COMPILE_CACHE_DIR
cd "$work"
"$panack" unit.panack > source.out
grep -qx 'tests: 88, failures: 0' source.out
"$panack" compile unit.panack -o unit.bc > /dev/null
"$vm" check unit.bc > /dev/null
"$panack" run unit.bc > bytecode.out
cmp source.out bytecode.out
"$panack" encode.panack > encode-source.out
grep -qx 'tests: 32, failures: 0' encode-source.out
"$panack" compile encode.panack -o encode.bc > /dev/null
"$vm" check encode.bc > /dev/null
"$panack" run encode.bc > encode-bytecode.out
cmp encode-source.out encode-bytecode.out
"$panack" inspect.panack example.json > inspect-source.out
cmp example.stdout inspect-source.out
"$panack" compile inspect.panack -o inspect.bc > /dev/null
"$vm" check inspect.bc > /dev/null
"$panack" run inspect.bc example.json > inspect-bytecode.out
cmp example.stdout inspect-bytecode.out
printf '%s\n' 'JSON relocated installation: 120 checks and file inspection passed in source and saved v10.'
