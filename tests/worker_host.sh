#!/bin/sh
set -eu
# PW4 host ownership, retaining the public process consumer and existing cleanup
# failures. No compiler rebuild, nested-pool rerun or whole-project validation.
make -j2 native native-module-build native-fault-build
build/vm/test_modules process-io
build/fault/test_faults process-io
build/fault/test_faults host-process
PANACK_TEST_COMPILER="$PWD/bootstrap/compiler-v10.bc" sh tests/process_async.sh
sh tests/native_headers.sh
