#!/bin/sh
# Test-only launcher: reuse compilation by entry point, optionally time calls.
set -eu
command=${PANACK_VALIDATION_COMMAND:-./bin/panack}
entry=${1-}
kind=source
case "$entry" in
    compile|check|run)
        kind=$entry
        entry=${2-}
        if [ "$entry" = --project ]; then entry=${3-}; fi
        ;;
esac
case "$entry" in *.bc) kind=saved ;; esac

# Each group invocation owns the parent directory. The compiler validates contents,
# imports, descriptors and toolchain identity on every reuse.
if [ -n "${PANACK_VALIDATION_CACHE_ROOT:-}" ] && [ "$kind" != saved ]; then
    key=$(printf '%s\n%s\n' "$PWD" "$entry" | shasum -a 256 | cut -d ' ' -f 1)
    case "$key" in ''|*[!0123456789abcdef]*) echo 'cannot select validation cache entry' >&2; exit 1 ;; esac
    [ "${#key}" = 64 ] || { echo 'invalid validation cache entry' >&2; exit 1; }
    PANACKELTY_COMPILE_CACHE_DIR=$PANACK_VALIDATION_CACHE_ROOT/$key
    mkdir -p "$PANACKELTY_COMPILE_CACHE_DIR"
    export PANACKELTY_COMPILE_CACHE_DIR
fi
if [ -z "${PANACK_VALIDATION_CALLS:-}" ]; then exec "$command" "$@"; fi

# Preserve stdin and forward termination to the command, including HTTP peers.
# One file per invocation avoids interleaved records from concurrent suites.
record=$(mktemp "$PANACK_VALIDATION_CALLS/call.XXXXXX")
started=$(date +%s)
child=
forward() {
    trap - HUP INT TERM
    if [ -n "$child" ]; then
        kill -"$1" "$child" 2>/dev/null || :
        wait "$child" 2>/dev/null || :
    fi
    rm -f "$record"
    exit "$2"
}
trap 'forward HUP 129' HUP
trap 'forward INT 130' INT
trap 'forward TERM 143' TERM
exec 7<&0
"$command" "$@" <&7 7<&- &
child=$!
status=0
wait "$child" || status=$?
child=
exec 7<&-
finished=$(date +%s)
printf '%s\t%s\t%s\t%s\n' "$kind" "$((finished - started))" "$status" "$entry" > "$record"
exit "$status"
