#!/bin/sh
# Real HTTP in source-authored typed routes under an explicit native owner grant.
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "$PWD/build/crawl-worker.XXXXXX")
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
native=${PANACK_NATIVE_MODULE_TEST:-build/vm/test_modules}
ports=${PANACK_HTTP_CLIENT:-build/vm/http_client}
project=tests/fixtures/crawl_worker/panack.json
"$panack" compile --project "$project" -o "$work/routes.bc" > /dev/null
"$panack" compile --project tests/fixtures/html_live/panack.json -o "$work/server.bc" > /dev/null
"$vm" check "$work/routes.bc" > /dev/null
"$vm" check "$work/server.bc" > /dev/null
port=$("$ports" port)
"$panack" run "$work/server.bc" "$port" > "$work/server.out" 2> "$work/server.err" &
peer=$!
ready=false
for attempt in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
  if curl --silent --fail --max-time 1 "http://127.0.0.1:$port/ready" > "$work/ready"; then ready=true; break; fi
  kill -0 "$peer" 2>/dev/null || { cat "$work/server.err"; exit 1; }
  sleep 0.05
done
[ "$ready" = true ] || { cat "$work/server.err"; exit 1; }
grep -qx ready "$work/ready"
printf 'listing:Shop\ndetail:7:Shop\n' > "$work/expected"
"$panack" run --project "$project" "http://127.0.0.1:$port/page" > "$work/source.out"
cmp "$work/expected" "$work/source.out"
"$panack" run "$work/routes.bc" "http://127.0.0.1:$port/page" > "$work/saved.out"
cmp "$work/source.out" "$work/saved.out"
"$native" worker-http "$work/routes.bc" "http://127.0.0.1:$port" "$work/server.out"
mkdir -p "$work/wrong/src"
cp "$project" "$work/wrong/panack.json"
cp tests/fixtures/crawl_worker/panack.lock.json "$work/wrong/panack.lock.json"
sed 's/Detail(url, 7)/Listing(url, "wrong")/' tests/fixtures/crawl_worker/src/main.panack > "$work/wrong/src/main.panack"
if "$panack" compile --project "$work/wrong/panack.json" -o "$work/wrong.bc" > "$work/wrong.out" 2> "$work/wrong.err"; then
  echo 'wrong crawl route context was accepted' >&2
  exit 1
fi
grep -F 'argument 2 to bind' "$work/wrong.err" > /dev/null || { cat "$work/wrong.err"; exit 1; }
test ! -e "$work/wrong.bc"
sed -e 's/sink_ok(item: Item)/sink_ok(item: Listing)/' -e 's/sink_finish():/sink_finish(unexpected: Str):/' tests/fixtures/crawl_worker/src/main.panack > "$work/wrong/src/main.panack"
if "$panack" compile --project "$work/wrong/panack.json" -o "$work/sink-wrong.bc" > "$work/sink-wrong.out" 2> "$work/sink-wrong.err"; then
  echo 'wrong crawl sink signatures were accepted' >&2
  exit 1
fi
grep -F 'argument 3 to run' "$work/sink-wrong.err" > /dev/null || { cat "$work/sink-wrong.err"; exit 1; }
grep -F 'argument 4 to run' "$work/sink-wrong.err" > /dev/null || { cat "$work/sink-wrong.err"; exit 1; }
test ! -e "$work/sink-wrong.bc"
printf '%s\n' 'Crawl HTTP authoring gate: source/saved routes, wrong-context rejection and native ownership passed.'
