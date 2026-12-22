#!/bin/sh
# Exercise isolated dispatch without running the compiler; real suites run in CI.
set -eu
root=$(pwd -P)
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-ci-partition.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -p "$work/bin" "$work/tree/tests"
cp tests/without_interpreter.sh tests/profile_command.sh "$work/tree/tests/"
cat > "$work/bin/make" <<'STUB'
#!/bin/sh
for utility in curl ps pgrep; do
    command -v "$utility" >/dev/null || { printf 'missing isolated utility: %s\n' "$utility" >&2; exit 99; }
done
printf '%s\n' "$*" >> "$CI_TEST_CALLS"
if [ "$*" = "${CI_TEST_FAIL:-}" ]; then exit 7; fi
STUB
chmod +x "$work/bin/make"
CI_TEST_REAL_LN=$(command -v ln); export CI_TEST_REAL_LN
cat > "$work/bin/ln" <<'STUB'
#!/bin/sh
if [ -n "${CI_TEST_HIDE_TOOL:-}" ] && [ "${3##*/}" = "$CI_TEST_HIDE_TOOL" ]; then exit 0; fi
exec "$CI_TEST_REAL_LN" "$@"
STUB
chmod +x "$work/bin/ln"
export CI_TEST_CALLS="$work/calls"
unset VALIDATION_PROFILE_FILE VALIDATION_TIMINGS_FILE
fail() { echo "CI partition: $*" >&2; exit 1; }
run() {
    : > "$CI_TEST_CALLS"
    result=0
    (cd "$work/tree"; PATH="$work/bin:$PATH" sh tests/without_interpreter.sh "$@") > "$work/output" 2>&1 || result=$?
}
for suite in compiler runtime runtime-groups bootstrap conformance-source conformance-bytecode; do
    run "$suite"
    [ "$result" = 0 ] || fail "dispatch failed: $suite"
    printf 'clean\nci-%s\n' "$suite" > "$work/expected"
    cmp "$work/expected" "$CI_TEST_CALLS" || fail "wrong suite: $suite"
    CI_TEST_FAIL=ci-$suite; export CI_TEST_FAIL
    run "$suite"
    [ "$result" = 7 ] || fail "lost failure: $suite"
    unset CI_TEST_FAIL
done
for utility in curl ps pgrep; do
    CI_TEST_HIDE_TOOL=$utility; export CI_TEST_HIDE_TOOL
    run runtime
    [ "$result" = 1 ] && [ ! -s "$CI_TEST_CALLS" ] || fail 'missing fixture tool performed build work'
    grep -F "isolated runtime requires $utility" "$work/output" >/dev/null || fail 'missing fixture-tool diagnostic'
done
unset CI_TEST_HIDE_TOOL
run
[ "$result" = 0 ] || fail 'default dispatch failed'
printf 'clean\ncheck\npackage\n' > "$work/expected"
cmp "$work/expected" "$CI_TEST_CALLS" || fail 'default no longer validates everything'
CI_TEST_FAIL=check; export CI_TEST_FAIL
run
[ "$result" = 7 ] || fail 'lost full-check failure'
printf 'clean\ncheck\n' > "$work/expected"
cmp "$work/expected" "$CI_TEST_CALLS" || fail 'packaged after failed check'
unset CI_TEST_FAIL
for phase in clean package; do
    CI_TEST_FAIL=$phase; export CI_TEST_FAIL
    run
    [ "$result" = 7 ] || fail "lost $phase failure"
    if [ "$phase" = clean ]; then
        printf 'clean\n' > "$work/expected"
        cmp "$work/expected" "$CI_TEST_CALLS" || fail 'validated after failed cleanup'
    fi
done
unset CI_TEST_FAIL
run unknown
[ "$result" = 2 ] && [ ! -s "$CI_TEST_CALLS" ] || fail 'invalid suite performed work'
run compiler runtime
[ "$result" = 2 ] && [ ! -s "$CI_TEST_CALLS" ] || fail 'extra suite was ignored'
cd "$root"
# Exercise the actual unit recipe: preserve all suites, bounded workers,
# successful-pair-before-runtime ordering and failure propagation.
mkdir "$work/unit"
cat > "$work/unit/make" <<'UNIT_MAKE'
#!/bin/sh
set -eu
group=$2
if [ "$group" = build/bootstrap/stage2/compiler.bc ]; then
    printf 'stage2\n' >> "$UNIT_CONTROL/bootstrap.calls"
    : > "$UNIT_CONTROL/bootstrap.done"
    exit 0
