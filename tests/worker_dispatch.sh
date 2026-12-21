#!/bin/sh
set -eu
# Check the complete nested acceptance environment before compiling any fixture.
for utility in curl ps pgrep; do
    command -v "$utility" >/dev/null || { printf 'worker/crawl acceptance requires %s on PATH\n' "$utility" >&2; exit 1; }
done
work=$(mktemp -d tests/worker-dispatch.XXXXXX)
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
panack() {
    if [ -n "${PANACK_TEST_COMPILER:-}" ]; then
        PANACKELTY_STDLIB_PATH="$PWD/src/stdlib" ./panack-vm run "$PANACK_TEST_COMPILER" "$@"
    else
        ./bin/panack "$@"
    fi
}
cp tests/fixtures/workers/contextual_dispatch.panack "$work/main.panack"
printf 'food\ndrinks:tea\n' > "$work/expected"
panack check "$work/main.panack" > /dev/null
panack run "$work/main.panack" > "$work/output"
cmp "$work/expected" "$work/output"
panack compile "$work/main.panack" -o "$work/main.bc" > /dev/null
./bin/panack run "$work/main.bc" > "$work/output"
cmp "$work/expected" "$work/output"
sed 's/ProductContext("drinks", "tea")/CatalogueContext("wrong")/' "$work/main.panack" > "$work/wrong.panack"
if panack check "$work/wrong.panack" > "$work/stdout" 2> "$work/stderr"; then
    echo 'wrong route context was accepted' >&2
    exit 1
fi
grep -F 'argument 2 to bind is wrong.panack:CatalogueContext, expected wrong.panack:ProductContext' "$work/stderr" > /dev/null || { cat "$work/stderr" >&2; exit 1; }
# The native adapter must use the same saved artifact without any source lookup.
rm "$work/main.panack" "$work/wrong.panack"
"${PANACK_NATIVE_MODULE_TEST:-build/vm/test_modules}" worker-dispatch "$work/main.bc" > "$work/output"
printf 'compiled contextual worker dispatch: ok\n' > "$work/expected-native"
cmp "$work/expected-native" "$work/output"
printf 'contextual worker source, bytecode and native admission: ok\n'

sh tests/profile_command.sh functional/crawl-worker-http sh tests/crawl_worker_http.sh

sh tests/profile_command.sh functional/crawl-frontier sh tests/crawl_frontier.sh

sh tests/profile_command.sh functional/crawl-batch sh tests/crawl_batch.sh

sh tests/profile_command.sh functional/crawl-acceptance sh tests/crawl_acceptance.sh

sh tests/profile_command.sh functional/crawl-lifetime sh tests/crawl_lifetime.sh
