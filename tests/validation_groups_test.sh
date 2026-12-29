#!/bin/sh
# Scheduling, coverage inventory and launcher contracts without expensive suites.
set -eu
unset VALIDATION_PROFILE_FILE VALIDATION_PROFILE_PARENT VALIDATION_PROFILE_RUN
unset PANACK_VALIDATION_CALLS PANACK_VALIDATION_CACHE_ROOT PANACK_VALIDATION_COMMAND PANACK_BIN
unset RUNTIME_VALIDATION_REUSE RUNTIME_VALIDATION_GROUP RUNTIME_VALIDATION_JOBS
# This test replaces every leaf with a scheduling probe; compilation is covered
# separately by the real HTML bundle and its source/saved assertions.
export RUNTIME_VALIDATION_PREPARED=0
root=$PWD
work=$(mktemp -d "${TMPDIR:-/tmp}/panack-validation-contracts.XXXXXX")
trap 'rm -rf "$work"' 0
trap 'exit 1' HUP INT TERM
mkdir -p "$work/tree with spaces/tests" "$work/control" "$work/cache" "$work/calls"
cp tests/validation_groups.mk tests/run_validation_groups.sh tests/validation_suite.sh \
    tests/validation_panack.sh tests/profile_command.sh "$work/tree with spaces/tests/"
cat > "$work/expected" <<'LIST'
crawl_acceptance
crawl_batch
crawl_frontier
crawl_lifetime
crawl_worker_http
html_attributes
html_doctypes
html_document_cases
html_foreign
html_fragments
html_framesets
html_handle_privacy
html_handle_products
html_handle_values
html_identifiers
html_input
html_instructions
html_noscript
html_open
html_page_structure
html_queries
html_recovered_preparation
html_references
html_script
html_sections
html_templates
html_text
html_topology
html_tree
recovery-html_adoption
recovery-html_body
recovery-html_end_tags
recovery-html_formatting
recovery-html_formatting_profile
recovery-html_forms
recovery-html_foster
recovery-html_foster_profile
recovery-html_generic
recovery-html_head_recovery
recovery-html_markers
recovery-html_select
recovery-html_select_profile
recovery-html_table_profile
recovery-html_tables
recovery-html_wrappers
worker_dispatch_cases
LIST
export VALIDATION_TEST_CONTROL="$work/control"
while IFS= read -r suite; do
    cat > "$work/tree with spaces/tests/$suite.sh" <<'SH'
