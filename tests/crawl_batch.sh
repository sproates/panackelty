#!/bin/sh
# Concurrent HTTP rendezvous, source/saved behaviour and native owned teardown.
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "$PWD/build/crawl-batch.XXXXXX")
peer=
cleanup() {
  if [ -n "$peer" ]; then kill "$peer" 2>/dev/null || :; wait "$peer" 2>/dev/null || :; fi
  rm -r "$work"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/cache"
PANACKELTY_COMPILE_CACHE_DIR=$work/cache
export PANACKELTY_COMPILE_CACHE_DIR
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
ports=${PANACK_HTTP_CLIENT:-build/vm/http_client}
project=tests/fixtures/crawl_batch/panack.json
"$panack" compile --project tests/fixtures/html_live/panack.json -o "$work/server.bc" > /dev/null
"$panack" compile --project "$project" -o "$work/contracts.bc" > /dev/null
"$vm" check "$work/contracts.bc" > /dev/null
closed_port=$("$ports" port)
port=$("$ports" port)
while [ "$closed_port" = "$port" ]; do closed_port=$("$ports" port); done
"$panack" run "$work/server.bc" "$port" > "$work/server.out" 2> "$work/server.err" &
peer=$!
ready=false
for attempt in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
  if curl --silent --fail --max-time 1 "http://127.0.0.1:$port/ready" > "$work/ready"; then ready=true; break; fi
  kill -0 "$peer" 2>/dev/null || { cat "$work/server.err"; exit 1; }
  sleep 0.05
done
[ "$ready" = true ] || { cat "$work/server.err"; exit 1; }
printf 'concurrent batch contracts passed\n' > "$work/expected"
"$panack" run --project "$project" "http://127.0.0.1:$port" "http://127.0.0.1:$closed_port" > "$work/source"
"$panack" run "$work/contracts.bc" "http://127.0.0.1:$port" "http://127.0.0.1:$closed_port" > "$work/saved"
cmp "$work/expected" "$work/source"
cmp "$work/source" "$work/saved"
"${PANACK_BATCH_NATIVE:-${PANACK_NATIVE_MODULE_TEST:-build/vm/test_modules}}" crawl-batch "$work/contracts.bc" "http://127.0.0.1:$port" "$work/server.out"
if [ -n "${PANACK_BATCH_EXTRA_NATIVE:-}" ]; then
  "$PANACK_BATCH_EXTRA_NATIVE" crawl-batch "$work/contracts.bc" "http://127.0.0.1:$port" "$work/server.out"
fi
example=examples/html/crawl_catalogue/panack.json
"$panack" compile --project "$example" -o "$work/catalogue.bc" > /dev/null
"$vm" check "$work/catalogue.bc" > /dev/null
"$panack" run --project "$example" "http://127.0.0.1:$port/catalogue" > "$work/catalogue.source"
"$panack" run "$work/catalogue.bc" "http://127.0.0.1:$port/catalogue" > "$work/catalogue.saved"
printf 'catalogue: Milk | £2\ncatalogue: Tea | £3\nproducts=2 duplicates=1 admitted=3 pending=0 skipped=0\n' > "$work/catalogue.expected"
LC_ALL=C sort "$work/catalogue.expected" > "$work/catalogue.expected.sorted"
LC_ALL=C sort "$work/catalogue.source" > "$work/catalogue.source.sorted"
LC_ALL=C sort "$work/catalogue.saved" > "$work/catalogue.saved.sorted"
cmp "$work/catalogue.expected.sorted" "$work/catalogue.source.sorted"
cmp "$work/catalogue.source.sorted" "$work/catalogue.saved.sorted"
"$panack" run --project "$example" "http://127.0.0.1:$port/catalogue-redirect" > "$work/redirect.source"
"$panack" run "$work/catalogue.bc" "http://127.0.0.1:$port/catalogue-redirect" > "$work/redirect.saved"
LC_ALL=C sort "$work/redirect.source" > "$work/redirect.source.sorted"
LC_ALL=C sort "$work/redirect.saved" > "$work/redirect.saved.sorted"
cmp "$work/catalogue.expected.sorted" "$work/redirect.source.sorted"
cmp "$work/redirect.source.sorted" "$work/redirect.saved.sorted"
"$panack" run --project "$example" "http://127.0.0.1:$port/catalogue-cross" "http://localhost:$port" > "$work/cross.source"
"$panack" run "$work/catalogue.bc" "http://127.0.0.1:$port/catalogue-cross" "http://localhost:$port" > "$work/cross.saved"
LC_ALL=C sort "$work/cross.source" > "$work/cross.source.sorted"
LC_ALL=C sort "$work/cross.saved" > "$work/cross.saved.sorted"
cmp "$work/catalogue.expected.sorted" "$work/cross.source.sorted"
cmp "$work/cross.source.sorted" "$work/cross.saved.sorted"
"$panack" run --project "$example" "http://127.0.0.1:$port/catalogue-cross" > "$work/excluded.source"
"$panack" run "$work/catalogue.bc" "http://127.0.0.1:$port/catalogue-cross" > "$work/excluded.saved"
printf 'catalogue: Tea | £3\nproducts=1 duplicates=0 admitted=2 pending=0 skipped=2\n' > "$work/excluded.expected"
LC_ALL=C sort "$work/excluded.source" > "$work/excluded.source.sorted"
LC_ALL=C sort "$work/excluded.saved" > "$work/excluded.saved.sorted"
cmp "$work/excluded.expected" "$work/excluded.source.sorted"
cmp "$work/excluded.source.sorted" "$work/excluded.saved.sorted"
mkdir -p "$work/wrong/src"
cp "$project" "$work/wrong/panack.json"
cp tests/fixtures/crawl_batch/panack.lock.json "$work/wrong/panack.lock.json"
cp tests/fixtures/crawl_batch/src/routes.panack "$work/wrong/src/routes.panack"
cp tests/fixtures/crawl_batch/src/scopes.panack "$work/wrong/src/scopes.panack"
cp tests/fixtures/crawl_batch/src/captures.panack "$work/wrong/src/captures.panack"
sed -e 's/async discard(item: Nat)/async discard(item: Str)/' -e 's/async finish():/async finish(unexpected: Str):/' tests/fixtures/crawl_batch/src/main.panack > "$work/wrong/src/main.panack"
if "$panack" compile --project "$work/wrong/panack.json" -o "$work/wrong.bc" > "$work/wrong.out" 2> "$work/wrong.err"; then
  echo 'wrong batch sink signature accepted' >&2
  exit 1
fi
grep -F 'argument 3 to batch' "$work/wrong.err" > /dev/null || { cat "$work/wrong.err"; exit 1; }
grep -F 'argument 4 to batch' "$work/wrong.err" > /dev/null || { cat "$work/wrong.err"; exit 1; }
test ! -e "$work/wrong.bc"
cp tests/fixtures/crawl_batch/src/main.panack "$work/wrong/src/main.panack"
sed 's/Listing("food")/Detail("food",0)/' tests/fixtures/crawl_batch/src/routes.panack > "$work/wrong/src/routes.panack"
if "$panack" compile --project "$work/wrong/panack.json" -o "$work/context.bc" > "$work/context.out" 2> "$work/context.err"; then
  echo 'wrong route context accepted' >&2
  exit 1
fi
grep -F 'argument 4 to submit' "$work/context.err" > /dev/null || { cat "$work/context.err"; exit 1; }
test ! -e "$work/context.bc"
printf 'Concurrent crawl: HTTP rendezvous, serial sinks, finalisation, peer failure and bounds passed.\n'
