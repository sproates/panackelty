#!/bin/sh
# Exercise the internal official preparation path over real local TLS. This
# validates transport/extraction only, not publisher admission by a local URL.
. tests/unit/harness/common.sh
pid=
trap 'status=$?; if [ -n "$pid" ]; then kill "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :; fi; if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
mkdir -p "$work/app/src" "$work/extract" "$work/reject"
version=$(cat VERSION)
export PANACKELTY_VERSION=$version
cat > "$work/app/panack.json" <<JSON
{"schema":1,"package":"panackelty.http_server","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{},"dependencies":{},"commands":{"http-server":"main.panack"}}
JSON
printf 'main(): Void {}\n' > "$work/app/src/main.panack"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/lib.tar.gz" -C "$work/app" .
hash=$(shasum -a 256 "$work/lib.tar.gz"); hash=${hash%% *}
openssl req -x509 -newkey rsa:2048 -nodes -days 1 -subj /CN=localhost \
    -addext 'subjectAltName=DNS:localhost' -keyout "$work/test.key" -out "$work/test.crt" > "$work/cert.log" 2>&1
CURL_CA_BUNDLE=$work/test.crt; export CURL_CA_BUNDLE
node tests/package_https_fixture.cjs "$work" > "$work/server.log" 2>&1 & pid=$!
attempt=0
while [ ! -s "$work/port" ]; do
    kill -0 "$pid" || fail 'TLS fixture exited'
    attempt=$((attempt+1)); test "$attempt" -lt 100 || fail 'TLS fixture readiness timeout'; sleep 0.1
done
url=https://localhost:$(cat "$work/port")/redirect.tar.gz
tool() { "$root/panack-vm" run "$root/build/tools/panack-packages.bc" "$@"; }
case_name=http-official-preparation-verified-https-extraction
tool app-http-extract "$url" "$work/extract" "$hash" online > "$work/out" 2> "$work/error"
contains "$work/out" "$hash"
cmp "$work/app/panack.json" "$work/extract/source/panack.json" || fail 'publisher manifest changed'
if tool app-extract "$url" "$work/reject" "$hash" online > "$work/out" 2> "$work/error"; then fail 'ordinary acquisition granted reserved command'; fi
contains "$work/error" 'reserved application command'
if tool app-http-extract "$url" "$work/reject" 0000000000000000000000000000000000000000000000000000000000000000 online > "$work/out" 2> "$work/error"; then fail 'wrong archive digest accepted'; fi
contains "$work/error" 'checksum mismatch'
test ! -e "$work/reject/source" || fail 'rejected source was published'
pass
