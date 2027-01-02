#!/bin/sh
# Real child handshakes establish overlap; wall time is measured, never asserted.
set -eu
root=$(pwd -P)
work=$(mktemp -d "$root/build/developer-workers.XXXXXX")
cleanup() {
  status=$?
  if [ "$status" != 0 ]; then
    printf 'Worker fixture retained at %s\n' "$work" >&2
    for log in "$work"/*.log "$work"/*.err; do [ ! -f "$log" ] || tail -20 "$log" >&2; done
  else rm -r "$work"; fi
}
trap cleanup 0
trap 'exit 1' HUP INT TERM
panack="$root/bin/panack"
project="$root/examples/tools/developer_tools/panack.json"
"$panack" compile --project "$project" -o "$work/tools.bc" > "$work/compile.log" 2>&1
"$root/panack-vm" check "$work/tools.bc"
invoke() {
  if [ "$mode" = source ]; then "$panack" run --project "$project" "$@"
  else "$root/panack-vm" run "$work/tools.bc" "$@"; fi
}
mkdir -p "$work/input/sub" "$work/output" "$work/markers" "$work/empty"
index=0
while [ "$index" -lt 12 ]; do printf '%s' "$index" > "$work/input/sub/$index.txt"; index=$((index+1)); done
cat > "$work/transform.sh" <<'SH'
set -eu
value=$(/bin/cat)
echo $$ > "$1/$value.pid"
: > "$1/$value.active"
active=$(find "$1" -name '*.active' | wc -l | tr -d ' ')
test "$active" -le "$2" || exit 81
# Numeric lexical names 0,1,10,11 arrive first. A barrier needs precisely N.
case "$value" in 0|1|10|11)
  : > "$1/$value.ready"
  attempts=0
  while [ "$(find "$1" -name '*.ready' | wc -l | tr -d ' ')" -lt "$2" ]; do
    attempts=$((attempts+1)); [ "$attempts" -lt 200 ] || exit 82
    sleep 0.01
  done;;
esac
printf 'converted %s' "$value"
rm "$1/$value.active"
SH
for mode in source saved; do
  for jobs in 1 2 4; do
    rm -f "$work/markers/"*
    invoke build --jobs "$jobs" "$work/input" "$work/output" '**/*.txt' none /bin/sh "$work/transform.sh" "$work/markers" "$jobs" > "$work/build.log" 2> "$work/build.err"
    test ! -s "$work/build.err"
    test "$(grep -c '^built sub/' "$work/build.log")" = 12
    test "$(tail -1 "$work/build.log")" = 'built 12 file(s); failed 0 file(s)'
    index=0
    while [ "$index" -lt 12 ]; do
      test "$(cat "$work/output/sub/$index.txt.out")" = "converted $index"
      ! kill -0 "$(cat "$work/markers/$index.pid")" 2>/dev/null
      index=$((index+1))
    done
    printf 'developer worker overlap: %s jobs=%s passed\n' "$mode" "$jobs"
  done
  invoke build --jobs 4 "$work/empty" "$work/output" '**' none /bin/cat > "$work/empty.log"
  test "$(cat "$work/empty.log")" = 'built 0 file(s); failed 0 file(s)'
  cat > "$work/fail.sh" <<'SH'
value=$(/bin/cat)
if [ "$value" = 1 ]; then printf rejected >&2; exit 9; fi
printf 'ok %s' "$value"
SH
  printf preserve > "$work/output/sub/1.txt.out"
  status=0
  invoke build --jobs 4 "$work/input" "$work/output" '**' none /bin/sh "$work/fail.sh" > "$work/partial.log" 2> "$work/partial.err" || status=$?
  test "$status" = 1
  test "$(cat "$work/output/sub/1.txt.out")" = preserve
  test "$(tail -1 "$work/partial.log")" = 'built 11 file(s); failed 1 file(s)'
  grep -F 'failed sub/1.txt: process exited 9: rejected' "$work/partial.err"
  test "$(cat "$work/output/sub/9.txt.out")" = 'ok 9'
  status=0
  invoke build --jobs 2 "$work/input" "$work/output" '**' none "$work/missing" > "$work/missing.log" 2> "$work/missing.err" || status=$?
  test "$status" = 1
  test "$(grep -c '^failed sub/' "$work/missing.err")" = 12
  test "$(tail -1 "$work/missing.log")" = 'built 0 file(s); failed 12 file(s)'
done
mode=saved
for jobs in 0 5 -1 nope 2x; do
  status=0
  invoke build --jobs "$jobs" "$work/input" "$work/output" '**' none /bin/cat > "$work/invalid.log" 2> "$work/invalid.err" || status=$?
  test "$status" = 2
  test ! -s "$work/invalid.err"
done
# Producer failure after admission must retire the pipeline, not strand receivers.
mkdir -p "$work/bad-input" "$work/bad-output" "$work/elsewhere"
printf good > "$work/bad-input/a.txt"
printf bad > "$work/bad-input/z.txt"
printf preserve > "$work/elsewhere/keep"
ln -s "$work/elsewhere/keep" "$work/bad-output/z.txt.out"
status=0
invoke build --jobs 2 "$work/bad-input" "$work/bad-output" '**' none /bin/cat > "$work/producer.log" 2> "$work/producer.err" || status=$?
test "$status" = 1
grep -F 'Output is not a regular file' "$work/producer.err"
test "$(cat "$work/elsewhere/keep")" = preserve
printf 'Developer worker pipeline: overlap, empty input, partial failures, launch errors and cancellation passed.\n'
# Streaming discovery starts publication before hitting a later discovery limit.
mkdir "$work/many" "$work/many-out"
index=0
while [ "$index" -lt 257 ]; do printf item > "$work/many/$index.txt"; index=$((index+1)); done
status=0
invoke build --jobs 4 "$work/many" "$work/many-out" '*.txt' none /bin/cat > "$work/limit.log" 2> "$work/limit.err" || status=$?
test "$status" = 1
grep -F '256 matching files' "$work/limit.err"
test "$(grep -c '^built ' "$work/limit.log")" -gt 0
! grep -F 'file(s)' "$work/limit.log"
test "$(find "$work/many-out" -type f | wc -l | tr -d ' ')" -le 256
printf 'Incremental discovery failure preserves bounded partial publication.\n'
