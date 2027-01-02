# Mutation controls for the offline policy check; no builds, network or releases.
require 'tmpdir'
require 'fileutils'
require_relative '../scripts/check_release_policy'

root = File.expand_path('..', __dir__)
files = %w[docs/releases/RELEASE_POLICY.md scripts/install.sh .github/workflows/release.yml]
policy_path = files.first
workflow_path = files.last
baseline = files.to_h { |path| [path, File.read(File.join(root, path))] }
acceptance = ReleasePolicy.table(baseline[policy_path], 'Coordinate').fetch('Acceptance record')[/\(([^)]+)\)/, 1]
baseline["docs/releases/#{acceptance}"] = File.read(File.join(root, 'docs/releases', acceptance))
count = 0
Dir.mktmpdir('panack-release-policy-') do |fixture|
  reset = lambda do
    baseline.each do |path, content|
      FileUtils.mkdir_p(File.dirname(File.join(fixture, path)))
      File.write(File.join(fixture, path), content)
    end
  end
  test = lambda do |name, expected, changes|
    reset.call
    changes.each { |path, content| File.write(File.join(fixture, path), content) }
    begin
      ReleasePolicy.check(fixture)
      raise "accepted #{name}" if expected
    rescue StandardError => error
      raise unless expected && error.message.include?(expected)
    end
    count += 1
    puts "PASS release policy: #{name}"
  end
  policy = baseline[policy_path]
  workflow = baseline[workflow_path]
  test.call('current checked-in policy', nil, {})
  test.call('development version can advance', nil, {'VERSION' => "9.9.9-beta.1\n"})
  test.call('stale policy default', 'policy installer default differs', {policy_path => policy.sub(/\| Installer default \| `[^`]+`/, '| Installer default | `0.0.0-alpha.1`')})
  test.call('installer promotion requires policy update', 'policy installer default differs', {'scripts/install.sh' => baseline['scripts/install.sh'].sub(/^version=.+$/, 'version=9.9.9-beta.1')})
  test.call('missing acceptance record', 'invalid or missing acceptance link', {policy_path => policy.sub(acceptance, 'MISSING_ACCEPTANCE.md')})
  record_path = "docs/releases/#{acceptance}"
  test.call('stale acceptance identity', 'acceptance record native version differs', {record_path => baseline[record_path].sub(/^Published native version:.*$/, 'Published native version: `0.0.0-alpha.1`.')})
  test.call('missing acceptance identity', 'acceptance record native version differs', {record_path => baseline[record_path].sub(/^Published native version:.*$/, '')})
  promoted = '9.9.9-beta.1'
  old_version = baseline['scripts/install.sh'][/^version=([^\s]+)$/, 1]
  test.call('coherent future promotion', nil, {policy_path => policy.sub("| Installer default | `#{old_version}`", "| Installer default | `#{promoted}`"), 'scripts/install.sh' => baseline['scripts/install.sh'].sub(/^version=.+$/, "version=#{promoted}"), record_path => baseline[record_path].sub(/^Published native version:.*$/, "Published native version: `#{promoted}`.")})
  test.call('full-only documentation', 'Validation mode differs', {policy_path => policy.lines.reject { |line| line.start_with?('| `reused`', '| `focused`') }.join})
  test.call('changed validation gate', 'Validation mode differs', {workflow_path => workflow.sub('fresh|reused|focused)', 'fresh|reused)')})
  test.call('changed package gate', 'Native package mode differs', {workflow_path => workflow.sub('case "$PACKAGE_MODE" in fresh|reused)', 'case "$PACKAGE_MODE" in fresh)')})
  test.call('changed profile', 'Validation profile differs', {workflow_path => workflow.sub('options: [complete, runtime-editor-v1]', 'options: [complete, runtime-editor-v2]')})
  test.call('missing mode table', 'expected one Validation mode table', {policy_path => policy.sub('| Validation mode |', '| Historical mode |')})
  row = policy.lines.find { |line| line.start_with?('| `focused`') }
  test.call('duplicate mode row', 'duplicate Validation mode rows', {policy_path => policy.sub(row, row + row)})
  test.call('unreadable gate fails closed', 'cannot read VALIDATION_MODE gate', {workflow_path => workflow.sub('case "$VALIDATION_MODE"', 'case "$CHANGED_MODE"')})
end
puts "#{count} release-policy contracts passed."
