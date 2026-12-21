#!/bin/sh
set -eu
suite=$1
shift
if [ "$#" = 0 ]; then set -- sh "tests/$suite.sh"; fi
# This suite samples the actual VM PID. Timing individual invocations would add
# a supervisor process and change the process tree under observation.
if [ "$suite" = crawl_lifetime ]; then unset PANACK_VALIDATION_CALLS; fi
label=$(printf '%s' "$suite" | tr '_' '-')
printf 'Starting validation: %s\n' "$label"
status=0
sh tests/profile_command.sh "functional/$label" "$@" \
    > "$PANACK_VALIDATION_LOGS/$suite.out" 2> "$PANACK_VALIDATION_LOGS/$suite.err" || status=$?
cat "$PANACK_VALIDATION_LOGS/$suite.out"
cat "$PANACK_VALIDATION_LOGS/$suite.err" >&2
printf 'Finished validation: %s (status %s)\n' "$label" "$status"
exit "$status"