fi
printf '%s\n' "$group" >> "$UNIT_CALLS"
: > "$UNIT_CONTROL/$group.started"
test -f "$UNIT_CONTROL/bootstrap.done" || exit 9
await_peer() {
    attempts=0
    while [ ! -f "$UNIT_CONTROL/$1.started" ]; do
        attempts=$((attempts + 1))
        [ "$attempts" -lt 50 ] || exit 9
        sleep 0.1
    done
}
case "$group" in
    unit-harness)
        [ "$VALIDATION_JOBS" = 1 ] || exit 9
        if [ "$UNIT_WORKERS" -gt 1 ]; then await_peer unit-compiler; fi ;;
    unit-compiler)
        expected=1
        if [ "$UNIT_WORKERS" -gt 1 ]; then expected=$((UNIT_WORKERS - 1)); fi
        [ "$VALIDATION_JOBS" = "$expected" ] || exit 9
        if [ "$UNIT_WORKERS" -gt 1 ]; then
            await_peer unit-harness
        fi ;;
    unit-runtime)
        [ "$VALIDATION_JOBS" = "$UNIT_WORKERS" ] || exit 9
        test -f "$UNIT_CONTROL/unit-harness.done"
        test -f "$UNIT_CONTROL/unit-compiler.done" ;;
    *) exit 9 ;;
esac
if [ "$UNIT_FAIL" = "$group" ]; then exit 7; fi
: > "$UNIT_CONTROL/$group.done"
UNIT_MAKE
chmod +x "$work/unit/make"
export UNIT_CONTROL="$work/unit" UNIT_CALLS="$work/unit/calls"
for workers in 1 2 3; do
    for fault in none unit-harness unit-compiler unit-runtime; do
        rm -f "$work/unit/"*.done "$work/unit/"*.started "$work/unit/bootstrap.calls"
        : > "$UNIT_CALLS"
        UNIT_WORKERS=$workers UNIT_FAIL=$fault
        export UNIT_WORKERS UNIT_FAIL
        result=0
        (unset MAKEFLAGS MFLAGS MAKELEVEL
         make --no-print-directory -f "$root/Makefile" unit-impl \
             MAKE="$work/unit/make" VALIDATION_JOBS="$workers") > "$work/unit/output" 2>&1 || result=$?
        if [ "$fault" = none ]; then
            [ "$result" = 0 ] || { cat "$work/unit/output"; fail 'unit recipe rejected success'; }
        else
            [ "$result" != 0 ] || fail "unit recipe lost failure: $fault"
        fi
        printf 'unit-harness\n' > "$work/unit/expected"
        if [ "$workers" -gt 1 ] || [ "$fault" != unit-harness ]; then
            printf 'unit-compiler\n' >> "$work/unit/expected"
        fi
        if [ "$fault" = none ] || [ "$fault" = unit-runtime ]; then
            printf 'unit-runtime\n' >> "$work/unit/expected"
            [ "$(tail -n 1 "$UNIT_CALLS")" = unit-runtime ] || fail 'runtime did not follow successful pair'
        fi
        sort "$work/unit/expected" > "$work/unit/expected.sorted"
        sort "$UNIT_CALLS" > "$work/unit/actual.sorted"
        cmp "$work/unit/expected.sorted" "$work/unit/actual.sorted" || fail "unit coverage changed: $workers/$fault"
        [ "$(cat "$work/unit/bootstrap.calls")" = stage2 ] || fail "stage 2 was not prepared exactly once: $workers/$fault"
    done
done
unset UNIT_CONTROL UNIT_CALLS UNIT_WORKERS UNIT_FAIL

