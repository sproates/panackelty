#!/bin/sh
# Reuse #997's seed/compiler checks only for byte-identical product inputs.
set -eu
accepted=2e4c23a72c486060adf95e92b0f32092d1db8870
git diff --exit-code "$accepted" HEAD -- src Makefile bootstrap/compiler-v10.bc bootstrap/compiler-v10.bc.sha256
make -j2 native package-tool
sh scripts/alpha20_metadata.sh
sh tests/unit/harness/release.sh
./bin/panack --help | grep -F 'panack run --source-errors' >/dev/null
export PANACK_TEST_COMPILER="$PWD/bootstrap/compiler-v10.bc"
# Retain real execution with the candidate version and regenerated project pins.
sh tests/runtime_diagnostics.sh
sh tests/project_stdin.sh
sh tests/browser_runtime_bundle.sh
git diff --exit-code HEAD --
