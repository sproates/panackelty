#!/bin/sh
# Focused acceptance for project replay; compile probes once and reuse the candidate.
set -eu
make -j2 native package-tool
sh tests/run_probe.sh --compile src/compiler/main.panack build/project-map-compiler.bc
export PANACK_TEST_COMPILER="$PWD/build/project-map-compiler.bc"
sh tests/run_probe.sh tests/runner/compiler_source_maps_unit.panack
sh tests/run_probe.sh tests/runner/compiler_source_maps_cli.panack
sh tests/run_probe.sh --compile tests/runner/typed_source_origins.panack build/probes/typed-source-origins.bc
node tests/typed_source_origins.cjs build/probes/typed-source-origins.bc
sh tests/project_source_maps.sh
sh tests/project_stdin.sh
