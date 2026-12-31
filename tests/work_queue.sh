#!/bin/sh
# Real service/client processes; all application and peer code is Panackelty.
set -eu
make native package-tool build/vm/http_client
root=$(pwd -P)
work=$(mktemp -d "$root/build/work-queue.XXXXXX")
phase=setup
server=
peer=
children=
cleanup() {
  code=$?
  for pid in $server $peer $children; do kill -TERM "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :; done
  if [ "$code" != 0 ]; then
    printf 'Work queue failed: %s\n' "$phase" >&2
    for file in "$work"/*.log "$work"/*.err "$work"/*.out; do
      [ ! -f "$file" ] || { printf '%s\n' "$file" >&2; tail -10 "$file" >&2; }
    done
  fi
  rm -r "$work"
  return "$code"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
export PANACKELTY_COMPILE_CACHE_DIR="$root/build/work-queue-cache"
panack="$root/bin/panack"
vm="$root/panack-vm"
project="$root/examples/network/work_queue/panack.json"
phase=compile
"$panack" compile --project "$project" -o "$work/app.bc" > "$work/compile.log" 2>&1
mkdir -p "$work/probe/src"
cp examples/network/work_queue/panack.json "$work/probe/"
cp examples/network/work_queue/src/*.panack "$work/probe/src/"
cp tests/fixtures/work_queue/model_contract.panack "$work/probe/src/main.panack"
"$panack" deps lock --project "$work/probe/panack.json" >> "$work/compile.log" 2>&1
"$panack" run --project "$work/probe/panack.json" > "$work/model-source.out" 2> "$work/model.err"
"$panack" compile --project "$work/probe/panack.json" -o "$work/model.bc" >> "$work/compile.log" 2>&1
"$panack" run "$work/model.bc" > "$work/model-saved.out"
printf 'Work queue model and contract passed\n' > "$work/expected"
cmp "$work/expected" "$work/model-source.out"
cmp "$work/expected" "$work/model-saved.out"
cp tests/fixtures/work_queue/peer.panack "$work/probe/src/main.panack"
"$panack" compile --project "$work/probe/panack.json" -o "$work/peer.bc" >> "$work/compile.log" 2>&1
for artifact in app model peer; do "$vm" check "$work/$artifact.bc" > /dev/null; done
ready() {
  attempt=0
  until curl -sS --max-time 1 "$1/health" > "$work/ready.out" 2>/dev/null; do
    kill -0 "$2" || { echo 'server exited before readiness' >&2; exit 1; }
    attempt=$((attempt + 1)); test "$attempt" -lt 200
    sleep 0.05
  done
}
expect() {
  wanted=$1; shift; status=0
  "$@" > "$work/result.out" 2> "$work/result.err" || status=$?
  test "$status" = "$wanted" || { echo "expected $wanted, got $status" >&2; exit 1; }
}
post() {
  code=$(curl -sS --max-time 5 -o "$work/body.out" -w '%{http_code}' \
    -H 'Content-Type: application/json' --data-binary "$2" "$base$1")
  test "$code" = "$3" || { cat "$work/body.out" >&2; exit 1; }
}
stop() {
  kill -TERM "$server"
  wait "$server"
  server=
  test ! -s "$work/server.err"
  if curl -fsS --max-time 1 "$base/health" > /dev/null 2>&1; then echo 'listener survived shutdown' >&2; exit 1; fi
}
for mode in source saved; do
  phase="$mode-roundtrip"
  port=$("$root/build/vm/http_client" port)
  base="http://127.0.0.1:$port"
  if [ "$mode" = source ]; then
    "$panack" run --project "$project" serve "$port" > "$work/server.out" 2> "$work/server.err" &
  else
    "$panack" run "$work/app.bc" serve "$port" > "$work/server.out" 2> "$work/server.err" &
  fi
  server=$!
  ready "$base" "$server"
  test "$(cat "$work/ready.out")" = ready
  if [ "$mode" = source ]; then
    expect 0 "$panack" run --project "$project" add "$base/" 'Review "λ"'
  else
    expect 0 "$panack" run "$work/app.bc" add "$base/" 'Review "λ"'
  fi
  printf '{"version":1,"task":{"id":"1","title":"Review \\"λ\\"","done":false}}\n' > "$work/expected"
  cmp "$work/expected" "$work/result.out"
  test ! -s "$work/result.err"
  expect 0 "$panack" run "$work/app.bc" complete "$base" 1
  cp "$work/result.out" "$work/completed.out"
  expect 0 "$panack" run "$work/app.bc" complete "$base" 1
  cmp "$work/completed.out" "$work/result.out"
  expect 0 "$panack" run "$work/app.bc" list "$base"
  grep -q '"done":true' "$work/result.out"
  expect 1 "$panack" run "$work/app.bc" complete "$base" 2
  test ! -s "$work/result.out"
  grep -q 'HTTP 404: missing:' "$work/result.err"
  stop
  # The same port can be reused and the new process starts empty.
  "$panack" run "$work/app.bc" serve "$port" > "$work/server.out" 2> "$work/server.err" &
  server=$!
  ready "$base" "$server"
  expect 0 "$panack" run "$work/app.bc" list "$base"
  test "$(cat "$work/result.out")" = '{"version":1,"tasks":[]}'
  if [ "$mode" = source ]; then stop; fi
done
phase=invalid-requests
for invalid in '{' '{"version":1,"title":"a","title":"b"}'; do post /tasks "$invalid" 400; done
for invalid in '{}' '{"version":2,"title":"a"}' '{"version":1,"title":false}' '{"version":1,"title":" "}' '{"version":1,"title":"a","extra":1}'; do post /tasks "$invalid" 422; done
post /complete '{"version":1,"id":"01"}' 422
post /tasks?ignored=1 '{"version":1,"title":"a"}' 400
post /unknown '{}' 404
code=$(curl -sS --max-time 5 -o "$work/body.out" -w '%{http_code}' --data-binary '{}' "$base/tasks")
test "$code" = 415
code=$(curl -sS --max-time 5 -o "$work/body.out" -w '%{http_code}' -H 'Content-Type: application/json' -H 'Content-Type: application/json' --data-binary '{}' "$base/tasks")
test "$code" = 415
printf '\377' > "$work/invalid.bin"
code=$(curl -sS --max-time 5 -o "$work/body.out" -w '%{http_code}' -H 'Content-Type: application/json' --data-binary "@$work/invalid.bin" "$base/tasks")
test "$code" = 400
printf '%4097s' '' > "$work/oversized.json"
code=$(curl -sS --max-time 5 -o "$work/body.out" -w '%{http_code}' -H 'Content-Type: application/json' --data-binary "@$work/oversized.json" "$base/tasks")
test "$code" = 400
expect 0 "$panack" run "$work/app.bc" list "$base"
test "$(cat "$work/result.out")" = '{"version":1,"tasks":[]}'
phase=concurrent-capacity
# Thirty-two batches of four callers stay within HTTP admission and fill the queue.
quote_wire=$(awk 'BEGIN {for(i=0;i<240;i++) printf "%c%c", 92, 34}')
index=1
while [ "$index" -le 128 ]; do
  children=
  end=$((index + 4))
  while [ "$index" -lt "$end" ]; do
    (code=$(curl -sS --max-time 10 -o "$work/add-$index.json" -w '%{http_code}' \
      -H 'Content-Type: application/json' --data-binary "{\"version\":1,\"title\":\"Task $index $quote_wire\"}" "$base/tasks"); if [ "$code" != 201 ]; then printf "add %s returned %s: " "$index" "$code" >&2; cat "$work/add-$index.json" >&2; exit 1; fi) &
    children="$children $!"
    index=$((index + 1))
  done
  for child in $children; do wait "$child"; done
  children=
done
sed -n 's/.*"id":"\([0-9]*\)".*/\1/p' "$work"/add-*.json | sort -n > "$work/ids"
awk 'BEGIN {for(i=1;i<=128;i++) print i}' > "$work/expected-ids"
cmp "$work/expected-ids" "$work/ids"
index=1
while [ "$index" -le 128 ]; do grep -q "\"title\":\"Task $index " "$work/add-$index.json"; index=$((index + 1)); done
expect 0 "$panack" run "$work/app.bc" list "$base"
cp "$work/result.out" "$work/full.out"
test "$(wc -c < "$work/full.out")" -gt 65536
curl -fsS --max-time 5 -o /dev/null -w 'Full queue GET: %{time_total} seconds\n' "$base/tasks"
if [ -e /dev/full ]; then
  status=0
  "$panack" run "$work/app.bc" list "$base" > /dev/full 2> "$work/write.err" || status=$?
  test "$status" = 1
fi
post /tasks '{"version":1,"title":"overflow"}' 409
children=
for index in 1 2 3 4; do
  (code=$(curl -sS --max-time 5 -o "$work/complete-$index.json" -w '%{http_code}' -H 'Content-Type: application/json' --data-binary '{"version":1,"id":"1"}' "$base/complete"); test "$code" = 200) &
  children="$children $!"
done
for child in $children; do wait "$child"; done
children=
for index in 2 3 4; do cmp "$work/complete-1.json" "$work/complete-$index.json"; done
post /tasks '{"version":1,"title":"still full"}' 409
phase=invalid-cli
for id in 0 01 129 -1 1.0; do expect 2 "$panack" run "$work/app.bc" complete "$base" "$id"; done
for bad_port in 0 65536 abc -1; do expect 2 "$panack" run "$work/app.bc" serve "$bad_port"; done
expect 2 "$panack" run "$work/app.bc"
expect 2 "$panack" run "$work/app.bc" add "$base" ' '
expect 2 "$panack" run "$work/app.bc" list "$base/tasks"
expect 2 "$panack" run "$work/app.bc" list "$base/#fragment"
expect 1 "$panack" run "$work/app.bc" serve "$port"
phase=installed
mkdir -m 700 "$work/home"
"$panack" run examples/network/work_queue/prepare.panack "$root" "$work" distribution > "$work/prepare.out" 2> "$work/prepare.err"
"$panack" deps lock --project "$work/distribution/panack.json" >> "$work/prepare.out" 2>> "$work/prepare.err"
(cd "$work/distribution"; "$panack" pack --list > "$work/inventory.out")
grep -qx 'vendor/http/panack.json' "$work/inventory.out"
cp "$work/distribution/panack.json" "$work/original.json"
expect 1 "$panack" run examples/network/work_queue/prepare.panack "$root" "$work" distribution
cmp "$work/original.json" "$work/distribution/panack.json"
(cd "$work/distribution"; "$panack" pack --output "$work/queue.tar.gz") > "$work/pack.log" 2>&1
mkdir "$work/unpacked"
tar -xzf "$work/queue.tar.gz" -C "$work/unpacked"
env HOME="$work/home" "$panack" install --path "$work/unpacked" --offline > "$work/install.out" 2> "$work/install.err"
mv "$work/unpacked" "$work/moved-unpacked"
mv "$work/distribution" "$work/moved-distribution"
expect 0 env HOME="$work/home" "$panack" work-queue list "$base"
grep -q '"id":"128"' "$work/result.out"
grep -q '"done":true' "$work/result.out"
stop
env HOME="$work/home" "$panack" work-queue serve "$port" > "$work/server.out" 2> "$work/server.err" &
server=$!
ready "$base" "$server"
expect 0 env HOME="$work/home" "$panack" work-queue add "$base" 'Installed task'
expect 0 env HOME="$work/home" "$panack" work-queue complete "$base" 1
grep -q '"done":true' "$work/result.out"
stop
mkdir -p "$work/bad-repository/examples/network/work_queue/src"
ln -s /dev/null "$work/bad-repository/examples/network/work_queue/src/bad.panack"
expect 1 "$panack" run examples/network/work_queue/prepare.panack "$work/bad-repository" "$work" rejected
test ! -e "$work/rejected"
grep -q 'not a regular file or directory' "$work/result.err"
phase=transport-failure
expect 1 "$panack" run "$work/app.bc" list "$base"
grep -q '^transport:' "$work/result.err"
phase=malformed-peers
peer_port=$("$root/build/vm/http_client" port)
peer_base="http://127.0.0.1:$peer_port"
for fault in malformed version field order media status busy mismatch control; do
  body='{"version":1,"tasks":[]}'
  status=200
  media=application/json
  action=list
  argument=
  case "$fault" in
    malformed) body='{' ;;
    version) body='{"version":2,"tasks":[]}' ;;
    field) body='{"version":1,"tasks":[],"extra":0}' ;;
    order) body='{"version":1,"tasks":[{"id":"2","title":"x","done":false}]}' ;;
    media) media=text/plain ;;
    status) status=500 ;;
    busy) status=503; media=text/plain; body='Service Unavailable' ;;
    control) status=422; body='{"version":1,"error":{"code":"invalid","message":"bad\u001b[31m"}}' ;;
    mismatch) action=complete; argument=1; body='{"version":1,"task":{"id":"2","title":"x","done":true}}' ;;
  esac
  "$panack" run "$work/peer.bc" "$peer_port" "$body" "$status" "$media" > "$work/peer.out" 2> "$work/peer.err" &
  peer=$!
  ready "$peer_base" "$peer"
  if [ -n "$argument" ]; then expect 1 "$panack" run "$work/app.bc" "$action" "$peer_base" "$argument"
  else expect 1 "$panack" run "$work/app.bc" "$action" "$peer_base"; fi
  test ! -s "$work/result.out"
  grep -q '^protocol:' "$work/result.err"
  kill -TERM "$peer"; wait "$peer"; peer=
done
printf 'Work queue: model, source/saved, strict protocol, concurrent capacity, lifecycle and installed relocation passed.\n'
