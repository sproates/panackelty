#!/bin/sh
set -eu
# PW4 host ownership, retaining the public process consumer and existing cleanup
# failures, plus source host integration and retained nested-owner cases.
# No compiler rebuild or whole-project validation.
make -j2 native native-module-build native-fault-build
build/vm/test_modules process-io
build/fault/test_faults process-io
build/fault/test_faults host-process
PANACK_TEST_COMPILER="$PWD/bootstrap/compiler-v10.bc" sh tests/process_async.sh
sh tests/native_headers.sh
build/vm/test_modules task-core
build/vm/test_modules worker-execution
build/vm/test_modules worker-scope
build/fault/test_faults task-lifecycle
build/fault/test_faults worker-scope
make -j2 worker-nested-check
node tests/public_worker_host.cjs
node tests/public_worker_nested.cjs
build/vm/test_modules filesystem-root
build/vm/test_modules console-io
build/fault/test_faults filesystem-io
build/fault/test_faults console-io
sh tests/browser_runtime_bundle.sh
make -j2 snapshot-check
node tests/public_worker_callbacks.cjs
sh tests/worker_map.sh
