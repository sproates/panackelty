#!/bin/sh
# Complete source/saved examples using controlled local files and child processes.
set -eu
root=$(pwd -P)
work=$(mktemp -d "$root/build/developer-tools.XXXXXX")
cleanup() {
    status=$?
    if [ "$status" -ne 0 ]; then
        for log in "$work"/*.log "$work"/*.err; do
            [ ! -f "$log" ] || tail -20 "$log" >&2
        done
    fi
    rm -r "$work"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
project=$root/examples/tools/developer_tools/panack.json
panack=$root/bin/panack
# Packing and compiling after relocation prove the example is a complete project.
(cd examples/tools/developer_tools; "$panack" pack --output "$work/tools.tar.gz") > "$work/pack.log" 2>&1
mkdir "$work/relocated"
tar -xzf "$work/tools.tar.gz" -C "$work/relocated"
"$panack" compile --project "$project" -o "$work/tools.bc" > "$work/compile.log" 2>&1
mkdir "$work/pattern-check"
cp tests/fixtures/developer_tools_patterns.panack "$work/pattern-check/main.panack"
cp examples/tools/developer_tools/src/patterns.panack "$work/pattern-check/patterns.panack"
"$panack" compile "$work/pattern-check/main.panack" -o "$work/patterns.bc" >> "$work/compile.log" 2>&1
"$root/panack-vm" check "$work/tools.bc"
"$root/panack-vm" check "$work/patterns.bc"
"$panack" run "$work/pattern-check/main.panack" > "$work/patterns.source"
"$panack" run "$work/patterns.bc" > "$work/patterns.saved"
printf 'Pattern cases passed\n' > "$work/patterns.expected"
cmp "$work/patterns.expected" "$work/patterns.source"
cmp "$work/patterns.expected" "$work/patterns.saved"

invoke() {
    if [ "$mode" = source ]; then "$panack" run --project "$project" "$@"
    else "$panack" run "$work/tools.bc" "$@"; fi
}
reject() {
    expected=$1
    shift
    status=0
    invoke "$@" > "$work/error.out" 2> "$work/error.err" || status=$?
    test "$status" = 1
    grep -F "$expected" "$work/error.err" > /dev/null
}

mkdir -p "$work/input/sub" "$work/input/generated" "$work/output" "$work/elsewhere"
printf 'alpha\n' > "$work/input/a.txt"
printf 'beta\n' > "$work/input/sub/b.txt"
printf 'hidden\n' > "$work/input/.hidden.txt"
printf 'unicode\n' > "$work/input/λ note.txt"
printf 'ignored\n' > "$work/input/sub/no.md"
printf 'generated\n' > "$work/input/generated/ignore.txt"
ln -s ../a.txt "$work/input/sub/link.txt"
ln -s .. "$work/input/sub/cycle"
printf '.hidden.txt\na.txt\nsub/b.txt\nλ note.txt\n' > "$work/find.expected"
cat > "$work/streams.sh" <<'SH'
/bin/cat
printf '%s' "$1"
printf 'diagnostic' >&2
exit 7
SH
for mode in source saved; do
    invoke find "$work/input" '**/*.txt' '**/generated/**' > "$work/find.$mode"
    cmp "$work/find.expected" "$work/find.$mode"
    invoke find "$work/input" '*.absent' > "$work/empty"
    test ! -s "$work/empty"
    reject 'Patterns must use' find "$work/input" '../*.txt'
    reject 'read metadata' find "$work/absent" '**'
    test ! -s "$work/error.out"
    ln -s "$work/input" "$work/root-link-$mode"
    reject 'Expected a real directory' find "$work/root-link-$mode" '**'

    invoke run 'hello λ' /bin/cat > "$work/cat.$mode"
    printf 'hello λ' > "$work/cat.expected"
    cmp "$work/cat.expected" "$work/cat.$mode"
    status=0
    (cd "$work"; invoke run 'input' /bin/sh "$work/streams.sh" 'literal $(touch should-not-exist)') > "$work/streams.out" 2> "$work/streams.err" || status=$?
    test "$status" = 7
    printf 'inputliteral $(touch should-not-exist)' > "$work/streams.expected"
    cmp "$work/streams.expected" "$work/streams.out"
    test "$(cat "$work/streams.err")" = diagnostic
    test ! -e "$work/should-not-exist"
    reject 'could not start' run '' "$work/missing-executable"

    invoke build "$work/input" "$work/output" '**/*.txt' '**/generated/**' /usr/bin/tr a-z A-Z > "$work/build.log"
    printf 'ALPHA\n' > "$work/a.expected"
    cmp "$work/a.expected" "$work/output/a.txt.out"
    printf 'BETA\n' > "$work/b.expected"
    cmp "$work/b.expected" "$work/output/sub/b.txt.out"
    printf 'built .hidden.txt\nbuilt a.txt\nbuilt sub/b.txt\nbuilt λ note.txt\nbuilt 4 file(s)\n' > "$work/build.expected"
    cmp "$work/build.expected" "$work/build.log"
    invoke build "$work/input" "$work/output" '**/*.txt' '**/generated/**' /usr/bin/tr a-z A-Z > "$work/repeat.log"
    cmp "$work/build.expected" "$work/repeat.log"
    printf 'changed\n' > "$work/input/a.txt"
    invoke build "$work/input" "$work/output" '**/*.txt' '**/generated/**' /usr/bin/tr a-z A-Z > "$work/changed.log"
    printf 'CHANGED\n' > "$work/changed.expected"
    cmp "$work/changed.expected" "$work/output/a.txt.out"
    reject 'process exited 7' build "$work/input" "$work/output" '**/*.txt' '**/generated/**' /bin/sh "$work/streams.sh" ''
    cmp "$work/changed.expected" "$work/output/a.txt.out"
    reject 'must not overlap' build "$work/input" "$work/input/sub" '**' '**/generated/**' /bin/cat
    reject 'must not overlap' build "$work/input/sub" "$work/input" '**' '**/generated/**' /bin/cat
    printf 'alpha\n' > "$work/input/a.txt"
done

# Failure and limit cases run through the same verified saved artifact.
mode=saved
"$panack" run --project "$work/relocated/panack.json" find "$work/input" '**/*.txt' '**/generated/**' > "$work/relocated.out"
cmp "$work/find.expected" "$work/relocated.out"
status=0
invoke --nonsense > "$work/usage.out" 2> "$work/usage.err" || status=$?
test "$status" = 2
test ! -s "$work/usage.err"
invoke --help > "$work/help.out"
cmp "$work/usage.out" "$work/help.out"
rm "$work/output/a.txt.out"
printf 'preserve\n' > "$work/elsewhere/keep"
ln -s "$work/elsewhere/keep" "$work/output/a.txt.out"
reject 'Output is not a regular file' build "$work/input" "$work/output" 'a.txt' 'none' /bin/cat
test "$(cat "$work/elsewhere/keep")" = preserve
rm "$work/output/a.txt.out"
rm "$work/output/sub/b.txt.out"
rmdir "$work/output/sub"
ln -s "$work/elsewhere" "$work/output/sub"
reject 'Output parent is not a real directory' build "$work/input" "$work/output" 'sub/*.txt' 'none' /bin/cat
test ! -e "$work/elsewhere/b.txt.out"

cat > "$work/timeout.sh" <<'SH'
echo $$ > "$1"
exec /bin/sleep 30
SH
reject 'did not complete' run '' /bin/sh "$work/timeout.sh" "$work/child.pid"
test ! -s "$work/error.out"
test -s "$work/child.pid"
! kill -0 "$(cat "$work/child.pid")" 2>/dev/null
cat > "$work/large.sh" <<'SH'
/usr/bin/awk 'BEGIN { for(i=0;i<65537;i++) printf "x" }'
SH
reject 'exceeded' run '' /bin/sh "$work/large.sh"
test ! -s "$work/error.out"
cat > "$work/signal.sh" <<'SH'
kill -TERM $$
SH
reject 'terminated by signal' run '' /bin/sh "$work/signal.sh"
cat > "$work/invalid-text.sh" <<'SH'
printf '\377'
SH
reject 'not UTF-8' run '' /bin/sh "$work/invalid-text.sh"
test ! -s "$work/error.out"
cat > "$work/warning.sh" <<'SH'
/bin/cat
printf 'warning\n' >&2
SH
invoke build "$work/input" "$work/output" 'a.txt' 'none' /bin/sh "$work/warning.sh" > "$work/warning.out" 2> "$work/warning.err"
printf 'a.txt: warning\n' > "$work/warning.expected"
cmp "$work/warning.expected" "$work/warning.err"
cmp "$work/input/a.txt" "$work/output/a.txt.out"
mkdir "$work/partial" "$work/partial-out"
printf good > "$work/partial/a.txt"
printf bad > "$work/partial/b.txt"
printf old > "$work/partial-out/a.txt.out"
printf preserve > "$work/partial-out/b.txt.out"
cat > "$work/fail-second.sh" <<'SH'
value=$(/bin/cat)
if [ "$value" = bad ]; then printf 'rejected input' >&2; exit 9; fi
printf '%s' "$value"
SH
reject 'b.txt: process exited 9' build "$work/partial" "$work/partial-out" '*.txt' 'none' /bin/sh "$work/fail-second.sh"
printf 'built a.txt\n' > "$work/partial.expected"
cmp "$work/partial.expected" "$work/error.out"
cmp "$work/partial/a.txt" "$work/partial-out/a.txt.out"
test "$(cat "$work/partial-out/b.txt.out")" = preserve
mkdir "$work/many"
index=0
while [ "$index" -lt 257 ]; do : > "$work/many/$index.txt"; index=$((index + 1)); done
reject '256 matching files' find "$work/many" '*.txt'
test ! -s "$work/error.out"
mkdir "$work/deep"
deep=$work/deep
index=0
while [ "$index" -lt 17 ]; do deep=$deep/x; mkdir "$deep"; index=$((index + 1)); done
reject '16 directory levels' find "$work/deep" '**'
test ! -s "$work/error.out"
# The exact matching-file boundary succeeds without depending on traversal order.
rm "$work/many/256.txt"
invoke find "$work/many" '*.txt' > "$work/exact-files.out"
test "$(wc -l < "$work/exact-files.out" | tr -d ' ')" = 256
mkdir "$work/entries"
index=0
while [ "$index" -lt 4097 ]; do : > "$work/entries/$index"; index=$((index + 1)); done
reject '4096 directory entries' find "$work/entries" '*.absent'
test ! -s "$work/error.out"
mkdir "$work/bytes" "$work/bytes-out"
/usr/bin/awk 'BEGIN { for(i=0;i<65536;i++) printf "x" }' > "$work/bytes/exact.txt"
invoke build "$work/bytes" "$work/bytes-out" '*.txt' 'none' /bin/cat > "$work/exact-bytes.log"
cmp "$work/bytes/exact.txt" "$work/bytes-out/exact.txt.out"
printf x >> "$work/bytes/exact.txt"
reject 'read' build "$work/bytes" "$work/bytes-out" '*.txt' 'none' /bin/cat
test "$(wc -c < "$work/bytes-out/exact.txt.out" | tr -d ' ')" = 65536
printf 'Developer tools: patterns, discovery, processes, builds and failure boundaries passed.\n'
