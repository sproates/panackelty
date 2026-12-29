#!/bin/sh
# Build retained, unpublished alpha.20 archives from the accepted product tree.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
cd "$root"
accepted=4ed17f6ef7d281099b6717c892cde40a910e3c3a
[ "$(cat VERSION)" = 0.1.0-alpha.20 ]
# This batch may change only its packaging checks, workflow routing and records.
git diff --name-only "$accepted" HEAD -- | while IFS= read -r path; do
  case "$path" in
    .github/workflows/candidate-packages.yml|.github/workflows/profile.yml|scripts/candidate_packages.sh|scripts/runtime_release_scope.sh|tests/candidate_packages.sh|tests/workflow_yaml.sh|docs/releases/ALPHA20_RELEASE_CANDIDATE.md) ;;
    *) echo "candidate packages: unreviewed input: $path" >&2; exit 1 ;;
  esac
done
[ -z "$(git status --porcelain --untracked-files=all)" ] || { echo 'candidate packages require a clean checkout' >&2; exit 1; }
case "$(uname -s)-$(uname -m)" in
  Linux-x86_64) target=linux-x86_64; mode=native-linux ;;
  Darwin-arm64) target=macos-arm64; mode=native-macos ;;
  *) exit 1 ;;
esac
version=$(cat VERSION)
commit=$(git rev-parse HEAD)
out=$root/build/candidate-assets
[ ! -e "$out" ]; mkdir -p "$out"
make -j2 package-archive
archive=panackelty-$version-$target.tar.gz
cp "build/$archive" "$out/"
checksum() { (cd "$out"; shasum -a 256 "$1" > "$1.sha256"); }
checksum "$archive"
{
  echo "archive=$archive"
  echo "sha256=$(awk '{print $1}' "$out/$archive.sha256")"
  echo "source_commit=$commit"
  echo "accepted_product=$accepted"
  echo "runner=${RUNNER_OS:-local}-${RUNNER_ARCH:-unknown}"
  echo "runner_image=${ImageOS:-unknown}"
  echo "runner_image_version=${ImageVersion:-unknown}"
  echo "producer_run=${GITHUB_RUN_ID:-local}"
  echo "producer_attempt=${GITHUB_RUN_ATTEMPT:-local}"
} > "$out/$archive.provenance"
if [ "$target" = linux-x86_64 ]; then
  make browser-runtime-bundle
  COPYFILE_DISABLE=1 tar -czf "$out/panackelty-browser-runtime-$version.tar.gz" -C build browser-runtime
  checksum "panackelty-browser-runtime-$version.tar.gz"
fi
sh scripts/release_assets.sh "$out" "$version" "$commit" "$mode"
sh tests/candidate_packages.sh "$out/$archive"
git diff --exit-code HEAD --
