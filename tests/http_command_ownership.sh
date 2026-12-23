#!/bin/sh
# Local managed-installation acceptance. Seed a verified retained publisher
# revision, then exercise the public offline lifecycle without a live release.
. tests/unit/harness/common.sh
trap 'status=$?; if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
make -o panack-vm -o package-tool -o explain-tool -o build/tools/http-server.bc install DESTDIR="$work/stage" PREFIX=/panackelty > "$work/install.log"
HOME=$work/home; export HOME
mkdir "$HOME"
version=$(cat VERSION)
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/runtime.tar.gz" -C "$work/stage" panackelty
digest=$(shasum -a 256 "$work/runtime.tar.gz"); digest=${digest%% *}
env -u SUDO_USER sh scripts/install.sh --version "$version" --archive "$work/runtime.tar.gz" --sha256 "$digest" --no-configure-path > "$work/out" 2> "$work/error"
prefix=$HOME/.local/opt/panackelty-installer
panack=$HOME/.local/bin/panack
store=$HOME/.local/share/panackelty/applications-v1
vm=$root/panack-vm
package_tool=$root/build/tools/panack-packages.bc
export PANACKELTY_VERSION=$version PANACKELTY_STDLIB_PATH=$root/src/stdlib
tool() { "$vm" run "$package_tool" "$@"; }
registry() { printf '%s/generations/%s/registry\n' "$prefix" "$(cat "$prefix/active")"; }
current() { awk '$1=="http-server" {print $2}' "$(registry)"; }
reject() {
    message=$1; shift
    if "$@" > "$work/out" 2> "$work/error"; then fail "accepted: $message"; fi
    contains "$work/error" "$message"
}
seed() {
    revision=app.fixture$1
    capsule=$store/versions/$revision
    mkdir -p "$capsule/source/src" "$capsule/runtime" "$capsule/commands-bytecode" "$store/receipts"
    cat > "$capsule/source/panack.json" <<JSON
{"schema":1,"package":"panackelty.http_server","version":"1.0.$1","language":"modules-v1","toolchain":"$version","source":"src","exports":{},"dependencies":{},"commands":{"http-server":"main.panack"}}
JSON
    printf 'main(): Void { print("independent HTTP %s") }\n' "$1" > "$capsule/source/src/main.panack"
    COPYFILE_DISABLE=1 tar --format ustar -czf "$work/http.tar.gz" -C "$capsule/source" .
    hash=$(shasum -a 256 "$work/http.tar.gz"); hash=${hash%% *}
    printf '%s\n' "$hash" > "$capsule/archive-digest"
    cat > "$capsule/http-release.json" <<JSON
{"id":101,"url":"https://api.github.com/repos/sproates/panackelty/releases/101","tag_name":"http-server-v1.0.$1","draft":false,"assets":[{"id":201,"name":"panack-http-server-1.0.$1.tar.gz","state":"uploaded","browser_download_url":"https://github.com/sproates/panackelty/releases/download/http-server-v1.0.$1/panack-http-server-1.0.$1.tar.gz","digest":"sha256:$hash"}]}
JSON
    tool http-release-receipt "$capsule/http-release.json" "1.0.$1" > "$capsule/http-receipt"
    sed -n '4p' "$capsule/http-receipt" > "$capsule/source-location"
    printf 'official-http-v1\n' > "$capsule/source-kind"
    printf 'application-lifecycle-v1\n' > "$capsule/lifecycle"
    tool app-http-metadata "$capsule/source" > "$capsule/metadata"
    printf 'http-server\n' > "$capsule/commands"
    tool app-http-prepare "$capsule/source" http-server > "$work/resolved.json"
    "$vm" run "$root/bootstrap/compiler-v10.bc" compile --resolved-project "$work/resolved.json" -o "$capsule/commands-bytecode/http-server.bc" > "$work/out"
    cp "$vm" "$capsule/runtime/panack-vm"; chmod 700 "$capsule/runtime/panack-vm"
    tool app-hash "$capsule" > "$store/receipts/$revision"
}
case_name=http-bundle-and-generic-ownership
"$panack" http-server --version > "$work/out"; contains "$work/out" 'panackelty-http-server 1'
"$panack" uninstall http-server > "$work/out"; contains "$work/out" 'no independent override'
seed 0
reject 'reserved application command' "$panack" install --path "$capsule/source" --offline
reject 'reserved application command' "$panack" install "$work/http.tar.gz" --offline
reject 'replacement sources' "$panack" update http-server --source "$work/http.tar.gz" --offline
mv "$store/receipts" "$store/receipts-owned"
ln -s receipts-owned "$store/receipts"
reject 'not an owned directory' "$panack" update http-server --offline
rm "$store/receipts"; mv "$store/receipts-owned" "$store/receipts"
pass
case_name=http-opt-in-dispatch-and-idempotence
"$panack" update http-server --version 1.0.0 --offline > "$work/out" 2> "$work/error"
first=$(current); test -n "$first" || fail 'HTTP selection missing'
"$panack" http-server > "$work/out"; contains "$work/out" 'independent HTTP 0'
"$prefix/current/bin/panack-http-server" > "$work/out"; contains "$work/out" 'independent HTTP 0'
"$panack" info http-server > "$work/out"; contains "$work/out" 'Owner: Panackelty official HTTP application'
"$panack" list > "$work/out"; test "$(grep -c '^http-server ' "$work/out")" = 1 || fail 'duplicate HTTP listing'
before=$(cat "$prefix/active")
"$panack" update http-server --version 1.0.0 --offline > "$work/out" 2> "$work/error"
test "$(cat "$prefix/active")" = "$before" || fail 'identical update changed generation'
pass
case_name=http-official-discovery-and-immutable-release-identity
mkdir "$work/network-bin"
cp "$store/versions/$first/http-release.json" "$work/network-release.json"
HTTP_TEST_RELEASE=$work/network-release.json; HTTP_TEST_REQUESTS=$work/requests; export HTTP_TEST_RELEASE HTTP_TEST_REQUESTS
cat > "$work/network-bin/curl" <<'SH'
#!/bin/sh
set -eu
output=; previous=
for argument do
    if [ "$previous" = --output ]; then output=$argument; fi
    previous=$argument
