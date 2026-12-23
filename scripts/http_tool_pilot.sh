#!/bin/sh
# Assemble an application closure; the published package manager owns locks,
# compilation, archive selection and verification. Never rebuild the toolchain.
set -eu
[ "$#" = 2 ] || { echo 'usage: http_tool_pilot.sh ABSOLUTE_PANACK NEW_OUTPUT_DIRECTORY' >&2; exit 2; }
panack=$1
output=$2
case "$panack" in /*) ;; *) echo 'panack must be an absolute path' >&2; exit 2 ;; esac
[ "$("$panack" --version)" = 'panack 0.1.0-alpha.17 (bytecode 10)' ] || {
    echo 'pilot requires published alpha.17' >&2; exit 1;
}
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
# Refuse existing output, including a dangling symlink. Leave failed staging
# available for diagnosis; there is no publication or registry mutation here.
[ ! -e "$output" ] && [ ! -L "$output" ] || { echo 'output already exists' >&2; exit 1; }
mkdir "$output"
output=$(CDPATH= cd -- "$output" && pwd -P)
mkdir -p "$output/project/vendor"
cp "$root/tools/http-server/pilot/panack.json" "$output/project/panack.json"
cp -R "$root/tools/http-server/src" "$output/project/src"
for library in static_http http; do
    mkdir "$output/project/vendor/$library"
    # This retained pilot deliberately runs on published alpha.17 even when
    # the checkout's bundled projects target a later toolchain.
    sed 's/"toolchain":"[^"]*"/"toolchain":"0.1.0-alpha.17"/' \
        "$root/packages/$library/panack.json" > "$output/project/vendor/$library/panack.json"
    cp -R "$root/packages/$library/src" "$output/project/vendor/$library/src"
done
start=$(date +%s)
"$panack" deps lock --project "$output/project/panack.json"
locked=$(date +%s)
(cd "$output/project" && "$panack" pack --output "$output/http-server-pilot-0.1.0.tar.gz")
packed=$(date +%s)
{
    printf 'phase\tseconds\nlock\t%s\npack\t%s\n' "$((locked-start))" "$((packed-locked))"
    printf 'toolchain\t%s\n' "$("$panack" --version)"
    printf 'source_commit\t%s\n' "$(git -C "$root" rev-parse HEAD)"
    printf 'source_dirty\t%s\n' "$(test -z "$(git -C "$root" status --porcelain --untracked-files=normal)" && echo false || echo true)"
} > "$output/timings.tsv"
cat "$output/timings.tsv"
