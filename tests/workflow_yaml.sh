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
ruby tests/release_policy.rb

ruby <<'RUBY'
require 'yaml'
profile = YAML.load_file('.github/workflows/profile.yml')
inputs = profile.fetch('on', profile[true]).fetch('workflow_dispatch').fetch('inputs')
abort 'workflow dispatch exceeds GitHub input limit' if inputs.size > 25
application = inputs.fetch('application')
abort 'application route must be opt-in' unless application['default'] == 'none'
abort 'application route choices changed' unless application['options'] == ['none', 'task-config', 'worker-build', 'ledger', 'inventory', 'catalogue', 'composition', 'documents', 'pack-lock', 'numeric', 'map-access', 'worker-foundation', 'worker-pool', 'worker-host', 'worker-acceptance', 'nightly-worker-contracts', 'worker-performance', 'worker-diagnosis', 'examples-distribution', 'callback-inference', 'map-context']
applications = {'map_context' => 'map-context', 'named_callback_inference' => 'callback-inference', 'examples_distribution' => 'examples-distribution', 'inventory' => 'inventory', 'ledger' => 'ledger', 'catalogue_collector' => 'catalogue', 'composition_examples' => 'composition', 'application_pack_lock' => 'pack-lock', 'worker_foundation' => 'worker-foundation', 'worker_pool' => 'worker-pool', 'worker_host' => 'worker-host', 'worker_acceptance' => 'worker-acceptance', 'nightly_worker_contracts' => 'nightly-worker-contracts', 'worker_performance' => 'worker-performance', 'worker_diagnosis' => 'worker-diagnosis', 'map_access' => 'map-access', 'checked_numeric' => 'numeric'}
profile.fetch('jobs').each do |name, job|
  expected = name == 'documentation_replay' ? 'documents' : applications.fetch(name, 'none')
  abort "application route selects #{name} incorrectly" unless job.fetch('if').include?("inputs.application == '#{expected}'")
end
documents = profile.fetch('jobs').fetch('documentation_replay')
abort 'documentation route must stay bounded' unless documents['timeout-minutes'] == 5
document_runs = documents.fetch('steps').map { |step| step.fetch('run', '') }.reject(&:empty?)
abort 'documentation route changes executable scope' unless document_runs == ["make docs\nsh tests/workflow_yaml.sh\ngit diff --check\n"]
applications.each do |name, choice|
  job = profile.fetch('jobs').fetch(name)
  abort "#{name} platforms changed" unless job.fetch('strategy').fetch('matrix').fetch('runner') == ['ubuntu-22.04', 'macos-15']
  abort "#{name} acceptance missing" unless job.fetch('steps').any? { |step| step.fetch('run', '').include?("sh tests/#{name}.sh") }
end
distribution = profile.fetch('jobs').fetch('examples_distribution')
abort 'distribution check must remain bounded' unless distribution['timeout-minutes'] == 15
abort 'work-queue route must be opt-in' unless inputs.fetch('work_queue')['default'] == false
profile.fetch('jobs').each do |name, job|
  next if name == 'work_queue'
  abort "work-queue route starts #{name}" unless job.fetch('if').include?('!inputs.work_queue')
end
queue = profile.fetch('jobs').fetch('work_queue')
abort 'work-queue platforms changed' unless queue.fetch('strategy').fetch('matrix').fetch('runner') == ['ubuntu-22.04', 'macos-15']
abort 'work-queue acceptance missing' unless queue.fetch('steps').any? { |step| step.fetch('run', '').include?('sh tests/work_queue.sh') }
abort 'developer-task route must be opt-in' unless inputs.fetch('developer_tasks')['default'] == false
profile.fetch('jobs').each do |name, job|
  next if name == 'developer_tasks'
  abort "developer-task route starts #{name}" unless job.fetch('if').include?('!inputs.developer_tasks')
end
tasks = profile.fetch('jobs').fetch('developer_tasks')
abort 'developer-task platforms changed' unless tasks.fetch('strategy').fetch('matrix')['runner'] == %w[ubuntu-22.04 macos-15]
%w[tests/developer_tasks.sh tests/developer_tools.sh].each do |path|
  abort "missing #{path}" unless tasks.fetch('steps').any? { |step| step['run'] == "sh #{path}" }
end
# Evaluate the exclusive task configuration selection using declared defaults.
def selected(expression, inputs)
  body = expression.sub(/\A\$\{\{\s*/, '').sub(/\s*\}\}\z/, '')
  body = body.gsub(/inputs\.([a-z_0-9]+)/) { inputs.fetch(Regexp.last_match(1)).inspect }
  eval(body)
end
%w[task-config worker-build none].each do |choice|
  values = inputs.transform_values { |input| input['default'] }
  values['application'] = choice
  values['developer_tasks'] = choice == 'none'
  active = profile.fetch('jobs').select { |name, job| selected(job.fetch('if'), values) }.keys
  abort "task selection is not exclusive: #{active}" unless active == ['developer_tasks']
  worker_runs = tasks.fetch('steps').select { |step| (step['run'] || '').match?(/developer_worker/) }
  abort 'missing worker gates' unless worker_runs.length == 3
  worker_runs.each do |step|
    benchmark = step.fetch('run').include?('benchmark')
    expected = choice == 'none' || (choice == 'worker-build' && !benchmark)
    abort 'worker reuse selection changed' unless selected(step.fetch('if'), values) == expected
  end
  %w[tests/developer_tasks.sh tests/developer_tools.sh].each do |path|
    step = tasks.fetch('steps').find { |item| item['run'] == "sh #{path}" }
    expected = !(choice == "worker-build" && path == "tests/developer_tasks.sh")
    actual = step["if"] ? selected(step["if"], values) : true
    abort "task selection changed #{path}" unless actual == expected
  end
end
abort 'developer-task route invokes full verification' if tasks.fetch('steps').any? { |step| (step['run'] || '').match?(/make\s+check(?:\s|$|-)/) }
abort 'practical-I/O route must be opt-in' unless inputs.fetch('practical_io_examples')['default'] == false
profile.fetch('jobs').each do |name, job|
  next if name == 'practical_io_examples'
  abort "practical-I/O route starts #{name}" unless job.fetch('if').include?('!inputs.practical_io_examples')
end
io = profile.fetch('jobs').fetch('practical_io_examples')
abort 'practical-I/O platforms changed' unless io.fetch('strategy').fetch('matrix')['runner'] == %w[ubuntu-22.04 macos-15]
abort 'missing practical-I/O acceptance' unless io.fetch('steps').any? { |step| step['run'] == 'sh tests/practical_io_examples.sh' }
abort 'practical-I/O route invokes full verification' if io.fetch('steps').any? { |step| (step['run'] || '').match?(/make\s+check(?:\s|$|-)/) }
abort 'site-audit route must be opt-in' unless inputs.fetch('site_audit')['default'] == false
profile.fetch('jobs').each do |name, job|
  next if name == 'site_audit'
  abort "site-audit route starts #{name}" unless job.fetch('if').include?('!inputs.site_audit')
