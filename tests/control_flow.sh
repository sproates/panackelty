#!/bin/sh
set -eu
work=$(mktemp -d build/control-flow-cache.XXXXXX)
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
compiler=${PANACK_TEST_COMPILER:-bootstrap/compiler-v10.bc}
export PANACKELTY_STDLIB_PATH="$PWD/src/stdlib"
mkdir "$work/project" "$work/cache"
chmod 700 "$work/cache"
cp tests/functional/cases/control_flow_exit/main.panack "$work/project/main.panack"
cp tests/functional/cases/control_flow_exit/wrapper.panack "$work/project/wrapper.panack"
case "$compiler" in
    /*) export PANACKELTY_COMPILER_PATH="$compiler" ;;
    *) export PANACKELTY_COMPILER_PATH="$PWD/$compiler" ;;
esac
export PANACKELTY_VM_PATH="$PWD/panack-vm"
export PANACKELTY_COMPILE_CACHE_DIR="$PWD/$work/cache" PANACKELTY_COMPILE_CACHE_TRACE=1
export PANACKELTY_COMPILE_CODE_CACHE=1
compile() {
    ./panack-vm run "$compiler" --local-compile-cache compile "$work/project/main.panack" -o "$work/$1.bc" > "$work/$1.out" 2> "$work/$1.err"
}
compile cold
compile warm
cmp "$work/cold.bc" "$work/warm.bc"
grep -q 'compile cache: hit' "$work/warm.err"
printf '\n// Recheck the caller against cached wrapper completion evidence.\n' >> "$work/project/main.panack"
compile caller
./panack-vm run "$work/caller.bc" > "$work/executed"
cmp tests/functional/cases/control_flow_exit/expected.stdout "$work/executed"
grep -q 'compile cache: typed function hits ' "$work/caller.err"
if grep -q 'compile cache: typed function hits 0' "$work/caller.err"; then
    echo 'Completion test did not reuse code modules' >&2
    exit 1
fi
cat > "$work/project/wrapper.panack" <<'SOURCE'
pub async stop(status: Nat): Unit { () }
SOURCE
if compile returning; then
    echo 'Returning wrapper incorrectly retained non-returning completion proof' >&2
    exit 1
fi
grep -q 'Result recovery' "$work/returning.err"
printf '%s\n' 'Completion proof survives cached imports and is invalidated by wrapper changes: ok'
