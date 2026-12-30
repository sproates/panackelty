#!/bin/sh
set -eu
make compiler package-tool
sh tests/workflow_yaml.sh
sh tests/run_probe.sh tests/runner/diagnostic_style.panack
mkdir -p build/diagnostic-colours
for suite in cli_diagnostic_display cli_explanations; do
  sh tests/run_probe.sh --compile "tests/functional/cases/$suite/main.panack" "build/diagnostic-colours/$suite.bc"
done
sh tests/diagnostic_colours.sh
