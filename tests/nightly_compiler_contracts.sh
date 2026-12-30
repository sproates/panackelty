#!/bin/sh
# Bounded regression route for the 29 December nightly's three failure causes.
set -eu
make native
sh tests/browser_runtime_bundle.sh
sh tests/workflow_yaml.sh
sh tests/unit/harness/compiler_shared.sh
sh tests/run_probe.sh tests/runner/main.panack --case compiler_skeleton
sh tests/run_probe.sh --compile tests/runner/compiler_shared_unit.panack build/compiler-shared-unit.bc
sh tests/run_probe.sh --compile tests/runner/compiler_process_shared_unit.panack build/compiler-process-shared-unit.bc
VALIDATION_JOBS=${VALIDATION_JOBS:-2} sh tests/run_probes.sh \
    tests/runner/compiler_shared_unit.panack::compiler_checker_unit \
    tests/runner/compiler_shared_unit.panack::compiler_instruction_sources_unit \
    tests/runner/compiler_shared_unit.panack::compiler_source_maps_unit \
    tests/runner/compiler_shared_unit.panack::compiler_source_inventory_unit \
    tests/runner/compiler_shared_unit.panack::compiler_coverage_unit \
    tests/runner/compiler_process_shared_unit.panack::compiler_module_bindings_unit \
    tests/runner/compiler_process_shared_unit.panack::compiler_loader_confinement_unit \
    tests/runner/compiler_process_shared_unit.panack::compiler_package_source_limits_unit
