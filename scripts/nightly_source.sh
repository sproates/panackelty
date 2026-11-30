#!/bin/sh
# Source agreement is mandatory evidence, independent of workload reporting.
set -eu
mode=${1-}
expected=${2-}
case "$expected" in ''|*[!0123456789abcdef]*) echo 'Missing or invalid nightly source revision' >&2; exit 1 ;; esac
[ "${#expected}" -eq 40 ] || { echo 'Invalid nightly source revision length' >&2; exit 1; }
case "$mode" in
    verify)
        actual=$(git rev-parse --verify HEAD^{commit})
        [ "$actual" = "$expected" ] || { echo "Nightly source mismatch: expected $expected, found $actual" >&2; exit 1; }
        printf 'sha=%s\n' "$actual"
        ;;
    aggregate)
        [ "${3-}" = success ] && [ "${4-}" = success ] && [ "${5-}" = success ] || {
            echo 'Nightly acceptance requires resolution and every source-checked matrix lane to pass' >&2
            exit 1
        }
        printf 'All nightly lanes validated source %s\n' "$expected"
        ;;
    *) echo 'Expected verify or aggregate' >&2; exit 2 ;;
esac
