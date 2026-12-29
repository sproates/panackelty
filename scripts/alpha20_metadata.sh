#!/bin/sh
# Check only the release metadata delta and existing project locks.
set -eu
baseline=2e4c23a72c486060adf95e92b0f32092d1db8870
[ "$(cat VERSION)" = 0.1.0-alpha.20 ]
work=$(mktemp -d "${TMPDIR:-/tmp}/alpha20-metadata.XXXXXX")
trap 'rm -r "$work"' EXIT
# Use the reviewed tracked inventory; do not admit newly added package manifests.
git ls-tree -r --name-only "$baseline" > "$work/files"
while IFS= read -r file; do
  case "$file" in */panack.json) ;; *) continue ;; esac
  git show "$baseline:$file" > "$work/original"
  if ! grep -q '0.1.0-alpha.19' "$work/original"; then continue; fi
  sed 's/0\.1\.0-alpha\.19/0.1.0-alpha.20/g' "$work/original" > "$work/expected"
  cmp "$work/expected" "$file"
  lock=${file%panack.json}panack.lock.json
  if git cat-file -e "$baseline:$lock" 2>/dev/null; then
    cp "$lock" "$work/lock"
    ./bin/panack deps lock --project "$file" > "$work/lock-output"
    cmp "$work/lock" "$lock"
  fi
done < "$work/files"
printf 'Alpha.20 metadata: version-only manifests and unchanged regenerated locks passed.\n'
