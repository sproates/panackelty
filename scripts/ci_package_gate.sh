#!/bin/sh
# Enforce the applicable package policy; success does not always mean a build ran.
set -eu

fail() {
    echo "$1" >&2
    exit 1
}

[ "${CI_SCOPE_RESULT-}" = success ] || fail 'validation routing did not succeed'

case "${CI_SCOPE_ROUTE-}" in
    docs)
        [ "${CI_PACKAGE_BUILD_RESULT-}" = skipped ] || \
            fail 'package validation unexpectedly ran for a documentation route'
        [ "${CI_PLATFORM_SMOKE_RESULT-}" = skipped ] || \
            fail 'platform validation unexpectedly ran for a documentation route'
        [ "${CI_WORKFLOW_RESULT-}" = skipped ] || \
            fail 'workflow validation unexpectedly ran for a documentation route'
        echo 'Package policy gate passed: documentation checks passed; package and platform validation are not applicable.' ;;
    workflow|maintenance)
        [ "${CI_PACKAGE_BUILD_RESULT-}" = skipped ] || \
            fail 'package validation unexpectedly ran for a workflow-only route'
        [ "${CI_PLATFORM_SMOKE_RESULT-}" = skipped ] || \
            fail 'platform validation unexpectedly ran for a workflow-only route'
        [ "${CI_WORKFLOW_RESULT-}" = success ] || \
            fail 'workflow configuration validation did not succeed'
        echo 'Package policy gate passed: focused checks succeeded. New maintenance release archives are accepted by the release workflow, not this PR gate.' ;;
    full)
        [ "${CI_WORKFLOW_RESULT-}" = skipped ] || \
            fail 'unexpected workflow validation outside the workflow-only route'
        if [ "${CI_NEXT_INTEGRATION-}" = true ]; then
            [ "${CI_PACKAGE_BUILD_RESULT-}" = skipped ] || \
                fail 'next package matrix must be deferred to nightly'
            [ "${CI_PLATFORM_SMOKE_RESULT-}" = skipped ] || \
                fail 'next validation must not run a macOS compiler job'
            echo 'Package policy gate passed: no packages were built here; full Linux/macOS validation and distribution builds are deferred to Nightly packages.'
        else
            [ "${CI_PACKAGE_BUILD_RESULT-}" = success ] || \
                fail 'full two-platform package validation did not succeed'
            [ "${CI_PLATFORM_SMOKE_RESULT-}" = skipped ] || \
                fail 'unexpected macOS smoke outside a next pull request'
            echo 'Full two-platform package validation passed.'
        fi ;;
    *) fail 'missing or invalid validation route' ;;
esac
