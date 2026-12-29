#!/bin/sh
# Read-only API acquisition. No arbitrary local receipt or artifact is accepted.
set -eu
fail() { echo "runtime release evidence: $*" >&2; exit 1; }
root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd -P)
cd "$root"
mode=${1:-}
[ "$mode" = components ] || [ "$mode" = acquire ] || fail 'expected components or acquire'
if [ "$mode" = components ]; then [ "$#" = 2 ] || fail 'components OUTPUT'; output=$2
else [ "$#" = 4 ] || fail 'acquire RUN ATTEMPT OUTPUT'; run=$2 attempt=$3 output=$4; fi
[ ! -e "$output" ] && [ ! -L "$output" ] || fail 'output exists'
work=$(mktemp -d "${TMPDIR:-/tmp}/runtime-evidence.XXXXXX")
created_output=false accepted=false
cleanup() {
  if [ "$created_output" = true ] && [ "$accepted" = false ]; then rm -r "$output"; fi
  rm -r "$work"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
umask 077
mkdir "$work/audit" "$work/home" "$work/tmp"
export GH_HOST=github.com GH_PAGER=cat
panack=${PANACK_RELEASE_PANACK:?set PANACK_RELEASE_PANACK to a trusted installed toolchain}
env -i PATH="$PATH" HOME="$work/home" TMPDIR="$work/tmp" "$panack" compile "$root/tools/release-evidence/src/focused.panack" -o "$work/check.bc" > "$work/compile.log" || { cat "$work/compile.log" >&2; exit 1; }
api() { (ulimit -f 2048; gh api "$@"); }
validate() {
  selected_mode=$1 id=$2 selected_attempt=$3 identity=$4 workflow=$5 prefix=$6
  for number in "$id" "$selected_attempt"; do
    printf '%s\n' "$number" | grep -Eq '^[1-9][0-9]{0,15}$' || fail 'invalid run identity'
  done
  base="repos/sproates/panackelty/actions/runs/$id/attempts/$selected_attempt"
  api "$base" > "$work/audit/$id-run.json"
  api "$base/jobs?per_page=100" --jq '[.]' > "$work/audit/$id-jobs.json"
  env -i PATH="$PATH" HOME="$work/home" TMPDIR="$work/tmp" "$panack" run "$work/check.bc" \
    "$selected_mode" "$id" "$selected_attempt" "$identity" "$workflow" "$prefix" \
    "$work/audit/$id-run.json" "$work/audit/$id-jobs.json" > "$work/selected"
}
if [ "$mode" = components ]; then
  # Immutable, reviewed producers for the accepted 079d27a0 product baseline.
  while IFS='|' read -r id sha workflow prefix; do
    validate component "$id" 1 "$sha" "$workflow" "$prefix"
  done <<'RUNS'
52031199831|e495c22e784715e48538bbd7789df697ff0135c9|.github/workflows/http-tls.yml|Focused HTTPS reporting
52354904516|c1641607c7ae8afaaa64908846edeb11bfabc097|.github/workflows/profile.yml|Crawl batch reproduction
52359039068|b1cb25cd109920ac1661207c449d542a293f0971|.github/workflows/profile.yml|Process launch diagnosis
52402654079|afa2361a38f2c4e82059cd806435b7d50e870e42|.github/workflows/profile.yml|Native failure capture
52405946357|cec6b5132d3e842ed0508f7a34143debbbaa40e4|.github/workflows/profile.yml|Project source-map replay
52414967976|072f19b798a14ac960aedaa28ecbd052842807d1|.github/workflows/profile.yml|Source maps and runtime diagnostics
52480793042|21857212a0c150c13205da02b9a08101cfc1f6b2|.github/workflows/profile.yml|VS Code extension
52567209527|57ce91c1320fe9ec7ce4c71e4f219918805c314d|.github/workflows/profile.yml|Runtime release evidence / Runtime release candidate
RUNS
else
  [ "${GITHUB_EVENT_NAME:-}" = workflow_dispatch ] && [ "${GITHUB_REF:-}" = refs/heads/main ] || fail 'acquisition requires manual main release'
  [ "${GITHUB_REPOSITORY:-}" = sproates/panackelty ] || fail 'wrong consumer repository'
  [ "$(git rev-parse HEAD)" = "${GITHUB_SHA:-}" ] || fail 'consumer checkout mismatch'
  sh scripts/runtime_release_scope.sh >&2
  git diff --exit-code HEAD -- >/dev/null || fail 'modified tracked inputs'
  promotion=false
  if [ "$run" = 52573270382 ]; then
    [ "$attempt" = 1 ] || fail 'unreviewed alpha.20 validation attempt'
    sh scripts/alpha20_promotion_scope.sh >&2
    promotion=true
  fi
  tree=$(git rev-parse HEAD^{tree})
  validate focused "$run" "$attempt" "$tree" .github/workflows/profile.yml 'Runtime release evidence / Runtime release candidate'
  producer=$(sed -n '1p' "$work/selected")
  completed=$(sed -n '2p' "$work/selected")
  cp "$work/selected" "$work/first-selection"
  # Producer commit is API-validated hex, never a filename or URL supplied by output.
  if "$promotion"; then
    [ "$producer" = 0a8cb29f64dc2b4ef84a0a25658edad25d76648b ] || fail 'unreviewed alpha.20 validation producer'
  else
  api "repos/sproates/panackelty/git/commits/$producer" --jq "if .sha == \"$producer\" then .tree.sha else error(\"commit mismatch\") end" > "$work/audit/producer-tree.txt"
  [ "$(cat "$work/audit/producer-tree.txt")" = "$tree" ] || fail 'source tree mismatch'
  fi
  printf '%s\n' "$completed" | grep -Eq '^[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}Z$' || fail 'invalid completion timestamp'
  case "$(uname -s)" in
    Darwin) epoch=$(TZ=UTC date -j -f '%Y-%m-%dT%H:%M:%SZ' "$completed" +%s) ;;
    Linux) epoch=$(date -u -d "$completed" +%s) ;;
    *) fail 'unsupported date conversion' ;;
  esac
  now=$(date +%s)
  [ "$epoch" -gt 0 ] && [ "$epoch" -le "$now" ] && [ "$now" -le "$((epoch + 604800))" ] || fail 'expired or future evidence'
  # Recheck final metadata; a rerun, cancellation or changed conclusion is not ignored.
  validate focused "$run" "$attempt" "$tree" .github/workflows/profile.yml 'Runtime release evidence / Runtime release candidate'
  cmp -s "$work/first-selection" "$work/selected" || fail 'producer changed during acquisition'
  if "$promotion"; then
    validate component 52592928089 1 c7da7b75fce308b51c7941ad02074f7af0143ad6 .github/workflows/profile.yml 'Unpublished candidate packages / Candidate package'
    validate component 52597601019 1 ed27bb6019780c0387e5ed0bc0e3e0956f24e455 .github/workflows/profile.yml 'VS Code extension'
    printf 'accepted_candidate=0a8cb29f64dc2b4ef84a0a25658edad25d76648b\npackage_producer=52592928089/1\neditor_producer=52597601019/1\n' > "$work/audit/promotion.txt"
  fi
  printf 'profile=runtime-editor-v1\nsource_tree=%s\nrun=%s\nattempt=%s\n' "$tree" "$run" "$attempt" > "$work/audit/receipt.txt"
fi
if [ "$mode" = acquire ]; then
  [ "$(git rev-parse HEAD)" = "$GITHUB_SHA" ] || fail 'consumer changed during acquisition'
  git diff --exit-code HEAD -- >/dev/null || fail 'consumer changed during acquisition'
fi
# Publish audit output only after all checks. Success comes from API metadata,
# not from accepting this receipt as a later independent credential.
mkdir "$output"
created_output=true
cp "$work/audit/"* "$output/"
accepted=true
printf 'Verified %s evidence\n' "$mode" >&2
