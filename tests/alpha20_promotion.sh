#!/bin/sh
# Bounded producer policy and product-delta rejection; no publication.
set -eu
root=$(pwd -P)
work=$(mktemp -d "${TMPDIR:-/tmp}/alpha20-policy.XXXXXXXX")
trap 'rm -r "$work"' EXIT
panack=${PANACK_RELEASE_PANACK:?set PANACK_RELEASE_PANACK}
"$panack" compile tools/release-evidence/src/transport.panack -o "$work/policy.bc" > "$work/compile.log"
commit=c7da7b75fce308b51c7941ad02074f7af0143ad6
run=52592928089
cat > "$work/run.json" <<JSON
{"id":$run,"run_attempt":1,"head_sha":"$commit","path":".github/workflows/profile.yml","event":"workflow_dispatch","head_branch":"release/alpha20-packages","status":"completed","conclusion":"success","repository":{"full_name":"sproates/panackelty"},"head_repository":{"full_name":"sproates/panackelty"}}
JSON
for pair in linux-x86_64:ubuntu-22.04 macos-arm64:macos-15; do
  target=${pair%:*}; runner=${pair#*:}
  cat > "$work/jobs.json" <<JSON
[{"total_count":1,"jobs":[{"name":"Unpublished candidate packages / Candidate package ($runner)","run_id":$run,"run_attempt":1,"head_sha":"$commit","status":"completed","conclusion":"success","labels":["$runner"],"completed_at":"2026-12-29T19:10:00Z","steps":[{"number":1,"name":"Check package workflow contracts","status":"completed","conclusion":"success"},{"number":2,"name":"Build and accept unpublished packages","status":"completed","conclusion":"success"},{"number":3,"name":"Retain accepted archives and provenance","status":"completed","conclusion":"success"}]}]}]
JSON
  hash=$(printf '%064d' 1)
  cat > "$work/artifacts.json" <<JSON
[{"total_count":1,"artifacts":[{"id":456,"name":"candidate-package-$runner-$run-1","expired":false,"size_in_bytes":1024,"digest":"sha256:$hash","workflow_run":{"id":$run,"head_sha":"$commit","head_branch":"release/alpha20-packages"}}]}]
JSON
  select_candidate() { "$panack" run "$work/policy.bc" candidate-package-select "$run" "${attempt:-1}" "$commit" "$target" "$work/run.json" "$work/jobs.json" "$work/artifacts.json" > "$work/out"; }
  select_candidate
  [ "$(sed -n '1p' "$work/out")" = 456 ]
  for file in run jobs artifacts; do cp "$work/$file.json" "$work/$file.original"; done
  reject() { if select_candidate; then echo "accepted invalid candidate: $1" >&2; exit 1; fi; }
  for change in 'run|profile.yml|release.yml' 'run|release/alpha20-packages|main' 'run|"conclusion":"success"|"conclusion":"failure"' 'run|"run_attempt":1|"run_attempt":2' 'run|sproates/panackelty|foreign/repository' 'jobs|Build and accept unpublished packages|Skipped build' 'jobs|"conclusion":"success"|"conclusion":"skipped"' 'jobs|"total_count":1|"total_count":2' 'artifacts|"expired":false|"expired":true' 'artifacts|"head_branch":"release/alpha20-packages"|"head_branch":"main"'; do
    file=${change%%|*}; rest=${change#*|}; before=${rest%%|*}; after=${rest#*|}
    sed "s~$before~$after~g" "$work/$file.original" > "$work/$file.json"
    reject "$change"
    cp "$work/$file.original" "$work/$file.json"
  done
  attempt=2; reject 'unreviewed attempt'; attempt=1
  select_candidate
  echo "PASS alpha.20 candidate policy: $target"
done
sh scripts/alpha20_promotion_scope.sh
export GIT_INDEX_FILE="$work/index"
git read-tree HEAD
blob=$(printf 'changed native input\n' | git hash-object -w --stdin)
git update-index --add --cacheinfo "100644,$blob,src/vm/unreviewed.c"
tree=$(git write-tree)
changed=$(printf 'promotion mutation fixture\n' | git -c user.name=sproates -c user.email=218187+sproates@users.noreply.github.com commit-tree "$tree" -p HEAD)
if sh scripts/alpha20_promotion_scope.sh "$changed" > "$work/out" 2>&1; then echo 'accepted changed native inputs' >&2; exit 1; fi
grep -F 'unreviewed input: src/vm/unreviewed.c' "$work/out"
echo 'PASS alpha.20 unchanged-product boundary and native-input rejection'
unset GIT_INDEX_FILE
ruby <<'RUBY'
require 'yaml'
require 'tempfile'
yaml = YAML.load_file('.github/workflows/release.yml')
step = yaml.fetch('jobs').fetch('prerequisites').fetch('steps').find {|s| s['name']=='Check archive reuse inputs before validation'}
Tempfile.create('alpha20-preflight') do |file|
  file.write(step.fetch('run')); file.flush
  environment = {'GITHUB_EVENT_NAME'=>'workflow_dispatch','GITHUB_REF'=>'refs/heads/main','REQUESTED_VERSION'=>'0.1.0-alpha.20','VALIDATION_PROFILE'=>'runtime-editor-v1','VALIDATION_RUN'=>'52573270382','VALIDATION_ATTEMPT'=>'1','LINUX_RUN'=>'52592928089','LINUX_ATTEMPT'=>'1','MACOS_RUN'=>'52592928089','MACOS_ATTEMPT'=>'1','REHEARSAL'=>'false'}
  abort 'valid promotion refused' unless system(environment,'bash','-eu',file.path,out:File::NULL,err:File::NULL)
  {'VALIDATION_PROFILE'=>'complete','VALIDATION_RUN'=>'','LINUX_RUN'=>'123','MACOS_ATTEMPT'=>'2','GITHUB_REF'=>'refs/tags/v0.1.0-alpha.20','GITHUB_EVENT_NAME'=>'push'}.each do |key,value|
    abort "accepted invalid preflight #{key}" if system(environment.merge(key=>value),'bash','-eu',file.path,out:File::NULL,err:File::NULL)
  end
end
puts 'PASS alpha.20 release preflight: accepted exact inputs; rejected full/fresh/wrong producers/tag publication'
RUBY
