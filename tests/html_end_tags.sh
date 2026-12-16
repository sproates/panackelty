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
grep -qx 'tests: 60, failures: 0' "$work/source.out"
"$panack" tests/html_formatting.panack > "$work/format-source.out"
"$panack" compile tests/html_formatting.panack -o "$work/format.bc" > /dev/null
"$vm" check "$work/format.bc" > /dev/null
"$panack" run "$work/format.bc" > "$work/format-saved.out"
cmp "$work/format-source.out" "$work/format-saved.out"
grep -qx 'tests: 10, failures: 0' "$work/format-source.out"
"$panack" tests/html_adoption.panack > "$work/adoption-source.out"
"$panack" compile tests/html_adoption.panack -o "$work/adoption.bc" > /dev/null
"$vm" check "$work/adoption.bc" > /dev/null
"$panack" run "$work/adoption.bc" > "$work/adoption-saved.out"
cmp "$work/adoption-source.out" "$work/adoption-saved.out"
grep -qx 'tests: 6, failures: 0' "$work/adoption-source.out"
"$panack" tests/html_markers.panack > "$work/marker-source.out"
"$panack" compile tests/html_markers.panack -o "$work/marker.bc" > /dev/null
"$vm" check "$work/marker.bc" > /dev/null
"$panack" run "$work/marker.bc" > "$work/marker-saved.out"
cmp "$work/marker-source.out" "$work/marker-saved.out"
grep -qx 'tests: 7, failures: 0' "$work/marker-source.out"
"$panack" compile tests/html_formatting_profile.panack -o "$work/profile.bc" > /dev/null
"$vm" check "$work/profile.bc" > /dev/null
"$panack" tests/html_formatting_profile.panack > "$work/profile-source.csv"
"$panack" run "$work/profile.bc" > "$work/profile-saved.csv"
cut -d, -f1-3,5-6 "$work/profile-source.csv" > "$work/source-shape.csv"
cut -d, -f1-3,5-6 "$work/profile-saved.csv" > "$work/saved-shape.csv"
cmp "$work/source-shape.csv" "$work/saved-shape.csv"
for mode in source saved; do
  if [ "$mode" = source ]; then set -- tests/html_formatting_profile.panack; else set -- run "$work/profile.bc"; fi
  if "$panack" "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated formatting oracle unexpectedly passed' >&2; exit 1
  fi
  grep -qx 'Formatting tree oracle mismatch' "$work/wrong.err"
done
printf '%s\n' 'HTML end tags: scoped recovery and EOF checks passed in source and saved v10.'
