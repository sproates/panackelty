#!/bin/sh
# One disposable cache namespace and a bounded Make worker pool per invocation.
set -eu
case "${1-}" in all|documents|recovery|workers) ;; *) echo 'expected all, documents, recovery or workers' >&2; exit 2 ;; esac
[ "$#" = 1 ] || exit 2
case "$1" in
    all|workers)
        for utility in curl ps pgrep; do
            command -v "$utility" >/dev/null || { printf 'worker/crawl acceptance requires %s on PATH\n' "$utility" >&2; exit 1; }
        done ;;
esac
jobs=${RUNTIME_VALIDATION_JOBS:-2}
case "$jobs" in 1|2|3|4) ;; *) echo 'RUNTIME_VALIDATION_JOBS must be 1, 2, 3 or 4' >&2; exit 2 ;; esac
# TMPDIR may itself be inside a source checkout. /tmp keeps this disposable
# cache outside projects, where the compiler's reuse policy permits it.
work=$(mktemp -d /tmp/panack-runtime-validation.XXXXXX)
trap 'rm -rf "$work"' 0
child=
stop() {
    trap - HUP INT TERM
    if [ -n "$child" ]; then
        kill -TERM "$child" 2>/dev/null || :
        wait "$child" 2>/dev/null || :
    fi
    exit 1
}
trap stop HUP INT TERM
mkdir -m 700 "$work/cache" "$work/logs"
PANACK_VALIDATION_LOGS=$work/logs
PANACK_VALIDATION_COMMAND=${PANACK_BIN:-$PWD/bin/panack}
PANACK_BIN=$PWD/tests/validation_panack.sh
export PANACK_BIN PANACK_VALIDATION_COMMAND PANACK_VALIDATION_LOGS
case "${RUNTIME_VALIDATION_REUSE:-1}" in
    1) PANACK_VALIDATION_CACHE_ROOT=$work/cache; export PANACK_VALIDATION_CACHE_ROOT ;;
    0) unset PANACK_VALIDATION_CACHE_ROOT ;;
    *) echo 'RUNTIME_VALIDATION_REUSE must be 0 or 1' >&2; exit 2 ;;
esac
# Keep going after a failed leaf so every independent assertion group produces
# evidence. Make still returns failure, and no subsequent functional phase runs.
make --no-print-directory -f tests/validation_groups.mk -j"$jobs" -k "$1" &
child=$!
status=0
wait "$child" || status=$?
child=
exit "$status"
