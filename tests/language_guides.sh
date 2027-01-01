#!/bin/sh
# Check the marked complete guide programs and the crawl-limit configuration.
set -eu
mkdir -p build
work=$(mktemp -d "$PWD/build/language-guides.XXXXXX")
cleanup() {
    status=$?
    if [ "$status" != 0 ]; then
        for log in "$work"/*.log "$work"/*.err; do [ ! -f "$log" ] || tail -25 "$log" >&2; done
    fi
    rm -r "$work"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
extract() {
    awk -v marker="<!-- $1 -->" '
        $0 == marker { selected=1; next }
        selected && /^```/ { if (code) { finished=1; exit }; code=1; next }
        code { print }
        END { if (!finished) exit 1 }
    ' "$2" > "$3"
    test -s "$3"
}
guide=docs/guides/LANGUAGE_ERGONOMICS.md
for name in ergonomic-results ergonomic-patterns ergonomic-records ergonomic-text; do
    if [ "$name" = ergonomic-results ]; then
        cp examples/configured_port.panack "$work/$name.panack"
    else
        extract "example:$name" "$guide" "$work/$name.panack"
    fi
    extract "output:$name" "$guide" "$work/$name.expected"
    ./bin/panack run "$work/$name.panack" > "$work/$name.source" 2> "$work/$name.err"
    cmp "$work/$name.expected" "$work/$name.source"
    test ! -s "$work/$name.err"
    ./bin/panack compile "$work/$name.panack" -o "$work/$name.bc" > "$work/$name.log" 2>&1
    ./panack-vm check "$work/$name.bc"
    ./bin/panack run "$work/$name.bc" > "$work/$name.saved" 2> "$work/$name.err"
    cmp "$work/$name.expected" "$work/$name.saved"
    test ! -s "$work/$name.err"
done

./bin/panack init "$work/limits" > "$work/limits.log" 2>&1
./bin/panack deps add crawl --path "$PWD/packages/crawl" --project "$work/limits/panack.json" >> "$work/limits.log" 2>&1
extract example:concurrency-limits docs/guides/CONCURRENCY.md "$work/limits.fragment"
{
    printf 'import crawl/run as crawl\nmain(): Void {\n'
    cat "$work/limits.fragment"
    printf '\nprint(limits.concurrency)\nprint(limits.requests)\nprint(limits.page.timeout_ms)\nprint(limits.timeout_ms)\n}\n'
} > "$work/limits/src/main.panack"
printf '4\n16\n5000\n60000\n' > "$work/limits.expected"
./bin/panack run --project "$work/limits/panack.json" > "$work/limits.source" 2> "$work/limits.err"
cmp "$work/limits.expected" "$work/limits.source"
test ! -s "$work/limits.err"
./bin/panack compile --project "$work/limits/panack.json" -o "$work/limits.bc" >> "$work/limits.log" 2>&1
./panack-vm check "$work/limits.bc"
./bin/panack run "$work/limits.bc" > "$work/limits.saved" 2> "$work/limits.err"
cmp "$work/limits.expected" "$work/limits.saved"
test ! -s "$work/limits.err"
printf 'Ergonomics guide programs and concurrency configuration: source/saved outputs passed\n'
