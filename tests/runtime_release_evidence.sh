#!/bin/sh
# Replace only the read-only GitHub network boundary. Parser/policy/Git are real.
set -eu
root=$(pwd)
panack=${PANACK_RELEASE_PANACK:?set PANACK_RELEASE_PANACK}
work=$(mktemp -d "${TMPDIR:-/tmp}/runtime-evidence-test.XXXXXX")
trap 'rm -r "$work"' EXIT
mkdir "$work/bin"
commit=$(git rev-parse HEAD)
tree=$(git rev-parse HEAD^{tree})
completed=$(date -u '+%Y-%m-%dT%H:%M:%SZ')
cat > "$work/run.json" <<JSON
{"id":123,"run_attempt":1,"head_sha":"$commit","path":".github/workflows/profile.yml","event":"workflow_dispatch","status":"completed","conclusion":"success","repository":{"full_name":"sproates/panackelty"},"head_repository":{"full_name":"sproates/panackelty"}}
JSON
printf '[{"total_count":3,"jobs":[' > "$work/jobs.json"
separator=
for runner in ubuntu-22.04 macos-15 scope; do
  name="Runtime release evidence / Runtime release candidate ($runner)"; step='Verify candidate seed and runtime diagnostics'
  if [ "$runner" = scope ]; then runner=ubuntu-22.04; name='Runtime release evidence / Verify runtime release scope'; step='Verify scoped baseline and component evidence'; fi
  printf '%s{"name":"%s","run_id":123,"run_attempt":1,"head_sha":"%s","status":"completed","conclusion":"success","labels":["%s"],"completed_at":"%s","steps":[{"name":"%s","status":"completed","conclusion":"success"}]}' "$separator" "$name" "$commit" "$runner" "$completed" "$step" >> "$work/jobs.json"
  separator=,