end
audit = profile.fetch('jobs').fetch('site_audit')
abort 'site-audit platforms changed' unless audit.fetch('strategy').fetch('matrix')['runner'] == %w[ubuntu-22.04 macos-15]
abort 'missing site-audit acceptance' unless audit.fetch('steps').any? { |step| step['run'] == 'sh tests/site_audit.sh' }
abort 'site-audit route invokes full verification' if audit.fetch('steps').any? { |step| (step['run'] || '').match?(/make\s+check(?:\s|$|-)/) }
abort 'guarded interpolation route must be opt-in' unless inputs.fetch('guarded_interpolation')['default'] == false
profile.fetch('jobs').each do |name, job|
  next if name == 'guarded_interpolation'
  abort "guarded interpolation route starts #{name}" unless job.fetch('if').include?('!inputs.guarded_interpolation')
end
guarded = profile.fetch('jobs').fetch('guarded_interpolation')
abort 'guarded interpolation platforms changed' unless guarded.fetch('strategy').fetch('matrix')['runner'] == %w[ubuntu-22.04 macos-15]
abort 'missing guarded interpolation acceptance' unless guarded.fetch('steps').any? { |step| step['run'] == 'sh tests/guarded_interpolation.sh' }
abort 'language/data route must be opt-in' unless inputs.fetch('language_data_examples')['default'] == false
profile.fetch('jobs').each do |name, job|
  next if name == 'language_data_examples'
  abort "example route starts #{name}" unless job.fetch('if').include?('!inputs.language_data_examples')
end
examples = profile.fetch('jobs').fetch('language_data_examples')
abort 'example platforms changed' unless examples.fetch('strategy').fetch('matrix')['runner'] == %w[ubuntu-22.04 macos-15]
run_steps = examples.fetch('steps').map { |step| step['run'] }.compact
%w[tests/fixture_inventory.sh tests/fixture_inventory_test.sh tests/language_data_examples.sh tests/language_guides.sh].each do |path|
  abort "missing example check #{path}" unless run_steps.any? { |run| run.include?("sh #{path}") }
end
abort 'example route invokes full verification' if run_steps.any? { |run| run.match?(/make\s+check(?:\s|$|-)/) }
abort 'diagnostic colours route must be opt-in' unless inputs.fetch('diagnostic_colours')['default'] == false
profile.fetch('jobs').each do |name, job|
  next if name == 'diagnostic_colours'
  abort "colour route starts #{name}" unless job.fetch('if').include?('!inputs.diagnostic_colours')
end
colours = profile.fetch('jobs').fetch('diagnostic_colours')
abort 'colour platforms changed' unless colours.fetch('strategy').fetch('matrix')['runner'] == %w[ubuntu-22.04 macos-15]
abort 'colour assertions missing' unless colours.fetch('steps').any? { |s| s['run'] == 'sh tests/diagnostic_colours_check.sh' && !s['if'] && !s['continue-on-error'] }
abort 'explain reuse route must be opt-in' unless inputs.fetch('explain_review_reuse')['default'] == false
profile.fetch('jobs').each do |name, job|
  next if name == 'explain_review_reuse'
  abort "explain route starts #{name}" unless job.fetch('if').include?('!inputs.explain_review_reuse')
end
explain = profile.fetch('jobs').fetch('explain_review_reuse')
abort 'explain platforms changed' unless explain.fetch('strategy').fetch('matrix')['runner'] == %w[ubuntu-22.04 macos-15]
abort 'explain assertions missing' unless explain.fetch('steps').any? { |s| s['run'] == 'sh tests/explain_review_reuse.sh' && !s['if'] && !s['continue-on-error'] }
abort 'nightly compiler route must be opt-in' unless inputs.fetch('nightly_compiler_contracts')['default'] == false
jobs = profile.fetch('jobs')
jobs.each do |name, job|
  next if name == 'nightly_compiler_contracts'
  abort "nightly compiler route starts #{name}" unless job.fetch('if').include?('!inputs.nightly_compiler_contracts')
end
job = jobs.fetch('nightly_compiler_contracts')
abort 'nightly compiler platforms changed' unless job.fetch('strategy').fetch('matrix')['runner'] == %w[ubuntu-22.04 macos-15]
abort 'nightly compiler assertions missing' unless job.fetch('steps').any? { |s| s['run'] == 'sh tests/nightly_compiler_contracts.sh' && !s['if'] && !s['continue-on-error'] }
checks = File.read('tests/nightly_compiler_contracts.sh')
%w[compiler_checker_unit compiler_instruction_sources_unit compiler_source_maps_unit compiler_source_inventory_unit compiler_coverage_unit compiler_module_bindings_unit compiler_loader_confinement_unit compiler_package_source_limits_unit].each do |name|
  abort "nightly route omits #{name}" unless checks.scan("::#{name}").length == 1
end
abort 'nightly route invokes aggregate validation' if checks.match?(/make\s+(?:check|unit|functional|bootstrap-check)(?:\s|$)/)
puts 'Focused nightly compiler route retains all eight suites and isolates unrelated jobs.'
RUBY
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

ruby - ".github/workflows/release.yml" <<'RUBY'
require 'yaml'
jobs=YAML.load_file(ARGV[0]).fetch('jobs')
abort 'expensive validation bypasses signing preflight' unless jobs.fetch('validate').fetch('needs') == 'prerequisites'
preflight=jobs.fetch('prerequisites')
abort 'preflight lacks signing environment' unless preflight.fetch('environment') == 'macos-release'
abort 'preflight permits a non-release source' unless preflight.fetch('if') == "(github.event_name == 'workflow_dispatch' && github.ref == 'refs/heads/main') || (github.event_name == 'push' && startsWith(github.ref, 'refs/tags/v'))"
installer=jobs.fetch('macos_installer')
abort 'installer bypasses validated runtime' unless installer.fetch('needs') == 'package'
abort 'installer has wrong runner/environment' unless installer.fetch('runs-on') == 'macos-15' && installer.fetch('environment') == 'macos-release'
steps=installer.fetch('steps')
source=steps.find{|step| step.fetch('uses','').start_with?('actions/checkout@')}
abort 'installer source not pinned' unless source.fetch('with').fetch('ref') == '${{ github.sha }}' && source.fetch('with').fetch('persist-credentials') == false
verify=steps.index{|step| step.fetch('run','').include?('scripts/release_assets.sh')}
sign=steps.index{|step| step.fetch('run','').include?('bash scripts/release_macos_package.sh')}
provenance=steps.index{|step| step['name'] == 'Record signed package checksum and provenance'}
upload=steps.index{|step| step.fetch('uses','').start_with?('actions/upload-artifact@')}
abort 'installer step order changed' unless verify < sign && sign < provenance && provenance < upload
[verify,sign,provenance,upload].each do |index|
  abort 'installer evidence can survive failure' if steps[index]['if'] || steps[index]['continue-on-error']
