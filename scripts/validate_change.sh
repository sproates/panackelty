#!/usr/bin/env bash
# Local entry point. Planning is read-only; --run executes the selected route.
set -eu
[[ $# == 2 && ( "$1" == --plan || "$1" == --run ) ]] || {
    echo 'usage: bash scripts/validate_change.sh --plan|--run BASE_REF' >&2
    exit 2
}
cd "$(git rev-parse --show-toplevel)"
# Resolve user-friendly refs here; the underlying CI selector accepts only SHAs.
base=$(git rev-parse --verify --end-of-options "$2^{commit}")
plan=$(bash scripts/ci_scope.sh --plan --worktree "$base")
printf '%s\n' "$plan"
[[ "$1" == --run ]] || exit 0
merge_base=$(git merge-base "$base" HEAD)
git diff --check "$merge_base" --
git diff --cached --check "$merge_base" --
route=${plan%%$'\n'*}
case "$route" in
    route=docs) make docs ;;
    route=workflow)
        echo 'Running focused workflow and CI routing validation; product validation is not applicable.'
        bash tests/ci_scope.sh
        bash tests/ci_apt.sh
        sh tests/workflow_yaml.sh
        sh tests/unit/harness/layout.sh
        node --test .github/actions/artifact-network/index.test.cjs
        node --test tests/source_coverage/route.test.cjs tests/source_coverage/release_gate.test.cjs ;;
    route=full)
        echo 'Running canonical local validation; CI additionally runs platform and instrumentation gates.'
        make docs
        make check ;;
    *) echo 'invalid validation plan' >&2; exit 1 ;;
esac
