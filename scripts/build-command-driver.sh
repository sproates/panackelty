#!/bin/sh
# Package the maintained CLI body as a function-only library.
set -eu
[ "$#" -eq 2 ] || { echo 'expected launcher source and output' >&2; exit 2; }
source=$1; output=$2
# Fail instead of emitting a driver if the launcher entry contract changes.
[ "$(grep -c '^launcher="\$0"$' "$source")" -eq 1 ] || { echo 'unrecognised launcher entry' >&2; exit 1; }
{
    printf '%s\n' '# Internal command functions; direct shell execution does nothing.' \
      'application_call() ( application_main "$@"; )' \
      'application_execute() { application_main "$@"; exit $?; }' \
      'command_driver() {' 'launcher_input=$1; shift'
    sed '1d; s/^launcher="\$0"$/launcher="$launcher_input"/; s/exec sh "\$applications"/application_execute "$driver_context" "$driver_generation" "$driver_library"/g; s/sh "\$applications"/application_call "$driver_context" "$driver_generation" "$driver_library"/g' "$source"
    printf '\n}\n'
} > "$output"
chmod 600 "$output"
