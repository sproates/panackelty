#!/bin/sh
set -eu
# PW2/PW3 snapshot and streaming slice. Reuse #1038's compiler evidence; sampling is
# compiled out of the normal VM. Never rebuild the compiler or run full validation.
make -j2 native build/vm/pw2_measure build/fault/pw2_measure build/vm/test_worker_channels build/fault/test_worker_channels build/vm/test_snapshot build/fault/test_snapshot build/vm/test_modules build/fault/test_faults build/vm/test_worker_nested build/fault/test_worker_nested
build/vm/test_worker_nested
build/fault/test_worker_nested
build/vm/test_snapshot
build/fault/test_snapshot
build/vm/test_modules worker-scope
build/fault/test_faults worker-scope
if command -v sha256sum >/dev/null 2>&1; then
    (cd bootstrap && sha256sum -c compiler-v10.bc.sha256)
else
    (cd bootstrap && shasum -a 256 -c compiler-v10.bc.sha256)
fi
./panack-vm check bootstrap/compiler-v10.bc
build/vm/test_worker_channels
build/fault/test_worker_channels
work=$(mktemp -d "$PWD/build/worker-owner.XXXXXX")
trap 'rm -rf "$work"' 0
sh tests/run_probe.sh --compile tests/runner/typed_execution.panack "$work/writer.bc"
node tests/public_worker_source.cjs "$work/writer.bc" bootstrap/compiler-v10.bc build/fault/test_faults build/vm/test_modules
node tests/public_worker_pool.cjs
node tests/public_worker_nested.cjs build/fault/test_faults build/vm/pw2_measure build/fault/pw2_measure
sh tests/native_headers.sh
