#!/bin/sh
# Real public application, local Panackelty fixture and independent JSON assertions.
set -eu
make native package-tool build/vm/http_client
root=$(pwd -P)
work=$(mktemp -d "$root/build/site-audit.XXXXXX")
peer=
phase=setup
cleanup() {
  status=$?
  if [ -n "$peer" ]; then kill "$peer" 2>/dev/null || :; wait "$peer" 2>/dev/null || :; fi
  if [ "$status" -ne 0 ]; then
    printf 'Site audit acceptance failed: %s\n' "$phase" >&2
    for file in "$work"/*.err "$work"/*.out "$work"/*.json; do
      [ ! -f "$file" ] || { printf '%s\n' "$file" >&2; tail -15 "$file" >&2; }
    done
  fi
  rm -r "$work"
  return "$status"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
export PANACKELTY_COMPILE_CACHE_DIR="$root/build/site-audit-cache"
panack="$root/bin/panack"
vm="$root/panack-vm"
project="$root/examples/html/site_audit/panack.json"
phase=compile
"$panack" compile --project "$project" -o "$work/audit.bc" > "$work/compile.out" 2> "$work/compile.err"
"$panack" compile --project tests/fixtures/site_audit/panack.json -o "$work/server.bc" >> "$work/compile.out" 2>> "$work/compile.err"
"$panack" compile tests/fixtures/site_audit/src/check_report.panack -o "$work/check.bc" >> "$work/compile.out" 2>> "$work/compile.err"
for artifact in audit server check; do "$vm" check "$work/$artifact.bc" > /dev/null; done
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
  wanted=$1; shift
  status=0
  "$@" > "$work/report.json" 2> "$work/error.err" || status=$?
  test "$status" = "$wanted"
}
check_report() {
  "$vm" run "$work/check.bc" "$work/report.json" "$base" "$1" > "$work/assertions.out"
  cat "$work/assertions.out"
  test ! -s "$work/error.err"
}
phase=source-serial
curl --silent --fail "$base/reset" > /dev/null
run_status 1 "$panack" run --project "$project" "$base/" --max-pages 12 --concurrency 1 --json
check_report full
cp "$work/report.json" "$work/serial.json"
curl --silent --fail "$base/stats" > "$work/stats.out"
grep -qx 'requests=12 denied=0 overlap=false robots=1' "$work/stats.out"
phase=saved-concurrent
curl --silent --fail "$base/reset-parallel" > /dev/null
run_status 1 "$panack" run "$work/audit.bc" "$base/" --max-pages 12 --concurrency 4 --json
check_report full
cmp "$work/serial.json" "$work/report.json"
curl --silent --fail "$base/stats" > "$work/stats.out"
grep -qx 'requests=12 denied=0 overlap=true robots=1' "$work/stats.out"
phase=capacity
curl --silent --fail "$base/reset" > /dev/null
run_status 3 "$panack" run "$work/audit.bc" "$base/" --max-pages 3 --concurrency 1 --json
check_report limited
phase=clean
run_status 0 "$panack" run "$work/audit.bc" "$base/clean" --json
check_report clean
phase=text
run_status 0 "$panack" run "$work/audit.bc" "$base/clean"
printf 'Site audit: %s/clean\n200 %s/clean [html] title="Clean"\ncomplete=true pages=1 findings=0 admitted=1 pending=0 duplicates=0 excluded=0 invalid_links=0 depth_limited=0 refused=0\n' "$base" "$base" > "$work/text.expected"
cmp "$work/text.expected" "$work/report.json"
phase=link-limit
run_status 3 "$panack" run "$work/audit.bc" "$base/link-limit" --json
check_report links
phase=fetch-and-parse-failures
run_status 1 "$panack" run "$work/audit.bc" "$base/loop" --json
check_report fetch
run_status 1 "$panack" run "$work/audit.bc" "$base/parse-limit" --json
check_report parse
run_status 0 "$panack" run "$work/audit.bc" "$base/outside-redirect" --json
check_report outside
run_status 1 "$panack" run "$work/audit.bc" "$base/long-title" --json
check_report title
phase=response-budgets
run_status 0 "$panack" run --project "$project" "$base/large" --json
check_report large
run_status 1 "$panack" run "$work/audit.bc" "$base/large" --max-body-bytes 65536 --json
check_report large-limit
run_status 0 "$panack" run "$work/audit.bc" "$base/body-1024" --max-body-bytes 1024 --json
check_report binary
run_status 1 "$panack" run "$work/audit.bc" "$base/body-1024" --max-body-bytes 1023 --json
check_report body-limit
run_status 0 "$panack" run "$work/audit.bc" "$base/body-max" --max-body-bytes 1048576 --max-header-bytes 65536 --fetch-timeout-seconds 60 --page-timeout-seconds 60 --crawl-timeout-seconds 3600 --json
check_report binary
run_status 0 "$panack" run "$work/audit.bc" "$base/large-header" --json
check_report headers
run_status 1 "$panack" run "$work/audit.bc" "$base/large-header" --max-header-bytes 8192 --json
check_report header-limit
phase=timeout-budgets
run_status 0 "$panack" run "$work/audit.bc" "$base/long" --json
check_report clean
run_status 1 "$panack" run "$work/audit.bc" "$base/slow" --fetch-timeout-seconds 1 --json
check_report fetch-timeout
run_status 0 "$panack" run "$work/audit.bc" "$base/slow" --fetch-timeout-seconds 5 --json
check_report clean
run_status 3 "$panack" run "$work/audit.bc" "$base/budget-links" --concurrency 2 --fetch-timeout-seconds 5 --page-timeout-seconds 1 --crawl-timeout-seconds 10 --json
check_report page-timeout
run_status 3 "$panack" run "$work/audit.bc" "$base/budget-links" --concurrency 2 --fetch-timeout-seconds 5 --page-timeout-seconds 5 --crawl-timeout-seconds 1 --json
check_report crawl-timeout
run_status 0 "$panack" run "$work/audit.bc" "$base/clean" --json
check_report clean
phase=robots-budget
curl --silent --fail "$base/reset-slow-robots" > /dev/null
run_status 4 "$panack" run "$work/audit.bc" "$base/clean" --fetch-timeout-seconds 1 --json
test ! -s "$work/report.json"
grep -q 'robots unavailable' "$work/error.err"
curl --silent --fail "$base/stats" > "$work/stats.out"
grep -qx 'requests=0 denied=0 overlap=false robots=1' "$work/stats.out"
run_status 0 "$panack" run "$work/audit.bc" "$base/clean" --fetch-timeout-seconds 5 --json
check_report clean
curl --silent --fail "$base/reset" > /dev/null
phase=invalid-commands
curl --silent --fail "$base/reset" > /dev/null
for value in 0 129 -1 wrong 100000 λ; do
  run_status 2 "$panack" run "$work/audit.bc" "$base/" --max-pages "$value"
  test ! -s "$work/report.json"
done
for value in 0 17 wrong; do
  run_status 2 "$panack" run "$work/audit.bc" "$base/" --concurrency "$value"
  test ! -s "$work/report.json"
done
for option in max-body-bytes max-header-bytes fetch-timeout-seconds page-timeout-seconds crawl-timeout-seconds; do
  case "$option" in
    max-body-bytes) over=1048577 ;;
    max-header-bytes) over=65537 ;;
    fetch-timeout-seconds|page-timeout-seconds) over=61 ;;
    crawl-timeout-seconds) over=3601 ;;
  esac
  for value in 0 -1 1.5 1e1 λ 12345678 "$over"; do
    run_status 2 "$panack" run "$work/audit.bc" "$base/" "--$option" "$value"
    test ! -s "$work/report.json"
  done
  run_status 2 "$panack" run "$work/audit.bc" "$base/" "--$option"
  run_status 2 "$panack" run "$work/audit.bc" "$base/" "--$option" 1 "--$option" 1
done
run_status 2 "$panack" run "$work/audit.bc" "$base/" --json --json
run_status 2 "$panack" run "$work/audit.bc" "$base/" --unknown
run_status 2 "$panack" run "$work/audit.bc" "$base/" --max-pages
run_status 2 "$panack" run "$work/audit.bc"
run_status 2 "$panack" run "$work/audit.bc" 'not a URL'
curl --silent --fail "$base/stats" > "$work/stats.out"
grep -qx 'requests=0 denied=0 overlap=false robots=0' "$work/stats.out"
run_status 0 "$panack" run "$work/audit.bc" --help
grep -q '^Usage: site-audit URL' "$work/report.json"
phase=robots-unavailable
run_status 4 "$panack" run "$work/audit.bc" http://127.0.0.1:1/ --json
test ! -s "$work/report.json"
grep -q 'robots unavailable' "$work/error.err"
if [ -e /dev/full ]; then
  phase=output-failure
  status=0
  "$panack" run "$work/audit.bc" "$base/clean" --json > /dev/full 2> "$work/error.err" || status=$?
  test "$status" = 4
fi
phase=installed-command
application_home="$work/home with spaces"
mkdir -m 700 "$application_home"
"$panack" run examples/html/prepare_application.panack "$root" "$work" distribution site_audit > "$work/prepare.out" 2> "$work/prepare.err"
"$panack" deps lock --project "$work/distribution/panack.json" >> "$work/prepare.out" 2>> "$work/prepare.err"
cp "$work/distribution/panack.json" "$work/manifest-before.json"
# Existing destinations must be refused without replacing or damaging them.
status=0
"$panack" run examples/html/prepare_application.panack "$root" "$work" distribution site_audit >> "$work/prepare.out" 2>> "$work/prepare.err" || status=$?
test "$status" = 1
cmp "$work/manifest-before.json" "$work/distribution/panack.json"
(cd "$work/distribution"; "$panack" pack --list > "$work/inventory.out")
grep -qx 'vendor/crawl/panack.json' "$work/inventory.out"
env HOME="$application_home" "$panack" install --path "$work/distribution" --offline > "$work/install.out" 2> "$work/install.err"
run_status 0 env HOME="$application_home" "$panack" site-audit "$base/clean" --json
check_report clean
phase=installed-after-relocation
mv "$work/distribution" "$work/moved-distribution"
(cd "$work"; env HOME="$application_home" "$panack" site-audit "$base/clean" --json > "$work/relocated.json")
cmp "$work/report.json" "$work/relocated.json"
run_status 0 env HOME="$application_home" "$panack" site-audit "$base/large" --max-body-bytes 1048576 --fetch-timeout-seconds 30 --page-timeout-seconds 60 --crawl-timeout-seconds 300 --json
check_report large
phase=distribution-rejects-links

mkdir -p "$work/bad-repository/examples/html/site_audit/src"
ln -s /dev/null "$work/bad-repository/examples/html/site_audit/src/bad.panack"
status=0
"$panack" run examples/html/prepare_application.panack "$work/bad-repository" "$work" rejected site_audit > "$work/prepare.out" 2> "$work/prepare.err" || status=$?
test "$status" = 1
test ! -e "$work/rejected"
grep -q 'not a regular file or directory' "$work/prepare.err"
printf '%s\n' 'Site audit: source/saved, serial/concurrent, bounded failures and installed named dispatch passed.'
