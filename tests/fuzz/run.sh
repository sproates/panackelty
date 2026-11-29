#!/bin/sh
set -eu
[ "$#" = 2 ] || { echo 'usage: run.sh FUZZER SECONDS' >&2; exit 2; }
case "$2" in 10|600) ;; *) echo 'choose a 10-second smoke or 600-second campaign' >&2; exit 2 ;; esac
binary=$1
output=${FUZZ_OUTPUT_DIR:-build/fuzz-runs}
mkdir -p "$output"
work=$(mktemp -d "$output/run.XXXXXX")
mkdir "$work/corpus" "$work/findings"
sh tests/fuzz/corpus.sh "$work/corpus"
{
    printf 'revision=%s\n' "$(git rev-parse HEAD)"
    printf 'seconds=%s\nseed=164\nmax_len=2097152\ntimeout=5\nrss_limit_mb=1024\nmalloc_limit_mb=256\n' "$2"
    printf 'binary=%s\n' "$binary"
    shasum -a 256 "$binary"
    git status --short
    # Identify uncommitted candidate sources as well as the parent revision.
    shasum -a 256 Makefile tests/fuzz/* src/vm/*.[ch]
    "${FUZZ_CC:-clang}" --version
    shasum -a 256 "$work"/corpus/*
} > "$work/metadata.txt"
printf 'fuzz evidence: %s\n' "$work"
status=0
UBSAN_OPTIONS=halt_on_error=1 "$binary" "$work/corpus" \
    -seed=164 -max_total_time="$2" -max_len=2097152 -timeout=5 \
    -rss_limit_mb=1024 -malloc_limit_mb=256 -print_final_stats=1 \
    -artifact_prefix="$work/findings/" > "$work/fuzzer.log" 2>&1 || status=$?
printf 'exit=%s\n' "$status" >> "$work/metadata.txt"
tail -35 "$work/fuzzer.log"
exit "$status"