end
abort 'signing secrets mismatch' unless steps[sign].fetch('env') == preflight.fetch('steps').first.fetch('env')
abort 'missing unconditional credential cleanup' unless steps.any?{|step| step['name']=='Remove temporary signing material' && step['if']=='always()'}
abort 'publication bypasses installer' unless jobs.fetch('publish').fetch('needs').sort == %w[macos_installer package validate]
abort 'unsigned package in release job' if File.read(ARGV[0]).include?('--unsigned-test-package')
puts 'Release signing, provenance and publication dependency contracts passed.'
RUBY

ruby - ".github/workflows/profile.yml" <<'RUBY'
require 'yaml'
profile = YAML.load_file(ARGV[0])
# YAML 1.1 treats the unquoted GitHub key 'on' as true.
events = profile.fetch('on', profile[true])
abort 'profile workload has automatic triggers' unless events.keys == ['workflow_dispatch']
inputs = events.fetch('workflow_dispatch').fetch('inputs')
abort 'runtime measurement is not opt-in' unless inputs.fetch('runtime_groups_trial').fetch('default') == false
abort 'unbounded runtime worker choices' unless inputs.fetch('runtime_workers').fetch('options') == %w[1 2 3 4]
abort 'runtime profile default differs from the group runner' unless inputs.fetch('runtime_workers').fetch('default') == '2'
abort 'runtime group selection changed' unless inputs.fetch('runtime_group').fetch('options') == %w[all html foundations handles] && inputs.fetch('runtime_group').fetch('default') == 'all'
jobs = profile.fetch('jobs')
abort 'release evidence is not opt-in' unless inputs.fetch('runtime_release_evidence').fetch('default') == false
(jobs.keys - ['runtime_release_evidence']).each do |name|
  abort "release evidence starts #{name}" unless jobs.fetch(name).fetch('if').include?('!inputs.runtime_release_evidence')
end
release_evidence = jobs.fetch('runtime_release_evidence')
abort 'wrong reusable evidence workflow' unless release_evidence.fetch('uses') == './.github/workflows/runtime-release.yml'
abort 'release evidence is not explicitly selected' unless release_evidence.fetch('if').include?('inputs.runtime_release_evidence &&')
abort 'release evidence privileges changed' unless release_evidence.fetch('permissions') == {'contents'=>'read', 'actions'=>'read'}
abort 'source replay is not opt-in' unless inputs.fetch('source_map_replay').fetch('default') == false
(jobs.keys - ['source_map_replay']).each do |name|
  abort "source replay starts #{name}" unless jobs.fetch(name).fetch('if').include?('!inputs.source_map_replay')
end
replay = jobs.fetch('source_map_replay')
abort 'source replay platform coverage changed' unless replay.fetch('strategy').fetch('matrix').fetch('runner') == %w[ubuntu-22.04 macos-15]
abort 'source replay must be explicit' unless replay.fetch('if').include?('inputs.source_map_replay &&')
abort 'source replay assertions missing' unless replay.fetch('steps').any? { |step| step['run'] == 'sh tests/source_map_replay.sh' && !step['if'] && !step['continue-on-error'] }
abort 'runtime diagnostics assertions missing' unless replay.fetch('steps').any? { |step| step['run'] == 'sh tests/runtime_diagnostics_check.sh' && !step['if'] && !step['continue-on-error'] }
diagnostic_checks = File.read('tests/runtime_diagnostics_check.sh')
%w[runtime-diagnostics-native-check runtime_failure_reports.panack runtime_diagnostics.sh protected_entry.sh fsanitize=address,undefined].each do |check|
  abort "runtime diagnostics omit #{check}" unless diagnostic_checks.include?(check)
end
abort 'runtime diagnostics run full verification' if diagnostic_checks.match?(/make\s+(?:check|compiler-check|bootstrap-check)/)
focused_source_checks = File.read('tests/source_map_replay.sh')
%w[compiler_source_maps_unit.panack compiler_source_maps_cli.panack typed_source_origins.cjs project_source_maps.sh project_stdin.sh].each do |check|
  abort "source replay omits #{check}" unless focused_source_checks.include?(check)
end
abort 'source replay runs full verification' if focused_source_checks.match?(/make\s+(?:check|compiler-check|bootstrap-check)/)
abort 'failure capture is not opt-in' unless inputs.fetch('native_failure_capture').fetch('default') == false
(jobs.keys - ['native_failure_capture']).each do |name|
  abort "failure capture starts #{name}" unless jobs.fetch(name).fetch('if').include?('!inputs.native_failure_capture')
end
capture = jobs.fetch('native_failure_capture')
abort 'failure capture platform coverage changed' unless capture.fetch('strategy').fetch('matrix').fetch('runner') == %w[ubuntu-22.04 macos-15]
abort 'failure capture must be explicitly selected' unless capture.fetch('if').include?('inputs.native_failure_capture &&')
capture_steps = capture.fetch('steps')
%w[build/vm/test_modules build/fault/test_faults build/failure-sanitize/vm/test_modules build/failure-sanitize/fault/test_faults].each do |binary|
  abort "missing capture assertions for #{binary}" unless capture_steps.any? { |step| step.fetch('run', '').lines.map(&:strip).include?("#{binary} failure-capture") && !step['if'] && !step['continue-on-error'] }
end
abort 'failure capture invokes full validation' if capture_steps.any? { |step| step.fetch('run', '').match?(/make (check|functional|unit|native-sanitize)(\s|$)/) }
abort 'editor checks are not opt-in' unless inputs.fetch('editor_support').fetch('default') == false
(jobs.keys - ['editor']).each do |name|
  abort "editor selection starts #{name}" unless jobs.fetch(name).fetch('if').include?('!inputs.editor_support')
end
editor = jobs.fetch('editor')
abort 'editor selection is missing' unless editor.fetch('if').include?('inputs.editor_support &&')
abort 'editor platform coverage changed' unless editor.fetch('strategy').fetch('matrix').fetch('runner') == %w[ubuntu-22.04 macos-15]
abort 'editor checks invoke product validation' if editor.fetch('steps').any? { |step| step.fetch('run', '').include?('make ') }

