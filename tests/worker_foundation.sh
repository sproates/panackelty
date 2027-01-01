#!/bin/sh
set -eu
# Compiler/library inputs and accepted seed are unchanged in this native batch.
make -j2 native build/vm/test_modules build/vm/test_typed_execution build/fault/test_faults
build/vm/test_modules worker-scope
build/vm/test_modules task-core
build/vm/test_modules worker-execution
build/fault/test_faults task-lifecycle
build/fault/test_faults worker-scope
work=$(mktemp -d "$PWD/build/worker-foundation.XXXXXX")
trap 'rm -rf "$work"' 0
sh tests/run_probe.sh --compile tests/runner/typed_execution.panack "$work/writer.bc"
node tests/typed_worker_source.cjs "$work/writer.bc" build/vm/test_typed_execution
node tests/worker_application.cjs "$work/writer.bc" build/vm/test_modules ./panack-vm
sh tests/native_headers.sh
printf '%s\n' 'Reusable task identity and retained worker acceptance passed.'
