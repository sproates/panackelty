#!/bin/sh
. tests/unit/harness/common.sh
server_pid=
cleanup() {
    status=$?
    if [ -n "$server_pid" ]; then kill -TERM "$server_pid" 2>/dev/null || :; wait "$server_pid" 2>/dev/null || :; fi
    if [ "$status" -ne 0 ]; then cat "$work/out" "$work/error" "$work/server-error" >&2 2>/dev/null || :; fi
    rm -rf "$work"
}
trap cleanup 0
panack=${PANACK_CREATION_COMMAND:-$root/bin/panack}
HOME=$work/home; export HOME
mkdir -p "$HOME" "$work/parent with spaces" "$work/caller"
case_name=project-create-run-pack-install
"$panack" init "$work/parent with spaces/hello-tool" --name example.hello > "$work/out" 2> "$work/error"
project=$work/parent\ with\ spaces/hello-tool
contains "$project/panack.json" 'example.hello'
contains "$project/panack.json" '"hello-tool":"main.panack"'
test -f "$project/panack.lock.json" || fail 'missing prepared lock'
(cd "$project"; "$panack" run) > "$work/out" 2> "$work/error"
contains "$work/out" 'Hello from Panackelty!'
(cd "$project"; "$panack" pack --output "$work/hello.tar.gz") > "$work/out" 2> "$work/error"
"$panack" install "$work/hello.tar.gz" --offline > "$work/out" 2> "$work/error"
(cd "$work/caller"; "$panack" hello-tool) > "$work/out" 2> "$work/error"
contains "$work/out" 'Hello from Panackelty!'
pass
case_name=project-init-refuses-conflicts-and-invalid-input
cp "$project/panack.json" "$work/before"
if "$panack" init "$project" > "$work/out" 2> "$work/error"; then fail 'nonempty project replaced'; fi
cmp "$project/panack.json" "$work/before" || fail 'project modified on refusal'
ln -s "$project" "$work/linked-tool"
if "$panack" init "$work/linked-tool" > "$work/out" 2> "$work/error"; then fail 'symlink destination accepted'; fi
for name in run http-server BadName; do
    if "$panack" init "$work/$name" > "$work/out" 2> "$work/error"; then fail 'invalid command name accepted'; fi
    test ! -e "$work/$name" || fail 'invalid name created destination'
done
if "$panack" init "$work/invalid-tool" --name 'bad/name' > "$work/out" 2> "$work/error"; then fail 'invalid package name accepted'; fi
if "$panack" init "$work/invalid-tool" --http --http > "$work/out" 2> "$work/error"; then fail 'duplicate option accepted'; fi
test ! -e "$work/invalid-tool" || fail 'invalid options created destination'
mkdir "$work/current-tool"
(cd "$work/current-tool"
    original=$(pwd -P)
    if "$panack" init . > "$work/out" 2> "$work/error"; then fail 'current-directory init accepted'; fi
    test "$(pwd -P)" = "$original" || fail 'current-directory refusal invalidated cwd'
    # macOS getcwd returns /private/tmp or /private/var for their public aliases.
    case "$original" in /private/tmp/*|/private/var/*) alias_path=${original#/private} ;; *) alias_path=$original ;; esac
    if "$panack" init "$alias_path" > "$work/out" 2> "$work/error"; then fail 'aliased current-directory init accepted'; fi
    test "$(pwd -P)" = "$original" || fail 'alias refusal invalidated caller cwd'
    test -d . || fail 'caller directory removed'
)
test -z "$(ls -A "$work/current-tool")" || fail 'refused current-directory init changed files'
mkdir "$work/empty-tool"
"$panack" init "$work/empty-tool" > "$work/out" 2> "$work/error"
test -f "$work/empty-tool/panack.lock.json" || fail 'empty destination unsupported'
mkdir "$project/child"
if (cd "$project/child"; "$panack" run) > "$work/out" 2> "$work/error"; then fail 'run searched parent project'; fi
pass
case_name=project-run-preserves-arguments-and-lock
cat > "$project/src/main.panack" <<'PANACK'
import stdlib/host as host
main(): Void { for argument in host.arguments() { print(argument) } }
PANACK
cp "$project/panack.lock.json" "$work/lock-before"
(cd "$project"; "$panack" run -- 'two words' --help) > "$work/out" 2> "$work/error"
printf 'two words\n--help\n' > "$work/expected"
cmp "$work/out" "$work/expected" || fail 'run changed application arguments'
cmp "$project/panack.lock.json" "$work/lock-before" || fail 'run rewrote lock'
pass
# The existing native peer allocates an ephemeral port; curl is only a test client.
make -s build/vm/http_client
fetch() {
    attempt=0
    until curl --noproxy '*' -fsS --max-time 1 "$1" > "$work/response" 2>/dev/null; do
        kill -0 "$server_pid" 2>/dev/null || fail 'HTTP server exited before responding'
        attempt=$((attempt + 1)); test "$attempt" -lt 100 || fail 'HTTP readiness timeout'
        sleep 0.1
    done
}
stop_server() { kill -TERM "$server_pid"; wait "$server_pid" 2>/dev/null || :; server_pid=; }
case_name=project-http-starter-relocation-and-live-response
"$panack" init "$work/status-tool" --http > "$work/out" 2> "$work/error"
test -f "$work/status-tool/vendor/http/panack.json" || fail 'bundled dependency missing'
mv "$work/status-tool" "$work/moved-service"
port=$("$root/build/vm/http_client" port)
(cd "$work/moved-service"; exec "$panack" run -- "$port") > "$work/server-out" 2> "$work/server-error" &
server_pid=$!
fetch "http://127.0.0.1:$port/status"
contains "$work/response" 'Hello from Panackelty!'
stop_server
(cd "$work/moved-service"; "$panack" pack --output "$work/status.tar.gz") > "$work/out" 2> "$work/error"
pass
case_name=bundled-http-discovery-ownership-and-live-response
"$panack" list > "$work/out"; contains "$work/out" http-server
"$panack" info http-server > "$work/out"; contains "$work/out" 'Owner: Panackelty distribution'
for operation in update uninstall rollback repair; do
    if "$panack" "$operation" http-server > "$work/out" 2> "$work/error"; then fail 'bundled ownership bypassed'; fi
    contains "$work/error" 'belongs to the Panackelty distribution'
done
printf 'served by bundled panack\n' > "$work/caller/index.html"
port=$("$root/build/vm/http_client" port)
(cd "$work/caller"; exec "$panack" http-server --root . --port "$port") > "$work/server-out" 2> "$work/server-error" &
server_pid=$!
fetch "http://127.0.0.1:$port/"
contains "$work/response" 'served by bundled panack'
stop_server
pass
