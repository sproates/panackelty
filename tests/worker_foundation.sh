#!/bin/sh
set -eu
# Candidate compiler contracts, scoped values and existing owner lifecycles.
# Reproduce the checked-in seed and retain focused worker acceptance.
make -j2 native build/vm/test_modules build/vm/test_typed_execution build/fault/test_faults build/fault/pw1_acceptance build/vm/pw1_measure
make -j2 build/vm/test_worker_channels build/fault/test_worker_channels
build/vm/test_worker_channels
build/fault/test_worker_channels
build/vm/test_modules worker-scope
build/vm/test_modules schemas
build/vm/test_modules task-core
build/vm/test_modules worker-execution
build/fault/test_faults task-lifecycle
build/fault/test_faults worker-scope
build/vm/test_modules console-io
build/fault/test_faults console-io
work=$(mktemp -d "$PWD/build/worker-foundation.XXXXXX")
trap 'rm -rf "$work"' 0
sh tests/run_probe.sh --compile tests/runner/typed_execution.panack "$work/writer.bc"
node tests/typed_worker_source.cjs "$work/writer.bc" build/vm/test_typed_execution
node tests/worker_application.cjs "$work/writer.bc" build/vm/test_modules ./panack-vm
sh tests/run_probe.sh --compile src/compiler/main.panack "$work/compiler.bc"
cmp bootstrap/compiler-v10.bc "$work/compiler.bc"
node tests/public_worker_seed.cjs "$work/compiler.bc"
PANACK_PW1_ACCEPTANCE="$PWD/build/fault/pw1_acceptance" PANACK_PW1_MEASURE="$PWD/build/vm/pw1_measure" \
  node tests/public_worker_source.cjs "$work/writer.bc" "$work/compiler.bc" build/fault/test_faults build/vm/test_modules
sh tests/native_headers.sh
node tests/public_worker_nested.cjs build/fault/test_faults
printf '%s\n' 'Reusable task identity and retained worker acceptance passed.'
node tests/public_worker_host.cjs

# Retain older bytecode, registry, CLI and module-runner consumers.
sh tests/nightly_worker_contracts.sh core
