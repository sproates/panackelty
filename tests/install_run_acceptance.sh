#!/bin/sh
# Joined author/consumer journey using packaged artifacts and disposable homes.
. tests/unit/harness/common.sh
server_pid=
trap 'status=$?; if [ -n "$server_pid" ]; then kill -TERM "$server_pid" 2>/dev/null || :; wait "$server_pid" 2>/dev/null || :; fi; if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" "$work/server-error" >&2 2>/dev/null || :; fi; rm -rf "$work"' 0
measure() {
    label=$1; shift
    /usr/bin/time -p "$@" > "$work/out" 2> "$work/error"
    elapsed=$(awk '$1=="real" {value=$2} END {print value}' "$work/error")
    printf 'MEASURE\t%s\t%s\n' "$label" "$elapsed"
}
make -o panack-vm -o explain-tool -o build/tools/http-server.bc install DESTDIR="$work/stage" PREFIX=/panackelty > "$work/install.log"
make -s build/vm/http_client
version=$(cat VERSION)
COPYFILE_DISABLE=1 tar --format ustar -czf "$work/runtime.tar.gz" -C "$work/stage" panackelty
if command -v sha256sum >/dev/null; then digest=$(sha256sum < "$work/runtime.tar.gz"); else digest=$(shasum -a 256 < "$work/runtime.tar.gz"); fi
digest=${digest%% *}
# Start shell discovery with system tools only; no inherited user PATH or rc files.
if [ -x /bin/zsh ]; then shell=/bin/zsh; else shell=/bin/bash; fi
install_home() {
    HOME=$work/$1; export HOME
    mkdir "$HOME"
    unset ZDOTDIR SUDO_USER
    SHELL=$shell; export SHELL
    measure "$1-runtime-install" sh scripts/install.sh --version "$version" --archive "$work/runtime.tar.gz" --sha256 "$digest" --configure-path
    env -i HOME="$HOME" SHELL="$shell" PATH=/usr/bin:/bin:/usr/sbin:/sbin "$shell" -lic 'command -v panack' > "$work/discovery" 2> "$work/shell-error"
    test "$(cat "$work/discovery")" = "$HOME/.local/bin/panack" || fail 'fresh shell did not discover installed panack'
    panack=$HOME/.local/bin/panack
    "$panack" --version > "$work/out"; contains "$work/out" "$version"
}
case_name=install-run-author-consumer-journey
install_home author
mkdir "$work/projects" "$work/downloads" "$work/elsewhere"
measure project-init "$panack" init "$work/projects/hello-tool"
(cd "$work/projects/hello-tool"; measure project-first-run "$panack" run)
contains "$work/out" 'Hello from Panackelty!'
(cd "$work/projects/hello-tool"; measure project-repeat-run "$panack" run --frozen)
contains "$work/out" 'Hello from Panackelty!'
(cd "$work/projects/hello-tool"; "$panack" pack --output "$work/downloads/hello-v1.tar.gz") > "$work/out" 2> "$work/error"
printf 'main(): Void { print("Hello version two!") }\n' > "$work/projects/hello-tool/src/main.panack"
(cd "$work/projects/hello-tool"; "$panack" pack --output "$work/downloads/hello-v2.tar.gz") > "$work/out" 2> "$work/error"
# Exercise the accepted stateful status service using only the generated project.
"$panack" init "$work/projects/status-tool" --http > "$work/out"
awk '/^```panack$/ {copy=1; next} /^```$/ && copy {exit} copy {print}' docs/guides/SHARE_A_TOOL.md > "$work/projects/status-tool/src/main.panack"
port=$("$root/build/vm/http_client" port)
(cd "$work/projects/status-tool"; exec "$panack" run -- "$port") > "$work/server-out" 2> "$work/server-error" & server_pid=$!
attempt=0
until curl --noproxy '*' -sS --max-time 1 "http://127.0.0.1:$port/" > "$work/response" 2>/dev/null; do
    kill -0 "$server_pid" 2>/dev/null || fail 'status server exited'
    attempt=$((attempt+1)); test "$attempt" -lt 200 || fail 'status service readiness timeout'; sleep 0.1