done
printf ']}]\n' >> "$work/jobs.json"
printf '%s\n' "$tree" > "$work/tree"
cat > "$work/bin/gh" <<'GH'
#!/bin/sh
set -eu
[ "$GH_HOST" = github.com ] || exit 98
[ "${NETWORK_FAILURE:-0}" = 0 ] || exit 97
case "$2" in
 repos/sproates/panackelty/actions/runs/123/attempts/1) cat "$FIXTURE/run.json" ;;
 'repos/sproates/panackelty/actions/runs/123/attempts/1/jobs?per_page=100')
   cat "$FIXTURE/jobs.json"
   if [ "${MUTATE_ON_REFRESH:-0}" = 1 ]; then
     sed 's/"conclusion":"success"/"conclusion":"failure"/' "$FIXTURE/run.json" > "$FIXTURE/changed"
     mv "$FIXTURE/changed" "$FIXTURE/run.json"
   fi ;;
 repos/sproates/panackelty/git/commits/*) cat "$FIXTURE/tree" ;;
 *) echo "unexpected API request: $2" >&2; exit 99 ;;
esac
GH
chmod +x "$work/bin/gh"
export PATH="$work/bin:$PATH" FIXTURE="$work" PANACK_RELEASE_PANACK="$panack"
export GITHUB_EVENT_NAME=workflow_dispatch GITHUB_REF=refs/heads/main GITHUB_REPOSITORY=sproates/panackelty GITHUB_SHA="$commit"
acquire() { sh scripts/runtime_release_evidence.sh acquire 123 1 "$work/result" > "$work/log" 2>&1; }
reject() { if acquire; then echo "accepted invalid evidence: $1" >&2; exit 1; fi; [ ! -e "$work/result" ] || exit 1; }
acquire || { cat "$work/log" >&2; exit 1; }
grep -Fx 'profile=runtime-editor-v1' "$work/result/receipt.txt"
rm -r "$work/result"
cp "$work/run.json" "$work/run-original"
cp "$work/jobs.json" "$work/jobs-original"
# A promotion commit may differ while preserving every tracked byte.
equivalent=$(printf 'identical-tree producer fixture\n' | git -c user.name=sproates -c user.email=218187+sproates@users.noreply.github.com commit-tree "$tree" -p HEAD)
sed "s/$commit/$equivalent/g" "$work/run-original" > "$work/run.json"
sed "s/$commit/$equivalent/g" "$work/jobs-original" > "$work/jobs.json"
acquire || { cat "$work/log" >&2; exit 1; }
rm -r "$work/result"
cp "$work/run-original" "$work/run.json"
cp "$work/jobs-original" "$work/jobs.json"
sed "s/$commit/0000000000000000000000000000000000000000/g" "$work/jobs-original" > "$work/jobs.json"
reject 'wrong job revision'; cp "$work/jobs-original" "$work/jobs.json"
for pair in '"conclusion":"success"|"conclusion":"failure"' '"run_attempt":1|"run_attempt":2' '"event":"workflow_dispatch"|"event":"pull_request"' 'profile.yml|check.yml' 'sproates/panackelty|foreign/repo'; do
 before=${pair%|*}; after=${pair#*|}
 sed "s~$before~$after~g" "$work/run-original" > "$work/run.json"
 reject "$pair"
 cp "$work/run-original" "$work/run.json"
done
for pair in '"total_count":3|"total_count":4' '"conclusion":"success"|"conclusion":"skipped"' '"run_attempt":1|"run_attempt":2' 'ubuntu-22.04|self-hosted' 'Verify candidate seed and runtime diagnostics|omitted checks' 'Verify scoped baseline and component evidence|omitted evidence' 'Runtime release evidence / Runtime release candidate (macos-15)|Runtime release evidence / Runtime release candidate (ubuntu-22.04)'; do
 before=${pair%|*}; after=${pair#*|}
 sed "s~$before~$after~g" "$work/jobs-original" > "$work/jobs.json"
 reject "$pair"
 cp "$work/jobs-original" "$work/jobs.json"
done
printf '%040d\n' 0 > "$work/tree"; reject 'changed source tree'; printf '%s\n' "$tree" > "$work/tree"
sed "s/$completed/2000-01-01T00:00:00Z/g" "$work/jobs-original" > "$work/jobs.json"; reject 'expired producer'; cp "$work/jobs-original" "$work/jobs.json"
sed "s/$completed/2999-01-01T00:00:00Z/g" "$work/jobs-original" > "$work/jobs.json"; reject 'future producer'; cp "$work/jobs-original" "$work/jobs.json"
sed "s/$completed/tomorrow/g" "$work/jobs-original" > "$work/jobs.json"; reject 'invalid timestamp'; cp "$work/jobs-original" "$work/jobs.json"
printf '{invalid JSON\n' > "$work/run.json"; reject 'invalid metadata'; cp "$work/run-original" "$work/run.json"
MUTATE_ON_REFRESH=1; export MUTATE_ON_REFRESH; reject 'changed during acquisition'; MUTATE_ON_REFRESH=0; export MUTATE_ON_REFRESH; cp "$work/run-original" "$work/run.json"
NETWORK_FAILURE=1; export NETWORK_FAILURE; reject 'network failure'; NETWORK_FAILURE=0; export NETWORK_FAILURE
GITHUB_REF=refs/heads/next; export GITHUB_REF; reject 'non-main consumer'; GITHUB_REF=refs/heads/main; export GITHUB_REF
GITHUB_SHA=wrong; export GITHUB_SHA; reject 'wrong checkout'; GITHUB_SHA="$commit"; export GITHUB_SHA
GITHUB_REPOSITORY=foreign/repo; export GITHUB_REPOSITORY; reject 'wrong consumer'; GITHUB_REPOSITORY=sproates/panackelty; export GITHUB_REPOSITORY
if sh scripts/runtime_release_evidence.sh acquire '' '' "$work/result" > "$work/log" 2>&1; then exit 1; fi
# Prove the negative cases restored a usable fixture and the checkout stayed fixed.
acquire || { cat "$work/log" >&2; exit 1; }
rm -r "$work/result"
printf 'Runtime release evidence: valid acquisition and all negative cases passed.\n'
