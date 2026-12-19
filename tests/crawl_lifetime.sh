#!/bin/sh
# Repeated public-API crawling with acknowledged lifetime observation points.
set -eu
for utility in curl ps pgrep; do
  command -v "$utility" >/dev/null || { printf 'crawl lifetime requires %s on PATH\n' "$utility" >&2; exit 1; }
done
export PANACKELTY_BOOTSTRAP_ROOT="$PWD"
work=$(mktemp -d "$PWD/build/crawl-lifetime.XXXXXX")
peer=
client=
phase=setup
mode=not-started
cleanup() {
  status=$?
  if [ -n "$client" ]; then
    children=$(pgrep -P "$client" || :)
    kill -TERM "$client" $children 2>/dev/null || :
    sleep 0.1
    kill -KILL "$client" $children 2>/dev/null || :
    wait "$client" 2>/dev/null || :
  fi
  if [ -n "$peer" ]; then kill -KILL "$peer" 2>/dev/null || :; wait "$peer" 2>/dev/null || :; fi
  if [ "$status" -ne 0 ]; then
    printf 'Crawl lifetime failed: phase=%s mode=%s status=%s evidence=%s\n' "$phase" "$mode" "$status" "$work" >&2
    for evidence in "$work"/*.err "$work"/*.out "$work"/*.stats; do
      [ -f "$evidence" ] || continue
      printf '\n--- %s (last 40 lines) ---\n' "${evidence##*/}" >&2
      tail -40 "$evidence" >&2
    done
  fi
  return "$status"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
mkdir -m 700 "$work/cache"
export PANACKELTY_COMPILE_CACHE_DIR=${PANACKELTY_COMPILE_CACHE_DIR:-$work/cache}
panack=${PANACK_BIN:-./bin/panack}
vm=${PANACK_VM:-./panack-vm}
ports=${PANACK_HTTP_CLIENT:-build/vm/http_client}
project=tests/fixtures/crawl_lifetime/panack.json
phase=compile-server
"$panack" compile --project tests/fixtures/crawl_lifetime_server/panack.json -o "$work/server.bc" > "$work/server-compile.out"
"$vm" check "$work/server.bc" > /dev/null
phase=compile-client
"$panack" compile --project "$project" -o "$work/client.bc" > "$work/client-compile.out"
"$vm" check "$work/client.bc" > /dev/null
phase=start-server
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
printf 'mode,phase,vm_pid,rss_kib\n' > "$work/memory.csv"
uname -sm > "$work/environment.txt"
"$panack" --version >> "$work/environment.txt"
shasum -a 256 "$vm" >> "$work/environment.txt"
# Read an exact next line with a bounded wait; never infer a phase from elapsed time.
expect_line() {
  expected=$1
  attempts=0
  while [ "$attempts" -lt 1800 ]; do
    actual=$(sed -n "${line}p" "$work/$mode.out")
    if [ -n "$actual" ]; then
      [ "$actual" = "$expected" ] || { printf 'Expected: %s\nGot: %s\n' "$expected" "$actual" >&2; exit 1; }
      line=$((line+1))
      return
    fi
    kill -0 "$client" 2>/dev/null || { cat "$work/$mode.err" >&2; exit 1; }
    attempts=$((attempts+1))
    sleep 0.05
  done
  echo 'Timed out waiting for lifetime checkpoint' >&2
  exit 1
}
checkpoint() {
  phase=$1
  expect_line "checkpoint $phase"
  if [ -z "$vm_pid" ]; then
    vm_pid=$client
    command=$(ps -o comm= -p "$vm_pid")
    case "$command" in *panack-vm) ;; *) vm_pid=$(pgrep -P "$client");; esac
  fi
  command=$(ps -o comm= -p "$vm_pid")
  case "$command" in *panack-vm) ;; *) echo "Checkpoint PID is not the VM: $command" >&2; exit 1;; esac
  rss=$(ps -o rss= -p "$vm_pid" | tr -d ' ')
  case "$rss" in ''|*[!0-9]*) echo 'Invalid RSS sample' >&2; exit 1;; esac
  [ "$rss" -gt 0 ]
  printf '%s,%s,%s,%s\n' "$mode" "$phase" "$vm_pid" "$rss" >> "$work/memory.csv"
  printf '\n' >&3
}
bounded_wait() {
  attempts=0
  while kill -0 "$client" 2>/dev/null; do
    if [ "$attempts" -ge "$1" ]; then echo 'Timed out waiting for client exit' >&2; return 124; fi
    attempts=$((attempts+1))
    sleep 0.05
  done
  wait "$client"
}
for mode in source saved; do
  curl --silent --fail --max-time 2 "$base/reset" > /dev/null
  mkfifo "$work/$mode.control"
  exec 3<> "$work/$mode.control"
  if [ "$mode" = source ]; then set -- run --project "$project"; else set -- run "$work/client.bc"; fi
  "$panack" "$@" "$base" < "$work/$mode.control" > "$work/$mode.out" 2> "$work/$mode.err" &
  client=$!
  vm_pid=
  line=1
  checkpoint baseline
  for label in normal-0 normal-1 normal-2 normal-3 normal-4 normal-5 normal-6 normal-7 failure-1 failure-2 failure-3 failure-4 recovery; do
    checkpoint "held $label"
    case "$label" in failure-1) pages=1; rows=1;; failure-2) pages=1; rows=0;; failure-3) pages=4; rows=4;; failure-4) pages=2; rows=2;; *) pages=32; rows=32;; esac
    expect_line "cycle $label pages=$pages rows=$rows finalised=1"
    checkpoint "released $label"
  done
  expect_line 'crawl lifetime acceptance passed'
  bounded_wait 100 || { cat "$work/$mode.err" >&2; exit 1; }
  client=
  exec 3>&-
  phase=completed-run-evidence
  test ! -s "$work/$mode.err"
  [ "$(wc -l < "$work/$mode.out" | tr -d ' ')" -eq 41 ]
  curl --silent --fail --max-time 2 "$base/stats" > "$work/$mode.stats"
  grep -Eq '^requests=296 active=0 peak=[234]$' "$work/$mode.stats"
  phase=wrong-record-oracle
  "$panack" "$@" "$base" --wrong > "$work/$mode.wrong.out" 2> "$work/$mode.wrong.err" &
  client=$!
  status=0
  bounded_wait 3600 || status=$?
  if [ "$status" -eq 0 ]; then
    echo 'Wrong extracted-record oracle unexpectedly passed' >&2; exit 1
  fi
  [ "$status" -eq 1 ] || { echo "Wrong-oracle exit status was $status, expected 1" >&2; exit 1; }
  grep -qx 'deliberately wrong record rejected' "$work/$mode.wrong.err"
  client=
done
cmp "$work/source.out" "$work/saved.out"
printf 'Crawl lifetime acceptance passed; evidence: %s\n' "$work"
