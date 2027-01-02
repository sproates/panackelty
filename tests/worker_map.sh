#!/bin/sh
set -eu
# Narrow compiler reserved-name exception, reproducible seed and map consumer.
sh tests/run_probe.sh tests/runner/compiler_module_bindings_unit.panack
work=$(mktemp -d "$PWD/build/worker-map.XXXXXX")
trap 'rm -rf "$work"' 0
sh tests/run_probe.sh --compile src/compiler/main.panack "$work/compiler.bc"
cmp bootstrap/compiler-v10.bc "$work/compiler.bc"
node tests/public_worker_map.cjs
PANACKELTY_STDLIB_PATH="$PWD/src/stdlib" ./panack-vm run bootstrap/compiler-v10.bc \
  compile examples/concurrency/mapped_workers/main.panack -o "$work/files.bc"
./panack-vm check "$work/files.bc"
./panack-vm run "$work/files.bc" README.md > "$work/output"
grep -Eq '^README.md: [0-9]+ bytes$' "$work/output"