done
curl --noproxy '*' -fsS --max-time 2 "http://127.0.0.1:$port/status" > "$work/response"
grep -Eq '^Requests counted: 1; uptime: [0-9]+\.[0-9]{3} seconds$' "$work/response" || fail 'first status response'
curl --noproxy '*' -fsS --max-time 2 "http://127.0.0.1:$port/status" > "$work/response"
grep -Eq '^Requests counted: 2; uptime: [0-9]+\.[0-9]{3} seconds$' "$work/response" || fail 'shared counter/decimal uptime'
kill -TERM "$server_pid"; wait "$server_pid" 2>/dev/null || :; server_pid=
install_home consumer
# The recipient needs only the archive, not the publisher's working tree.
mv "$work/projects" "$work/author-projects-removed"
measure application-install "$panack" install "$work/downloads/hello-v1.tar.gz" --offline
(cd "$work/elsewhere"; "$panack" hello-tool) > "$work/out"
contains "$work/out" 'Hello from Panackelty!'
i=1
while [ "$i" -le 5 ]; do measure "small-warm-launch-$i" "$panack" hello-tool; contains "$work/out" 'Hello from Panackelty!'; i=$((i+1)); done
measure application-update "$panack" update hello-tool --source "$work/downloads/hello-v2.tar.gz" --offline
"$panack" hello-tool > "$work/out"; contains "$work/out" 'Hello version two!'
measure application-rollback "$panack" rollback hello-tool
"$panack" hello-tool > "$work/out"; contains "$work/out" 'Hello from Panackelty!'
rm "$work/downloads/hello-v1.tar.gz" "$work/downloads/hello-v2.tar.gz"
measure application-repair "$panack" repair hello-tool --offline
"$panack" hello-tool > "$work/out"; contains "$work/out" 'Hello from Panackelty!'
if "$panack" update hello-tool --source "$work/downloads/missing.tar.gz" --offline > "$work/out" 2> "$work/error"; then fail 'missing publisher accepted'; fi
"$panack" hello-tool > "$work/out"; contains "$work/out" 'Hello from Panackelty!'
pass
case_name=install-run-bounded-asset-cost
# Test data only: add assets while keeping the program's work identical.
"$panack" init "$work/asset-tool" > "$work/out"
mkdir "$work/asset-tool/src/assets"
dd if=/dev/zero of="$work/asset-tool/src/assets/blob" bs=1048576 count=8 2> "$work/dd.log"
i=1; while [ "$i" -le 256 ]; do printf 'asset %s\n' "$i" > "$work/asset-tool/src/assets/file-$i"; i=$((i+1)); done
(cd "$work/asset-tool"; "$panack" pack --output "$work/downloads/assets.tar.gz") > "$work/out" 2> "$work/error"
measure asset-application-install "$panack" install "$work/downloads/assets.tar.gz" --offline
i=1
while [ "$i" -le 5 ]; do measure "asset-warm-launch-$i" "$panack" asset-tool; contains "$work/out" 'Hello from Panackelty!'; i=$((i+1)); done
manager=$HOME/.local/opt/panackelty-installer
generation=$(cat "$manager/active")
registry=$manager/generations/$generation/registry
# Report physical allocated storage, retaining byte/file-count context above.
store=$HOME/.local/share/panackelty/applications-v1
for name in hello-tool asset-tool; do
    revision=$(awk -v name="$name" '$1==name {print $2}' "$registry")
    test -n "$revision" || fail 'missing measured revision'
    printf 'STORAGE_KIB\t%s-original\t%s\n' "$name" "$(du -sk "$store/versions/$revision" | awk '{print $1}')"
    printf 'STORAGE_KIB\t%s-recovery\t%s\n' "$name" "$(du -sk "$store/recovery/$revision" | awk '{print $1}')"
    i=1
    while [ "$i" -le 5 ]; do
        measure "$name-direct-vm-$i" "$store/versions/$revision/runtime/panack-vm" run "$store/versions/$revision/commands-bytecode/$name.bc"
        contains "$work/out" 'Hello from Panackelty!'
        i=$((i+1))
    done
done
pass
