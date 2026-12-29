#!/bin/sh
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
[ "$#" = 4 ] || { echo 'usage: http_published_install.sh MANAGER_VERSION HTTP_VERSION RUNTIME_VERSION NEW_RESULTS_DIRECTORY' >&2; exit 2; }
manager_version=$1 http_version=$2 required_runtime=$3
for version in "$manager_version" "$http_version" "$required_runtime"; do
    printf '%s\n' "$version" | grep -Eq '^[0-9]+\.[0-9]+\.[0-9]+(-alpha\.[0-9]+)?$' || exit 2
done
[ ! -e "$4" ] && [ ! -L "$4" ] || { echo 'results already exist' >&2; exit 2; }
mkdir "$4"
work=$(CDPATH= cd -- "$4" && pwd -P)
start=$(date +%s)
pid=
cleanup() {
    result=$?
    if [ -n "$pid" ]; then kill "$pid" 2>/dev/null || :; wait "$pid" 2>/dev/null || :; fi
    if [ "$result" != 0 ]; then
        for log in "$work"/*.log; do [ ! -f "$log" ] || cat "$log" >&2; done
    fi
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
mkdir "$work/home" "$work/assets" "$work/site"
export HOME="$work/home"
gh release download http-server-v$http_version --repo sproates/panackelty --dir "$work/assets"
(cd "$work/assets" && shasum -a 256 -c panack-http-server-$http_version.tar.gz.sha256)
grep -Fx "toolchain=$required_runtime" "$work/assets/provenance.txt"
sh "$root/scripts/install.sh" --version "$manager_version" --no-configure-path --bin-dir "$work/home/bin" > "$work/runtime.log" 2>&1
panack="$HOME/bin/panack"
"$panack" --version | tee "$work/manager-version.log"
grep -Fx "panack $manager_version (bytecode 10)" "$work/manager-version.log"
if [ "$required_runtime" != "$manager_version" ]; then
    "$panack" toolchain install "$required_runtime" > "$work/retained-runtime.log" 2>&1
fi
acquired=$(date +%s)
prefix="$HOME/.local/opt/panackelty-installer"
store="$HOME/.local/share/panackelty/applications-v1"
registry() { printf '%s/generations/%s/registry\n' "$prefix" "$(cat "$prefix/active")"; }
current() { awk '$1=="http-server" {print $2}' "$(registry)"; }
"$panack" info http-server > "$work/bundled.log"
"$panack" update http-server --version "$http_version" > "$work/update.log" 2>&1
"$panack" info http-server > "$work/info.log"
grep -Fx "$http_version" "$work/info.log"
grep -F "$required_runtime" "$work/info.log"
first=$(current)
case "$first" in app.*) ;; *) echo 'Invalid installed revision' >&2; exit 1 ;; esac
pin=$(awk '$1=="http-server" {print $3}' "$(registry)")
"$panack" http-server --version > "$work/version.log"
grep -Fx 'panackelty-http-server 1' "$work/version.log"
printf 'published independent HTTP\n' > "$work/site/index.html"
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror "$root/tests/http_client.c" -o "$work/client"
port=$("$work/client" port)
"$panack" http-server --root "$work/site" --port "$port" --no-cache --noindex > "$work/server.log" 2>&1 & pid=$!
curl --fail --silent --show-error --retry 10 --retry-connrefused --retry-delay 1 --max-time 2 "http://127.0.0.1:$port/" > "$work/body"
cmp "$work/site/index.html" "$work/body"
kill "$pid"; wait "$pid"; pid=
"$panack" update http-server > "$work/discovery.log" 2>&1
test "$(current)" = "$first"
"$panack" update http-server --offline > "$work/offline.log" 2>&1
test "$(current)" = "$first"
"$panack" repair http-server --offline > "$work/repair.log" 2>&1
# Withhold both payload copies only inside this disposable installation. The
# real publisher must restore the original pinned revision from its small record.
mv "$store/versions/$first" "$work/held-version"
mv "$store/recovery/$first" "$work/held-recovery"
if "$panack" repair http-server --offline > "$work/missing.log" 2>&1; then echo 'Offline repair accepted missing payloads' >&2; exit 1; fi
"$panack" repair http-server > "$work/online-repair.log" 2>&1
test "$(awk '$1=="http-server" {print $3}' "$(registry)")" = "$pin"
"$panack" http-server --version > "$work/repaired-version.log"
cmp "$work/version.log" "$work/repaired-version.log"
"$panack" rollback http-server > "$work/rollback.log" 2>&1
test -z "$(current)"
"$panack" update http-server --version "$http_version" --offline > "$work/reselect.log" 2>&1
"$panack" uninstall http-server > "$work/uninstall.log" 2>&1
test -z "$(current)"
"$panack" http-server --version > "$work/bundle-version.log"
cmp "$work/version.log" "$work/bundle-version.log"
printf 'PASS stock published manager and HTTP: checksum/provenance, explicit update, latest discovery, serving, offline reuse, exact online recovery, rollback and uninstall.\n'
finished=$(date +%s)
printf 'phase\tseconds\nacquire\t%s\nlifecycle\t%s\ntotal\t%s\n' "$((acquired-start))" "$((finished-acquired))" "$((finished-start))" > "$work/timings.tsv"
cat "$work/timings.tsv"
