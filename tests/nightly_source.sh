#!/bin/sh
set -eu
root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
fail() { echo "FAIL nightly source: $*" >&2; exit 1; }
script=$root/scripts/nightly_source.sh
git init -q "$work/source"
cd "$work/source"
git -c user.name=Fixture -c user.email=fixture@example.invalid commit --allow-empty -qm first
pinned=$(git rev-parse HEAD)
git branch selected
# The selected branch moves after the one-time resolution.
git checkout -q selected
git -c user.name=Fixture -c user.email=fixture@example.invalid commit --allow-empty -qm second
if sh "$script" verify "$pinned" > "$work/out" 2>&1; then fail 'accepted moved branch'; fi
git checkout -q --detach "$pinned"
[ "$(sh "$script" verify "$pinned")" = "sha=$pinned" ] || fail 'pinned source rejected'
for invalid in '' abc 000000000000000000000000000000000000000x; do
    if sh "$script" verify "$invalid" > "$work/out" 2>&1; then fail 'accepted invalid revision'; fi
    if sh "$script" aggregate "$invalid" success success success > "$work/out" 2>&1; then fail 'accepted missing source evidence'; fi
done
sh "$script" aggregate "$pinned" success success success > "$work/out"
for result in failure cancelled skipped ''; do
    for position in 1 2 3; do
        a=success b=success c=success
        case "$position" in 1) a=$result ;; 2) b=$result ;; 3) c=$result ;; esac
        if sh "$script" aggregate "$pinned" "$a" "$b" "$c" > "$work/out" 2>&1; then
            fail 'accepted incomplete matrix evidence'
        fi
    done
done
ruby - "$root/.github/workflows/nightly-packages.yml" <<'RUBY'
require 'yaml'
yaml = YAML.load_file(ARGV[0])
jobs = yaml.fetch('jobs')
abort 'missing one-time resolver output' unless jobs.fetch('resolve_source').fetch('outputs').fetch('sha') == '${{ steps.source.outputs.sha }}'
%w[package_build linux_validation].each do |name|
  job = jobs.fetch(name)
  abort 'matrix does not depend on resolver' unless job.fetch('needs') == 'resolve_source'
  steps = job.fetch('steps')
  source = steps.find { |step| step['name'] == 'Check out pinned source' }
  abort 'matrix uses mutable source' unless source.fetch('with').fetch('ref') == '${{ needs.resolve_source.outputs.sha }}'
  verify = steps.index { |step| step.fetch('run', '').include?('nightly_source.sh verify') }
  workload = steps.index { |step| step.fetch('run', '').include?('make ') }
  abort 'workload precedes source verification' unless verify && workload && verify < workload
  abort 'source mismatch can be ignored' if steps[verify]['continue-on-error'] || steps[verify]['if']
  abort 'wrong expected revision' unless steps[verify].fetch('env').fetch('EXPECTED_SOURCE') == '${{ needs.resolve_source.outputs.sha }}'
end
report = jobs.fetch('validation_report')
abort 'incomplete aggregate dependencies' unless report.fetch('needs').sort == %w[resolve_source package_build linux_validation].sort
acceptance = report.fetch('steps').find { |step| step.fetch('run', '').include?('nightly_source.sh aggregate') }
abort 'missing source acceptance' unless acceptance && acceptance['if'] == 'always()' && !acceptance['continue-on-error']
abort 'selected branch resolved more than once' unless File.read(ARGV[0]).scan("ref: ${{ inputs.branch || 'next' }}").length == 1
RUBY
echo 'Nightly immutable-source, branch-movement and failure-evidence contracts passed.'
