#!/bin/sh
# B3 completion: named teaching programs and controlled local peers only.
set -eu
make native package-tool build/vm/http_fixture
root=$(pwd -P)
work=$(mktemp -d "$root/build/b3-composition.XXXXXX")
peer=
phase=preparation
cleanup() {
  result=$?
  if [ -n "$peer" ]; then kill "$peer" 2>/dev/null || :; wait "$peer" 2>/dev/null || :; fi
  if [ "$result" != 0 ]; then
    printf 'B3 composition failed: %s\n' "$phase" >&2
    for log in "$work"/*.err "$work"/*.out; do [ ! -f "$log" ] || tail -15 "$log" >&2; done
  fi
  rm -r "$work"
  return "$result"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
export PANACKELTY_COMPILE_CACHE_DIR="$root/build/b3-composition-cache"
panack="$root/bin/panack"
source="$root/examples/io/composition"
run_status() {
  expected=$1; shift
  result=0
  "$@" > "$work/run.out" 2> "$work/run.err" || result=$?
  test "$result" = "$expected"
}
for name in deadlines gzip_boundaries http_stream_bytes diagnostic_repaired; do
  "$panack" compile "$source/$name.panack" -o "$work/$name.bc" > "$work/compile.out" 2> "$work/compile.err"
done
cat > "$work/deadlines.expected" <<'OUT'
Budget fits: true; boundary: false; expired: false
One eighth second: 125000000 ns
Fractional nanosecond rejected
Clock did not move backwards: true
OUT
cat > "$work/gzip_boundaries.expected" <<'OUT'
Three-byte input chunks: hello
Rejected: output limit
Rejected: incomplete input
Rejected: invalid gzip
Closed decoder alias rejected
OUT
cat > "$work/diagnostic_repaired.expected" <<'OUT'
Ok(7)
Error("No item at 2.")
OUT
for name in deadlines gzip_boundaries diagnostic_repaired; do
  phase="$name"
  for entry in "$source/$name.panack" "$work/$name.bc"; do
    run_status 0 "$panack" run "$entry"
    cmp "$work/$name.expected" "$work/run.out"
    test ! -s "$work/run.err"
  done
  printf 'B3 %s: source/saved transcript passed\n' "$name"
done
phase=http-stream
build/vm/http_fixture "$work/port" > "$work/peer.out" 2> "$work/peer.err" &
peer=$!
tries=0
while [ ! -s "$work/port" ]; do
  tries=$((tries+1)); test "$tries" -lt 100; kill -0 "$peer"; sleep 0.05
done
port=$(cat "$work/port")
# Independent wire contract of the existing HTTP peer, not an output captured from the example.
bytes=$(printf 'HTTP/1.1 200 OK\r\nContent-Length: 2\r\nX-Repeat: one\r\nX-Repeat: two\r\nConnection: close\r\n\r\nok' | wc -c | tr -d ' ')
printf 'Wire bytes: %s\n' "$bytes" > "$work/stream.expected"
for entry in "$source/http_stream_bytes.panack" "$work/http_stream_bytes.bc"; do
  run_status 0 "$panack" run "$entry" "$port" "$bytes"
  cmp "$work/stream.expected" "$work/run.out"; test ! -s "$work/run.err"
  run_status 1 "$panack" run "$entry" "$port" "$((bytes-1))"
  test ! -s "$work/run.out"; grep -q 'response exceeded the byte limit' "$work/run.err"
  for bad in 0 65536 -1 wrong; do run_status 1 "$panack" run "$entry" "$bad"; test ! -s "$work/run.out"; done
  run_status 1 "$panack" run "$entry"
  grep -q '^Usage:' "$work/run.err"
  # A new invocation can succeed after the failed, explicitly closed stream.
  run_status 0 "$panack" run "$entry" "$port"
  cmp "$work/stream.expected" "$work/run.out"
done
printf 'B3 stream: raw wire count, exact limit, refusal and fresh invocation passed\n'
phase=http-body-fold
project="$root/examples/network/http_body_fold/panack.json"
"$panack" compile --project "$project" -o "$work/body.bc" > "$work/compile.out"
for mode in source saved; do
  if [ "$mode" = source ]; then set -- --project "$project"; else set -- "$work/body.bc"; fi
  for route in ok chunked close missing; do
    expected=0
    case "$route" in
      ok) report='HTTP 200; 2 body bytes.' ;;
      chunked) report='HTTP 200; 5 body bytes.' ;;
      close) report='HTTP 200; 10 body bytes.' ;;
      missing) report='HTTP 404; 7 body bytes.'; expected=1 ;;
    esac
    run_status "$expected" "$panack" run "$@" "http://127.0.0.1:$port/$route"
    printf '%s\n' "$report" > "$work/body.expected"
    cmp "$work/body.expected" "$work/run.out"; test ! -s "$work/run.err"
  done
  for route in truncated duplicate pattern; do
    run_status 1 "$panack" run "$@" "http://127.0.0.1:$port/$route"
    test ! -s "$work/run.out"; grep -q 'Cannot accept the HTTP response' "$work/run.err"
  done
  run_status 2 "$panack" run "$@"
  grep -q '^Usage:' "$work/run.err"
done
printf 'B3 body fold: source/saved framing, HTTP status, truncation and bounds passed\n'
phase=http-diagnostics
project="$root/examples/network/http_diagnostic_client/panack.json"
"$panack" compile --project "$project" -o "$work/diagnostic-client.bc" > "$work/compile.out"
for mode in source saved; do
  if [ "$mode" = source ]; then set -- --project "$project"; else set -- "$work/diagnostic-client.bc"; fi
  run_status 0 "$panack" run "$@" "http://127.0.0.1:$port/ok"
  grep -qx 'HTTP 200; 2 body bytes.' "$work/run.out"
  run_status 1 "$panack" run "$@" "http://127.0.0.1:$port/missing"
  grep -qx 'HTTP 404; 7 body bytes.' "$work/run.out"; test ! -s "$work/run.err"
  run_status 1 "$panack" run "$@" 'not a URL'
  test ! -s "$work/run.out"; test -s "$work/run.err"
done
# Reuse the existing private-CA fixture and its transport-detail assertions.
PANACK_HTTP_DIAGNOSTIC_CLIENT=1 sh tests/http_client_package.sh tls-wrong-host > "$work/tls.out" 2> "$work/tls.err"
printf 'B3 HTTP diagnosis: status versus transport and controlled TLS detail passed\n'
phase=transport-deadline-adaptation
sed -e 's@GET / HTTP@GET /delay HTTP@' -e 's/time.seconds(2)/time.milliseconds(1)/' "$source/http_stream_bytes.panack" > "$work/timeout.panack"
"$panack" compile "$work/timeout.panack" -o "$work/timeout.bc" > "$work/compile.out"
for entry in "$work/timeout.panack" "$work/timeout.bc"; do
  run_status 1 "$panack" run "$entry" "$port"
  test ! -s "$work/run.out"; grep -Eq 'deadline|timed out' "$work/run.err"
done
printf 'B3 stream deadline: controlled slow peer rejected in source/saved modes\n'
phase=source-diagnostics
run_status 1 "$panack" run --source-errors "$source/diagnostic_failure.panack"
test ! -s "$work/run.out"
grep -q 'index is out of bounds' "$work/run.err"
grep -q 'diagnostic_failure.panack:pick' "$work/run.err"
grep -q 'items\[index\]' "$work/run.err"
cp "$work/run.err" "$work/source.err"
"$panack" compile "$source/diagnostic_failure.panack" -o "$work/failure.bc" --source-map "$work/failure.pmap" > "$work/compile.out"
run_status 1 "$panack" run --source-errors "$work/failure.bc" --source "$source/diagnostic_failure.panack" --source-map "$work/failure.pmap"
cmp "$work/source.err" "$work/run.err"
printf 'B3 diagnostic repair: source/saved failing frames and checked recovery passed\n'
phase=retained-lessons
for name in async_timing async_gzip async_digest test_booking_limits testing_report; do
  sh tests/run_probe.sh tests/runner/main.panack --example "$name" > "$work/retained.out" 2> "$work/retained.err"
  printf 'B3 retained %s: source/saved transcript passed\n' "$name"
done
phase=boundary-test-adaptation
sed 's/seats >= 2/seats > 2/' examples/test_booking_limits.panack > "$work/booking.panack"
run_status 1 "$panack" run "$work/booking.panack"
grep -q 'FAIL exactly enough' "$work/run.out"
"$panack" compile "$work/booking.panack" -o "$work/booking.bc" > "$work/compile.out"
run_status 1 "$panack" run "$work/booking.bc"
grep -q 'FAIL exactly enough' "$work/run.out"
printf 'B3 composition: deadlines, resources, streams, tests and diagnostic repair passed.\n'