job = jobs.fetch('runtime_groups')
abort 'runtime group selection is not forwarded' unless job.fetch('env').fetch('RUNTIME_VALIDATION_GROUP') == '${{ inputs.runtime_group }}'
abort 'runtime profile not selected explicitly' unless job.fetch('if') == %q(${{ !inputs.diagnostic_colours && !inputs.explain_review_reuse && !inputs.nightly_compiler_contracts && !inputs.alpha20_promotion && !inputs.candidate_packages && !inputs.runtime_release_evidence && !inputs.source_map_replay && !inputs.native_failure_capture && !inputs.editor_support && !inputs.crawl_batch_trial && inputs.runtime_groups_trial && !inputs.language_data_examples && !inputs.guarded_interpolation && !inputs.site_audit && !inputs.practical_io_examples && !inputs.developer_tasks && !inputs.work_queue && inputs.application == 'none' }})
abort 'runtime backstop excludes the measured serial workload' unless job.fetch('timeout-minutes') == "${{ inputs.runtime_workers == '1' && 150 || 90 }}"
(jobs.keys - ['runtime_groups']).each do |name|
  abort "runtime selection also starts #{name}" unless jobs.fetch(name).fetch('if').include?('!inputs.runtime_groups_trial')
end
steps = job.fetch('steps')
measure = steps.find { |step| step.fetch('run', '') == 'make check-no-interpreter CI_SUITE=runtime-groups' }
abort 'runtime measurement omits or masks assertions' unless measure && !measure['continue-on-error'] && !measure['if']
archive = steps.find { |step| step['uses'].to_s.start_with?('actions/upload-artifact@') }
abort 'runtime timing evidence missing on failure' unless archive && archive['if'] == 'always()'
puts 'Runtime profile selection and evidence contracts passed.'
batch = jobs.fetch('crawl_batch')
abort 'crawler reproduction is not opt-in' unless inputs.fetch('crawl_batch_trial').fetch('default') == false
abort 'crawler reproduction must cover Linux and macOS' unless batch.fetch('runs-on') == '${{ matrix.runner }}' &&
  batch.fetch('strategy').fetch('matrix').fetch('runner') == ['ubuntu-22.04', 'macos-15']
contracts = batch.fetch('steps').find { |step| step.fetch('run', '').include?('sh tests/crawl_batch.sh') }
abort 'crawler source/saved pacing contracts missing' unless contracts && !contracts.key?('if')
prerequisites = batch.fetch('steps').find { |step| step.fetch('name', '') == 'Build crawler fixture prerequisites' }
abort 'crawler clock fault-test prerequisite missing' unless prerequisites.fetch('run').include?('native-fault-build')
abort 'crawler reproduction overlaps runtime groups' unless batch.fetch('if') == %q(${{ !inputs.diagnostic_colours && !inputs.explain_review_reuse && !inputs.nightly_compiler_contracts && !inputs.alpha20_promotion && !inputs.candidate_packages && !inputs.runtime_release_evidence && !inputs.source_map_replay && !inputs.native_failure_capture && !inputs.editor_support && inputs.crawl_batch_trial && !inputs.runtime_groups_trial && !inputs.language_data_examples && !inputs.guarded_interpolation && !inputs.site_audit && !inputs.practical_io_examples && !inputs.developer_tasks && !inputs.work_queue && inputs.application == 'none' }})
(jobs.keys - ['crawl_batch']).each do |name|
  abort "crawler selection also starts #{name}" unless jobs.fetch(name).fetch('if').include?('!inputs.crawl_batch_trial')
end
repetitions = batch.fetch('steps').find { |step| step.fetch('run', '').include?('sh tests/crawl_batch_reproduce.sh') }
abort 'crawler reproduction masks a failure' unless repetitions && !repetitions['continue-on-error'] && repetitions.fetch('run').include?('set -o pipefail')
abort 'crawler reproduction unexpectedly selects full verification' if batch.fetch('steps').any? { |step| step.fetch('run', '').match?(/make (check|functional|unit)(\s|$)/) }
puts 'Focused crawler reproduction excludes unrelated workloads and preserves failures.'
mode = inputs.fetch('process_launch_mode')
abort 'launch reproduction modes changed' unless mode.fetch('options') == %w[stress explanations] && mode.fetch('default') == 'stress'
launch = jobs.fetch('process_launch')
steps = launch.fetch('steps')
stress = steps.find { |step| step['name'] == 'Exercise launches without retry' }
proofs = steps.find { |step| step['name'] == 'Exercise affected source and saved-bytecode fixture' }
abort 'launch modes overlap' unless stress.fetch('if') == "inputs.process_launch_mode != 'explanations'" && proofs.fetch('if') == "inputs.process_launch_mode == 'explanations'"
abort 'launch fixture failure is ignored' if proofs['continue-on-error']
abort 'launch fixture runner changed' unless proofs.fetch('run') == 'sh tests/experiments/process_launch/proofs.sh'
abort 'launch trace is lost on failure' unless steps.find { |step| step['name'] == 'Preserve observations' }.fetch('if') == 'always()'
RUBY

ruby - '.github/workflows/installed-toolchains.yml' <<'RUBY'
require 'yaml'
jobs = YAML.load_file(ARGV[0]).fetch('jobs')
public_http = jobs.fetch('public_http')
abort 'public HTTP acceptance must be an exclusive manual route' unless public_http.fetch('if') == "github.event_name == 'workflow_dispatch' && inputs.http_release && !inputs.published_release && !inputs.release_pilot"
abort 'public HTTP platform coverage changed' unless public_http.fetch('strategy').fetch('matrix').fetch('runner') == ['ubuntu-22.04', 'macos-15']
%w[published installed release_pilot].each do |name|
  abort 'public HTTP also selects another installation suite' unless jobs.fetch(name).fetch('if').include?('!inputs.http_release')
end
public_commands = public_http.fetch('steps').map { |step| step['run'] }.compact.join("\n")
abort 'public HTTP acceptance must use stock releases' unless public_commands.include?('http_published_install.sh 0.1.0-alpha.19 0.1.0 0.1.0-alpha.18')
abort 'public HTTP route rebuilds the toolchain' if public_commands.match?(/\bmake\b/)
pilot = jobs.fetch('release_pilot')
abort 'pilot scope dependency missing' unless pilot.fetch('needs') == 'scope'
abort 'pilot must require manual or focused PR selection' unless pilot.fetch('if') == "always() && ((github.event_name == 'workflow_dispatch' && inputs.release_pilot && !inputs.http_release) || (github.event_name == 'pull_request' && needs.scope.result == 'success' && needs.scope.outputs.route == 'workflow'))"
abort 'normal installed suites selected for focused PR' unless jobs.fetch('installed').fetch('if') == "(always() && ((github.event_name == 'pull_request' && needs.scope.result == 'success' && needs.scope.outputs.route != 'workflow') || (github.event_name == 'workflow_dispatch' && !inputs.published_release && !inputs.release_pilot && !inputs.http_release))) && !(github.event_name == 'pull_request' && github.base_ref == 'main' && github.head_ref == 'release/alpha20-promotion')"
abort 'pilot has wrong platform coverage' unless pilot.fetch('strategy').fetch('matrix').fetch('runner') == ['ubuntu-22.04', 'macos-15']
abort 'pilot is missing its bounded timeout' unless pilot.fetch('timeout-minutes') == 15
%w[published installed].each do |name|
  abort 'pilot also selects another installation suite' unless jobs.fetch(name).fetch('if').include?('!inputs.release_pilot')
