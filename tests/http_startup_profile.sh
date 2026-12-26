#!/bin/sh
# Diagnostic only. Use disposable published installations; never time acquisition.
set -eu
if [ "${1:-}" = --ready ]; then
    shift
    sample=$1 site=$2 port=$3; shift 3
    "$@" --root "$site" --port "$port" --no-cache --noindex > "$sample.server" 2>&1 &
    pid=$!
    printf '%s\n' "$pid" > "$sample.pid"
    trap 'kill "$pid" 2>/dev/null || :' HUP INT TERM
    attempt=0
    while [ "$attempt" -lt 200 ]; do
        if curl --noproxy '*' --fail --silent --max-time 1 "http://127.0.0.1:$port/" > "$sample.body"; then
            if cmp -s "$site/index.html" "$sample.body"; then exit 0; fi
            break
        fi
        kill -0 "$pid" 2>/dev/null || break
        attempt=$((attempt+1)); sleep 0.01
    done
    kill "$pid" 2>/dev/null || :
    cat "$sample.server" >&2
    exit 1
fi
[ "$#" = 3 ] || { echo 'usage: http_startup_profile.sh BUNDLED_HOME INDEPENDENT_HOME NEW_RESULTS_DIRECTORY' >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
bundled=$(CDPATH= cd -- "$1" && pwd -P)
independent=$(CDPATH= cd -- "$2" && pwd -P)
[ ! -e "$3" ] && [ ! -L "$3" ] || exit 2
mkdir "$3"
results=$(CDPATH= cd -- "$3" && pwd -P)
unset PANACKELTY_VERSION PANACKELTY_STDLIB_PATH PANACKELTY_COMPILER_PATH
export LC_ALL=C
{ date -u; uname -sm; uptime; } > "$results/host.txt"
mkdir "$results/site"
printf 'matched HTTP startup\n' > "$results/site/index.html"
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror "$root/tests/http_client.c" -o "$results/client"
for home in "$bundled" "$independent"; do
    env HOME="$home" "$home/bin/panack" --version
    env HOME="$home" "$home/bin/panack" info http-server
done > "$results/identity.txt"
bundled_prefix=$bundled/.local/opt/panackelty-installer
bundled_generation=$(cat "$bundled_prefix/active")
if awk '$1=="http-server" {found=1} END {exit !found}' "$bundled_prefix/generations/$bundled_generation/registry"; then
    echo 'bundled home must not select an independent HTTP application' >&2; exit 2
fi
prefix=$independent/.local/opt/panackelty-installer
generation=$(cat "$prefix/active")
revision=$(awk '$1=="http-server" {print $2}' "$prefix/generations/$generation/registry")
case "$revision" in app.*) ;; *) echo 'independent HTTP selection required' >&2; exit 2 ;; esac
app=$independent/.local/share/panackelty/applications-v1/versions/$revision
bundle=$bundled/.local/opt/panackelty-installer/current
printf 'mode\tround\toperation\treal_seconds\n' > "$results/samples.tsv"
sample=
cleanup() {
    if [ -n "$sample" ] && [ -f "$sample.pid" ]; then
        kill "$(cat "$sample.pid")" 2>/dev/null || :
        rm "$sample.pid"
    fi
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
measure() {
    mode=$1 round=$2; shift 2
    for operation in version ready; do
        sample=$results/$mode-$round-$operation
        if [ "$operation" = version ]; then
            /usr/bin/time -p "$@" --version > "$sample.out" 2> "$sample.time"
            grep -Fx 'panackelty-http-server 1' "$sample.out" >/dev/null
        else
            port=$("$results/client" port)
            /usr/bin/time -p sh "$root/tests/http_startup_profile.sh" --ready "$sample" "$results/site" "$port" "$@" > "$sample.out" 2> "$sample.time"
            cleanup
        fi
        elapsed=$(awk '$1=="real" {print $2}' "$sample.time")
        [ -n "$elapsed" ]
        printf '%s\t%s\t%s\t%s\n' "$mode" "$round" "$operation" "$elapsed" >> "$results/samples.tsv"
    done
}
# Round zero is the first observed launch, not a claim of cold OS caches.
# Reverse order each round to reduce systematic order bias.
for round in 0 1 2 3 4 5 6; do
    if [ "$((round % 2))" = 0 ]; then modes='bundled independent raw-bundled raw-independent'
    else modes='raw-independent raw-bundled independent bundled'; fi
    for mode in $modes; do
        case "$mode" in
            bundled) measure "$mode" "$round" env HOME="$bundled" "$bundled/bin/panack" http-server ;;
            independent) measure "$mode" "$round" env HOME="$independent" "$independent/bin/panack" http-server ;;
            raw-bundled) measure "$mode" "$round" "$bundle/libexec/panackelty/panack-vm" run "$bundle/share/panackelty/http-server-v1.bc" ;;
            raw-independent) measure "$mode" "$round" "$app/runtime/panack-vm" run "$app/commands-bytecode/http-server.bc" ;;
        esac
    done
done
# Uninstrumented component probes are explanatory controls, not additive phases.
# The ownership probe itself includes app-verify.
runtime=$prefix/current
digest=$(awk '$1=="http-server" {print $3}' "$prefix/generations/$generation/registry")
for round in 1 2 3; do
    for component in app-verify ownership generation; do
        case "$component" in
            app-verify) set -- "$runtime/libexec/panackelty/panack-vm" run "$runtime/share/panackelty/panack-packages-v1.bc" app-verify "$app" "$digest" ;;
            ownership) set -- sh -c '. "$1/libexec/panackelty/http-ownership.sh"; http_owned_revision "$1/libexec/panackelty/panack-vm" "$1/share/panackelty/panack-packages-v1.bc" "$2" "$3"' probe "$runtime" "$app" "$digest" ;;
            generation) set -- sh -c '. "$1/libexec/panackelty/manager.sh"; manager_root=$2; manager_validate_generation "$3"' probe "$runtime" "$prefix" "$prefix/generations/$generation" ;;
        esac
        /usr/bin/time -p "$@" > "$results/$component-$round.out" 2> "$results/$component-$round.time"
    done
done
# Count external shell utilities separately, so tracing cannot inflate timings.
mkdir "$results/trace-bin"
for command in find cat wc awk grep sed dirname readlink mktemp rm mkdir rmdir sha256sum shasum; do
    executable=$(command -v "$command") || continue
    printf '#!/bin/sh\nprintf "%%s\\n" "%s" >> "$TRACE_FILE"\nexec "%s" "$@"\n' "$command" "$executable" > "$results/trace-bin/$command"
    chmod +x "$results/trace-bin/$command"
done
for mode in bundled independent; do
    case "$mode" in bundled) home=$bundled ;; independent) home=$independent ;; esac
    env HOME="$home" TRACE_FILE="$results/$mode.processes" PATH="$results/trace-bin:$PATH" "$home/bin/panack" http-server --version > "$results/$mode.traced-version"
    grep -Fx 'panackelty-http-server 1' "$results/$mode.traced-version" >/dev/null
    sort "$results/$mode.processes" | uniq -c > "$results/$mode.counts"
done
cat "$results/samples.tsv"