#!/bin/sh
set -eu
suite=${0##*/}; suite=${suite%.sh}
if [ "$suite" = html_end_tags_cases ]; then suite=recovery-$1; fi
control=$VALIDATION_TEST_CONTROL
while ! mkdir "$control/lock" 2>/dev/null; do sleep 0.01; done
active=$(cat "$control/active")
active=$((active + 1))
printf '%s\n' "$active" > "$control/active"
printf '%s\n' "$active" >> "$control/concurrency"
printf '%s\n' "$suite" >> "$control/calls"
printf '%s\n' "$PANACK_VALIDATION_CACHE_ROOT" >> "$control/roots"
rmdir "$control/lock"
sleep 0.05
while ! mkdir "$control/lock" 2>/dev/null; do sleep 0.01; done
active=$(cat "$control/active")
printf '%s\n' "$((active - 1))" > "$control/active"
rmdir "$control/lock"
echo "output:$suite"
if [ "$suite" = "${VALIDATION_TEST_FAIL:-}" ]; then echo "failure:$suite" >&2; exit 7; fi
SH
done < "$work/expected"
cp "$work/tree with spaces/tests/recovery-html_end_tags.sh" "$work/tree with spaces/tests/html_end_tags_cases.sh"
for jobs in 1 2 4; do
    for fault in none html_document_cases crawl_acceptance recovery-html_end_tags html_tree; do
        printf '0\n' > "$work/control/active"
        : > "$work/control/calls"; : > "$work/control/concurrency"; : > "$work/control/roots"
        status=0
        (cd "$work/tree with spaces"; RUNTIME_VALIDATION_JOBS=$jobs VALIDATION_TEST_FAIL=$fault \
            sh tests/run_validation_groups.sh all) > "$work/output" 2> "$work/error" || status=$?
        if [ "$fault" = none ]; then test "$status" = 0; else
            test "$status" != 0
            grep -qx "failure:$fault" "$work/error"
        fi
        sort "$work/control/calls" > "$work/actual"
        cmp "$work/expected" "$work/actual"
        test "$(cat "$work/control/active")" = 0
        test "$(sort -nr "$work/control/concurrency" | head -1)" = "$jobs"
        test "$(sort -u "$work/control/roots" | wc -l | tr -d ' ')" = 1
        test ! -e "$(head -1 "$work/control/roots")"
    done
done
cat > "$work/expected-foundations" <<'LIST'
html_attributes
html_open
html_page_structure
html_references
html_script
html_text
html_topology
html_tree
LIST
grep -v -E '^(crawl_|worker_dispatch_cases$)' "$work/expected" > "$work/expected-html"
cat > "$work/expected-handles" <<'LIST'
html_handle_privacy
html_handle_products
html_handle_values
html_recovered_preparation
html_sections
LIST
for group in foundations html handles; do
    failing_leaf=html_tree
    if [ "$group" = handles ]; then failing_leaf=html_handle_privacy; fi
    for fault in none "$failing_leaf"; do
        printf '0\n' > "$work/control/active"
        : > "$work/control/calls"; : > "$work/control/concurrency"; : > "$work/control/roots"
        status=0
        (cd "$work/tree with spaces"; VALIDATION_TEST_FAIL=$fault \
            sh tests/run_validation_groups.sh "$group") > "$work/output" 2> "$work/error" || status=$?
        if [ "$fault" = none ]; then test "$status" = 0; else
            test "$status" != 0
            grep -qx "failure:$fault" "$work/error"
        fi
        sort "$work/control/calls" > "$work/actual"
        cmp "$work/expected-$group" "$work/actual"
        test "$(cat "$work/control/active")" = 0
        test "$(sort -nr "$work/control/concurrency" | head -1)" = 2
        test ! -e "$(head -1 "$work/control/roots")"
    done
done
# The direct aggregate covers the same five leaves, without nested scheduling.
cp "$root/tests/html_handles.sh" "$work/tree with spaces/tests/html_handles.sh"
printf '0\n' > "$work/control/active"
: > "$work/control/calls"
(cd "$work/tree with spaces"; PANACK_VALIDATION_CACHE_ROOT="$work/cache" sh tests/html_handles.sh) > "$work/output"
sort "$work/control/calls" > "$work/actual"
cmp "$work/expected-handles" "$work/actual"
status=0
(cd "$work/tree with spaces"; PANACK_VALIDATION_CACHE_ROOT="$work/cache" VALIDATION_TEST_FAIL=html_handle_privacy sh tests/html_handles.sh) > "$work/output" 2> "$work/error" || status=$?
test "$status" = 7
grep -qx 'failure:html_handle_privacy' "$work/error"
cat > "$work/prepare" <<'SH'
#!/bin/sh
printf '%s\n' "$4" > "$VALIDATION_TEST_CONTROL/prepared"
test "${VALIDATION_TEST_PREPARE_FAIL:-0}" = 0 || exit 7
printf 'prepared\n' > "$4"
SH
cat > "$work/verify" <<'SH'
#!/bin/sh
test "$1" = check
grep -qx prepared "$2"
test "${VALIDATION_TEST_VERIFY_FAIL:-0}" = 0 || exit 8
SH
chmod +x "$work/prepare" "$work/verify"
for fault in none prepare verify; do
    : > "$work/control/calls"
    : > "$work/control/concurrency"
    printf '0\n' > "$work/control/active"
    status=0
    (cd "$work/tree with spaces"; RUNTIME_VALIDATION_PREPARED=1 \
        PANACK_BIN="$work/prepare" PANACK_VM="$work/verify" \
        VALIDATION_TEST_PREPARE_FAIL=$([ "$fault" = prepare ] && echo 1 || echo 0) \
        VALIDATION_TEST_VERIFY_FAIL=$([ "$fault" = verify ] && echo 1 || echo 0) \
        sh tests/run_validation_groups.sh all) > "$work/output" 2> "$work/error" || status=$?
    if [ "$fault" = none ]; then
        test "$status" = 0
        sort "$work/control/calls" > "$work/actual"
        cmp "$work/expected" "$work/actual"
        test "$(sort -nr "$work/control/concurrency" | head -1)" = 2
    else
        test "$status" != 0
        test ! -s "$work/control/calls"
    fi
    test ! -e "$(cat "$work/control/prepared")"
done
for jobs in 0 5 invalid; do
    if (cd "$work/tree with spaces"; RUNTIME_VALIDATION_JOBS=$jobs sh tests/run_validation_groups.sh all) > "$work/output" 2>&1; then
        echo "accepted invalid worker count: $jobs" >&2; exit 1
    fi
done
if (cd "$work/tree with spaces"; sh tests/run_validation_groups.sh unknown) > "$work/output" 2>&1; then
    echo 'accepted an unknown group' >&2; exit 1
fi
grep '^recovery-' "$work/expected" > "$work/expected-recovery"
sed -n 's/^all|\(html_[a-z_]*\))$/recovery-\1/p' "$root/tests/html_end_tags_cases.sh" | sort > "$work/actual-recovery"
cmp "$work/expected-recovery" "$work/actual-recovery"
status=0
sh "$root/tests/html_end_tags_cases.sh" unknown > "$work/output" 2> "$work/error" || status=$?
test "$status" = 2
grep -qx 'unknown recovery case' "$work/error"

# Both full validation and the focused parent commands must use the same list.
# The other functional groups remain in their original serial recipe.
test "$(grep -Fc 'tests/run_validation_groups.sh $(RUNTIME_VALIDATION_GROUP)' "$root/Makefile")" = 1
for parent in html_document html_end_tags worker_dispatch html_references html_text html_script html_open html_tree html_topology html_attributes html_page_structure; do
    if grep -F "sh tests/$parent.sh" "$root/Makefile" > /dev/null; then
        echo "functional recipe runs $parent twice" >&2; exit 1
    fi
done
make -n functional-groups > "$work/dry-run"
grep -F 'sh tests/run_validation_groups.sh all' "$work/dry-run" > /dev/null
make -n functional-groups RUNTIME_VALIDATION_GROUP=html > "$work/html-dry-run"
grep -F 'sh tests/run_validation_groups.sh html' "$work/html-dry-run" > /dev/null
if grep -F 'Starting validation:' "$work/dry-run" > /dev/null; then
    echo 'dry run executed validation groups' >&2; exit 1
fi

cat > "$work/command" <<'SH'
#!/bin/sh
printf '%s\n' "${PANACKELTY_COMPILE_CACHE_DIR:-none}" >> "$VALIDATION_TEST_CONTROL/cache-paths"
printf '%s\n' "$*" >> "$VALIDATION_TEST_CONTROL/arguments"
case "${1-}" in
    stdin) cat ;;
    fail) echo exact-error >&2; exit 7 ;;
    hold)
        trap 'echo stopped > "$VALIDATION_TEST_CONTROL/stopped"; exit 143' TERM
        echo "$$" > "$VALIDATION_TEST_CONTROL/peer"
        while :; do sleep 0.05; done ;;
    *) printf 'unchanged-output\n' ;;