end
steps = pilot.fetch('steps')
checkout = steps.find { |step| step['uses'].to_s.start_with?('actions/checkout@') }
abort 'pilot source is not pinned' unless checkout.fetch('with').fetch('ref') == '${{ github.sha }}'
abort 'pilot retains credentials' unless checkout.fetch('with').fetch('persist-credentials') == false
commands = steps.map { |step| step['run'] }.compact.join("\n")
abort 'pilot rebuilds the toolchain' if commands.match?(/\bmake\b/)
abort 'pilot can publish releases' if commands.match?(/gh release|git push/)
%w[release_evidence.sh http_tool_pilot.sh].each do |test|
  step = steps.find { |candidate| candidate.fetch('run', '').include?(test) }
  abort "pilot omits or masks #{test}" unless step && !step['continue-on-error'] && !step['if']
end
abort 'pilot accepts conflicting modes' unless commands.include?('test "$PUBLISHED_RELEASE" != true')
abort 'pilot does not pin published alpha.17' unless commands.include?('scripts/install.sh --version 0.1.0-alpha.17')
puts 'Independent HTTP pilot selection and isolation contracts passed.'
RUBY

ruby - '.github/workflows/release.yml' <<'RUBY'
require 'yaml'
jobs = YAML.load_file(ARGV[0]).fetch('jobs')
steps = jobs.fetch('validate').fetch('steps')
validation = steps.index { |step| step['name'] == 'Run the complete project validation' }
record = steps.index { |step| step['name'] == 'Retain validation evidence' }
abort 'evidence precedes validation' unless validation && record && record > validation
command = steps.fetch(validation).fetch('run')
abort 'capture wrapper not selected' unless command.include?('sh scripts/release_evidence_capture.sh "$RUNNER_TEMP/release-evidence"')
abort 'tag validation fallback missing' unless command.include?('make check') && command.include?('workflow_dispatch') && command.include?('refs/heads/main')
upload = steps.fetch(record)
abort 'evidence must not upload on failure, reuse or tags' unless upload.fetch('if') == "steps.validation.outputs.mode == 'fresh' && !inputs.rehearsal && github.event_name == 'workflow_dispatch' && github.ref == 'refs/heads/main'"
abort 'evidence attempt identity missing' unless upload.fetch('with').fetch('name') == 'release-validation-${{ github.run_id }}-${{ github.run_attempt }}'
abort 'evidence retention changed' unless upload.fetch('with').fetch('retention-days') == 7
abort 'missing evidence must fail' unless upload.fetch('with').fetch('if-no-files-found') == 'error'
abort 'capture masks errors' if steps.fetch(validation)['continue-on-error'] || upload['continue-on-error']
puts 'Validation evidence capture ordering and failure contracts passed.'
selector = steps.index { |step| step['id'] == 'validation' }
abort 'reuse decision must precede complete validation' unless selector && selector < validation
decision = steps.fetch(selector)
abort 'decision failure can be hidden' if decision['continue-on-error'] || decision['if']
abort 'untrusted inputs interpolated into shell' if decision.fetch('run').include?('${{')
abort 'selection failure must prevent output' unless decision.fetch('run').include?('selection=$(sh scripts/release_validation_select.sh') && decision.fetch('run').include?('"$selection" >> "$GITHUB_OUTPUT"')
abort 'fresh validation is not conditional' unless steps.fetch(validation).fetch('if') == "steps.validation.outputs.mode == 'fresh' && !inputs.rehearsal"
abort 'reuse needs read-only authenticated acquisition' unless jobs.fetch('validate').fetch('permissions') == {'contents' => 'read', 'actions' => 'read'}
reader = steps.find { |step| step['name'] == 'Acquire published evidence reader' }
abort 'reader must use pinned published toolchain without changing PATH' unless reader && reader.fetch('run').include?('reader_version=0.1.0-alpha.17') && reader.fetch('run').include?('reader_version=0.1.0-alpha.19') && reader.fetch('run').include?('scripts/install.sh --version "$reader_version" --no-configure-path') && !reader.fetch('run').include?('GITHUB_PATH')
audit = steps.find { |step| step['name'] == 'Retain validation reuse audit' }
abort 'reuse audit missing or confused with a producer' unless audit && audit.fetch('if') == "steps.validation.outputs.mode == 'reused' || steps.validation.outputs.mode == 'focused'" && audit.fetch('with').fetch('name').start_with?('validation-reuse-audit-') && audit.fetch('with').fetch('if-no-files-found') == 'error'
abort 'unknown validation modes can succeed' unless steps.last.fetch('run').include?('case "$VALIDATION_MODE" in fresh|reused|focused) ;; *) exit 1 ;; esac')
abort 'validation gate is bypassed' unless jobs.fetch('package').fetch('needs') == 'validate' && jobs.fetch('publish').fetch('needs').include?('validate')
puts 'Validation reuse selection, original-producer and publication-gate contracts passed.'
package = jobs.fetch('package')
abort 'package acquisition needs read-only metadata access' unless package.fetch('permissions') == {'contents' => 'read', 'actions' => 'read'}
matrix = package.fetch('strategy').fetch('matrix').fetch('include')
%w[linux macos].each do |platform|
  entry = matrix.find { |item| item.fetch('target').start_with?(platform) }
  abort 'platform reuse inputs crossed' unless entry.fetch('reuse_run') == "${{ inputs.#{platform}_package_run }}" && entry.fetch('reuse_attempt') == "${{ inputs.#{platform}_package_attempt }}"
end
package_steps = package.fetch('steps')
decision = package_steps.find { |step| step['id'] == 'native' }
abort 'package selection can hide failure' if decision['if'] || decision['continue-on-error']
abort 'unsafe package selection output' unless decision.fetch('run').include?('selection=$(sh scripts/release_package_acquire.sh') && !decision.fetch('run').include?('${{')
['Build and verify the native release package', 'Record build provenance'].each do |name|
  step = package_steps.find { |item| item['name'] == name }
  abort 'reused package can claim a fresh build' unless step.fetch('if') == "steps.native.outputs.mode == 'fresh' && !inputs.rehearsal" && !step['continue-on-error']
