#!/bin/sh
# Diagnostic experiment only: reuse compiled fixtures under runner contention.
set -eu
work=$(mktemp -d "$PWD/build/crawl-reproduce.XXXXXX")
peer=
busy=
cleanup() {
  result_code=$?
  for process in $peer $busy; do kill "$process" 2>/dev/null || :; done
  for process in $peer $busy; do wait "$process" 2>/dev/null || :; done
  if [ "$result_code" -ne 0 ]; then
    for evidence in "$work/server.err" "$work/server.out"; do
      [ ! -f "$evidence" ] || tail -40 "$evidence" >&2
    done
  fi
  rm -r "$work"
  return "$result_code"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
export PANACKELTY_BOOTSTRAP_ROOT="$PWD"
./bin/panack compile --project tests/fixtures/html_live/panack.json -o "$work/server.bc" >/dev/null
./bin/panack compile --project tests/fixtures/crawl_batch/panack.json -o "$work/contracts.bc" >/dev/null
port=$(build/vm/http_client port)
./panack-vm run "$work/server.bc" "$port" > "$work/server.out" 2> "$work/server.err" &
peer=$!
ready=false
for attempt in $(seq 1 40); do
  if curl --silent --fail --max-time 1 "http://127.0.0.1:$port/ready" >/dev/null; then ready=true; break; fi
  kill -0 "$peer"
  sleep 0.05
done
[ "$ready" = true ]
for mode in baseline contended; do
  if [ "$mode" = contended ]; then
    for worker in $(seq 1 "$(getconf _NPROCESSORS_ONLN)"); do
      yes >/dev/null &
      busy="$busy $!"
    done
  fi
  for repetition in 1 2 3; do
    printf 'Native crawler mode=%s repetition=%s\n' "$mode" "$repetition"
    build/vm/test_modules crawl-batch "$work/contracts.bc" "http://127.0.0.1:$port" "$work/server.out"
  done
done
