#!/bin/sh
# Focused completion-wakeup contracts, followed by the fixed acceptance replay.
set -eu
make -j2 native native-module-build
build/vm/test_modules host-completion
build/vm/test_modules worker-scope
build/vm/test_modules process-io
build/vm/test_modules filesystem-root
build/vm/test_modules console-io
node tests/public_worker_host.cjs
node tests/developer_worker_lifecycle.cjs
sh tests/native_headers.sh
sh tests/browser_runtime_bundle.sh
node tests/developer_worker_benchmark.cjs --acceptance
