#!/bin/sh
# This is a release-specific input boundary, not a general validation bypass.
set -eu
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
cd "$root"
baseline=079d27a05758ed4588a555c5d3807b464dbcd60e
candidate=${1:-HEAD}
case "$candidate" in HEAD) candidate=$(git rev-parse HEAD) ;; esac
printf '%s\n' "$candidate" | grep -Eq '^[0-9a-f]{40}$' || exit 1
git cat-file -e "$baseline^{commit}"
git cat-file -e "$candidate^{commit}"
# Every permitted executable change belongs to this profile's seed/evidence
# implementation. Product changes elsewhere require a newly reviewed profile.
changed=$(mktemp "${TMPDIR:-/tmp}/runtime-scope.XXXXXX")
trap 'rm -f "$changed"' EXIT
git diff --name-only --no-renames "$baseline" "$candidate" -- > "$changed"
while IFS= read -r file; do
  case "$file" in
    .github/workflows/native-filesystem.yml|.github/workflows/http-tls.yml|.github/workflows/installed-toolchains.yml|.github/workflows/http-tool-release.yml|.github/workflows/value-depth.yml|.github/workflows/bytecode-fuzz.yml|\
    .github/workflows/check.yml|tests/source_coverage/route.test.cjs|tests/unit/harness/layout.sh|tests/ci_scope.sh|tests/ci_report.sh|.github/workflows/candidate-packages.yml|scripts/candidate_packages.sh|tests/candidate_packages.sh|\
    editors/vscode/README.md|editors/vscode/CHANGELOG.md|editors/vscode/DEVELOPING.md|editors/vscode/RELEASE.md|\
    .github/workflows/alpha20-promotion.yml|scripts/alpha20_promotion_scope.sh|scripts/release_package_acquire.sh|scripts/release_assets.sh|\
    tools/release-evidence/src/packages.panack|tools/release-evidence/src/transport.panack|tests/alpha20_promotion.sh|docs/releases/ALPHA20_PROMOTION.md|\
    VERSION|CHANGELOG.md|scripts/alpha20_metadata.sh|docs/releases/ALPHA20_RELEASE_CANDIDATE.md|\
    bootstrap/compiler-v10.bc|bootstrap/compiler-v10.bc.sha256|\
    .github/workflows/runtime-release.yml|.github/workflows/release.yml|.github/workflows/profile.yml|\
    scripts/runtime_release_scope.sh|scripts/runtime_release_evidence.sh|scripts/runtime_release_check.sh|\
    scripts/browser_runtime_bundle.sh|\
    tools/release-evidence/src/focused.panack|tools/release-evidence/README.md|\
    tests/runtime_release_evidence.sh|tests/runtime_release_scope.sh|tests/workflow_yaml.sh|\
    docs/NEXT_RELEASE_STATUS.md|docs/releases/RUNTIME_EDITOR_RELEASE_READINESS.md|docs/releases/RUNTIME_RELEASE_EVIDENCE.md) ;;
    */panack.json|*/panack.lock.json)
      git cat-file -e "$baseline:$file" || exit 1 ;;
    *) echo "runtime release scope: unreviewed input: $file" >&2; exit 1 ;;
  esac
done < "$changed"
printf 'Profile runtime-editor-v1: product baseline %s, candidate %s\n' "$baseline" "$candidate"