done
printf '%s\n' "$argument" >> "$HTTP_TEST_REQUESTS"
case "$argument" in
    'https://api.github.com/repos/sproates/panackelty/releases?per_page=25&page=1')
        { printf '['; cat "$HTTP_TEST_RELEASE"; printf ']'; } > "$output" ;;
    https://api.github.com/repos/sproates/panackelty/releases/tags/http-server-v1.0.0)
        cp "$HTTP_TEST_RELEASE" "$output" ;;
    *) exit 97 ;;
esac
printf '200'
SH
chmod +x "$work/network-bin/curl"
PATH="$work/network-bin:$PATH" "$panack" update http-server > "$work/out" 2> "$work/error"
test "$(cat "$prefix/active")" = "$before" || fail 'online identical update changed generation'
test "$(wc -l < "$work/requests" | tr -d ' ')" = 2 || fail 'unexpected discovery requests'
sed 's/"id":201/"id":202/' "$work/network-release.json" > "$work/changed-release.json"
mv "$work/changed-release.json" "$work/network-release.json"
reject 'release identity changed' env PATH="$work/network-bin:$PATH" "$panack" update http-server --version 1.0.0
test "$(cat "$prefix/active")" = "$before" || fail 'changed published identity activated'
pass
case_name=http-damage-refuses-fallback-and-exact-repair
printf damaged >> "$store/versions/$first/commands-bytecode/http-server.bc"
reject 'installed application changed' "$panack" http-server
"$panack" repair http-server --offline > "$work/out" 2> "$work/error"
"$panack" http-server > "$work/out"; contains "$work/out" 'independent HTTP 0'
"$panack" rollback http-server > "$work/out" 2> "$work/error"
"$panack" http-server --version > "$work/out"; contains "$work/out" 'panackelty-http-server 1'
pass
case_name=http-update-rollback-uninstall-and-retained-offline-reuse
"$panack" update http-server --version 1.0.0 --offline > "$work/out" 2> "$work/error"
seed 1
"$panack" update http-server --offline > "$work/out" 2> "$work/error"
"$panack" http-server > "$work/out"; contains "$work/out" 'independent HTTP 1'
cp "$store/versions/app.fixture0/http-release.json" "$work/network-release.json"
before=$(cat "$prefix/active")
reject 'cannot downgrade' env PATH="$work/network-bin:$PATH" "$panack" update http-server
test "$(cat "$prefix/active")" = "$before" || fail 'default discovery downgraded HTTP selection'
"$panack" rollback http-server > "$work/out" 2> "$work/error"
"$panack" http-server > "$work/out"; contains "$work/out" 'independent HTTP 0'
pass
case_name=http-failed-publication-and-mutation-exclusion
before=$(cat "$prefix/active")
mkdir "$prefix/.manager-lock-v3"
reject 'locked' "$panack" update http-server --version 1.0.1 --offline
rmdir "$prefix/.manager-lock-v3"
mkdir "$work/fault-bin"
cat > "$work/fault-bin/mv" <<'SH'
#!/bin/sh
for argument do case "$argument" in */active) exit 1 ;; esac; done
exec /bin/mv "$@"
SH
chmod +x "$work/fault-bin/mv"
reject 'generation publication failed' env PATH="$work/fault-bin:$PATH" "$panack" update http-server --version 1.0.1 --offline
test "$(cat "$prefix/active")" = "$before" || fail 'failed update changed selection'
"$panack" http-server > "$work/out"; contains "$work/out" 'independent HTTP 0'
pass
case_name=http-compatible-runtime-switch-preserves-pin
printf '9.0.0\n' > "$work/stage/panackelty/share/panackelty/VERSION"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/new-runtime.tar.gz" -C "$work/stage" panackelty
hash=$(shasum -a 256 "$work/new-runtime.tar.gz"); hash=${hash%% *}
before_revision=$(current)
env -u SUDO_USER sh scripts/install.sh --version 9.0.0 --archive "$work/new-runtime.tar.gz" --sha256 "$hash" --no-configure-path > "$work/out" 2> "$work/error"
test "$(current)" = "$before_revision" || fail 'installer replaced independent HTTP revision'
"$panack" http-server > "$work/out"; contains "$work/out" 'independent HTTP 0'
"$panack" toolchain use "$version" > "$work/out" 2> "$work/error"
test "$(current)" = "$before_revision" || fail 'toolchain switch replaced independent HTTP revision'
pass
case_name=http-incompatible-runtime-refusal-and-explicit-return-to-bundle
printf '9.1.0\n' > "$work/stage/panackelty/share/panackelty/VERSION"
rm "$work/stage/panackelty/share/panackelty/http-command-ownership"
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/old-runtime.tar.gz" -C "$work/stage" panackelty
hash=$(shasum -a 256 "$work/old-runtime.tar.gz"); hash=${hash%% *}
before=$(cat "$prefix/active")
reject 'cannot retain official HTTP ownership' env -u SUDO_USER sh scripts/install.sh --version 9.1.0 --archive "$work/old-runtime.tar.gz" --sha256 "$hash" --no-configure-path
test "$(cat "$prefix/active")" = "$before" || fail 'incompatible installer changed selection'
reject 'cannot retain official HTTP ownership' "$panack" toolchain use 9.1.0
"$panack" uninstall http-server > "$work/out" 2> "$work/error"
"$panack" http-server --version > "$work/out"; contains "$work/out" 'panackelty-http-server 1'
"$panack" toolchain use 9.1.0 > "$work/out" 2> "$work/error"
"$panack" cleanup > "$work/out" 2> "$work/error"
"$panack" http-server --version > "$work/out"; contains "$work/out" 'panackelty-http-server 1'
pass