end
bundle = package_steps.find { |item| item['name'] == 'Build versioned browser-runtime dependency bundle' }
abort 'bundle rebuilt during reuse' unless bundle.fetch('if') == "steps.native.outputs.mode == 'fresh' && !inputs.rehearsal && matrix.target == 'linux-x86_64'"
verification = package_steps.index { |item| item['name'] == 'Verify native release asset set' }
upload = package_steps.index { |item| item['name'] == 'Retain validated release assets' }
abort 'package upload precedes verification' unless verification < upload
[verification, upload].each do |index|
  abort 'package verification/upload can be bypassed' if package_steps[index]['if'] || package_steps[index]['continue-on-error']
end
retention = package_steps.fetch(upload).fetch('with')
abort 'package artifact is not attempt-bound' unless retention.fetch('name') == 'release-package-${{ matrix.target }}-${{ github.run_id }}-${{ github.run_attempt }}'
abort 'package upload can include build outputs' unless retention.fetch('path') == '${{ runner.temp }}/native-release-assets/'
abort 'package retention mismatch' unless retention.fetch('retention-days') == 7
download = jobs.fetch('macos_installer').fetch('steps').find { |item| item.fetch('uses', '').start_with?('actions/download-artifact@') }
abort 'installer can download another attempt' unless download.fetch('with').fetch('name') == 'release-package-macos-arm64-${{ github.run_id }}-${{ github.run_attempt }}'
published = jobs.fetch('publish').fetch('steps').find { |item| item.fetch('uses', '').start_with?('actions/download-artifact@') }
abort 'publication can combine attempts' unless published.fetch('with').fetch('pattern') == 'release-package-*-${{ github.run_id }}-${{ github.run_attempt }}'
puts 'Native archive reuse, platform inputs, attempt isolation and publication contracts passed.'
workflow = YAML.load_file(ARGV[0])
events = workflow['on'] || workflow[true]
inputs = events.fetch('workflow_dispatch').fetch('inputs')
abort 'too many dispatch inputs' unless inputs.length <= 10
abort 'rehearsal input must be an explicit boolean' unless inputs.fetch('rehearsal').fetch('type') == 'boolean' && inputs.fetch('rehearsal').fetch('default') == false
abort 'rehearsal can enter publication' unless jobs.fetch('publish').fetch('if') == "github.event_name != 'workflow_dispatch' || !inputs.rehearsal"
rehearsal = jobs.fetch('rehearsal')
abort 'rehearsal must be explicit and manual' unless rehearsal.fetch('if') == "github.event_name == 'workflow_dispatch' && inputs.rehearsal"
abort 'rehearsal bypasses release gates' unless rehearsal.fetch('needs').sort == %w[macos_installer package validate]
abort 'rehearsal has write permissions' unless rehearsal.fetch('permissions') == {'contents' => 'read'}
rehearsal_steps = rehearsal.fetch('steps')
checkout = rehearsal_steps.find { |step| step.fetch('uses', '').start_with?('actions/checkout@') }
abort 'rehearsal source or credentials are not isolated' unless checkout.fetch('with').fetch('ref') == '${{ github.sha }}' && checkout.fetch('with').fetch('persist-credentials') == false
commands = rehearsal_steps.map { |step| step.fetch('run', '') }.join("\n")
abort 'rehearsal contains publication or build commands' if commands.match?(/gh release|git (push|tag)|\bmake\b/)
rehearsal_steps.each do |step|
  abort 'rehearsal can hide failure' if step['if'] || step['continue-on-error']
  next unless step['uses']
  abort 'unexpected rehearsal action' unless step['uses'].match?(/\Aactions\/(checkout|download-artifact)@/)
end
download = rehearsal_steps.find { |step| step.fetch('uses', '').start_with?('actions/download-artifact@') }
abort 'rehearsal can combine artifact attempts' unless download.fetch('with').fetch('pattern') == 'release-package-*-${{ github.run_id }}-${{ github.run_attempt }}'
abort 'rehearsal omits complete asset verification' unless commands.include?('sh scripts/release_assets.sh rehearsal-assets "$(cat VERSION)" "$GITHUB_SHA" complete')
preflight = jobs.fetch('prerequisites').fetch('steps').find { |step| step['name'] == 'Check archive reuse inputs before validation' }
abort 'rehearsal input checks can be skipped' if preflight['if'] || preflight['continue-on-error']
abort 'rehearsal does not require every producer' unless preflight.fetch('run').include?('for target in VALIDATION LINUX MACOS') && preflight.fetch('run').include?('test "${REHEARSAL:-false}" != true')
puts 'Unpublished rehearsal requires reuse, preserves verification and cannot publish.'
RUBY

ruby - '.github/workflows/http-tool-release.yml' <<'RUBY'
require 'yaml'
yaml = YAML.load_file(ARGV[0])
jobs = yaml.fetch('jobs')
abort 'HTTP default token can write' unless yaml.fetch('permissions') == {'contents'=>'read'}
events = yaml['on'] || yaml[true]
abort 'HTTP workflow has an automatic release trigger' if events.key?('push') || events.key?('release')
abort 'HTTP rehearsal is not the default' unless events.fetch('workflow_dispatch').fetch('inputs').fetch('publish').fetch('default') == false
abort 'HTTP publication can cancel an earlier transaction' unless yaml.fetch('concurrency').fetch('cancel-in-progress') == false
prepare = jobs.fetch('prepare')
abort 'HTTP source publication is not main-only manual work' unless prepare.fetch('if') == "github.event_name == 'workflow_dispatch' && github.ref == 'refs/heads/main'"
accept = jobs.fetch('accept')
abort 'HTTP acceptance does not follow preparation' unless accept.fetch('needs') == 'prepare'
abort 'HTTP platform acceptance incomplete' unless accept.fetch('strategy').fetch('matrix').fetch('runner').sort == %w[macos-15 ubuntu-22.04]
publish = jobs.fetch('publish')
abort 'HTTP publication bypasses acceptance' unless publish.fetch('needs').sort == %w[accept prepare]
abort 'HTTP publication needs explicit opt-in' unless publish.fetch('if') == "github.event_name == 'workflow_dispatch' && github.ref == 'refs/heads/main' && inputs.publish"
abort 'HTTP publisher lacks scoped write access' unless publish.fetch('permissions') == {'contents'=>'write'}
%w[prepare accept publish].each do |name|
  job = jobs.fetch(name)
  abort 'HTTP release can ignore a failure' if job['continue-on-error']
  job.fetch('steps').each do |step|
    abort 'HTTP step can ignore a failure' if step['continue-on-error']
    run = step.fetch('run', '')
    abort 'HTTP release rebuilds core or runs full validation' if run.match?(/\bmake\b|regenerate-seed|release_macos/)
    if step.fetch('uses', '').include?('actions/checkout@')
      abort 'HTTP release checkout is mutable' unless step.fetch('with').fetch('ref') == '${{ github.sha }}'
    end
    if step.fetch('uses', '').include?('artifact@')
      abort 'HTTP artifact is not attempt-bound' unless step.fetch('with').fetch('name') == 'http-source-${{ github.run_id }}-${{ github.run_attempt }}'
    end
  end
