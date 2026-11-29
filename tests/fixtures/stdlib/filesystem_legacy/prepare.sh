#!/bin/sh
set -eu
work=$1
mkdir -p "$work"
sh tests/fixtures/stdlib/prepare_modes.sh tests/fixtures/stdlib/filesystem_legacy/template.panack "$work"
# The ordinary adapter preserves EINVAL; async preflight rejects the limit first.
for mode in ordinary async; do
  if [ "$mode" = ordinary ]; then code=filesystem_error; publication="legacy_publication(parent)"
  else code=out_of_range; publication=; fi
  sed -e "s/CHUNK_ERROR/$code/g" -e "s/LEGACY_PUBLICATION/$publication/g" "$work/$mode.panack" > "$work/$mode.tmp"
  mv "$work/$mode.tmp" "$work/$mode.panack"
done
