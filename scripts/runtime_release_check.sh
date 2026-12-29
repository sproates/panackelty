#!/bin/sh
# The candidate's real packaged seed, not a freshly compiled substitute.
set -eu
make -j2 native package-tool
make regenerate-seed
# A committed seed must already be at the fixed point on each supported host.
git diff --exit-code -- bootstrap/compiler-v10.bc bootstrap/compiler-v10.bc.sha256
./bin/panack --help | grep -F 'panack run --source-errors' >/dev/null
export PANACK_TEST_COMPILER="$PWD/bootstrap/compiler-v10.bc"
sh tests/run_probe.sh tests/runner/compiler_source_maps_unit.panack
sh tests/run_probe.sh tests/runner/compiler_source_maps_cli.panack
sh tests/runtime_diagnostics.sh
sh tests/project_stdin.sh
sh tests/browser_runtime_bundle.sh
git diff --exit-code HEAD --
