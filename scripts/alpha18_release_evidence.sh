#!/bin/sh
# Read-only verification of the original successful runs. Never emits a fresh
# whole-project validation receipt or substitutes for new archive acceptance.
set -eu
bash scripts/alpha18_release_scope.sh "${1:-HEAD}"
while read -r run sha workflow; do
    observed=$(gh api "repos/sproates/panackelty/actions/runs/$run/attempts/1" --jq '[.head_sha,.path,.status,.conclusion,.run_attempt,.repository.full_name] | @tsv')
    expected=$(printf '%s\t.github/workflows/%s\tcompleted\tsuccess\t1\tsproates/panackelty' "$sha" "$workflow")
    test "$observed" = "$expected" || { echo "Release evidence mismatch: $run" >&2; exit 1; }
    printf 'Carried forward successful attempt 1: https://github.com/sproates/panackelty/actions/runs/%s (%s)\n' "$run" "$sha"
done <<'EVIDENCE'
51101352685 03e7a0208a8f8343dc55307b12aeb79ad582e1cc release.yml
51418955912 1ae3f884a98c2ffbd6a0cec79a6c1f5c3484212b installed-toolchains.yml
51427506433 6547711b408f6b202b41874fa2014dae0397f341 installed-toolchains.yml
51442949536 2d9fdf7b2571bbeba3bce474732f184fa31d7bf6 check.yml
51442949690 2d9fdf7b2571bbeba3bce474732f184fa31d7bf6 http-tool-release.yml
EVIDENCE
