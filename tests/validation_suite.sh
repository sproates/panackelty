#!/bin/sh
set -eu
suite=$1
label=$(printf '%s' "$suite" | tr '_' '-')
printf 'Starting validation: %s\n' "$label"
status=0
sh tests/profile_command.sh "functional/$label" sh "tests/$suite.sh" \
    > "$PANACK_VALIDATION_LOGS/$suite.out" 2> "$PANACK_VALIDATION_LOGS/$suite.err" || status=$?
cat "$PANACK_VALIDATION_LOGS/$suite.out"
cat "$PANACK_VALIDATION_LOGS/$suite.err" >&2
printf 'Finished validation: %s (status %s)\n' "$label" "$status"
exit "$status"
