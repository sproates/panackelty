#!/bin/sh
set -eu
# PW2 acceptance-only slice. Reuse #1038's compiler/PW1 evidence; test sampling is
# compiled out of the normal VM. Never rebuild the compiler or run full validation.
make -j2 native build/vm/pw2_measure build/fault/pw2_measure build/vm/test_worker_channels build/fault/test_worker_channels
if command -v sha256sum >/dev/null 2>&1; then
    (cd bootstrap && sha256sum -c compiler-v10.bc.sha256)
else
    (cd bootstrap && shasum -a 256 -c compiler-v10.bc.sha256)
fi
./panack-vm check bootstrap/compiler-v10.bc
build/vm/test_worker_channels
build/fault/test_worker_channels
node tests/public_worker_pool.cjs
sh tests/native_headers.sh
