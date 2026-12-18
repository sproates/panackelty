#!/bin/sh
# Complete application acceptance; no compiler/VM implementation suite.
set -eu
export PANACKELTY_BOOTSTRAP_ROOT="$PWD"
work=$(mktemp -d "$PWD/build/crawl-acceptance.XXXXXX")
client=
peer=
cleanup() {
  if [ -n "$client" ]; then kill "$client" 2>/dev/null || :; wait "$client" 2>/dev/null || :; fi
  if [ -n "$peer" ]; then kill "$peer" 2>/dev/null || :; wait "$peer" 2>/dev/null || :; fi
  rm -r "$work"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/cache"
export PANACKELTY_COMPILE_CACHE_DIR=${PANACKELTY_COMPILE_CACHE_DIR:-$work/cache}
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
ports=${PANACK_HTTP_CLIENT:-build/vm/http_client}
project=examples/html/crawl_catalogue/panack.json
"$panack" compile --project tests/fixtures/crawl_acceptance/panack.json -o "$work/server.bc" > /dev/null
"$vm" check "$work/server.bc" > /dev/null
"$panack" compile --project "$project" -o "$work/catalogue.bc" > /dev/null
"$vm" check "$work/catalogue.bc" > /dev/null
port=$("$ports" port)
base="http://127.0.0.1:$port"
"$panack" run "$work/server.bc" "$port" > "$work/server.out" 2> "$work/server.err" &
peer=$!
ready=false
for attempt in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
  if curl --silent --fail --max-time 1 "$base/ready" > /dev/null; then ready=true; break; fi
  kill -0 "$peer" 2>/dev/null || { cat "$work/server.err" >&2; exit 1; }
  sleep 0.05
done
[ "$ready" = true ] || { cat "$work/server.err" >&2; exit 1; }
# These fixture fields contain no newlines. The separate multiline case below
# compares raw CSV bytes without sorting records or their embedded newlines.
LC_ALL=C sort tests/fixtures/crawl_acceptance/products.csv > "$work/expected.sorted"
for mode in source saved; do
  if [ "$mode" = source ]; then set -- run --project "$project"; else set -- run "$work/catalogue.bc"; fi
  for start in shop/list/1 start; do
    curl --silent --fail "$base/reset" > /dev/null
    "$panack" "$@" --csv "$base/$start" > "$work/products.csv" 2> "$work/summary"
    LC_ALL=C sort "$work/products.csv" > "$work/products.sorted"
    cmp "$work/expected.sorted" "$work/products.sorted"
    if [ "$start" = start ]; then duplicates=7; admitted=8; else duplicates=3; admitted=7; fi
    grep -qx "products=4 duplicates=$duplicates admitted=$admitted pending=0 skipped=2" "$work/summary"
    curl --silent --fail "$base/stats" > "$work/stats"
    grep -qx 'retries=2 denied=0 overlap=true' "$work/stats"
  done
  "$panack" "$@" --csv "$base/newline" > "$work/newline.csv" 2> "$work/summary"
  printf 'category,name,price\n"catalogue","Line\nTwo","£1"\n' > "$work/newline.expected"
  cmp "$work/newline.expected" "$work/newline.csv"
  for failure in failure invalid; do
    if "$panack" "$@" --csv "$base/$failure" > "$work/failure.csv" 2> "$work/failure.err"; then
      echo 'Failed extraction unexpectedly succeeded' >&2; exit 1
    fi
    printf 'category,name,price\n' > "$work/empty.csv"
    cmp "$work/empty.csv" "$work/failure.csv"
    grep -qx 'products=0 duplicates=0 admitted=2 pending=0 skipped=0' "$work/failure.err"
    grep -qx 'crawl incomplete; printed products remain written' "$work/failure.err"
  done
  "$panack" "$@" --csv "$base/partial" > "$work/partial.csv" 2> "$work/partial.err" &
  client=$!
  observed=false
  # Wait for an acknowledged row, not a guessed HTTP completion delay.
  attempts=0
  while [ "$attempts" -lt 1200 ]; do
    if grep -q '^"catalogue","Milk & cream","£2.50"$' "$work/partial.csv"; then observed=true; break; fi
    kill -0 "$client" 2>/dev/null || break
    attempts=$((attempts+1))
    sleep 0.05
  done
  [ "$observed" = true ] || { cat "$work/partial.err" >&2; exit 1; }
  curl --silent --fail "$base/release-failure" > /dev/null
  if wait "$client"; then echo 'Partial crawl unexpectedly succeeded' >&2; exit 1; fi
  client=
  printf 'category,name,price\n"catalogue","Milk & cream","£2.50"\n' > "$work/partial.expected"
  cmp "$work/partial.expected" "$work/partial.csv"
  grep -qx 'products=1 duplicates=0 admitted=4 pending=0 skipped=0' "$work/partial.err"
  grep -qx 'crawl incomplete; printed products remain written' "$work/partial.err"
  if "$panack" "$@" --csv > "$work/usage.out" 2> "$work/usage.err"; then exit 1; fi
  test ! -s "$work/usage.out"
  grep -qx 'Usage: crawl_catalogue \[--csv\] URL \[ALLOWED_ORIGIN ...\]' "$work/usage.err"
done
printf '%s\n' 'Catalogue acceptance: pagination, recovery, CSV, retries, robots, overlap and failures passed in source/saved v10.'
# Optional external comparison, deliberately outside normal dependency/CI scope.
if [ -n "${PANACK_COMPARE_PYTHON:-}" ]; then
  "$PANACK_COMPARE_PYTHON" tests/comparisons/crawl_acceptance.py "$base" "$panack" "$work/catalogue.bc"
fi
