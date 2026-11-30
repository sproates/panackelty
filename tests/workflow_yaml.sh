#!/usr/bin/env sh
set -eu

ruby <<'RUBY'
require 'psych'

paths = Dir.glob('.github/workflows/*.{yml,yaml}').sort
abort 'no GitHub Actions workflow files found' if paths.empty?

paths.each do |path|
  document = Psych.parse_file(path)
  root = document&.root
  unless root.is_a?(Psych::Nodes::Mapping)
    abort "#{path}: workflow must be a YAML mapping"
  end

  entries = root.children.each_slice(2).to_h do |key, value|
    [key.value, value]
  end
  %w[name on jobs].each do |key|
    abort "#{path}: missing top-level #{key}" unless entries.key?(key)
  end

  jobs = entries.fetch('jobs')
  unless jobs.is_a?(Psych::Nodes::Mapping) && !jobs.children.empty?
    abort "#{path}: jobs must be a non-empty mapping"
  end
  jobs.children.each_slice(2) do |name, definition|
    unless definition.is_a?(Psych::Nodes::Mapping)
      abort "#{path}: job #{name.value} must be a mapping"
    end
  end
end

puts "Validated YAML syntax and top-level workflow structure for #{paths.length} workflows."
RUBY

ruby scripts/check_action_pins.rb
ruby tests/action_pins.rb

ruby - ".github/workflows/nightly-packages.yml" <<'RUBY'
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
