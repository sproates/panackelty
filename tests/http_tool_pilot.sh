#!/bin/sh
# Application-only acceptance on a published toolchain, with isolated user state.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
panack=${PANACK_RELEASE_PANACK:?set PANACK_RELEASE_PANACK to an absolute installed panack}
[ "$#" = 1 ] || { echo 'usage: http_tool_pilot.sh NEW_RESULTS_DIRECTORY' >&2; exit 2; }
[ ! -e "$1" ] && [ ! -L "$1" ] || { echo 'results already exist' >&2; exit 1; }
mkdir "$1"
work=$(CDPATH= cd -- "$1" && pwd -P)
pid=
cleanup() {
    status=$?
    if [ -n "$pid" ]; then kill -KILL "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :; fi
    if [ "$status" -ne 0 ]; then
        for log in "$work"/*.log; do [ ! -f "$log" ] || cat "$log" >&2; done
    fi
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
mkdir "$work/home" "$work/caller" "$work/site"
# Child processes alone receive this home. The supplied runtime is never updated.
export HOME="$work/home"
start=$(date +%s)
sh "$root/scripts/http_tool_pilot.sh" "$panack" "$work/build" > "$work/build.log" 2>&1
built=$(date +%s)
archive=$work/build/http-server-pilot-0.1.0.tar.gz
"$panack" install "$archive" --sha256 "$(awk '{print $1}' "$archive.sha256")" --offline > "$work/install.log" 2>&1
installed=$(date +%s)
(cd "$work/caller" && "$panack" http-server-pilot --version) > "$work/version.log"
grep -x 'panackelty-http-server 1' "$work/version.log" >/dev/null
"$panack" info http-server-pilot > "$work/info.log"
grep -x '0.1.0' "$work/info.log" >/dev/null
"$panack" http-server-pilot --help > "$work/help.log"
grep -F -- '--root DIRECTORY' "$work/help.log" >/dev/null
# Relocation and source independence: neither publisher tree nor archive remains
# at its original path during execution.
mv "$work/build" "$work/publisher-moved"
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror "$root/tests/http_client.c" -o "$work/client"
port=$("$work/client" port)
printf 'pilot index' > "$work/site/index.html"
printf 'a\000b' > "$work/site/binary.txt"
printf 'spaced name' > "$work/site/a b.txt"
printf 'private' > "$work/private.txt"
ln -s ../private.txt "$work/site/outside"
(cd "$work/caller" && exec "$panack" http-server-pilot --root "$work/site" --port "$port" --no-cache --noindex) > "$work/server.log" 2> "$work/server-error.log" &
pid=$!
ready=false
for attempt in 1 2 3 4 5 6 7 8 9 10; do
    if curl --silent --max-time 2 "http://127.0.0.1:$port/" -o "$work/body"; then ready=true; break; fi
    kill -0 "$pid" || { echo 'server exited before readiness' >&2; exit 1; }
    sleep 0.1
done
"$ready" || { echo 'server readiness timeout' >&2; exit 1; }
cmp "$work/site/index.html" "$work/body"
status=$(curl --silent --show-error --max-time 5 -D "$work/headers" -o "$work/body" -w '%{http_code}' "http://127.0.0.1:$port/binary.txt")
[ "$status" = 200 ]
cmp "$work/site/binary.txt" "$work/body"
grep -i 'Cache-Control: no-store' "$work/headers" >/dev/null
grep -i 'X-Robots-Tag: noindex' "$work/headers" >/dev/null
curl --silent --show-error --fail --max-time 5 "http://127.0.0.1:$port/a%20b.txt" > "$work/body"
cmp "$work/site/a b.txt" "$work/body"
for pair in 'missing:404' 'outside:404' '%2e%2e/private.txt:400'; do
    path=${pair%:*}; expected=${pair#*:}
    status=$(curl --path-as-is --silent --show-error --max-time 5 -o "$work/body" -w '%{http_code}' "http://127.0.0.1:$port/$path")
    [ "$status" = "$expected" ] || { echo "$path returned $status, expected $expected" >&2; exit 1; }
done
kill -TERM "$pid"
for attempt in 1 2 3 4 5 6 7 8 9 10; do
    if ! kill -0 "$pid" 2>/dev/null; then break; fi
    sleep 0.1
done
if kill -0 "$pid" 2>/dev/null; then echo 'server shutdown timeout' >&2; exit 1; fi
wait "$pid"
pid=
[ ! -s "$work/server-error.log" ]
if "$panack" http-server-pilot --port invalid > "$work/invalid.log" 2>&1; then
    echo 'invalid port accepted' >&2; exit 1
else
    [ "$?" = 2 ]
fi
grep -F 'port must be an integer' "$work/invalid.log" >/dev/null
served=$(date +%s)
# Build a second application version without changing toolchain or server code.
project=$work/publisher-moved/project
sed 's/"version":"0.1.0"/"version":"0.1.1"/' "$project/panack.json" > "$work/manifest"
mv "$work/manifest" "$project/panack.json"
"$panack" deps update --project "$project/panack.json" > "$work/update-build.log" 2>&1
(cd "$project" && "$panack" pack --output "$work/http-server-pilot-0.1.1.tar.gz") >> "$work/update-build.log" 2>&1
packed_update=$(date +%s)
"$panack" update http-server-pilot --source "$work/http-server-pilot-0.1.1.tar.gz" --offline > "$work/update.log" 2>&1
"$panack" info http-server-pilot > "$work/info.log"
grep -x '0.1.1' "$work/info.log" >/dev/null
"$panack" http-server-pilot --version > "$work/version.log"
grep -x 'panackelty-http-server 1' "$work/version.log" >/dev/null
updated=$(date +%s)
# A wrong archive digest must preserve the active revision.
if "$panack" update http-server-pilot --source "$work/http-server-pilot-0.1.1.tar.gz" --sha256 0000000000000000000000000000000000000000000000000000000000000000 --offline > "$work/rejected.log" 2>&1; then
    echo 'wrong digest accepted' >&2; exit 1
fi
grep -F 'Application archive checksum mismatch' "$work/rejected.log" >/dev/null
"$panack" info http-server-pilot > "$work/after-rejection.log"
cmp "$work/info.log" "$work/after-rejection.log"
"$panack" rollback http-server-pilot > "$work/rollback.log" 2>&1
"$panack" info http-server-pilot > "$work/info.log"
grep -x '0.1.0' "$work/info.log" >/dev/null
"$panack" http-server-pilot --version > "$work/version.log"
grep -x 'panackelty-http-server 1' "$work/version.log" >/dev/null
rolled_back=$(date +%s)
"$panack" uninstall http-server-pilot > "$work/uninstall.log" 2>&1
if "$panack" http-server-pilot --version > "$work/removed.log" 2>&1; then echo 'uninstalled command still runs' >&2; exit 1; fi
# Built-in command ownership has not been replaced by the pilot.
"$panack" http-server --version > "$work/bundled.log"
grep -x 'panackelty-http-server 1' "$work/bundled.log" >/dev/null
{
    printf 'phase\tseconds\n'
    printf 'build\t%s\ninstall\t%s\nserve-and-errors\t%s\n' "$((built-start))" "$((installed-built))" "$((served-installed))"
    printf 'update-build\t%s\nupdate\t%s\nrollback-and-rejection\t%s\n' "$((packed_update-served))" "$((updated-packed_update))" "$((rolled_back-updated))"
    printf 'total\t%s\n' "$(($(date +%s)-start))"
} > "$work/timings.tsv"
cat "$work/timings.tsv"
printf 'PASS independent HTTP application lifecycle\n'
