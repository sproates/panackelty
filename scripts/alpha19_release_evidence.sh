#!/bin/sh
# Read-only verification of the original successful runs. Never emits a fresh
# whole-project validation receipt or substitutes for new archive acceptance.
set -eu
bash scripts/alpha19_release_scope.sh "${1:-HEAD}"
while read -r run sha workflow; do
    observed=$(gh api "repos/sproates/panackelty/actions/runs/$run/attempts/1" --jq '[.head_sha,.path,.status,.conclusion,.run_attempt,.repository.full_name] | @tsv')
    expected=$(printf '%s\t.github/workflows/%s\tcompleted\tsuccess\t1\tsproates/panackelty' "$sha" "$workflow")
    test "$observed" = "$expected" || { echo "Release evidence mismatch: $run" >&2; exit 1; }
    printf 'Carried forward successful attempt 1: https://github.com/sproates/panackelty/actions/runs/%s (%s)\n' "$run" "$sha"
done <<'EVIDENCE'
51101352685 03e7a0208a8f8343dc55307b12aeb79ad582e1cc release.yml
51454221886 e119656fdc12b7af5deb4772b8043e52f73fcaa6 release.yml
51485148087 aed275be4e9ce8df77eacf8e78284985e707a104 check.yml
51485148105 aed275be4e9ce8df77eacf8e78284985e707a104 installed-toolchains.yml
51485148091 aed275be4e9ce8df77eacf8e78284985e707a104 http-tool-release.yml
51485148135 aed275be4e9ce8df77eacf8e78284985e707a104 http-tls.yml
EVIDENCE
