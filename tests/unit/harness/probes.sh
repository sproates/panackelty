#!/bin/sh
. tests/unit/harness/common.sh
checkout=$work/'probe checkout (spaces)'
mkdir -p "$checkout/src/stdlib" "$checkout/src/compiler" \
    "$checkout/tests/runner" "$checkout/tests/relative/sub" "$checkout/tests" \
    "$checkout/examples" "$checkout/bootstrap"
cp tests/run_probe.sh tests/run_probes.sh tests/probe_dependencies.awk \
    tests/profile_command.sh tests/check.sh "$checkout/tests/"
printf 'seed\n' > "$checkout/bootstrap/compiler-v10.bc"
printf 'pub import stdlib/import::{Thing}\nsource output\n' > "$checkout/tests/probe.panack"
printf 'import "transitive.panack"\nimported source\n' > "$checkout/src/stdlib/import.panack"
printf 'transitive source\n' > "$checkout/src/stdlib/transitive.panack"
printf 'core source\n' > "$checkout/src/stdlib/core.panack"
cat > "$checkout/vm" <<'VM'
#!/bin/sh
set -eu
if [ "$1" = check ]; then printf 'ok\n'; exit; fi
if [ "${3:-}" = --local-compile-cache ]; then
    printf '%s\n' "$PANACKELTY_COMPILER_PATH" "$PANACKELTY_VM_PATH" "$PANACKELTY_COMPILE_CACHE_DIR" > reuse
    compiler=$2
    shift 3
    set -- run "$compiler" "$@"
    if [ "${PANACKELTY_COMPILE_CACHE_TRACE:-}" = 1 ]; then printf 'compile cache: module hits 2\ncompile cache: code module hits 2\ncompile cache: source inputs hit\ncompile cache: source summary hits 2\n' >&2; fi
    if [ -f not-stored ]; then printf 'compile cache: not stored\ncompile cache: not stored: inputs changed or reuse limit exceeded\n' >&2; fi
    if [ -f unexpected-diagnostic ]; then printf 'unexpected diagnostic\n' >&2; fi
fi
if [ "${3:-}" = compile ]; then
    printf 'compile\n' >> calls
    cp "$4" "$6"
    if [ -f reject-compile ]; then exit 7; fi
    if [ -f edit-input ]; then printf 'changed\n' >> src/stdlib/import.panack; fi
    printf 'wrote %s\n' "$6"
    exit
fi
printf 'run\n' >> runs
cat "$2"
shift 2
for argument do printf '%s\n' "$argument"; done
exit "${PROBE_TEST_EXIT:-0}"
VM
chmod +x "$checkout/vm"
cd "$checkout"
unset PANACKELTY_STDLIB_PATH PANACK_PROBE_SEED
PANACK_PROBE_VM=./vm
PANACK_PROBE_CACHE='cache with spaces'
export PANACK_PROBE_VM PANACK_PROBE_CACHE
probe() { sh tests/run_probe.sh tests/probe.panack 'argument with spaces' > actual; }
count() { test "$(wc -l < calls | tr -d ' ')" = "$1" || fail "expected $1 compilations"; }

case_name=probe-cache-reuses-compilation-not-results
probe
probe
count 1
printf 'pub import stdlib/import::{Thing}\nsource output\nargument with spaces\n' > expected
equal_files expected actual
test "$(wc -l < runs | tr -d ' ')" = 2 || fail 'cached probe was not executed'
if PROBE_TEST_EXIT=7 probe; then fail 'cached execution failure was hidden'; else test "$?" = 7; fi
unset PROBE_TEST_EXIT
count 1
sh tests/run_probe.sh --compile tests/probe.panack 'copied probe.bc' > actual
printf 'wrote copied probe.bc\n' > expected
equal_files expected actual
equal_files tests/probe.panack 'copied probe.bc'
test "$(wc -l < runs | tr -d ' ')" = 3 || fail 'compile-only mode executed the probe'
count 1
pass

