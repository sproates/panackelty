#!/bin/sh
# Construct unreachable Git test objects; never change the checkout or branch.
set -eu
root=$(pwd)
work=$(mktemp -d "${TMPDIR:-/tmp}/runtime-scope-test.XXXXXX")
trap 'rm -r "$work"' EXIT
sh scripts/runtime_release_scope.sh
export GIT_INDEX_FILE="$work/index"
git read-tree HEAD
blob=$(printf 'unexpected product input\n' | git hash-object -w --stdin)
git update-index --add --cacheinfo "100644,$blob,src/unreviewed.panack"
tree=$(git write-tree)
commit=$(printf 'scope negative fixture\n' | git -c user.name=sproates -c user.email=218187+sproates@users.noreply.github.com commit-tree "$tree" -p HEAD)
if sh scripts/runtime_release_scope.sh "$commit" > "$work/log" 2>&1; then echo 'accepted unreviewed product input' >&2; exit 1; fi
grep -F 'unreviewed input: src/unreviewed.panack' "$work/log"
if sh scripts/runtime_release_scope.sh invalid > "$work/log" 2>&1; then exit 1; fi
printf 'Runtime release scope: accepted baseline and rejected changed product/invalid identity.\n'