end
%w[accept publish].each do |name|
  gate = jobs.fetch(name).fetch('steps').find { |step| step.fetch('run', '').include?('http_tool_release.sh') }
  abort 'HTTP artifact digest is not producer-bound' unless gate.fetch('env').fetch('EXPECTED_DIGEST') == '${{ needs.prepare.outputs.digest }}'
  abort 'HTTP artifact digest gate missing' unless gate.fetch('run').include?('test "${actual%% *}" = "$EXPECTED_DIGEST"')
end
puts 'Independent HTTP publication gates passed.'
RUBY

ruby - ".github/workflows/http-tls.yml" <<'RUBY'
require 'yaml'
workflow = YAML.load_file(ARGV[0])
events = workflow.fetch('on', workflow[true])
abort 'HTTPS reporting needs manual dispatch' unless events.key?('workflow_dispatch')
jobs = workflow.fetch('jobs')
abort 'manual HTTPS reporting enters broad PR routing' unless jobs.fetch('changes').fetch('if') == "github.event_name == 'pull_request'"
focused = jobs.fetch('reporting')
abort 'focused HTTPS reporting must be manual only' unless focused.fetch('if') == "github.event_name == 'workflow_dispatch'"
abort 'HTTPS platforms changed' unless focused.fetch('strategy').fetch('matrix').fetch('os') == %w[ubuntu-22.04 macos-15]
commands = focused.fetch('steps').map { |step| step.fetch('run', '') }.join("\n")
abort 'focused HTTPS checks missing' unless commands.include?('sh tests/http_tls_reporting.sh')
abort 'focused HTTPS project coordinator missing' unless commands.include?('make -j2 native package-tool build/vm/http_fixture')
abort 'focused HTTPS job invokes broad validation' if commands.match?(/make\s+(?:check(?:\s|$)|functional|release-smoke)/)
puts 'Focused HTTPS reporting route passed.'
RUBY

ruby <<'RUBY'
require 'yaml'
workflow = YAML.load_file('.github/workflows/runtime-release.yml')
events = workflow.fetch('on', workflow[true])
abort 'focused release evidence must be called explicitly' unless events.keys == ['workflow_call']
abort 'focused evidence can publish' unless workflow.fetch('permissions') == {'contents'=>'read','actions'=>'read'}
jobs = workflow.fetch('jobs')
abort 'unexpected focused workload' unless jobs.keys.sort == %w[candidate scope]
scope = jobs.fetch('scope')
abort 'scope checkout needs frozen baseline' unless scope.fetch('steps').first.fetch('with').fetch('fetch-depth') == 0
step = scope.fetch('steps').find { |s| s['name'] == 'Verify scoped baseline and component evidence' }
abort 'scope can be skipped' unless step && !step['if'] && !step['continue-on-error']
%w[scripts/runtime_release_scope.sh scripts/runtime_release_evidence.sh tests/runtime_release_scope.sh tests/runtime_release_evidence.sh tests/workflow_yaml.sh].each do |script|
  abort "missing scope contract #{script}" unless step.fetch('run').include?(script)
end
candidate = jobs.fetch('candidate')
abort 'candidate bypasses scope' unless candidate.fetch('needs') == 'scope'
abort 'candidate platforms changed' unless candidate.fetch('strategy').fetch('matrix').fetch('runner') == %w[ubuntu-22.04 macos-15]
step = candidate.fetch('steps').find { |s| s['name'] == 'Verify candidate seed and runtime diagnostics' }
abort 'candidate checks can be skipped' unless step && !step['if'] && !step['continue-on-error'] && step.fetch('run').include?('sh scripts/runtime_release_check.sh')
checks = File.read('scripts/runtime_release_check.sh')
abort 'focused route starts full verification' if checks.match?(/make\s+(check|compiler-check|bootstrap-check)/)
release = YAML.load_file('.github/workflows/release.yml')
input = release.fetch('on',release[true]).fetch('workflow_dispatch').fetch('inputs').fetch('validation_profile')
abort 'profile selection is ambiguous' unless input.fetch('default') == 'complete' && input.fetch('options') == %w[complete runtime-editor-v1]
selector = release.fetch('jobs').fetch('validate').fetch('steps').find { |s| s['id'] == 'validation' }
checkout = release.fetch('jobs').fetch('validate').fetch('steps').find { |s| s['name'] == 'Check out exact release source' }
abort 'consumer cannot compare frozen baseline' unless checkout.fetch('with').fetch('fetch-depth') == 0
abort 'focused evidence is not acquired' unless selector.fetch('run').include?('sh scripts/runtime_release_evidence.sh acquire "$VALIDATION_RUN" "$VALIDATION_ATTEMPT"')
abort 'focused evidence has no distinct result' unless selector.fetch('run').include?('selection=mode=focused')
puts 'Focused runtime release scope, platform and publication-isolation contracts passed.'
RUBY

ruby <<'RUBY'
checks = File.read('scripts/runtime_release_check.sh')
abort 'candidate lost metadata acceptance' unless checks.include?('sh scripts/alpha20_metadata.sh')
abort 'candidate reuses changed product inputs' unless checks.include?('git diff --exit-code "$accepted" HEAD -- src Makefile bootstrap/compiler-v10.bc bootstrap/compiler-v10.bc.sha256')
abort 'candidate lost versioned execution' unless checks.include?('sh tests/runtime_diagnostics.sh') && checks.include?('sh tests/project_stdin.sh')
abort 'accepted seed checks repeated' if checks.include?('make regenerate-seed')
puts 'Alpha.20 metadata, unchanged-product reuse and execution contracts passed.'
RUBY

ruby <<'RUBY'
require 'yaml'
profile = YAML.load_file('.github/workflows/profile.yml')
inputs = profile.fetch('on', profile[true]).fetch('workflow_dispatch').fetch('inputs')
abort 'candidate package route is not opt-in' unless inputs.fetch('candidate_packages')['default'] == false
profile.fetch('jobs').each do |name, job|
  next if name == 'candidate_packages'
  abort "candidate packages start #{name}" unless job.fetch('if').include?('!inputs.candidate_packages')