# The canonical unit path and CI must call the same suite implementations.
for contract in \
    '$(MAKE) --no-print-directory unit-runtime' \
    'ci-compiler: policy native native-registry-check native-contract-proof package-tool' \
    'sh tests/run_suites.sh $(MAKE) unit-harness unit-compiler' \
    'sh tests/run_suites.sh $(MAKE) unit-runtime-native unit-runtime-probes' \
    'tests/check.sh $(MAKE) --no-print-directory ci-runtime-phases' \
    'ci-runtime-phases: unit-runtime functional' \
    'ci-next-smoke: native-registry-check native-contract-proof native $(STAGE2_COMPILER) package-tool $(BUILD_DIR)/vm/http_fixture' \
    'sh tests/ci_next_smoke.sh "$(abspath $(STAGE2_COMPILER))"' \
    'CI_PACKAGE_SMOKE_TARGETS := quick-start' \
    'ci-bootstrap: bootstrap-check $(CI_PACKAGE_SMOKE_TARGETS)' \
    'sh tests/run_suites.sh $(MAKE) bootstrap-fixed-point bootstrap-seed-refresh' \
    'bootstrap-fixed-point: $(STAGE3_COMPILER) $(STAGE1_STDLIB) $(STAGE2_STDLIB) $(STAGE3_STDLIB)' \
    'seed-refresh/native-staging sh tests/seed_refresh.sh --native' \
    'native-conformance/source sh tests/native_conformance.sh source' \
    'ci-conformance-bytecode-check: native $(STAGE2_COMPILER)' \
    'native-conformance/bytecode sh tests/native_conformance.sh bytecode' \
    'ci-conformance-bytecode: ci-conformance-bytecode-check $(CI_PACKAGE_SMOKE_TARGETS)'; do
    grep -F "$contract" Makefile >/dev/null || fail "missing shared coverage: $contract"
done
grep -F 'sh tests/http_client_package.sh dns-late' tests/ci_next_smoke.sh >/dev/null || fail 'next smoke omitted the focused HTTP DNS regression'
grep -F 'sh tests/http_client_package.sh dns-failure' tests/ci_next_smoke.sh >/dev/null || fail 'next smoke omitted HTTP DNS failure mapping'
grep -F 'sh tests/http_client_package.sh connect-failure' tests/ci_next_smoke.sh >/dev/null || fail 'next smoke omitted HTTP connect failure mapping'
for target in ci-bootstrap ci-conformance-bytecode; do
    make -n --no-print-directory "$target" CI_SKIP_PACKAGE=true > "$work/package-skipped"
    if grep -F 'quick-start' "$work/package-skipped" >/dev/null; then fail "next route packages from $target"; fi
    make -n --no-print-directory "$target" CI_SKIP_PACKAGE=false > "$work/package-enabled"
    grep -F 'quick-start' "$work/package-enabled" >/dev/null || fail "default route lost package smoke from $target"
done
grep -F 'suite: [compiler, runtime, bootstrap, conformance-source, conformance-bytecode]' .github/workflows/check.yml >/dev/null || fail 'missing package partition'
grep -F 'suite: [compiler, runtime, bootstrap, sanitize-vm, sanitize-oracle, sanitize-runner, coverage]' .github/workflows/check.yml >/dev/null || fail 'missing full main validation partition'
grep -F 'run: make check-no-interpreter CI_SUITE=${{ matrix.suite }}' .github/workflows/check.yml >/dev/null || fail 'missing isolated suite dispatch'
grep -F 'run: sh tests/profile_command.sh ci/${{ matrix.suite }} make ci-${{ matrix.suite }}' .github/workflows/check.yml >/dev/null || fail 'missing project suite dispatch'
grep -F 'run: make check-no-interpreter CI_SUITE=next-smoke' .github/workflows/check.yml >/dev/null || fail 'next PR does not use the bounded smoke'
grep -E '^for utility in .*curl-config' tests/without_interpreter.sh >/dev/null || fail 'isolated native build cannot discover libcurl linker flags'
grep -F "needs.changes.outputs.next_integration != 'true' && !cancelled()" .github/workflows/check.yml >/dev/null || fail 'next runs full verification'
sh tests/validation_groups_test.sh
sh tests/html_validation_test.sh
echo 'CI partition dispatch, failure propagation and shared coverage passed.'
