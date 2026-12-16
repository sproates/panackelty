#!/bin/sh
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-html-topology.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
# Reuse verified compilation, never assertion results. This cache dies with the suite.
mkdir -m 700 "$work/compile-cache"
PANACKELTY_COMPILE_CACHE_DIR="$work/compile-cache"
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
"$panack" tests/html_topology_slots.panack > "$work/source.out"
"$panack" compile tests/html_topology_slots.panack -o "$work/slots.bc" > /dev/null
"$vm" check "$work/slots.bc" > /dev/null
"$panack" run "$work/slots.bc" > "$work/saved.out"
cmp "$work/source.out" "$work/saved.out"
grep -qx 'tests: 6, failures: 0' "$work/source.out"
"$panack" tests/html_topology_tree.panack > "$work/tree-source.out"
"$panack" compile tests/html_topology_tree.panack -o "$work/tree.bc" > /dev/null
"$vm" check "$work/tree.bc" > /dev/null
"$panack" run "$work/tree.bc" > "$work/tree-saved.out"
cmp "$work/tree-source.out" "$work/tree-saved.out"
grep -qx 'tests: 10, failures: 0' "$work/tree-source.out"
"$panack" compile tests/html_tree_repair_profile.panack -o "$work/repair.bc" > /dev/null
"$vm" check "$work/repair.bc" > /dev/null
"$panack" tests/html_tree_repair_profile.panack > "$work/repair-source.csv"
"$panack" run "$work/repair.bc" > "$work/repair-saved.csv"
cut -d, -f1,5-7 "$work/repair-source.csv" > "$work/repair-source-shape.csv"
cut -d, -f1,5-7 "$work/repair-saved.csv" > "$work/repair-saved-shape.csv"
cmp "$work/repair-source-shape.csv" "$work/repair-saved-shape.csv"
for mode in source saved; do
  if [ "$mode" = source ]; then set -- tests/html_tree_repair_profile.panack; else set -- run "$work/repair.bc"; fi
  if "$panack" "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated tree repair oracle unexpectedly passed' >&2; exit 1
  fi
  grep -qx 'Repair oracle mismatch' "$work/wrong.err"
done
"$panack" compile tests/html_topology_profile.panack -o "$work/profile.bc" > /dev/null
"$vm" check "$work/profile.bc" > /dev/null
for backend in tree map; do
  for count in 32 2048; do
    "$panack" tests/html_topology_profile.panack "$backend" "$count" > "$work/source.csv"
    "$panack" run "$work/profile.bc" "$backend" "$count" > "$work/saved.csv"
    cut -d, -f1-3,7-9 "$work/source.csv" > "$work/source-shape.csv"
    cut -d, -f1-3,7-9 "$work/saved.csv" > "$work/saved-shape.csv"
    cmp "$work/source-shape.csv" "$work/saved-shape.csv"
  done
  for mode in source saved; do
    if [ "$mode" = source ]; then set -- tests/html_topology_profile.panack; else set -- run "$work/profile.bc"; fi
    if "$panack" "$@" "$backend" 32 --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
      echo 'Mutated topology oracle unexpectedly passed' >&2; exit 1
    fi
    grep -q 'checksum mismatch' "$work/wrong.err"
    if "$panack" "$@" "$backend" 7 > "$work/invalid.out" 2> "$work/invalid.err"; then exit 1; fi
    grep -qx 'Unsupported profile count' "$work/invalid.err"
  done
done
printf '%s\n' 'HTML topology: storage, ordered repair, output, bounds and profile oracles passed in source and saved v10.'
