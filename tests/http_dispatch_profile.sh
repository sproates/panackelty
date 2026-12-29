#!/bin/sh
# Diagnostic experiment: alternate adapters in one DISPOSABLE installed runtime.
set -eu
[ "$#" = 4 ] || { echo 'usage: http_dispatch_profile.sh DISPOSABLE_HOME BASELINE_APPLICATIONS CANDIDATE_APPLICATIONS NEW_RESULTS_DIRECTORY' >&2; exit 2; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
home=$(CDPATH= cd -- "$1" && pwd -P)
baseline=$2 candidate=$3
[ ! -e "$4" ] && [ ! -L "$4" ] || exit 2
mkdir "$4"
results=$(CDPATH= cd -- "$4" && pwd -P)
library=$home/.local/opt/panackelty-installer/current/libexec/panackelty
for source in "$baseline" "$candidate"; do
    tail -n 1 "$source" | grep -Fx 'application_main legacy '\'\'' "$(dirname "$0")" "$@"' >/dev/null
done
cp "$library/applications.sh" "$results/original-applications.sh"
cp "$library/application-driver.sh" "$results/original-driver.sh"
cp "$baseline" "$results/baseline.sh"; cp "$candidate" "$results/candidate.sh"
sample=
cleanup() {
    if [ -n "$sample" ] && [ -f "$sample.pid" ]; then kill "$(cat "$sample.pid")" 2>/dev/null || :; rm "$sample.pid"; fi
}
finish() {
    result=$?
    cleanup
    cp "$results/original-applications.sh" "$library/applications.sh" || result=1
    cp "$results/original-driver.sh" "$library/application-driver.sh" || result=1
    exit "$result"
}
trap finish EXIT
trap 'exit 1' HUP INT TERM
unset PANACKELTY_VERSION PANACKELTY_STDLIB_PATH PANACKELTY_COMPILER_PATH
export LC_ALL=C
{ date -u; uname -sm; uptime; env HOME="$home" "$home/bin/panack" --version; env HOME="$home" "$home/bin/panack" info http-server; } > "$results/identity.txt"
mkdir "$results/site"
printf 'matched HTTP startup\n' > "$results/site/index.html"
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror "$root/tests/http_client.c" -o "$results/client"
printf 'variant\tround\toperation\treal_seconds\n' > "$results/samples.tsv"
for round in 1 2 3 4 5 6 7 8 9 10; do
    if [ "$((round % 2))" = 1 ]; then variants='baseline candidate'; else variants='candidate baseline'; fi
    for variant in $variants; do
        cp "$results/$variant.sh" "$library/applications.sh"
        sed '$d' "$results/$variant.sh" > "$library/application-driver.sh"
        for operation in version ready; do
            sample=$results/$round-$variant-$operation
            if [ "$operation" = version ]; then
                /usr/bin/time -p env HOME="$home" "$home/bin/panack" http-server --version > "$sample.out" 2> "$sample.time"
                grep -Fx 'panackelty-http-server 1' "$sample.out" >/dev/null
            else
                port=$("$results/client" port)
                /usr/bin/time -p sh "$root/tests/http_startup_profile.sh" --ready "$sample" "$results/site" "$port" env HOME="$home" "$home/bin/panack" http-server > "$sample.out" 2> "$sample.time"
                cleanup
            fi
            elapsed=$(awk '$1=="real" {print $2}' "$sample.time")
            [ -n "$elapsed" ]
            printf '%s\t%s\t%s\t%s\n' "$variant" "$round" "$operation" "$elapsed" >> "$results/samples.tsv"
        done
    done
done
cat "$results/samples.tsv"
