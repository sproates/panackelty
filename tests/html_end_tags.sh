#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-end.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
"$panack" tests/html_end_tags.panack > "$work/source.out"
"$panack" compile tests/html_end_tags.panack -o "$work/end.bc" > /dev/null
"$vm" check "$work/end.bc" > /dev/null
"$panack" run "$work/end.bc" > "$work/bytecode.out"
cmp "$work/source.out" "$work/bytecode.out"
grep -qx 'tests: 23, failures: 0' "$work/source.out"
printf '%s\n' 'HTML end tags: scoped recovery and EOF checks passed in source and saved v10.'
