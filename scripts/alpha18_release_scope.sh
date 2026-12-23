#!/usr/bin/env bash
# One release's explicit evidence carry-forward, not generic validation reuse.
set -euo pipefail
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
substitutions=$(mktemp)
trap 'rm "$paths" "$substitutions"' EXIT
# Derive lock digest replacements from the exact version-only manifest edits.
# All bundled manifests have a final newline; locks are compared as text with
# only the same version and corresponding manifest digests substituted.
printf 's/0\.1\.0-alpha\.17/0.1.0-alpha.18/g\n' > "$substitutions"
while IFS= read -r manifest; do
    [[ "$manifest" != tools/http-server/pilot/panack.json ]] || continue
    old=$(git show "$candidate:$manifest" | shasum -a 256); old=${old%% *}
    new=$(git show "$candidate:$manifest" | sed 's/0\.1\.0-alpha\.17/0.1.0-alpha.18/g' | shasum -a 256); new=${new%% *}
    printf 's/%s/%s/g\n' "$old" "$new" >> "$substitutions"
done < <(git ls-tree -r --name-only "$candidate" | grep '/panack.json$')
git diff --no-renames --name-only -z "$candidate" "$revision" > "$paths"
while IFS= read -r -d '' path; do
    case "$path" in
        */panack.json)
            [[ "$path" != tools/http-server/pilot/panack.json ]] || fail 'published alpha.17 pilot changed'
            expected=$(git show "$candidate:$path" | sed 's/0\.1\.0-alpha\.17/0.1.0-alpha.18/g')
            [[ $(git show "$revision:$path") == "$expected" ]] || fail "non-version manifest change: $path" ;;
        */panack.lock.json)
            expected=$(git show "$candidate:$path" | sed -f "$substitutions")
            [[ $(git show "$revision:$path") == "$expected" ]] || fail "non-version lock change: $path" ;;
        VERSION|CHANGELOG.md|ROADMAP.md|docs/NEXT_RELEASE_STATUS.md|\
        docs/releases/ALPHA18_RELEASE_ACCEPTANCE.md|docs/releases/RELEASE_POLICY.md|\
        .github/workflows/check.yml|.github/workflows/release.yml|\
        .github/workflows/installed-toolchains.yml|.github/workflows/http-tls.yml|.github/workflows/native-filesystem.yml|\
        scripts/alpha18_release_scope.sh|scripts/alpha18_release_evidence.sh|scripts/http_tool_pilot.sh|\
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
git diff --quiet "$baseline" "$revision" -- bootstrap src/compiler src/bytecode src/runtime src/vm src/stdlib src/project_model packages tools/http-server/src ':!**/panack.json' ':!**/panack.lock.json' || fail 'core or HTTP implementation changed'
printf 'alpha.18 scope verified: baseline=%s tested_candidate=%s source=%s\n' "$baseline" "$candidate" "$(git rev-parse "$revision")"
