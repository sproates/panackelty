#!/usr/bin/env bash
# One release's explicit evidence carry-forward, not generic validation reuse.
set -eu
revision=${1:-HEAD}
candidate=2ee06c567cf9296a93495b16e3f6781c25ed2eab
baseline=03e7a0208a8f8343dc55307b12aeb79ad582e1cc
fail() { echo "alpha.18 scope: $*" >&2; exit 1; }
git cat-file -e "$candidate^{commit}" 2>/dev/null || fail 'tested candidate unavailable'
git cat-file -e "$baseline^{commit}" 2>/dev/null || fail 'released baseline unavailable'
git cat-file -e "$revision^{commit}" 2>/dev/null || fail 'candidate is not a commit'
test "$(git show "$revision:VERSION")" = 0.1.0-alpha.18 || fail 'wrong release version'
# Check the complete tree against the fixed, already tested integration. Only
# this release's metadata and validation wiring may differ. No broad doc glob.
paths=$(mktemp)
trap 'rm "$paths"' EXIT
git diff --no-renames --name-only -z "$candidate" "$revision" > "$paths"
while IFS= read -r -d '' path; do
    case "$path" in
        VERSION|CHANGELOG.md|ROADMAP.md|docs/NEXT_RELEASE_STATUS.md|\
        docs/releases/ALPHA18_RELEASE_ACCEPTANCE.md|docs/releases/RELEASE_POLICY.md|\
        .github/workflows/check.yml|.github/workflows/release.yml|\
        .github/workflows/installed-toolchains.yml|.github/workflows/http-tls.yml|.github/workflows/native-filesystem.yml|\
        scripts/alpha18_release_scope.sh|scripts/alpha18_release_evidence.sh|\
        scripts/ci_scope.sh|scripts/ci_gate.sh|scripts/ci_package_gate.sh|\
        scripts/ci_report.sh|scripts/source_coverage_route.cjs|\
        tests/alpha18_release_scope.sh|tests/workflow_yaml.sh|tests/ci_scope.sh|tests/action_pins.rb|tests/unit/harness/layout.sh|\
        tests/source_coverage/route.test.cjs) ;;
        *) fail "unvalidated change: $path" ;;
    esac
    entry=$(git --literal-pathspecs ls-tree "$revision" -- "$path")
    [[ "$entry" == '100644 '* ]] || fail "missing or non-regular release input: $path"
done < "$paths"
# Verify the stated core equivalence independently of the allowlist above.
git diff --quiet "$baseline" "$revision" -- bootstrap src/compiler src/bytecode src/runtime src/vm src/stdlib src/project_model packages tools/http-server/src || fail 'core or HTTP implementation changed'
printf 'alpha.18 scope verified: baseline=%s tested_candidate=%s source=%s\n' "$baseline" "$candidate" "$(git rev-parse "$revision")"
