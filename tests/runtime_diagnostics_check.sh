#!/bin/sh
# Targeted channel/coordinator acceptance; no full compiler or runtime suite.
set -eu
make -j2 runtime-diagnostics-native-check package-tool
sh tests/run_probe.sh --compile src/compiler/main.panack build/project-map-compiler.bc
export PANACK_TEST_COMPILER="$PWD/build/project-map-compiler.bc"
sh tests/run_probe.sh tests/runner/runtime_failure_reports.panack
sh tests/runtime_diagnostics.sh
sh tests/protected_entry.sh
sh tests/native_headers.sh
make -j2 BUILD_DIR=build/diagnostic-sanitize CFLAGS='-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined' LDFLAGS='-fsanitize=address,undefined' build/diagnostic-sanitize/vm/test_failure_report build/diagnostic-sanitize/vm/test_failure_runner application-runner
UBSAN_OPTIONS=halt_on_error=1 build/diagnostic-sanitize/vm/test_failure_report
UBSAN_OPTIONS=halt_on_error=1 sh tests/runtime_diagnostics_native.sh "$PWD/build/diagnostic-sanitize/vm/test_failure_runner"
UBSAN_OPTIONS=halt_on_error=1 RUNTIME_DIAGNOSTICS_RUNNER="$PWD/build/diagnostic-sanitize/tools/application-runner" sh tests/runtime_diagnostics.sh
