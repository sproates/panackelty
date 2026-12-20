#!/bin/sh
# Both application services and the incompatible peer run Panackelty code.
set -eu
root=$(pwd -P)
work=$(mktemp -d "$root/tests/typed-http.XXXXXX")
pids=
ports=
cleanup() {
    status=$?
    for pid in $pids; do kill -TERM "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :; done
    if [ "$status" != 0 ]; then
        for log in "$work"/*.log "$work"/*.err; do [ ! -f "$log" ] || tail -20 "$log" >&2; done
    fi
    rm -r "$work"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
port_tool=${PANACK_HTTP_CLIENT:-$root/build/vm/http_client}
panack=$root/bin/panack
project=$root/examples/network/typed_http/panack.json
"$panack" compile --project "$project" -o "$work/services.bc" > "$work/compile.log" 2>&1
mkdir -p "$work/app/src"
cp examples/network/typed_http/panack.json "$work/app/panack.json"
cp examples/network/typed_http/src/contract.panack "$work/app/src/"
cp tests/fixtures/typed_http/probe.panack "$work/app/src/main.panack"
"$panack" deps lock --project "$work/app/panack.json" >> "$work/compile.log" 2>&1
"$panack" run --project "$work/app/panack.json" > "$work/probe.source"
"$panack" compile --project "$work/app/panack.json" -o "$work/probe.bc" >> "$work/compile.log" 2>&1
"$panack" run "$work/probe.bc" > "$work/probe.saved"
printf 'Typed HTTP probe passed\n' > "$work/probe.expected"
cmp "$work/probe.expected" "$work/probe.source"
cmp "$work/probe.expected" "$work/probe.saved"
cp tests/fixtures/typed_http/peer.panack "$work/app/src/main.panack"
"$panack" compile --project "$work/app/panack.json" -o "$work/peer.bc" >> "$work/compile.log" 2>&1

ready() {
    attempt=0
    until curl -fsS --max-time 1 "http://127.0.0.1:$1/health" > "$work/ready" 2>/dev/null; do
        kill -0 "$2" || { echo 'service exited before readiness' >&2; exit 1; }
        attempt=$((attempt + 1))
        test "$attempt" -lt 100 || { echo 'service readiness deadline exceeded' >&2; exit 1; }
        sleep 0.05
    done
    test "$(cat "$work/ready")" = ready
    ports="$ports $1"
}
start() {
    label=$1; shift
    "$panack" "$@" > "$work/$label.log" 2> "$work/$label.err" &
    started=$!
    pids="$pids $started"
}
stop() {
    for pid in $pids; do kill -TERM "$pid"; wait "$pid"; done
    pids=
    for port in $ports; do
        if curl -fsS --max-time 1 "http://127.0.0.1:$port/health" > /dev/null 2>&1; then
            echo 'listener survived process shutdown' >&2; exit 1
        fi
    done
    ports=
}
post() {
    code=$(curl -sS --max-time 5 -o "$work/body" -w '%{http_code}' \
        -H 'Content-Type: application/json' --data-binary "$3" "http://127.0.0.1:$1$2")
    test "$code" = "$4" || { cat "$work/body" >&2; exit 1; }
}
for mode in source saved; do
    greeting_port=$("$port_tool" port)
    if [ "$mode" = source ]; then
        start greeting run --project "$project" greeting "$greeting_port"
    else
        start greeting run "$work/services.bc" greeting "$greeting_port"
    fi
    ready "$greeting_port" "$started"
    gateway_port=$("$port_tool" port)
    if [ "$mode" = source ]; then
        start gateway run --project "$project" gateway "$gateway_port" "http://127.0.0.1:$greeting_port/greet"
    else
        start gateway run "$work/services.bc" gateway "$gateway_port" "http://127.0.0.1:$greeting_port/greet"
    fi
    ready "$gateway_port" "$started"
    post "$gateway_port" /welcome '{"version":1,"name":"Zoë λ"}' 200
    printf '{"version":1,"message":"Hello, Zoë λ!"}' > "$work/expected"
    cmp "$work/expected" "$work/body"
    code=$(curl -sS --max-time 5 -o "$work/body" -w '%{http_code}' -H 'Content-Type: text/plain' \
        --data-binary '{"version":1,"name":"A"}' "http://127.0.0.1:$gateway_port/welcome")
    test "$code" = 415
    for destination in "$greeting_port/greet" "$gateway_port/welcome"; do
        selected_port=${destination%%/*}; route=/${destination#*/}
        post "$selected_port" "$route" '{' 400
        grep '^serialization:' "$work/body" > /dev/null
        for invalid in '{"version":2,"name":"A"}' '{"version":1,"name":42}' '{"version":1}' '{"version":1,"name":"A","extra":0}'; do
            post "$selected_port" "$route" "$invalid" 422
            grep '^contract:' "$work/body" > /dev/null
        done
    done
    stop
done

for fault in malformed version type missing status; do
    peer_port=$("$port_tool" port)
    start peer run "$work/peer.bc" "$peer_port" "$fault"
    ready "$peer_port" "$started"
    gateway_port=$("$port_tool" port)
    start gateway run "$work/services.bc" gateway "$gateway_port" "http://127.0.0.1:$peer_port/greet"
    ready "$gateway_port" "$started"
    post "$gateway_port" /welcome '{"version":1,"name":"A"}' 502
    case "$fault" in
        malformed) grep '^upstream-serialization:' "$work/body" > /dev/null ;;
        status) grep '^upstream-status: HTTP 503\.' "$work/body" > /dev/null ;;
        *) grep '^upstream-contract:' "$work/body" > /dev/null ;;
    esac
    "$panack" run "$work/probe.bc" "http://127.0.0.1:$peer_port/echo" "http://127.0.0.1:$peer_port/health" > "$work/wire.log"
    cmp "$work/probe.expected" "$work/wire.log"
    stop
done
unused_port=$("$port_tool" port)
gateway_port=$("$port_tool" port)
while [ "$unused_port" = "$gateway_port" ]; do gateway_port=$("$port_tool" port); done
start gateway run "$work/services.bc" gateway "$gateway_port" "http://127.0.0.1:$unused_port/greet"
ready "$gateway_port" "$started"
post "$gateway_port" /welcome '{"version":1,"name":"A"}' 502
grep '^transport:' "$work/body" > /dev/null
stop
for invalid_port in 0 65536 abc; do
    if "$panack" run "$work/services.bc" greeting "$invalid_port" > "$work/invalid.log" 2> "$work/invalid.err"; then
        echo 'invalid port accepted' >&2; exit 1
    fi
    grep -Fx 'Port must be 1 to 65535.' "$work/invalid.err" > /dev/null
done
"$panack" init "$work/shared" --http > "$work/share.log" 2>&1
cp examples/network/typed_http/src/*.panack "$work/shared/src/"
(cd "$work/shared"; "$panack" pack --output "$work/typed-http.tar.gz") >> "$work/share.log" 2>&1
mkdir "$work/relocated"
tar -xzf "$work/typed-http.tar.gz" -C "$work/relocated"
"$panack" compile --project "$work/relocated/panack.json" -o "$work/relocated.bc" >> "$work/share.log" 2>&1
relocated_port=$("$port_tool" port)
start relocated run "$work/relocated.bc" greeting "$relocated_port"
ready "$relocated_port" "$started"
post "$relocated_port" /greet '{"version":1,"name":"Ada"}' 200
printf '{"version":1,"message":"Hello, Ada!"}' > "$work/expected"
cmp "$work/expected" "$work/body"
stop
printf 'Typed HTTP services: round trips, contract rejection, framing and cleanup passed\n'
