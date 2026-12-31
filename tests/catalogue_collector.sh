#!/bin/sh
set -eu
make native package-tool build/vm/http_client
root=$(pwd -P)
work=$(mktemp -d "$root/build/catalogue-collector.XXXXXX")
peer=
phase=setup
cleanup() {
  status=$?
  if [ -n "$peer" ]; then kill "$peer" 2>/dev/null || :; wait "$peer" 2>/dev/null || :; fi
  if [ "$status" != 0 ]; then
    printf 'Catalogue acceptance failed: %s\n' "$phase" >&2
    for file in "$work"/*.err "$work"/*.out; do [ ! -f "$file" ] || { printf '%s\n' "$file" >&2; tail -8 "$file" | cut -c 1-1200 >&2; }; done
  fi
  rm -r "$work"
  return "$status"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
export PANACKELTY_COMPILE_CACHE_DIR="$root/build/catalogue-collector-cache"
panack="$root/bin/panack"
vm="$root/panack-vm"
project="$root/examples/html/catalogue_collector/panack.json"
phase=compile
"$panack" compile --project "$project" -o "$work/app.bc" > "$work/compile.out" 2> "$work/compile.err"
"$panack" compile --project tests/fixtures/catalogue_collector/panack.json -o "$work/server.bc" >> "$work/compile.out" 2>> "$work/compile.err"
"$panack" compile tests/fixtures/catalogue_collector/src/check_report.panack -o "$work/check.bc" >> "$work/compile.out" 2>> "$work/compile.err"
mkdir "$work/probe"
cp examples/html/catalogue_collector/src/model.panack examples/html/catalogue_collector/src/report.panack "$work/probe/"
cp tests/fixtures/catalogue_collector/contracts.panack "$work/probe/main.panack"
"$panack" compile "$work/probe/main.panack" -o "$work/contracts.bc" >> "$work/compile.out" 2>> "$work/compile.err"
for name in app server check contracts; do "$vm" check "$work/$name.bc" > /dev/null; done
"$panack" run "$work/contracts.bc" > "$work/contracts.out"
grep -qx 'Catalogue domain contracts passed' "$work/contracts.out"
port=$(build/vm/http_client port)
base="http://127.0.0.1:$port"
"$vm" run "$work/server.bc" "$port" > "$work/server.out" 2> "$work/server.err" &
peer=$!
ready=false
for attempt in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20; do
  if curl --silent --fail --max-time 1 "$base/ready" > /dev/null; then ready=true; break; fi
  kill -0 "$peer" 2>/dev/null || exit 1
  sleep 0.05
done
[ "$ready" = true ]
run_status() {
  wanted=$1; shift; code=0
  "$@" > "$work/report.out" 2> "$work/error.err" || code=$?
  test "$code" = "$wanted" || { printf 'Expected %s, got %s\n' "$wanted" "$code" >&2; exit 1; }
}
check() { "$vm" run "$work/check.bc" "$work/report.out" "$base" "$1"; test ! -s "$work/error.err"; }
phase=source-serial
run_status 0 "$panack" run --project "$project" books "$base/books" --unit GBP --category gifts "$base/gifts" --concurrency 1 --json
check full
cp "$work/report.out" "$work/serial.json"
phase=saved-concurrent
curl --silent --fail "$base/reset-parallel" > /dev/null
run_status 0 "$panack" run "$work/app.bc" books "$base/books" --unit GBP --category gifts "$base/gifts" --json
check full
cmp "$work/serial.json" "$work/report.out"
curl --silent --fail "$base/stats" > "$work/stats.out"
grep -qx 'requests=7 denied=0 overlap=true' "$work/stats.out"
curl --silent --fail "$base/reset" > /dev/null
phase=csv
run_status 0 "$panack" run "$work/app.bc" books "$base/books" --unit GBP --category gifts "$base/gifts"
cat > "$work/csv.expected" <<TEXT
category,url,final_url,name,unit,price
"books","$base/a","$base/a","A ""book""
λ","GBP","0.1"
"books","$base/b","$base/b","B","GBP","0.2"
"books","$base/shared","$base/shared","Shared","GBP","999999999.999999"
"gifts","$base/shared","$base/shared","Shared","GBP","999999999.999999"
TEXT
cmp "$work/csv.expected" "$work/report.out"
grep -q '"complete":true,"product_count":4' "$work/error.err"
phase=findings
run_status 1 "$panack" run "$work/app.bc" books "$base/dirty" --unit GBP --json
check dirty
curl --silent --fail "$base/stats" > "$work/stats.out"
grep -q 'denied=0' "$work/stats.out"
run_status 3 "$panack" run "$work/app.bc" books "$base/partial" --unit GBP --json
check partial
phase=redirect
run_status 0 "$panack" run "$work/app.bc" books "$base/start" --unit GBP --json
check redirect
phase=workload
run_status 0 "$panack" run "$work/app.bc" books "$base/large" --unit GBP --json
check large
phase=bounds
run_status 3 "$panack" run "$work/app.bc" books "$base/limit" --unit GBP --json
check limit
run_status 3 "$panack" run "$work/app.bc" books "$base/capacity" --unit GBP --concurrency 1 --json
check capacity
run_status 3 "$panack" run "$work/app.bc" one "$base/issue-limit" --category two "$base/issue-limit" --category three "$base/issue-limit" --category four "$base/issue-limit" --category five "$base/issue-limit" --unit GBP --json
check issue-limit
phase=commands
curl --silent --fail "$base/reset" > /dev/null
run_status 2 "$panack" run "$work/app.bc"
run_status 2 "$panack" run "$work/app.bc" books "$base/books"
run_status 2 "$panack" run "$work/app.bc" books "$base/books" --unit GBP --unit GBP
run_status 2 "$panack" run "$work/app.bc" books "$base/books" --unit GBP --category books "$base/gifts"
run_status 2 "$panack" run "$work/app.bc" books "$base/books" --unit GBP --category gifts http://127.0.0.1:1/gifts
for bad in 0 5 -1 wrong; do run_status 2 "$panack" run "$work/app.bc" books "$base/books" --unit GBP --concurrency "$bad"; done
run_status 2 "$panack" run "$work/app.bc" 'bad label' "$base/books" --unit GBP
test ! -s "$work/report.out"
curl --silent --fail "$base/stats" > "$work/stats.out"
grep -qx 'requests=0 denied=0 overlap=false' "$work/stats.out"
run_status 0 "$panack" run "$work/app.bc" --help
grep -q '^Usage: catalogue-collect' "$work/report.out"
run_status 3 "$panack" run "$work/app.bc" books http://127.0.0.1:1/ --unit GBP --json
test ! -s "$work/report.out"
if [ -e /dev/full ]; then
  code=0
  "$panack" run "$work/app.bc" books "$base/empty" --unit GBP --json > /dev/full 2> "$work/error.err" || code=$?
  test "$code" = 4
fi
phase=distribution
run_status 2 "$panack" run examples/html/prepare_application.panack "$root" "$work" rejected unknown
test ! -e "$work/rejected"
"$panack" run examples/html/prepare_application.panack "$root" "$work" distribution catalogue_collector > "$work/prepare.out" 2> "$work/prepare.err"
"$panack" deps lock --project "$work/distribution/panack.json" >> "$work/prepare.out" 2>> "$work/prepare.err"
cp "$work/distribution/panack.json" "$work/manifest.expected"
run_status 1 "$panack" run examples/html/prepare_application.panack "$root" "$work" distribution catalogue_collector
cmp "$work/manifest.expected" "$work/distribution/panack.json"
(cd "$work/distribution"; "$panack" pack --output "$work/catalogue.tar.gz") > "$work/pack.out" 2> "$work/pack.err"
mkdir "$work/home" "$work/elsewhere" "$work/unpacked"
tar -xzf "$work/catalogue.tar.gz" -C "$work/unpacked"
env HOME="$work/home" "$panack" install --path "$work/unpacked" --offline > "$work/install.out" 2> "$work/install.err"
mv "$work/distribution" "$work/moved-distribution"
mv "$work/unpacked" "$work/moved-source"
(cd "$work/elsewhere"; env HOME="$work/home" "$panack" catalogue-collect books "$base/books" --unit GBP --category gifts "$base/gifts" --json) > "$work/installed.out"
cmp "$work/serial.json" "$work/installed.out"
phase=retained-preparation
"$panack" run examples/html/prepare_application.panack "$root" "$work" site-audit site_audit > "$work/prepare.out" 2> "$work/prepare.err"
"$panack" deps lock --project "$work/site-audit/panack.json" >> "$work/prepare.out" 2>> "$work/prepare.err"
(cd "$work/site-audit"; "$panack" pack --list) > "$work/pack.out"
grep -qx 'vendor/crawl/panack.json' "$work/pack.out"
mkdir -p "$work/bad/examples/html/catalogue_collector/src"
ln -s /dev/null "$work/bad/examples/html/catalogue_collector/src/bad.panack"
run_status 1 "$panack" run examples/html/prepare_application.panack "$work/bad" "$work" rejected catalogue_collector
test ! -e "$work/rejected"
grep -q 'not a regular file or directory' "$work/error.err"
printf 'Catalogue: contracts, serial/concurrent reports, failures, bounds and installed relocation passed.\n'
