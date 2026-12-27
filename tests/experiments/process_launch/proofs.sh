#!/bin/sh
# Bounded reproduction: every failed trial remains a failure, never a retry pass.
set -eu
mkdir -p build/process-launch
PANACK_PROCESS_LAUNCH_TRACE="$PWD/build/process-launch/proofs.trace"
export PANACK_PROCESS_LAUNCH_TRACE
: > "$PANACK_PROCESS_LAUNCH_TRACE"
{
    git rev-parse HEAD
    uname -a
    printf 'runner_image=%s\nrunner_image_version=%s\n' "${ImageOS:-local}" "${ImageVersion:-unknown}"
} > build/process-launch/environment.txt
status=0
for trial in 1 2 3; do
    if ./bin/panack run tests/runner/main.panack --case cli_explanations_proofs > "build/process-launch/proofs-$trial.log" 2>&1; then
        echo "PASS compiler explanation source/compile/saved trial $trial"
    else
        status=1
        echo "FAIL compiler explanation source/compile/saved trial $trial"
        cat "build/process-launch/proofs-$trial.log"
    fi
done
cat "$PANACK_PROCESS_LAUNCH_TRACE"
exit "$status"
