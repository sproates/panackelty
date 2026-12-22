#!/bin/sh
# Guard the complete portable VM inventory, not just header closure.
set -eu
root=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
cd "$root"
sh scripts/browser_runtime_bundle.sh
for source in src/vm/*.c src/vm/*.h src/vm/*.inc; do
    name=${source##*/}
    [ "$name" != host_capabilities.c ] || continue
    cmp "$source" "build/browser-runtime/vm/$name"
    grep -q " vm/$name$" build/browser-runtime/MANIFEST
done
test ! -e build/browser-runtime/vm/host_capabilities.c
printf '%s\n' 'Browser runtime: complete VM inventory and host-adapter boundary passed.'
