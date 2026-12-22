#!/bin/sh
# Complete application acceptance; no compiler/VM implementation suite.
set -eu
command -v curl >/dev/null || { echo 'catalogue acceptance requires curl on PATH' >&2; exit 1; }
export PANACKELTY_BOOTSTRAP_ROOT="$PWD"
work=$(mktemp -d "$PWD/build/crawl-acceptance.XXXXXX")
client=
peer=
phase=setup
mode=not-started
format=not-started
start=not-started
cleanup() {
  status=$?
  if [ -n "$client" ]; then kill "$client" 2>/dev/null || :; wait "$client" 2>/dev/null || :; fi
  if [ -n "$peer" ]; then kill "$peer" 2>/dev/null || :; wait "$peer" 2>/dev/null || :; fi
  if [ "$status" -ne 0 ]; then
    printf 'Catalogue acceptance failed: phase=%s mode=%s format=%s start=%s status=%s\n' "$phase" "$mode" "$format" "$start" "$status" >&2
    for evidence in "$work"/*.err "$work"/*.out "$work/summary" "$work/stats" "$work/products.csv"; do
      [ -f "$evidence" ] || continue
      printf '\n--- %s (last 40 lines) ---\n' "${evidence##*/}" >&2
      tail -40 "$evidence" >&2
    done
  fi
  rm -r "$work"
  return "$status"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/cache"
export PANACKELTY_COMPILE_CACHE_DIR=${PANACKELTY_COMPILE_CACHE_DIR:-$work/cache}
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
# Stage the actual application diagnostic module with the report fixtures.
# Applications cannot be package dependencies; do not duplicate its logic.
cp -R tests/fixtures/crawl_diagnostics "$work/reports"
cp examples/html/crawl_catalogue/src/diagnostics.panack "$work/reports/src/diagnostics.panack"
phase=diagnostic-reports
"$panack" run --project "$work/reports/panack.json" > "$work/report-source.out"
grep -qx 'tests: 4, failures: 0' "$work/report-source.out"
"$panack" compile --project "$work/reports/panack.json" -o "$work/reports.bc" > /dev/null
"$vm" check "$work/reports.bc" > /dev/null
"$panack" run "$work/reports.bc" > "$work/report-saved.out"
cmp "$work/report-source.out" "$work/report-saved.out"
ports=${PANACK_HTTP_CLIENT:-build/vm/http_client}
project=examples/html/crawl_catalogue/panack.json
phase=compile-server-and-catalogue
"$panack" compile --project tests/fixtures/crawl_acceptance/panack.json -o "$work/server.bc" > /dev/null
"$vm" check "$work/server.bc" > /dev/null
"$panack" compile --project "$project" -o "$work/catalogue.bc" > /dev/null
"$vm" check "$work/catalogue.bc" > /dev/null
port=$("$ports" port)
base="http://127.0.0.1:$port"
"$panack" run "$work/server.bc" "$port" > "$work/server.out" 2> "$work/server.err" &
peer=$!
phase=server-readiness
ready=false
for attempt in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
  if curl --silent --fail --max-time 1 "$base/ready" > /dev/null; then ready=true; break; fi
  kill -0 "$peer" 2>/dev/null || { cat "$work/server.err" >&2; exit 1; }
  sleep 0.05
done
[ "$ready" = true ] || { cat "$work/server.err" >&2; exit 1; }
# Source execution retains real project loading, argument forwarding, successful
# extraction and a non-zero application result. The complete matrix below uses
# the same freshly compiled catalogue without loading the project for each URL.
phase=source-success
curl --silent --fail "$base/reset" > /dev/null
"$panack" run --project "$project" --csv "$base/shop/list/1" > "$work/source.csv" 2> "$work/source-summary"
LC_ALL=C sort "$work/source.csv" > "$work/source.sorted"
LC_ALL=C sort tests/fixtures/crawl_acceptance/products.csv > "$work/source.expected"
cmp "$work/source.expected" "$work/source.sorted"
grep -qx 'products=4 duplicates=3 admitted=7 pending=0 skipped=2' "$work/source-summary"
curl --silent --fail "$base/stats" > "$work/stats"
grep -qx 'retries=2 denied=0 overlap=true' "$work/stats"
phase=source-failure
if "$panack" run --project "$project" --jsonl "$base/invalid" > "$work/source-failure.out" 2> "$work/source-failure.err"; then exit 1; fi
test ! -s "$work/source-failure.out"
grep -qx 'products=0 duplicates=0 admitted=2 pending=0 skipped=0' "$work/source-failure.err"
grep -qx 'crawl incomplete; printed products remain written' "$work/source-failure.err"
grep -Fx "page 2 failed: $base/invalid-product: invalid product UTF-8" "$work/source-failure.err" > /dev/null
grep -qx 'page 2 stop: handler failure' "$work/source-failure.err"
# These fixture fields contain no newlines. The separate multiline case below
# compares raw CSV bytes without sorting records or their embedded newlines.
mode=saved
set -- run "$work/catalogue.bc"
for format in csv jsonl; do
  for start in shop/list/1 start; do
    phase=products-and-server-statistics
    curl --silent --fail "$base/reset" > /dev/null
    "$panack" "$@" "--$format" "$base/$start" > "$work/products.csv" 2> "$work/summary"
    LC_ALL=C sort "$work/products.csv" > "$work/products.sorted"
    LC_ALL=C sort "tests/fixtures/crawl_acceptance/products.$format" > "$work/format.expected"
    cmp "$work/format.expected" "$work/products.sorted"
    if [ "$start" = start ]; then duplicates=7; admitted=8; else duplicates=3; admitted=7; fi
    grep -qx "products=4 duplicates=$duplicates admitted=$admitted pending=0 skipped=2" "$work/summary"
    curl --silent --fail "$base/stats" > "$work/stats"
    grep -qx 'retries=2 denied=0 overlap=true' "$work/stats"
  done