esac
SH
chmod +x "$work/command"
export PANACK_VALIDATION_COMMAND="$work/command" PANACK_VALIDATION_CACHE_ROOT="$work/cache"
export PANACK_VALIDATION_CALLS="$work/calls"
launcher=$root/tests/validation_panack.sh
"$launcher" compile 'test one.panack' -o "$work/one.bc" > "$work/output"
"$launcher" run 'test two.panack' > "$work/output"
"$launcher" 'test one.panack' > "$work/output"
"$launcher" check 'test one.panack' > "$work/output"
first=$(sed -n '1p' "$work/control/cache-paths")
test "$first" != "$(sed -n '2p' "$work/control/cache-paths")"
test "$first" = "$(sed -n '3p' "$work/control/cache-paths")"
test "$first" = "$(sed -n '4p' "$work/control/cache-paths")"
"$launcher" compile --project 'project with spaces/panack.json' -o "$work/p.bc" > "$work/output"
"$launcher" run --project 'project with spaces/panack.json' arg > "$work/output"
test "$(sed -n '5p' "$work/control/cache-paths")" = "$(sed -n '6p' "$work/control/cache-paths")"
printf 'input bytes\n' | "$launcher" stdin > "$work/output"
printf 'input bytes\n' > "$work/expected-output"
cmp "$work/expected-output" "$work/output"
status=0
"$launcher" fail > "$work/output" 2> "$work/error" || status=$?
test "$status" = 7
test ! -s "$work/output"
printf 'exact-error\n' > "$work/expected-error"
cmp "$work/expected-error" "$work/error"
awk -F '\t' '$1 == "source" && $3 == 7 {found=1} END {exit !found}' "$work/calls/"call.*
"$launcher" hold > "$work/output" 2> "$work/error" &
wrapper=$!
for attempt in 1 2 3 4 5 6 7 8 9 10; do
    [ ! -f "$work/control/peer" ] || break
    sleep 0.05
done
test -f "$work/control/peer"
kill -TERM "$wrapper"
status=0
wait "$wrapper" || status=$?
test "$status" = 143
test -f "$work/control/stopped"
if kill -0 "$(cat "$work/control/peer")" 2>/dev/null; then echo 'profiled peer leaked' >&2; exit 1; fi
printf '%s\n' 'Validation groups: exact inventory, bounded concurrency, failure propagation, private cache routing and command fidelity passed.'
