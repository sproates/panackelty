#!/bin/sh
# Reuse the established TLS protocol fixture; no external service is contacted.
. tests/unit/harness/common.sh
pid=
cleanup() {
    status=$?
    if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" "$work/server.log" >&2 2>/dev/null || :; fi
    if [ -n "$pid" ]; then kill "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :; fi
    rm -rf "$work"
}
trap cleanup 0
HOME="$work/home"; export HOME
mkdir -p "$HOME" "$work/app/src"
version=$(cat VERSION)
cat > "$work/app/panack.json" <<JSON
{"schema":1,"package":"example.https_tool","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{},"dependencies":{},"commands":{"https-tool":"main.panack"}}
JSON
printf 'main(): Void { print("downloaded tool") }\n' > "$work/app/src/main.panack"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/lib.tar.gz" -C "$work/app" .
openssl req -x509 -newkey rsa:2048 -nodes -days 1 -subj /CN=localhost \
    -addext 'subjectAltName=DNS:localhost' -keyout "$work/test.key" -out "$work/test.crt" > "$work/cert.log" 2>&1
CURL_CA_BUNDLE=$work/test.crt; export CURL_CA_BUNDLE
node tests/package_https_fixture.cjs "$work" > "$work/server.log" 2>&1 &
pid=$!
attempt=0
while [ ! -s "$work/port" ] && [ "$attempt" -lt 100 ]; do
    kill -0 "$pid" 2>/dev/null || fail 'TLS fixture exited'
    attempt=$((attempt+1)); sleep 0.1
done
[ -s "$work/port" ] || fail 'TLS fixture readiness timeout'
url=https://localhost:$(cat "$work/port")
case_name=application-https-redirect-and-recorded-digest
"$root/bin/panack" install "$url/redirect.tar.gz" > "$work/out" 2> "$work/error"
contains "$work/error" 'Installed: panack https-tool'
contains "$work/requests" '/redirect.tar.gz'
contains "$work/requests" '/lib.tar.gz'
registry=$HOME/.local/share/panackelty/applications-v1/registry
cp "$registry" "$work/before"
if "$root/bin/panack" install "$url/downgrade.tar.gz" > "$work/out" 2> "$work/error"; then fail 'HTTPS downgrade accepted'; fi
cmp "$registry" "$work/before" || fail 'failed network acquisition changed registry'
if "$root/bin/panack" install "$url/lib.tar.gz" --sha256 0000000000000000000000000000000000000000000000000000000000000000 > "$work/out" 2> "$work/error"; then fail 'wrong root digest accepted'; fi
contains "$work/error" 'checksum mismatch'
printf 'main(): Void { print("updated downloaded tool") }\n' > "$work/app/src/main.panack"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/lib.tar.gz" -C "$work/app" .
"$root/bin/panack" update https-tool > "$work/out" 2> "$work/error"
contains "$work/error" 'Updated application'
"$root/bin/panack" https-tool > "$work/out"
contains "$work/out" 'updated downloaded tool'
cp "$registry" "$work/before"
if "$root/bin/panack" update https-tool --offline > "$work/out" 2> "$work/error"; then fail 'unsupported offline root HTTPS update accepted'; fi
cmp "$registry" "$work/before" || fail 'offline rejection changed registry'
if "$root/bin/panack" update https-tool --source "$url/downgrade.tar.gz" > "$work/out" 2> "$work/error"; then fail 'update downgrade accepted'; fi
cmp "$registry" "$work/before" || fail 'downgrade update changed registry'
kill "$pid"; wait "$pid" 2>/dev/null || :; pid=
"$root/bin/panack" https-tool > "$work/out"
contains "$work/out" 'downloaded tool'
pass
