#!/bin/sh
set -eu
root=$(pwd -P)
watchdog=${PANACK_COMPILER_WATCHDOG_BINARY:-$root/build/vm/compiler-watchdog}
observer=${PANACK_COMPILER_WATCHDOG_VM:-$root/build/vm/compiler-observer-vm}
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-watchdog-contracts.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
PANACKELTY_BOOTSTRAP_ROOT=$root
PANACKELTY_STDLIB_PATH=$root/src/stdlib
export PANACKELTY_BOOTSTRAP_ROOT PANACKELTY_STDLIB_PATH
"$watchdog" --self-test
expect() {
    wanted=$1
    shift
    status=0
    "$@" > "$work/out" 2> "$work/err" || status=$?
    if [ "$status" != "$wanted" ]; then
        cat "$work/out" "$work/err" >&2
        echo "watchdog contract expected status $wanted, got $status" >&2
        exit 1
    fi
}
# Exercise the release fixture wrapper with each profile, capturing the exact
# deadline it passes to supervision. The real stall tests below use short clocks.
cat > "$work/read-budget" <<'SH'
#!/bin/sh
printf '%s\n' "$1"
SH
chmod +x "$work/read-budget"
for profile in ordinary sanitizer; do
    actual=$(PANACK_COMPILER_WATCHDOG_PROFILE=$profile PANACK_COMPILER_WATCHDOG_BINARY="$work/read-budget" PANACK_COMPILER_WATCHDOG_DIR="$work/profile" sh tests/compiler_watchdog/run.sh run probe)
    case "$profile:$actual" in ordinary:90|sanitizer:120) ;; *) echo "unexpected watchdog budget $profile:$actual" >&2; exit 1 ;; esac
done
mkdir "$work/healthy"
expect 0 "$watchdog" 0.5 "$work/healthy" "$watchdog" --test-child healthy
for mode in heartbeats silent partial missing; do
    mkdir "$work/$mode"
    expect 124 "$watchdog" 0.5 "$work/$mode" "$watchdog" --test-child "$mode"
    case "$mode" in
        heartbeats) grep -q 'stuck.panack::loop' "$work/err" ;;
        silent) grep -q 'startup or between stages' "$work/err"
            grep -q 'child_status=137' "$work/$mode"/run.*/result.txt ;;
        partial) grep -q 'partial progress record' "$work/err" ;;
        missing) grep -q 'without complete progress' "$work/err" ;;
    esac
done
echo 'PASS compiler watchdog process supervision'
mkdir "$work/launch-failure"
expect 125 "$watchdog" 2 "$work/launch-failure" /missing/panack-observer
grep -q 'execute observed compiler' "$work/err"
grep -q 'Evidence:' "$work/err"
source=tests/functional/cases/hello_world/main.panack
for phase in check_module_signatures check_module_guards_indexed check_module_effects_indexed check_module_bodies_explained_indexed check_module_bodies_explained bind_body_block bind_body_block_expected compile_typed_modules_mode compile_program serialize_bytecode; do
    # Only the compatibility writer visits the legacy checker and serializer.
    case "$phase" in
        check_module_bodies_explained*|compile_program|serialize_bytecode) export PANACKELTY_EXPERIMENTAL_TYPED=0 ;;
        *) unset PANACKELTY_EXPERIMENTAL_TYPED ;;
    esac
    mkdir "$work/$phase"
    if [ "$phase" = bind_body_block ] || [ "$phase" = bind_body_block_expected ]; then
        expect 124 env PANACK_COMPILER_STALL="$phase" PANACK_COMPILER_STALL_FUNCTION=main \
            "$watchdog" 2 "$work/$phase" "$observer" run bootstrap/compiler-v10.bc run "$source"
        grep -q 'main.panack::main' "$work/err"
    else
        expect 124 env PANACK_COMPILER_STALL="$phase" \
            "$watchdog" 2 "$work/$phase" "$observer" run bootstrap/compiler-v10.bc run "$source"
        grep -q "${phase%_indexed}" "$work/err"
    fi
    case "$phase" in check_module_signatures|check_module_guards*|check_module_bodies*) grep -q 'Module: .*\.panack' "$work/err" ;; esac
    grep -q 'Compiler evidence:' "$work/err"
done
unset PANACKELTY_EXPERIMENTAL_TYPED
mkdir "$work/typed-body"
expect 124 env PANACK_COMPILER_STALL=check_typed_module_bodies_indexed \
    "$watchdog" 2 "$work/typed-body" "$observer" run bootstrap/compiler-v10.bc run "$source"
grep -q 'check_typed_module_bodies' "$work/err"
grep -q 'Module: .*\.panack' "$work/err"
mkdir "$work/recovery"
expect 0 "$watchdog" 90 "$work/recovery" "$observer" run bootstrap/compiler-v10.bc run "$source"
cmp tests/functional/cases/hello_world/expected.stdout "$work/out"
test ! -s "$work/err"
echo 'PASS compiler watchdog real phase stalls and recovery'
cat > "$work/interpolation.panack" <<'SOURCE'
main(): Void { print("${[1,2].len()}") }
SOURCE
mkdir "$work/interpolation"
expect 0 env PANACKELTY_BOOTSTRAP_ROOT="$work" "$watchdog" 90 "$work/interpolation" "$observer" run bootstrap/compiler-v10.bc run "$work/interpolation.panack"
printf '2\n' > "$work/expected"
cmp "$work/expected" "$work/out"
test ! -s "$work/err"
echo 'PASS compiler watchdog nested interpolation lexer'