case_name=check-session-is-fresh-and-cleaned-on-failure
printf 'stale report\n' > stale-report
export PANACK_CHECK_RUNNER_REPORT="$checkout/stale-report"
export PANACK_TEST_RUNNER_REPORT="$checkout/stale-report"
export PANACK_TEST_CAPTURE_RUNNER_REPORT="$checkout/stale-report"
for status in 0 7; do
    actual_status=0
    sh tests/check.sh sh -c '
        test ! -e "$PANACK_CHECK_RUNNER_REPORT" || exit 9
        test -z "${PANACK_TEST_RUNNER_REPORT+x}" || exit 9
        test -z "${PANACK_TEST_CAPTURE_RUNNER_REPORT+x}" || exit 9
        printf "%s\n" "$PANACK_CHECK_RUNNER_REPORT" > session-path
        printf "fresh report\n" > "$PANACK_CHECK_RUNNER_REPORT"
        exit "$1"
    ' sh "$status" || actual_status=$?
    test "$actual_status" = "$status" || fail 'check wrapper changed status or reused ambient report'
    test ! -e "$(cat session-path)" || fail 'check report survived session'
done
printf 'stale report\n' > expected
equal_files expected stale-report
unset PANACK_CHECK_RUNNER_REPORT PANACK_TEST_RUNNER_REPORT PANACK_TEST_CAPTURE_RUNNER_REPORT
pass

case_name=probe-cache-content-and-toolchain-invalidation
touch -r src/stdlib/import.panack original-time
printf 'edited import\n' >> src/stdlib/import.panack
touch -r original-time src/stdlib/import.panack
probe
count 2
printf 'new source\n' > src/added.panack
probe
count 2
rm src/added.panack
probe
count 2
printf 'edited transitive import\n' >> src/stdlib/transitive.panack
probe
count 3
printf 'unrelated stdlib source\n' > src/stdlib/unrelated.panack
probe
count 3
rm src/stdlib/unrelated.panack
probe
count 3
printf 'edited core source\n' >> src/stdlib/core.panack
probe
count 4
printf 'new seed\n' >> bootstrap/compiler-v10.bc
probe
count 5
printf '\n# different instrumented VM\n' >> vm
probe
count 6
printf 'new probe\n' >> tests/probe.panack
probe
count 7
pass

case_name=probe-cache-project-import-closure
printf '%s\n' 'pub import project/src/compiler/first::{Thing}' 'project output' \
    > tests/runner/project_probe.panack
printf '%s\n' 'import project/src/compiler/second' > src/compiler/first.panack
printf 'project dependency\n' > src/compiler/second.panack
project_probe() {
    sh tests/run_probe.sh tests/runner/project_probe.panack 'argument with spaces' > actual
}
project_probe
count 8
printf 'changed project dependency\n' >> src/compiler/first.panack
project_probe
count 9
printf 'changed transitive project dependency\n' >> src/compiler/second.panack
project_probe
count 10
printf 'unrelated compiler source\n' > src/compiler/unrelated.panack
project_probe
count 10
rm src/compiler/unrelated.panack
pass

case_name=probe-cache-relative-import-closure
printf '%s\n' 'import "first.panack" as first' 'relative output' \
    > tests/relative/main.panack
printf '%s\n' 'import "sub/second.panack" as second' 'first relative dependency' \
    > tests/relative/first.panack
printf 'second relative dependency\n' > tests/relative/sub/second.panack
relative_probe() {
    sh tests/run_probe.sh tests/relative/main.panack 'argument with spaces' > actual
}
relative_probe
count 11
printf 'changed relative dependency\n' >> tests/relative/first.panack
relative_probe
count 12
printf 'changed transitive relative dependency\n' >> tests/relative/sub/second.panack
relative_probe
count 13
printf 'unrelated relative source\n' > tests/relative/unrelated.panack
relative_probe
count 13
rm tests/relative/unrelated.panack
pass

case_name=probe-cache-unknown-imports-use-global-fingerprint
printf '%s\n' 'import "unsupported\escape.panack"' > tests/probe.panack
probe
count 14
printf 'new source\n' > src/added.panack
probe
count 15
rm src/added.panack
probe
count 15
pass

