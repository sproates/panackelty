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
. tests/html_validation.sh
html_test_source html_topology_slots > "$work/source.out"
html_test_compile html_topology_slots "$work/slots.bc" > /dev/null
"$vm" check "$work/slots.bc" > /dev/null
html_test_saved html_topology_slots "$work/slots.bc" > "$work/saved.out"
cmp "$work/source.out" "$work/saved.out"
grep -qx 'tests: 6, failures: 0' "$work/source.out"
html_test_source html_topology_tree > "$work/tree-source.out"
html_test_compile html_topology_tree "$work/tree.bc" > /dev/null
"$vm" check "$work/tree.bc" > /dev/null
html_test_saved html_topology_tree "$work/tree.bc" > "$work/tree-saved.out"
cmp "$work/tree-source.out" "$work/tree-saved.out"
grep -qx 'tests: 10, failures: 0' "$work/tree-source.out"
html_test_compile html_tree_repair_profile "$work/repair.bc" > /dev/null
"$vm" check "$work/repair.bc" > /dev/null
html_test_source html_tree_repair_profile > "$work/repair-source.csv"
html_test_saved html_tree_repair_profile "$work/repair.bc" > "$work/repair-saved.csv"
cut -d, -f1,5-7 "$work/repair-source.csv" > "$work/repair-source-shape.csv"
cut -d, -f1,5-7 "$work/repair-saved.csv" > "$work/repair-saved-shape.csv"
cmp "$work/repair-source-shape.csv" "$work/repair-saved-shape.csv"
for mode in source saved; do
  if [ "$mode" = source ]; then set -- source html_tree_repair_profile; else set -- saved html_tree_repair_profile "$work/repair.bc"; fi
  if html_test "$@" --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
    echo 'Mutated tree repair oracle unexpectedly passed' >&2; exit 1
  fi
  grep -qx 'Repair oracle mismatch' "$work/wrong.err"
done
html_test_compile html_topology_profile "$work/profile.bc" > /dev/null
"$vm" check "$work/profile.bc" > /dev/null
for backend in tree map; do
  for count in 32 2048; do
    html_test_source html_topology_profile "$backend" "$count" > "$work/source.csv"
    html_test_saved html_topology_profile "$work/profile.bc" "$backend" "$count" > "$work/saved.csv"
    cut -d, -f1-3,7-9 "$work/source.csv" > "$work/source-shape.csv"
    cut -d, -f1-3,7-9 "$work/saved.csv" > "$work/saved-shape.csv"
    cmp "$work/source-shape.csv" "$work/saved-shape.csv"
  done
  for mode in source saved; do
    if [ "$mode" = source ]; then set -- source html_topology_profile; else set -- saved html_topology_profile "$work/profile.bc"; fi
    if html_test "$@" "$backend" 32 --wrong > "$work/wrong.out" 2> "$work/wrong.err"; then
      echo 'Mutated topology oracle unexpectedly passed' >&2; exit 1
    fi
    grep -q 'checksum mismatch' "$work/wrong.err"
    if html_test "$@" "$backend" 7 > "$work/invalid.out" 2> "$work/invalid.err"; then exit 1; fi
    grep -qx 'Unsupported profile count' "$work/invalid.err"
  done
done
printf '%s\n' 'HTML topology: storage, ordered repair, output, bounds and profile oracles passed in source and saved v10.'