done
phase=multiline-records
"$panack" "$@" --csv "$base/newline" > "$work/newline.csv" 2> "$work/summary"
printf 'category,name,price\n"catalogue","Line\nTwo","£1"\n' > "$work/newline.expected"
cmp "$work/newline.expected" "$work/newline.csv"
"$panack" "$@" --jsonl "$base/newline" > "$work/newline.jsonl" 2> "$work/summary"
printf '%s\n' '{"category":"catalogue","name":"Line\u000aTwo","price":"£1"}' > "$work/newline-json.expected"
cmp "$work/newline-json.expected" "$work/newline.jsonl"
for format in csv jsonl; do
  for failure in failure invalid; do
    phase=failed-extraction-$failure
    if "$panack" "$@" "--$format" "$base/$failure" > "$work/failure.csv" 2> "$work/failure.err"; then
      echo 'Failed extraction unexpectedly succeeded' >&2; exit 1
    fi
    if [ "$format" = csv ]; then printf 'category,name,price\n' > "$work/empty.csv"; else : > "$work/empty.csv"; fi
    cmp "$work/empty.csv" "$work/failure.csv"
    grep -qx 'products=0 duplicates=0 admitted=2 pending=0 skipped=0' "$work/failure.err"
    grep -qx 'crawl incomplete; printed products remain written' "$work/failure.err"
    if [ "$failure" = failure ]; then reason='product lacks a name or price'; endpoint=broken; else reason='invalid product UTF-8'; endpoint=invalid-product; fi
    grep -Fx "page 2 failed: $base/$endpoint: $reason" "$work/failure.err" > /dev/null
    grep -qx 'page 2 stop: handler failure' "$work/failure.err"
  done
  phase=partial-startup
  curl --silent --fail "$base/prepare-partial" > /dev/null
  curl --silent --fail "$base/partial-started" > "$work/started"
  grep -qx waiting "$work/started"
  "$panack" "$@" "--$format" "$base/partial" > "$work/partial.csv" 2> "$work/partial.err" &
  client=$!
  # Request receipt and emitted output have separate bounded waits. Compilation
  # has already completed, so this measures only application startup.
  deadline=$(($(date +%s)+60))
  started=false
  while [ "$(date +%s)" -lt "$deadline" ]; do
    if curl --silent --fail --max-time 1 "$base/partial-started" > "$work/started" && grep -qx started "$work/started"; then started=true; break; fi
    kill -0 "$client" 2>/dev/null || break
    sleep 0.05
  done
  [ "$started" = true ] || { echo 'Partial crawl did not start within its startup bound' >&2; cat "$work/partial.err" >&2; exit 1; }
  phase=partial-output
  if [ "$format" = csv ]; then row='"catalogue","Milk & cream","£2.50"'; else row='{"category":"catalogue","name":"Milk & cream","price":"£2.50"}'; fi
  observed=false
  # Wait for an acknowledged row, not a guessed HTTP completion delay.
  attempts=0
  while [ "$attempts" -lt 1200 ]; do
    if grep -Fx "$row" "$work/partial.csv" > /dev/null; then observed=true; break; fi
    kill -0 "$client" 2>/dev/null || break
    attempts=$((attempts+1))
    sleep 0.05
  done
  [ "$observed" = true ] || { cat "$work/partial.err" >&2; exit 1; }
  curl --silent --fail "$base/release-failure" > /dev/null
  if wait "$client"; then echo 'Partial crawl unexpectedly succeeded' >&2; exit 1; fi
  client=
  if [ "$format" = csv ]; then printf 'category,name,price\n%s\n' "$row" > "$work/partial.expected"; else printf '%s\n' "$row" > "$work/partial.expected"; fi
  cmp "$work/partial.expected" "$work/partial.csv"
  grep -qx 'products=1 duplicates=0 admitted=4 pending=0 skipped=0' "$work/partial.err"
  grep -qx 'crawl incomplete; printed products remain written' "$work/partial.err"
  grep -F "failed: $base/broken: product lacks a name or price" "$work/partial.err" > /dev/null
done
phase=usage
if "$panack" "$@" --csv > "$work/usage.out" 2> "$work/usage.err"; then exit 1; fi
test ! -s "$work/usage.out"
grep -qx 'Usage: crawl_catalogue \[--csv|--jsonl\] URL \[ALLOWED_ORIGIN ...\]' "$work/usage.err"
printf '%s\n' 'Catalogue acceptance: complete saved v10 matrix passed; real project source success and failure checked.'
# Optional external comparison, deliberately outside normal dependency/CI scope.
if [ -n "${PANACK_COMPARE_PYTHON:-}" ]; then
  "$PANACK_COMPARE_PYTHON" tests/comparisons/crawl_acceptance.py "$base" "$panack" "$work/catalogue.bc"
fi
