#!/bin/sh
# Report evidence separately from stable branch-protection gate names.
set -eu
row() {
    label=$1 result=$2 skipped=$3
    case "$result" in
        success) state='Executed: passed' ;;
        failure) state='Executed: failed' ;;
        cancelled) state='Cancelled: completion not established' ;;
        skipped) state=$skipped ;;
        *) state='Unknown: no result supplied' ;;
    esac
    printf '| %s | %s |\n' "$label" "$state"
}
report() {
    printf '## Validation evidence\n\n'
    printf 'The stable `test` and `Package (…)` checks are policy gates. A green gate does not mean every suite or package build ran.\n\n'
    case "${CI_REPORT_KIND-check}" in
        nightly)
            printf 'Pinned source revision: `%s`\n\n' "${NIGHTLY_SOURCE_SHA-unavailable}"
            printf 'Selected route: **nightly full validation**. Results below aggregate all matrix lanes; inspect individual jobs for failures.\n\n'
            printf '| Work | Evidence |\n| --- | --- |\n'
            row 'Linux compiler/runtime/bootstrap, sanitizers and native coverage' "${CI_VALIDATION_RESULT-}" 'Not run: expected nightly validation'
            row 'Linux and macOS suites, package builds and archive/installation smoke' "${CI_PACKAGE_BUILD_RESULT-}" 'Not run: expected nightly validation'
            ;;
        check)
            not_run='Not run: expected on this route'
            full_skip=$not_run smoke_skip=$not_run workflow_skip=$not_run policy_skip=$not_run
            if [ "${CI_SCOPE_RESULT-}" != success ]; then
                route='unknown (routing did not succeed)'
                full_skip='Not run: routing did not succeed'
                smoke_skip=$full_skip workflow_skip=$full_skip policy_skip=$full_skip
            else
                case "${CI_SCOPE_ROUTE-}" in
                    docs)
                        route='informational documentation'
                        full_skip='Not applicable: informational documentation'
                        smoke_skip=$full_skip workflow_skip=$full_skip policy_skip=$full_skip ;;
                    maintenance) route="alpha.18 maintenance: verified carry-forward and focused checks"; full_skip="Reused: pinned alpha.17 core and HTTP integration evidence; release archives checked separately" ;;
                    workflow)
                        route='focused workflow validation'
                        full_skip='Not applicable: workflow configuration only'
                        smoke_skip=$full_skip policy_skip=$full_skip ;;
                    full)
                        route='product validation'
                        workflow_skip='Not applicable: separate workflow job not selected'
                        smoke_skip='Not applicable: full suites selected'
                        if [ "${CI_NEXT_INTEGRATION-}" = true ]; then
                            full_skip='Deferred: Nightly packages validates next on Linux and macOS; this run supplies no package evidence'
                            case "${CI_EVENT_NAME-}" in
                                pull_request) route='next pull request: bounded Linux smoke' ;;
                                push)
                                    route='next merge push: policy checks'
                                    smoke_skip='Deferred: no repeated PR smoke; Nightly packages validates next' ;;
                                *) route='unknown next event'; full_skip=$not_run ;;
                            esac
                        fi ;;
                    *) route='unknown'; full_skip=$not_run ;;
                esac
            fi
            printf 'Selected route: **%s**. Results aggregate matrix lanes; inspect individual jobs for failures.\n\n' "$route"
            printf '| Work | Evidence |\n| --- | --- |\n'
            row 'Routing, documentation and local links' "${CI_SCOPE_RESULT-}" "$not_run"
            row 'Workflow syntax, routing and repository contracts' "${CI_WORKFLOW_RESULT-}" "$workflow_skip"
            row 'Source coverage report-integrity checks (no percentage target)' "${CI_SOURCE_POLICY_RESULT-}" "$policy_skip"
            row 'Next Linux source/bytecode and network smoke' "${CI_NEXT_SMOKE_RESULT-}" "$smoke_skip"
            row 'Full Linux suites, sanitizers and native coverage' "${CI_VALIDATION_RESULT-}" "$full_skip"
            row 'Linux and macOS package suites and archive smoke' "${CI_PACKAGE_BUILD_RESULT-}" "$full_skip"
            printf '\n| Stable policy gate | Result |\n| --- | --- |\n'
            row 'test (route acceptance)' "${CI_TEST_GATE_RESULT-}" 'Not run'
            row 'Package (linux-x86_64), Package (macos-arm64) (route acceptance)' "${CI_PACKAGE_GATE_RESULT-}" 'Not run'
            ;;
        *) echo 'Unknown report kind' >&2; return 1 ;;
    esac
    printf '\nSource coverage collection/publication is independent: weekly Source coverage and Coverage Pages workflows, or manual dispatch. Coverage percentages are informational; report-integrity checks do not enforce a minimum.\n'
}
report
if [ -n "${GITHUB_STEP_SUMMARY-}" ]; then report >> "$GITHUB_STEP_SUMMARY"; fi
