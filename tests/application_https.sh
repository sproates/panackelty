#!/bin/sh
# Reuse the established TLS protocol fixture; no external service is contacted.
. tests/unit/harness/common.sh
pid=
panack=${PANACK_HTTPS_COMMAND:-$root/bin/panack}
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
mkdir -p "$work/dependency/src"
cat > "$work/dependency/panack.json" <<JSON
{"schema":1,"package":"example.cached_dependency","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{"api":"api.panack"},"dependencies":{}}
JSON
printf 'pub pure message(): Str { "downloaded tool" }\n' > "$work/dependency/src/api.panack"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/other.tar.gz" -C "$work/dependency" .
cat > "$work/app/panack.json" <<JSON
{"schema":1,"package":"example.https_tool","version":"1.0.0","language":"modules-v1","toolchain":"$version","source":"src","exports":{},"dependencies":{"lib":{"archive":"$url/other.tar.gz"}},"commands":{"https-tool":"main.panack"}}
JSON
printf 'import lib/api as lib\nmain(): Void { print(lib.message()) }\n' > "$work/app/src/main.panack"
"$panack" deps lock --project "$work/app/panack.json" > "$work/out" 2> "$work/error"
rm -rf "$work/app/.panack_modules"
rm -f "$work/app/.panack-project.lock"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/lib.tar.gz" -C "$work/app" .
case_name=application-https-redirect-and-recorded-digest
"$panack" install "$url/redirect.tar.gz" > "$work/out" 2> "$work/error"
contains "$work/error" 'Installed: panack https-tool'
contains "$work/requests" '/redirect.tar.gz'
contains "$work/requests" '/lib.tar.gz'
registry=$HOME/.local/share/panackelty/applications-v1/registry
store=${registry%/registry}
first_revision=$(awk 'NR==1 {print $2}' "$registry")
first_digest=$(cat "$store/versions/$first_revision/archive-digest")
cp "$registry" "$work/before"
if "$panack" install "$url/downgrade.tar.gz" > "$work/out" 2> "$work/error"; then fail 'HTTPS downgrade accepted'; fi
cmp "$registry" "$work/before" || fail 'failed network acquisition changed registry'
if "$panack" install "$url/lib.tar.gz" --sha256 0000000000000000000000000000000000000000000000000000000000000000 > "$work/out" 2> "$work/error"; then fail 'wrong root digest accepted'; fi
contains "$work/error" 'checksum mismatch'
printf 'import lib/api as lib\nmain(): Void { print("updated " + lib.message()) }\n' > "$work/app/src/main.panack"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/lib.tar.gz" -C "$work/app" .
"$panack" update https-tool > "$work/out" 2> "$work/error"
contains "$work/error" 'Updated application'
"$panack" https-tool > "$work/out"
contains "$work/out" 'updated downloaded tool'
cp "$registry" "$work/before"
if "$panack" update https-tool --source "$url/downgrade.tar.gz" > "$work/out" 2> "$work/error"; then fail 'update downgrade accepted'; fi
cmp "$registry" "$work/before" || fail 'downgrade update changed registry'
pass

case_name=application-https-offline-pins-and-no-network
cp "$work/connections" "$work/connections-before"
second_revision=$(awk 'NR==1 {print $2}' "$registry")
second_digest=$(cat "$store/versions/$second_revision/archive-digest")
"$panack" update https-tool --offline > "$work/out" 2> "$work/error"
"$panack" https-tool > "$work/out"
contains "$work/out" 'updated downloaded tool'
for arguments in missing-pin wrong-pin wrong-url replacement-no-pin; do
    cp "$registry" "$work/before"
    case "$arguments" in
        missing-pin) set -- install "$url/redirect.tar.gz" --offline ;;
        wrong-pin) set -- install "$url/redirect.tar.gz" --offline --sha256 0000000000000000000000000000000000000000000000000000000000000000 ;;
        wrong-url) set -- install "$url/lib.tar.gz" --offline --sha256 "$second_digest" ;;
        replacement-no-pin) set -- update https-tool --source "$url/redirect.tar.gz" --offline ;;
    esac
    if "$panack" "$@" > "$work/out" 2> "$work/error"; then fail "accepted $arguments"; fi
    cmp "$registry" "$work/before" || fail 'offline failure changed registry'
done
"$panack" update https-tool --offline --sha256 "$first_digest" > "$work/out" 2> "$work/error"
"$panack" https-tool > "$work/out"
[ "$(cat "$work/out")" = 'downloaded tool' ] || fail 'offline explicit digest selected the wrong cached version'
cmp "$work/connections" "$work/connections-before" || fail 'offline commands opened a connection'
pass

case_name=application-https-offline-recovery-and-cleanup
kill "$pid"; wait "$pid" 2>/dev/null || :; pid=
# Isolate one retained recovery copy; other updates must not satisfy this lookup.
original_store=$store
HOME=$work/offline-home; export HOME
store=$HOME/.local/share/panackelty/applications-v1
registry=$store/registry
mkdir -p "$store/versions" "$store/recovery" "$store/receipts"
printf '%s\n' panackelty-applications-v1 > "$store/.owner"
: > "$registry"
cp -R "$original_store/recovery/$second_revision" "$store/recovery/app.zzzzzzzz"
cp "$original_store/receipts/$second_revision" "$store/receipts/app.zzzzzzzz"
# An unrelated damaged pair sorts first and must not block the intact match.
cp -R "$original_store/versions/$first_revision" "$store/versions/app.00000000"
cp -R "$original_store/recovery/$first_revision" "$store/recovery/app.00000000"
cp "$original_store/receipts/$first_revision" "$store/receipts/app.00000000"
printf 'altered\n' > "$store/versions/app.00000000/source/src/main.panack"
printf 'altered\n' > "$store/recovery/app.00000000/source/src/main.panack"
"$panack" install "$url/redirect.tar.gz" --sha256 "$second_digest" --offline > "$work/out" 2> "$work/error"
"$panack" https-tool > "$work/out"
contains "$work/out" 'updated downloaded tool'
"$panack" install "$url/redirect.tar.gz" --sha256 "$second_digest" --offline > "$work/out" 2> "$work/error"
contains "$work/error" 'Already installed'
# Only the damaged pair carries the first digest in this isolated store.
cp "$registry" "$work/before"
if "$panack" update https-tool --sha256 "$first_digest" --offline > "$work/out" 2> "$work/error"; then fail 'accepted altered cached source'; fi
cmp "$registry" "$work/before" || fail 'altered cache changed registration'
# Preserve the damaged pair outside the disposable cleanup fixture.
mv "$store/versions/app.00000000" "$work/damaged-original"
mv "$store/recovery/app.00000000" "$work/damaged-recovery"
rm "$store/receipts/app.00000000"
"$panack" uninstall https-tool > "$work/out" 2> "$work/error"
"$panack" cleanup > "$work/out" 2> "$work/error"
cp "$registry" "$work/before"
if "$panack" install "$url/redirect.tar.gz" --sha256 "$second_digest" --offline > "$work/out" 2> "$work/error"; then fail 'reused source after cleanup'; fi
cmp "$registry" "$work/before" || fail 'cache miss changed registry'
contains "$work/error" 'not in a verified retained revision'
pass