end
wrapper = profile.fetch('jobs').fetch('candidate_packages')
abort 'wrong candidate workflow' unless wrapper['uses'] == './.github/workflows/candidate-packages.yml'
abort 'candidate packages not explicit' unless wrapper.fetch('if').include?('inputs.candidate_packages &&')
workflow = YAML.load_file('.github/workflows/candidate-packages.yml')
abort 'candidate workflow has automatic triggers' unless workflow.fetch('on', workflow[true]).keys == ['workflow_call']
abort 'candidate workflow has write access' unless workflow['permissions'] == {'contents'=>'read'}
job = workflow.fetch('jobs').fetch('package')
abort 'candidate platforms changed' unless job.fetch('strategy').fetch('matrix')['runner'] == %w[ubuntu-22.04 macos-15]
abort 'candidate uses signing environment' if job.key?('environment')
steps = job.fetch('steps')
check = steps.index { |s| s['run'] == 'sh scripts/candidate_packages.sh' && !s['if'] && !s['continue-on-error'] }
retain = steps.index { |s| s.fetch('uses','').start_with?('actions/upload-artifact@') }
abort 'unchecked candidate artifact retained' unless check && retain && check < retain && !steps[retain]['if']
abort 'candidate retention changed' unless steps[retain].fetch('with')['retention-days'] == 30
text = File.read('.github/workflows/candidate-packages.yml') + File.read('scripts/candidate_packages.sh')
abort 'candidate can publish or sign' if text.match?(/contents: write|secrets\.|release_macos_package|gh release (create|upload)|make check/)
puts 'Unpublished candidate isolation, platform, retention and permission contracts passed.'
RUBY

ruby <<'RUBY'
require 'yaml'
profile = YAML.load_file('.github/workflows/profile.yml')
inputs = profile.fetch('on', profile[true]).fetch('workflow_dispatch').fetch('inputs')
abort 'promotion route not opt-in' unless inputs.fetch('alpha20_promotion')['default'] == false
profile.fetch('jobs').each do |name, job|
  next if name == 'alpha20_promotion'
  abort "promotion starts #{name}" unless job.fetch('if').include?('!inputs.alpha20_promotion')
end
workflow = YAML.load_file('.github/workflows/alpha20-promotion.yml')
abort 'promotion can publish' unless workflow['permissions'] == {'contents'=>'read','actions'=>'read'}
abort 'promotion has automatic triggers' unless workflow.fetch('on',workflow[true]).keys == ['workflow_call']
job = workflow.fetch('jobs').fetch('acceptance')
abort 'promotion uses signing secrets' if job['environment']
abort 'promotion platform coverage changed' unless job.fetch('strategy').fetch('matrix').fetch('include').map{|p|p['target']}.sort == %w[linux-x86_64 macos-arm64]
text = File.read('.github/workflows/alpha20-promotion.yml')
abort 'promotion builds or publishes' if text.match?(/make (check|package|native)|secrets\.|contents: write|gh release/)
%w[tests/alpha20_promotion.sh tests/release_package_acquire.sh tests/runtime_release_evidence.sh].each {|p| abort "missing #{p}" unless text.include?(p)}
release = YAML.load_file('.github/workflows/release.yml')
preflight = release.fetch('jobs').fetch('prerequisites').fetch('steps').find{|s|s['name']=='Check archive reuse inputs before validation'}
%w[52573270382 52592928089 runtime-editor-v1].each {|v| abort "alpha20 fallback guard missing #{v}" unless preflight.fetch('run').include?(v)}
puts 'Alpha.20 read-only promotion, platform and no-fresh-fallback contracts passed.'
RUBY

ruby <<'RUBY'
require 'yaml'
workflow=YAML.load_file('.github/workflows/check.yml')
jobs=workflow.fetch('jobs')
selector=jobs.fetch('changes').fetch('steps').find{|s|s['name']=='Select validation route'}
%w[release/alpha20-promotion sproates/panackelty alpha20_promotion_scope.sh].each {|value| abort "unbounded promotion selector #{value}" unless selector.fetch('run').include?(value)}
%w[package test].each do |name|
  job=jobs.fetch(name)
  abort 'promotion gate has no acceptance dependency' unless job.fetch('needs').include?('alpha20_promotion')
  step=job.fetch('steps').find{|s|s['name']=='Require accepted alpha.20 promotion'}
  abort 'promotion gate does not require success' unless step && step['if']=="needs.changes.outputs.route == 'alpha20-promotion'" && step.fetch('run').include?('test "$PROMOTION_RESULT" = success') && step.fetch('env')['PROMOTION_RESULT']=='${{ needs.alpha20_promotion.result }}'
end
acceptance=jobs.fetch('alpha20_promotion')
abort 'gate checks virtual merge instead of PR head' unless acceptance.fetch('with')['source_sha']=='${{ github.event.pull_request.head.sha }}'
abort 'gate can publish' unless acceptance['permissions']=={'contents'=>'read','actions'=>'read'}
%w[package_build test_run source_policy_tests].each {|name| abort 'broad job loses full-only route' unless jobs.fetch(name).fetch('if').include?("route == 'full'")}
puts 'Alpha.20 PR gates retain required names and require authenticated focused acceptance.'
RUBY

ruby <<'RUBY'
require 'yaml'
{'native-filesystem.yml'=>'filesystem','http-tls.yml'=>'tls','installed-toolchains.yml'=>'installed','http-tool-release.yml'=>'contracts','value-depth.yml'=>'depth','bytecode-fuzz.yml'=>'fuzz'}.each do |file,name|
  job=YAML.load_file('.github/workflows/'+file).fetch('jobs').fetch(name)
  guard=job.fetch('if')
  %w[github.event_name github.base_ref github.head_ref release/alpha20-promotion].each {|part| abort "#{file} can rebuild during promotion" unless guard.include?(part)}
end
puts 'Previously accepted native jobs are excluded only from the bounded main-promotion PR.'
RUBY

ruby - <<'RUBY'
require 'yaml'
%w[.github/workflows/check.yml .github/workflows/nightly-packages.yml].each do |file|
  jobs = YAML.load_file(file).fetch('jobs')
  steps = jobs.values.flat_map { |job| job.fetch('steps', []) }
  installer = steps.find { |s| s['name'] == 'Verify optional installer against the published release' }
  abort "#{file}: installer discovery must share authenticated transport" unless installer && installer['run'] == 'sh scripts/ci_published_transport.sh sh tests/release_installer.sh'
  abort "#{file}: missing job token" unless installer.fetch('env')['GH_TOKEN'] == '${{ github.token }}'
  abort "#{file}: installer failure ignored" if installer['continue-on-error']
end
published = YAML.load_file('.github/workflows/installed-toolchains.yml').fetch('jobs').fetch('published')
run = published.fetch('steps').find { |s| s['name'] == 'Check documented archive and installer journeys' }.fetch('run')
abort 'published workflow bypasses shared transport' unless run.include?('sh scripts/ci_published_transport.sh sh tests/release_installer.sh')
abort 'published workflow duplicates curl wrapper' if run.include?('Authorization: Bearer')
puts 'Published installer discovery uses one transport in manual, integration and nightly jobs.'
RUBY
node --test tests/published_transport.test.cjs
