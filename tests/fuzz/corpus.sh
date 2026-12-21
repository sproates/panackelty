#!/bin/sh
# Materialise the independent native oracle inputs, never regenerate their bytes.
set -eu
[ "$#" = 1 ] || { echo 'usage: corpus.sh EMPTY_DIRECTORY' >&2; exit 2; }
mkdir -p "$1"
[ -z "$(ls -A "$1")" ] || { echo 'seed directory must be empty' >&2; exit 2; }
for source in tests/fixtures/vm_contracts/*.hex; do
    name=${source##*/}
    xxd -r -p "$source" "$1/${name%.hex}.bc"
done
