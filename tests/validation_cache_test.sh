#!/bin/sh
# Exercise the real compiler through the test launcher, including invalidation.
set -eu
work=$(mktemp -d /tmp/panack-validation-cache-test.XXXXXX)
cleanup() {
    status=$?
    if [ "$status" != 0 ]; then cat "$work/out" "$work/error" >&2 2>/dev/null || :; fi
    rm -rf "$work"
    exit "$status"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/cache" "$work/source"
export PANACK_VALIDATION_CACHE_ROOT="$work/cache" PANACKELTY_COMPILE_CACHE_TRACE=1
unset PANACKELTY_BOOTSTRAP_ROOT
unset PANACK_VALIDATION_CALLS PANACK_VALIDATION_COMMAND
panack=$PWD/tests/validation_panack.sh
printf 'pub pure value(): Nat { 1 }\n' > "$work/source/value.panack"
printf 'import "value.panack" as value\nmain(): Void { print(value.value()) }\n' > "$work/source/one.panack"
printf 'main(): Void { print(2) }\n' > "$work/source/two.panack"
"$panack" compile "$work/source/one.panack" -o "$work/one.bc" > "$work/out" 2> "$work/error"
grep -qx 'compile cache: stored' "$work/error"
"$panack" compile "$work/source/two.panack" -o "$work/two.bc" > "$work/out" 2> "$work/error"
"$panack" "$work/source/one.panack" > "$work/out" 2> "$work/error"
grep -qx '1' "$work/out"
grep -qx 'compile cache: source inputs hit' "$work/error"
printf 'pub pure value(): Nat { 3 }\n' > "$work/source/value.panack"
"$panack" "$work/source/one.panack" > "$work/out" 2> "$work/error"
grep -qx '3' "$work/out"
if grep -qx 'compile cache: source inputs hit' "$work/error"; then exit 1; fi
printf 'pub pure value(): Nat { "wrong" }\n' > "$work/source/value.panack"
if "$panack" "$work/source/one.panack" > "$work/out" 2> "$work/error"; then
    echo 'invalid edited source borrowed cached output' >&2; exit 1
fi
test ! -s "$work/out"
printf '%s\n' 'Validation cache: alternating entries reuse compilation; dependency edits and invalid source remain observable.'
