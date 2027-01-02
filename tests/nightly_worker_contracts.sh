#!/bin/sh
# Exact legacy consumers of the public-worker/version/stdlib contracts.
# Run both parts for nightly diagnosis; worker routes reuse the relevant part.
set -eu
case "${1:-all}" in all|core|package) scope=${1:-all} ;; *) exit 2 ;; esac
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-nightly-contracts.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
if [ "$scope" != package ]; then
    make -j2 native native-module-build build/vm/test_typed_execution build/fault/test_faults
    sh tests/run_probe.sh --compile tests/runner/typed_execution.panack "$work/writer.bc"
    node tests/typed_execution.cjs "$work/writer.bc" build/vm/test_typed_execution build/fault/test_faults
    sh tests/run_probe.sh tests/runner/bytecode_native_unit.panack
    sh tests/run_probe.sh tests/runner/native_contracts_unit.panack
    sh tests/run_probe.sh tests/runner/main.panack --case compiler_skeleton
    # A successful nested test must not alter the enclosing runner's transcript.
    build/vm/test_modules > "$work/modules.out" 2> "$work/modules.err"
    printf 'native module contracts: ok\n' > "$work/modules.expected"
    cmp "$work/modules.expected" "$work/modules.out"
    test ! -s "$work/modules.err"
fi
if [ "$scope" != core ]; then
    # Reuse built tools; do not invoke quick-start/full release validation.
    make -j2 package-archive PACKAGE_NAME=nightly-worker-contracts
    archive="$PWD/build/nightly-worker-contracts.tar.gz"
    . tests/unit/harness/archive.sh
    archive_contract "$archive"
    mkdir "$work/extracted"
    tar -xzf "$archive" -C "$work/extracted"
    (cd "$work/extracted/panackelty" && find . -type f | sed 's|^./||' | LC_ALL=C sort) > "$work/files"
    {
        cat tests/unit/harness/installed-files.txt
        printf 'LICENSE\nREADME.md\ndocs/guides/INSTALLATION.md\n'
        find examples -type f
    } | LC_ALL=C sort > "$work/expected"
    diff -u "$work/expected" "$work/files"
    mv "$work/extracted/panackelty" "$work/relocated toolchain"
    "$work/relocated toolchain/bin/panack" --version
fi
printf 'Nightly worker integration contracts (%s): passed\n' "$scope"
