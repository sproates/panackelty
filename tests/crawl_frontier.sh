#!/bin/sh
# URL/frontier contracts and real cyclic multi-page traversal, source and bytecode.
set -eu
PANACKELTY_BOOTSTRAP_ROOT=$PWD
export PANACKELTY_BOOTSTRAP_ROOT
work=$(mktemp -d "$PWD/build/crawl-frontier.XXXXXX")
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
project=tests/fixtures/crawl_frontier/panack.json
example=examples/html/crawl_site/panack.json
"$panack" run --project "$project" > "$work/contracts.source"
"$panack" compile --project "$project" -o "$work/contracts.bc" > /dev/null
"$vm" check "$work/contracts.bc" > /dev/null
"$panack" run "$work/contracts.bc" > "$work/contracts.saved"
printf 'URL and frontier contracts passed\n' > "$work/contracts.expected"
cmp "$work/contracts.expected" "$work/contracts.source"
cmp "$work/contracts.source" "$work/contracts.saved"
"$panack" compile --project tests/fixtures/html_live/panack.json -o "$work/server.bc" > /dev/null
# Keep the example in the compilation cache for its source invocation below.
"$panack" compile --project "$example" -o "$work/site.bc" > /dev/null
"$vm" check "$work/site.bc" > /dev/null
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
printf 'Start\nChapter\nOther\npages=3 duplicates=2 skipped=1 refused=1 pending=0 drained=true\n' > "$work/expected"
"$panack" run --project "$example" "http://127.0.0.1:$port/crawl/start" > "$work/source"
"$panack" run "$work/site.bc" "http://127.0.0.1:$port/crawl/start" > "$work/saved"
LC_ALL=C sort "$work/expected" > "$work/expected.sorted"
LC_ALL=C sort "$work/source" > "$work/source.sorted"
LC_ALL=C sort "$work/saved" > "$work/saved.sorted"
cmp "$work/expected.sorted" "$work/source.sorted"
cmp "$work/source.sorted" "$work/saved.sorted"
printf 'Start\npages=1 duplicates=0 skipped=0 refused=3 pending=1 drained=false\n' > "$work/limited.expected"
status=0
"$panack" run "$work/site.bc" "http://127.0.0.1:$port/crawl/start" 2 1 > "$work/limited" || status=$?
[ "$status" -eq 3 ]
cmp "$work/limited.expected" "$work/limited"
# Rolling dispatch starts the admitted child before the following refusal closes
# the frontier. Already dispatched work settles; no further target is dispatched.
status=0
"$panack" run "$work/site.bc" "http://127.0.0.1:$port/crawl/capacity" 2 4 > "$work/rolling-limited" || status=$?
[ "$status" -eq 3 ]
printf 'Capacity\nOther\npages=2 duplicates=0 skipped=0 refused=1 pending=0 drained=false\n' > "$work/rolling-limited.expected"
LC_ALL=C sort "$work/rolling-limited" > "$work/rolling-limited.sorted"
LC_ALL=C sort "$work/rolling-limited.expected" > "$work/rolling-limited.expected.sorted"
cmp "$work/rolling-limited.expected.sorted" "$work/rolling-limited.sorted"
status=0
"$panack" run "$work/site.bc" "http://127.0.0.1:$port/redirect" > "$work/redirect" 2> "$work/redirect.err" || status=$?
[ "$status" -eq 1 ]
test ! -s "$work/redirect"
grep -F 'page invocation failed' "$work/redirect.err" > /dev/null
status=0
"$panack" run "$work/site.bc" "http://127.0.0.1:$port/crawl/failure" > "$work/partial" 2> "$work/partial.err" || status=$?
[ "$status" -eq 1 ]
printf 'Before failure\n' > "$work/partial.expected"
cmp "$work/partial.expected" "$work/partial"
grep -F 'previously printed titles remain written' "$work/partial.err" > /dev/null
# Resolve exports and transitive dependencies from a relocated tree.
mkdir -p "$work/relocated/packages" "$work/relocated/tests/fixtures"
cp -R packages/http packages/crawl "$work/relocated/packages/"
cp -R tests/fixtures/crawl_frontier "$work/relocated/tests/fixtures/"
"$panack" run --project "$work/relocated/tests/fixtures/crawl_frontier/panack.json" > "$work/relocated.out"
cmp "$work/contracts.expected" "$work/relocated.out"
printf 'Crawl frontier: URL contracts, cyclic source/saved traversal, capacity stop, partial failure, redirect refusal and relocated imports passed.\n'
