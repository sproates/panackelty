#!/usr/bin/env bash
# One release's explicit evidence carry-forward, not generic validation reuse.
set -euo pipefail
revision=${1:-HEAD}
candidate=aed275be4e9ce8df77eacf8e78284985e707a104
baseline=e119656fdc12b7af5deb4772b8043e52f73fcaa6
fail() { echo "alpha.19 scope: $*" >&2; exit 1; }
git cat-file -e "$candidate^{commit}" 2>/dev/null || fail 'tested candidate unavailable'
git cat-file -e "$baseline^{commit}" 2>/dev/null || fail 'released baseline unavailable'
git cat-file -e "$revision^{commit}" 2>/dev/null || fail 'candidate is not a commit'
test "$(git show "$revision:VERSION")" = 0.1.0-alpha.19 || fail 'wrong release version'
# Check the complete tree against the fixed, already tested integration. Only
# this release's metadata and validation wiring may differ. No broad doc glob.
paths=$(mktemp)
substitutions=$(mktemp)
trap 'rm "$paths" "$substitutions"' EXIT
# Derive lock digest replacements from the exact version-only manifest edits.
# All bundled manifests have a final newline; locks are compared as text with
# only the same version and corresponding manifest digests substituted.
printf 's/0\.1\.0-alpha\.17/0.1.0-alpha.19/g\n' > "$substitutions"
while IFS= read -r manifest; do
    [[ "$manifest" != tools/http-server/pilot/panack.json ]] || continue
    old=$(git show "$candidate:$manifest" | shasum -a 256); old=${old%% *}
    new=$(git show "$candidate:$manifest" | sed 's/0\.1\.0-alpha\.17/0.1.0-alpha.19/g' | shasum -a 256); new=${new%% *}
    printf 's/%s/%s/g\n' "$old" "$new" >> "$substitutions"
done < <(git ls-tree -r --name-only "$candidate" | grep '/panack.json$')
git diff --no-renames --name-only -z "$candidate" "$revision" > "$paths"
while IFS= read -r -d '' path; do
    case "$path" in
        */panack.json)
            [[ "$path" != tools/http-server/pilot/panack.json ]] || fail 'published alpha.17 pilot changed'
            expected=$(git show "$candidate:$path" | sed 's/0\.1\.0-alpha\.17/0.1.0-alpha.19/g')
            [[ $(git show "$revision:$path") == "$expected" ]] || fail "non-version manifest change: $path" ;;
        */panack.lock.json)
            expected=$(git show "$candidate:$path" | sed -f "$substitutions")
            [[ $(git show "$revision:$path") == "$expected" ]] || fail "non-version lock change: $path" ;;
        scripts/install.sh)
            expected=$(git show "$candidate:$path" | sed 's/^version=0\.1\.0-alpha\.17$/version=0.1.0-alpha.19/')
            [[ $(git show "$revision:$path") == "$expected" ]] || fail 'installer changed beyond its default version' ;;
        tests/release_installer.sh)
            expected=$(git show "$candidate:$path" | sed -e 's/0\.1\.0-alpha\.17/0.1.0-alpha.19/g' -e 's/alpha\.16-to-alpha\.17/alpha.16-to-alpha.19/')
            [[ $(git show "$revision:$path") == "$expected" ]] || fail 'installer acceptance changed beyond its selected release' ;;
        VERSION|CHANGELOG.md|README.md|docs/guides/INSTALLATION.md|ROADMAP.md|docs/NEXT_RELEASE_STATUS.md|\
        docs/releases/ALPHA19_RELEASE_ACCEPTANCE.md|docs/releases/RELEASE_POLICY.md|\
        .github/workflows/check.yml|.github/workflows/release.yml|\
        .github/workflows/installed-toolchains.yml|.github/workflows/http-tls.yml|.github/workflows/native-filesystem.yml|\
        scripts/alpha19_release_scope.sh|scripts/alpha19_release_evidence.sh|scripts/http_tool_pilot.sh|\
        scripts/ci_scope.sh|scripts/ci_gate.sh|scripts/ci_package_gate.sh|\
        scripts/ci_report.sh|scripts/source_coverage_route.cjs|\
        tests/alpha19_release_scope.sh|tests/workflow_yaml.sh|tests/ci_scope.sh|tests/action_pins.rb|tests/unit/harness/layout.sh|\
        tests/source_coverage/route.test.cjs) ;;
        *) fail "unvalidated change: $path" ;;
    esac
    entry=$(git --literal-pathspecs ls-tree "$revision" -- "$path")
    expected_mode=100644
    case "$path" in scripts/install.sh|tests/release_installer.sh) expected_mode=$(git --literal-pathspecs ls-tree "$candidate" -- "$path" | cut -d' ' -f1) ;; esac
    [[ "$entry" == "$expected_mode "* ]] || fail "missing or non-regular release input: $path"
done < "$paths"
# Verify the stated core equivalence independently of the allowlist above.
git diff --quiet "$baseline" "$revision" -- bootstrap src/compiler src/bytecode src/runtime src/vm src/stdlib src/project_model packages tools/http-server/src ':!**/panack.json' ':!**/panack.lock.json' || fail 'core or HTTP implementation changed'
printf 'alpha.19 scope verified: baseline=%s tested_candidate=%s source=%s\n' "$baseline" "$candidate" "$(git rev-parse "$revision")"
