#!/usr/bin/env bash
# Synthetic commit trees exercise the real pinned baseline, without touching
# the working tree, branch refs, or the user's index.
set -eu
work=$(mktemp -d)
trap 'rm -r "$work"' EXIT
export GIT_INDEX_FILE=$work/index
export GIT_AUTHOR_NAME=sproates GIT_COMMITTER_NAME=sproates
export GIT_AUTHOR_EMAIL=218187+sproates@users.noreply.github.com
export GIT_COMMITTER_EMAIL=$GIT_AUTHOR_EMAIL
candidate=2ee06c567cf9296a93495b16e3f6781c25ed2eab
put() { blob=$(printf '%s\n' "$3" | git hash-object -w --stdin); git update-index --add --cacheinfo "$1,$blob,$2"; }
commit() { git write-tree | xargs -I TREE git commit-tree TREE -p "$candidate" -m 'Temporary maintenance scope regression'; }
reset_fixture() { git read-tree "$candidate"; put 100644 VERSION 0.1.0-alpha.18; }
reject() {
    revision=$(commit)
    if bash scripts/alpha18_release_scope.sh "$revision" > "$work/out" 2>&1; then echo 'Accepted an invalid maintenance candidate' >&2; exit 1; fi
}
reset_fixture
good=$(commit)
bash scripts/alpha18_release_scope.sh "$good"
test "$(bash scripts/ci_scope.sh "$candidate" "$good")" = maintenance
for path in src/compiler/new.panack src/vm/new.c scripts/applications.sh tools/http-server/src/main.panack tests/http_command_ownership.sh packages/http/panack.json tools/http-server/panack.lock.json unexpected.txt new/panack.json; do
    reset_fixture; put 100644 "$path" changed; reject
    if bash scripts/ci_scope.sh "$candidate" "$revision" > "$work/out" 2>&1; then echo 'Invalid alpha.18 candidate silently chose another route' >&2; exit 1; fi
done
reset_fixture; put 100644 VERSION 0.1.0-alpha.19; reject
reset_fixture; put 100755 CHANGELOG.md executable; reject
reset_fixture; put 120000 CHANGELOG.md other-file; reject
reset_fixture; git update-index --force-remove CHANGELOG.md; reject
reset_fixture; put 100644 CHANGELOG.md 'Release notes'; bash scripts/alpha18_release_scope.sh "$(commit)"
for gate in ci_gate ci_package_gate; do
    CI_SCOPE_RESULT=success CI_SCOPE_ROUTE=maintenance CI_WORKFLOW_RESULT=success CI_VALIDATION_RESULT=skipped CI_NEXT_SMOKE_RESULT=skipped CI_PACKAGE_BUILD_RESULT=skipped CI_PLATFORM_SMOKE_RESULT=skipped sh "scripts/$gate.sh"
    if CI_SCOPE_RESULT=success CI_SCOPE_ROUTE=maintenance CI_WORKFLOW_RESULT=failure CI_VALIDATION_RESULT=skipped CI_NEXT_SMOKE_RESULT=skipped CI_PACKAGE_BUILD_RESULT=skipped CI_PLATFORM_SMOKE_RESULT=skipped sh "scripts/$gate.sh" > "$work/out" 2>&1; then echo 'Maintenance gate ignored failed checks' >&2; exit 1; fi
done
echo 'Maintenance scope, changed-input rejection and failed-evidence gates passed.'
mkdir "$work/bin"
cat > "$work/bin/gh" <<'SH'
#!/bin/sh
test "${MOCK_FAIL:-false}" != true || exit 1
case "$2" in
 */51101352685/attempts/1) sha=03e7a0208a8f8343dc55307b12aeb79ad582e1cc; workflow=release.yml ;;
 */51418955912/attempts/1) sha=1ae3f884a98c2ffbd6a0cec79a6c1f5c3484212b; workflow=installed-toolchains.yml ;;
 */51427506433/attempts/1) sha=6547711b408f6b202b41874fa2014dae0397f341; workflow=installed-toolchains.yml ;;
 */51442949536/attempts/1) sha=2d9fdf7b2571bbeba3bce474732f184fa31d7bf6; workflow=check.yml ;;
 */51442949690/attempts/1) sha=2d9fdf7b2571bbeba3bce474732f184fa31d7bf6; workflow=http-tool-release.yml ;;
 *) exit 1 ;;
esac
printf '%s\t.github/workflows/%s\tcompleted\t%s\t1\tsproates/panackelty\n' "$sha" "$workflow" "${MOCK_CONCLUSION:-success}"
SH
chmod 700 "$work/bin/gh"
PATH="$work/bin:$PATH" sh scripts/alpha18_release_evidence.sh "$good" > "$work/out"
if PATH="$work/bin:$PATH" MOCK_FAIL=true sh scripts/alpha18_release_evidence.sh "$good" > "$work/out" 2>&1; then echo 'Unavailable evidence accepted' >&2; exit 1; fi
if PATH="$work/bin:$PATH" MOCK_CONCLUSION=failure sh scripts/alpha18_release_evidence.sh "$good" > "$work/out" 2>&1; then echo 'Failed evidence accepted' >&2; exit 1; fi
echo 'Original attempt evidence success, API failure and failed-run checks passed.'
