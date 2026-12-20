#!/bin/sh
set -eu
work=$(mktemp -d tests/async-stdlib.XXXXXX)
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
panack() {
    if [ -n "${PANACK_TEST_COMPILER:-}" ]; then
        PANACKELTY_STDLIB_PATH="$PWD/src/stdlib" ./panack-vm run "$PANACK_TEST_COMPILER" "$@"
    else
        ./bin/panack "$@"
    fi
}
cp tests/fixtures/stdlib/async_stdlib.panack "$work/main.panack"
export PANACK_ASYNC_VALUE=ready PANACK_ASYNC_EMPTY=
unset PANACK_ASYNC_MISSING
printf 'async stdlib: ok\n' > "$work/expected"
panack check "$work/main.panack" > /dev/null
panack run "$work/main.panack" > "$work/output"
cmp "$work/expected" "$work/output"
panack compile "$work/main.panack" -o "$work/main.bc" > /dev/null
./bin/panack run "$work/main.bc" > "$work/output"
cmp "$work/expected" "$work/output"
cat > "$work/ordinary.panack" <<'SOURCE'
import stdlib/time as time
import stdlib/host as host
main(): Unit {
  first = time.sleep(time.nanoseconds(0))
  second = host.sleep(time.nanoseconds(0))
  checked = [0][if first == Ok(()) && second == Ok(()) { 0 } else { 1 }]
  ()
}
SOURCE
panack run "$work/ordinary.panack" > "$work/output"
test ! -s "$work/output"
panack compile "$work/ordinary.panack" -o "$work/ordinary.bc" > /dev/null
./bin/panack run "$work/ordinary.bc" > "$work/output"
test ! -s "$work/output"
reject() {
    source=$1
    expected=$2
    printf '%s\n' "$source" > "$work/invalid.panack"
    if panack check "$work/invalid.panack" > "$work/stdout" 2> "$work/stderr"; then
        echo "unexpectedly accepted: $source" >&2
        exit 1
    fi
    grep -F "$expected" "$work/stderr" > /dev/null || { cat "$work/stderr" >&2; exit 1; }
}
reject 'import stdlib/time/async as time
async main(): Unit { reading = time.now(); () }' 'async call requires await'
reject 'import stdlib/time/async as time
pure main(): Unit { reading = await time.now(); () }' 'pure function cannot call impure'
reject 'import stdlib/time/async as time
main(): Unit { reading = await time.now(); () }' 'await'
reject 'import stdlib/time as time
async main(): Unit { reading = time.now(); () }' 'import stdlib/time/async and await this call'
reject 'import stdlib/environment as environment
async main(): Unit { value = environment.get("HOME"); () }' 'import stdlib/environment/async and await this call'
reject 'import stdlib/environment/async as environment
async main(): Unit { value = await environment.get(42); () }' 'Str'
reject 'import stdlib/environment/async as environment
pure main(): Unit { value = await environment.get("HOME"); () }' 'pure function cannot call impure'
reject 'async main(): Unit { value = await instant_now_async(); () }' 'removed global primitive'
reject 'async main(): Unit { value = await environment_lookup_async("HOME"); () }' 'removed global primitive'
reject 'import stdlib/time/async as time
async main(): Unit { value = await time.now(1); () }' 'arguments'
reject 'import stdlib/time/async as time
async main(): Unit { value = await time.seconds(1); () }' 'await requires an async call'
reject 'import stdlib/time/async as time
async main(): Unit { value = time.sleep(time.seconds(1)); () }' 'async call requires await'
reject 'import stdlib/time/async as time
pure main(): Unit { value = await time.sleep(time.seconds(1)); () }' 'pure function cannot call impure'
reject 'import stdlib/time/async as time
async main(): Unit { value = await time.sleep(1); () }' 'Duration'
reject 'async main(): Unit { value = await host_sleep_async(1); () }' 'removed global primitive'
printf '%s\n' 'Async stdlib paths, source/bytecode execution, and effect diagnostics: ok'

# Complete filesystem/process consumer, including its pure matching fixture.
sh tests/profile_command.sh functional/developer-tools sh tests/developer_tools.sh
sh tests/profile_command.sh functional/language-guides sh tests/language_guides.sh
