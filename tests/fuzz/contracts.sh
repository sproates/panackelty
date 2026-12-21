#!/bin/sh
# Check the operator boundary without starting a long campaign.
set -eu
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-fuzz-contracts.XXXXXX")
trap 'rm -rf "$work"' 0
sh tests/fuzz/corpus.sh "$work/seeds"
count=$(find "$work/seeds" -type f | wc -l | tr -d ' ')
expected=$(find tests/fixtures/vm_contracts -name '*.hex' | wc -l | tr -d ' ')
[ "$count" = "$expected" ] && [ "$count" -gt 0 ]
if sh tests/fuzz/corpus.sh "$work/seeds" >/dev/null 2>&1; then
    echo 'corpus generation accepted a nonempty destination' >&2; exit 1
fi
printf 'fuzz corpus and bounded runner contracts: passed (%s seeds)\n' "$count"
# Use a successful stub so invalid-duration rejection cannot be confused with
# failure to locate a real fuzzer. Also prove bounds and failure propagation.
cat > "$work/fuzzer" <<'STUB'
#!/bin/sh
printf '%s\n' "$@" > "$FUZZ_TEST_ARGS"
exit "${FUZZ_TEST_STATUS:-0}"
STUB
chmod +x "$work/fuzzer"
export FUZZ_TEST_ARGS="$work/args"
export FUZZ_OUTPUT_DIR="$work/runs"
for duration in 0 1 601 invalid; do
    if sh tests/fuzz/run.sh "$work/fuzzer" "$duration" >/dev/null 2>&1; then
        echo 'runner accepted unsupported duration with valid binary' >&2; exit 1
    fi
done
for duration in 10 600; do
    sh tests/fuzz/run.sh "$work/fuzzer" "$duration" >/dev/null
    for option in "-max_total_time=$duration" -seed=164 -max_len=2097152 -timeout=5 -rss_limit_mb=1024 -malloc_limit_mb=256; do
        grep -Fx -- "$option" "$work/args" >/dev/null
    done
done
status=0
FUZZ_TEST_STATUS=77 sh tests/fuzz/run.sh "$work/fuzzer" 10 >/dev/null || status=$?
[ "$status" = 77 ] || { echo 'runner hid fuzzer failure' >&2; exit 1; }
grep -l '^exit=77$' "$work"/runs/*/metadata.txt >/dev/null
printf 'fuzz invocation bounds and failure propagation: passed\n'
# Link against stubs only: adding a VM/host call must fail to link.
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -Isrc/vm tests/fuzz/bytecode.c \
    tests/fuzz/harness_contract.c -o "$work/harness-contract"
"$work/harness-contract"
printf 'fuzz decode/verify/cleanup boundary: passed\n'
