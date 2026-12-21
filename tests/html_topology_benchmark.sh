#!/bin/sh
# Optional isolated benchmark. Keep the output directory as raw evidence.
set -eu
if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then echo 'Usage: sh tests/html_topology_benchmark.sh NEW_OUTPUT_DIRECTORY [COUNT]' >&2; exit 2; fi
output=$1
counts='32 128 512 2048 8192'
if [ "$#" -eq 2 ]; then
  case "$2" in 32|128|512|2048|8192) counts=$2 ;; *) echo 'Unsupported benchmark count' >&2; exit 2 ;; esac
fi
if [ -e "$output" ] || [ -L "$output" ]; then echo 'Output destination must not exist' >&2; exit 2; fi
mkdir -p "$output"
mkdir -p build
work=$(mktemp -d "$PWD/build/html-topology-benchmark.XXXXXX")
trap 'rm -r "$work"' 0
trap 'exit 1' HUP INT TERM
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
for backend in paged binary wide flat; do
  module=project/packages/html/src/topology_slots
  if [ "$backend" != paged ]; then module="project/tests/fixtures/html_topology_backend/$backend"; fi
  sed "s@project/packages/html/src/topology_slots@$module@" tests/html_topology_profile.panack > "$work/$backend.panack"
  grep -qx "import $module as slots" "$work/$backend.panack"
  "$panack" compile "$work/$backend.panack" -o "$output/$backend.bc" > "$output/$backend-compile.out"
  "$vm" check "$output/$backend.bc" > "$output/$backend-verify.out"
done
for count in $counts; do
  for candidate in binary wide paged; do
    for cohort in candidate1 flat1 flat2 candidate2; do
      backend=$candidate
      case "$cohort" in flat*) backend=flat ;; esac
      "$panack" run "$output/$backend.bc" tree "$count" > "$output/$candidate-$count-$cohort.csv"
    done
  done
done
printf '%s\n' 'Topology backend measurements and complete-result checks retained.'
