#!/bin/sh
# One release's reviewed non-product delta; not a general cross-revision waiver.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
cd "$root"
candidate=${1:-HEAD}
[ "$candidate" != HEAD ] || candidate=$(git rev-parse HEAD)
printf '%s\n' "$candidate" | grep -Eq '^[0-9a-f]{40}$'
baseline=0a8cb29f64dc2b4ef84a0a25658edad25d76648b
[ "$(git show "$candidate:VERSION")" = 0.1.0-alpha.20 ]
git diff --name-only --no-renames "$baseline" "$candidate" -- | while IFS= read -r file; do
  case "$file" in
    .github/workflows/native-filesystem.yml|.github/workflows/http-tls.yml|.github/workflows/installed-toolchains.yml|.github/workflows/http-tool-release.yml|.github/workflows/value-depth.yml|.github/workflows/bytecode-fuzz.yml|\
    .github/workflows/check.yml|tests/source_coverage/route.test.cjs|tests/unit/harness/layout.sh|tests/ci_scope.sh|tests/ci_report.sh|.github/workflows/profile.yml|.github/workflows/release.yml|.github/workflows/candidate-packages.yml|.github/workflows/alpha20-promotion.yml|\
    scripts/candidate_packages.sh|scripts/alpha20_promotion_scope.sh|scripts/release_package_acquire.sh|scripts/release_assets.sh|scripts/runtime_release_scope.sh|scripts/runtime_release_evidence.sh|\
    tools/release-evidence/src/packages.panack|tools/release-evidence/src/transport.panack|\
    tests/candidate_packages.sh|tests/alpha20_promotion.sh|tests/workflow_yaml.sh|\
    docs/NEXT_RELEASE_STATUS.md|docs/releases/ALPHA20_RELEASE_CANDIDATE.md|docs/releases/ALPHA20_PROMOTION.md|\
    editors/vscode/README.md|editors/vscode/CHANGELOG.md|editors/vscode/DEVELOPING.md|editors/vscode/RELEASE.md) ;;
    *) echo "alpha.20 promotion: unreviewed input: $file" >&2; exit 1 ;;
  esac
done
printf 'Alpha.20 product inputs match accepted candidate %s\n' "$baseline" >&2
