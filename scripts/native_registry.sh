#!/bin/sh
# The checked-in include lets the initial VM build precede this seed-built tool.
set -eu
mode=${1:---check}
case "$mode" in --check|--write) ;; *) echo 'usage: native_registry.sh [--check|--write]' >&2; exit 2 ;; esac
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$root"
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-native-registry.XXXXXX")
pending=
trap 'if [ -n "$pending" ]; then rm -f "$pending"; fi; rm -r "$work"' EXIT HUP INT TERM
export PANACKELTY_BOOTSTRAP_ROOT="$root" PANACKELTY_STDLIB_PATH="$root/src/stdlib"
seed=${SEED_COMPILER:-bootstrap/compiler-v10.bc}
./panack-vm run "$seed" compile src/compiler/native_registry.panack -o "$work/emitter.bc" > "$work/compile.log"
./panack-vm run "$work/emitter.bc" > "$work/native_registry.inc"
if [ "$mode" = --write ]; then
    # The complete, validated output is on disk before replacing the include.
    pending=$(mktemp src/vm/native_registry.inc.XXXXXX)
    cp "$work/native_registry.inc" "$pending"
    chmod 644 "$pending"
    mv "$pending" src/vm/native_registry.inc
    pending=
elif ! cmp -s "$work/native_registry.inc" src/vm/native_registry.inc; then
    echo 'native registry is stale; run make native-registry-write' >&2
    diff -u src/vm/native_registry.inc "$work/native_registry.inc" >&2 || :
    exit 1
fi
