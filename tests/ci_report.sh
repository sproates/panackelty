#!/bin/sh
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
fail() { echo "FAIL CI report: $*" >&2; exit 1; }
report() {
    env -i PATH="$PATH" CI_SCOPE_RESULT=success CI_SCOPE_ROUTE="$1" \
        CI_WORKFLOW_RESULT="$2" CI_SOURCE_POLICY_RESULT="$3" \
        CI_NEXT_INTEGRATION="$4" CI_EVENT_NAME="$5" \
        CI_VALIDATION_RESULT="$6" CI_PACKAGE_BUILD_RESULT="$7" \
        CI_NEXT_SMOKE_RESULT="$8" CI_TEST_GATE_RESULT=success CI_PACKAGE_GATE_RESULT=success \
        GITHUB_STEP_SUMMARY="$work/summary" sh "$root/scripts/ci_report.sh" > "$work/out"
    cmp "$work/out" "$work/summary" || fail 'summary differs from output'
    rm "$work/summary"
}
require() { grep -F "$1" "$work/out" >/dev/null || fail "missing $1"; }
report docs skipped skipped false pull_request skipped skipped skipped
require 'Not applicable: informational documentation'
require 'green gate does not mean every suite or package build ran'
report workflow success skipped false pull_request skipped skipped skipped
require '| Workflow syntax, routing and repository contracts | Executed: passed |'
require 'Not applicable: workflow configuration only'
report full skipped success false pull_request success success skipped
require '| Linux and macOS package suites and archive smoke | Executed: passed |'
report full skipped success true pull_request skipped skipped success
require 'next pull request: bounded Linux smoke'
require 'Deferred: Nightly packages validates next'
report full skipped success true push skipped skipped skipped
require 'no repeated PR smoke'
for result in failure cancelled skipped ''; do
    report full skipped "$result" false push "$result" "$result" skipped
    if grep -E '^\| (Full Linux|Linux and macOS package|Source coverage).*Executed: passed' "$work/out"; then
        fail 'unsuccessful workload presented as passing'
    fi
done
env -i PATH="$PATH" CI_SCOPE_RESULT=failure CI_SCOPE_ROUTE=docs CI_VALIDATION_RESULT=skipped \
    sh "$root/scripts/ci_report.sh" > "$work/out"
require 'unknown (routing did not succeed)'
require 'Not run: routing did not succeed'
env -i PATH="$PATH" CI_REPORT_KIND=nightly CI_VALIDATION_RESULT=success CI_PACKAGE_BUILD_RESULT=failure \
    sh "$root/scripts/ci_report.sh" > "$work/out"
require 'nightly full validation'
require 'Executed: failed'
require 'Coverage percentages are informational'
# Reporting must run after failures and include the actual result of each job.
for text in 'needs: [changes, workflow_validation, source_policy_tests, next_smoke, test_run, package_build, test, package, alpha20_promotion]' \
    'CI_SOURCE_POLICY_RESULT: ${{ needs.source_policy_tests.result }}' \
    'CI_PACKAGE_GATE_RESULT: ${{ needs.package.result }}' \
    'name: Source coverage report-integrity checks'; do
    grep -F "$text" "$root/.github/workflows/check.yml" >/dev/null || fail "missing wiring: $text"
done
for workflow in check nightly-packages; do
    sed -n '/^  validation_report:/,$p' "$root/.github/workflows/$workflow.yml" > "$work/job"
    grep -F 'if: always()' "$work/job" >/dev/null || fail 'summary skips failures'
    grep -F 'run: sh scripts/ci_report.sh' "$work/job" >/dev/null || fail 'missing summary execution'
done
sh "$root/tests/nightly_source.sh"
echo 'CI evidence summaries passed.'
