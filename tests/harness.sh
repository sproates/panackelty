#!/bin/sh
# Native development harness contracts.
set -eu
root=$(pwd -P)
workspace=$(mktemp -d "${TMPDIR:-/tmp}/panack-harness-command.XXXXXX")
trap 'rm -rf "$workspace"' 0
trap 'exit 1' HUP INT TERM
HARNESS_COMMAND=$workspace/command.bc
export HARNESS_COMMAND
sh tests/profile_command.sh harness/supervisor-build ./bin/panack compile tests/runner/harness_command.panack -o "$HARNESS_COMMAND"
case "${1:-all}" in
    all) groups='layout installer release validation probes compiler_shared compilation_cache typed_writer bootstrap runner distribution' ;;
    compiler) groups='installer probes compiler_shared compilation_cache typed_writer bootstrap runner' ;;
    compilation-cache) groups=compilation_cache ;;
    *) echo 'usage: sh tests/harness.sh [all|compiler|compilation-cache]' >&2; exit 1 ;;
esac
for group in $groups; do
    sh tests/profile_command.sh "harness/$group" sh "$root/tests/unit/harness/$group.sh"
done
if [ "${1:-all}" != compilation-cache ]; then
    sh tests/profile_command.sh harness/macos_installer sh "$root/tests/macos_installer.sh"
fi