case_name=probe-cache-corruption-and-missing-digest
for artifact in "$PANACK_PROBE_CACHE"/*.bc; do printf 'corrupt\n' > "$artifact"; done
probe
count 16
rm "$PANACK_PROBE_CACHE"/*.sha256
probe
count 17
pass

case_name=probe-cache-failed-build-is-not-published
printf 'failed compile input\n' >> tests/probe.panack
touch reject-compile
if probe 2> errors; then fail 'failed compilation was accepted'; fi
count 18
rm reject-compile
probe
count 19
pass

case_name=probe-cache-rejects-input-edits-during-build
printf 'concurrent edit input\n' >> tests/probe.panack
touch edit-input
if probe 2> errors; then fail 'changed inputs were published'; fi
contains errors 'probe inputs changed during compilation'
rm edit-input
probe
count 21
test -z "$(find "$PANACK_PROBE_CACHE" -name '.compile.*' -print)" || fail 'temporary compilation directory leaked'
pass

case_name=probe-cache-separates-output-formats
(
    export PANACK_PROBE_CACHE="$checkout/format-cache"
    probe
    PANACKELTY_EXPERIMENTAL_TYPED=1 probe
    PANACKELTY_EXPERIMENTAL_TYPED=0 probe
    PANACKELTY_EXPERIMENTAL_TYPED=1 probe
    PANACKELTY_EXPERIMENTAL_TYPED=1 probe
    count 23
)
pass

case_name=probe-cache-missing-input-is-not-reused
rm bootstrap/compiler-v10.bc
if probe 2> errors; then fail 'missing compiler seed was accepted'; fi
count 23
pass

case_name=probe-incremental-miss-and-complete-artifact-hit
printf 'seed\n' > bootstrap/compiler-v10.bc
printf 'incremental input\n' > tests/incremental.panack
PANACKELTY_COMPILE_CACHE_DIR="$work/module cache"
PANACKELTY_COMPILE_CACHE_TRACE=1
export PANACKELTY_COMPILE_CACHE_DIR PANACKELTY_COMPILE_CACHE_TRACE
sh tests/run_probe.sh --incremental --compile tests/incremental.panack candidate.bc > actual 2> trace
contains trace 'compile cache: module hits 2'
contains trace 'compile cache: code module hits 2'
contains reuse "$(pwd -P)/bootstrap/compiler-v10.bc"
contains reuse "$(pwd -P)/vm"
contains reuse "$work/module cache/"
test -d "$(sed -n '3p' reuse)" || fail 'module cache directory missing'
equal_files tests/incremental.panack candidate.bc
cp calls before-calls
rm reuse
sh tests/run_probe.sh --incremental --compile tests/incremental.panack candidate.bc > actual 2> trace
equal_files before-calls calls
test ! -e reuse || fail 'complete artifact hit invoked the compiler'
test ! -s trace || fail 'complete artifact hit emitted compiler trace'
pass

case_name=probe-incremental-edits-and-fresh-default
printf 'edited\n' >> tests/incremental.panack
sh tests/run_probe.sh --incremental --compile tests/incremental.panack candidate.bc > actual 2> trace
test -e reuse || fail 'edited source did not invoke incremental compilation'
equal_files tests/incremental.panack candidate.bc
rm reuse
printf 'edited again\n' >> tests/incremental.panack
sh tests/run_probe.sh --compile tests/incremental.panack candidate.bc > actual 2> trace
test ! -e reuse || fail 'ordinary probe unexpectedly enabled module reuse'
equal_files tests/incremental.panack candidate.bc
pass

case_name=probe-incremental-unavailable-cache-and-unexpected-diagnostics
printf 'not a directory\n' > blocked-parent
PANACKELTY_COMPILE_CACHE_DIR="$checkout/blocked-parent"
printf 'changed\n' >> tests/incremental.panack
touch not-stored
sh tests/run_probe.sh --incremental --compile tests/incremental.panack candidate.bc > actual 2> trace
rm not-stored
contains trace 'compile cache: not stored'
test -z "$(sed -n '3p' reuse)" || fail 'unavailable cache did not fall back'
equal_files tests/incremental.panack candidate.bc
printf 'changed again\n' >> tests/incremental.panack
touch unexpected-diagnostic
if sh tests/run_probe.sh --incremental --compile tests/incremental.panack candidate.bc > actual 2> trace; then
    fail 'unexpected compiler diagnostic was ignored'
fi
contains trace 'unexpected diagnostic'
rm unexpected-diagnostic
unset PANACKELTY_COMPILE_CACHE_DIR PANACKELTY_COMPILE_CACHE_TRACE
pass

case_name=probe-incremental-default-cache-location
printf 'default cache\n' >> tests/incremental.panack
XDG_CACHE_HOME="$work/user cache" sh tests/run_probe.sh --incremental --compile tests/incremental.panack candidate.bc > actual 2> trace
contains reuse "$work/user cache/panackelty/compiler-probes/"
test -d "$(sed -n '3p' reuse)" || fail 'default cache was not created'
equal_files tests/incremental.panack candidate.bc
pass

case_name=development-compiler-targets-leave-bootstrap-fresh
make -s -n -C "$root" compiler > development-plan
contains development-plan '--incremental --compile src/compiler/main.panack'
contains development-plan 'build/compiler/candidate.bc'
make -s -n -C "$root" compiler-fresh > fresh-plan
absent fresh-plan '--incremental'
absent fresh-plan '--local-compile-cache'
make -s -n -C "$root" bootstrap > bootstrap-plan
absent bootstrap-plan '--incremental'
absent bootstrap-plan '--local-compile-cache'
pass

case_name=parallel-probes-preserve-order-streams-and-failures
cat > tests/run_probe.sh <<'PROBE'
#!/bin/sh
set -eu
if [ "$1" = grouped.panack ]; then
    case "$PANACK_PROBE_GROUP" in
        frontend)
            attempts=0
            while [ ! -f grouped-snapshot-started ] && [ "$attempts" -lt 5 ]; do
                sleep 1
                attempts=$((attempts + 1))
            done
            test -f grouped-snapshot-started || exit 9 ;;
        snapshot) touch grouped-snapshot-started ;;
    esac
    printf 'group %s out\n' "$PANACK_PROBE_GROUP"
    printf 'group %s err\n' "$PANACK_PROBE_GROUP" >&2
    test "$PANACK_PROBE_GROUP" != failed || exit 7
    exit
fi
case "$1" in
    first)
        attempts=0
        while [ ! -f second-started ] && [ "$attempts" -lt 5 ]; do
            sleep 1
            attempts=$((attempts + 1))
        done
        test -f second-started || exit 9 ;;
    second) touch second-started ;;
esac
printf '%s out\n' "$1"
printf '%s err\n' "$1" >&2
test "$1" != failed || exit 7
PROBE
VALIDATION_JOBS=2 sh tests/run_probes.sh first second > actual 2> errors
printf 'first out\nsecond out\n' > expected
equal_files expected actual
printf 'first err\nsecond err\n' > expected
equal_files expected errors
for jobs in 1 2; do
    status=0
    VALIDATION_JOBS=$jobs sh tests/run_probes.sh failed second last > actual 2> errors || status=$?
    test "$status" = 7 || fail 'batch lost failed probe status'
    printf 'failed out\nsecond out\nlast out\n' > expected
    equal_files expected actual
    printf 'failed err\nsecond err\nlast err\n' > expected
    equal_files expected errors
done
case_name=parallel-grouped-probes-preserve-group-and-order
VALIDATION_JOBS=2 sh tests/run_probes.sh grouped.panack::frontend grouped.panack::snapshot > actual 2> errors
printf 'group frontend out\ngroup snapshot out\n' > expected
equal_files expected actual
printf 'group frontend err\ngroup snapshot err\n' > expected
equal_files expected errors
pass

case_name=parallel-grouped-probes-propagate-failure
status=0
VALIDATION_JOBS=2 sh tests/run_probes.sh grouped.panack::failed grouped.panack::snapshot > actual 2> errors || status=$?
test "$status" = 7 || fail 'grouped probe batch lost failed status'
printf 'group failed out\ngroup snapshot out\n' > expected
equal_files expected actual
printf 'group failed err\ngroup snapshot err\n' > expected
equal_files expected errors
pass

case_name=grouped-probes-reject-invalid-group-names
if sh tests/run_probes.sh grouped.panack::invalid/group > actual 2> errors; then
    fail 'grouped probe accepted invalid group name'
fi
test ! -s actual || fail 'invalid group performed probe work'
contains errors 'invalid grouped probe'
pass

case_name=probe-concurrency-rejects-invalid-worker-count
for jobs in 0 -1 invalid 33; do
    if VALIDATION_JOBS=$jobs sh tests/run_probes.sh first > actual 2> errors; then
        fail "accepted invalid concurrency: $jobs"
    fi
done
pass
