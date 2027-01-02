# Offline documentation contract, alongside the existing Ruby workflow checks.
require 'yaml'

module ReleasePolicy
  def self.table(text, heading)
    lines = text.lines
    starts = lines.each_index.select { |i| lines[i].match?(/^\|\s*#{Regexp.escape(heading)}\s*\|/) }
    raise "expected one #{heading} table" unless starts.length == 1
    rows = []
    lines.drop(starts.first + 1).each do |line|
      break unless line.start_with?('|')
      cells = line.strip.split('|', -1)[1...-1].map(&:strip)
      next if cells.all? { |cell| cell.match?(/\A:?-+:?\z/) }
      raise "invalid #{heading} row" unless cells.length == 2 && cells.none?(&:empty?)
      rows << cells
    end
    raise "empty or duplicate #{heading} rows" if rows.empty? || rows.map(&:first).uniq.length != rows.length
    rows.to_h
  end

  def self.gate_modes(workflow, job, variable)
    steps = workflow.fetch('jobs').fetch(job).fetch('steps')
    gates = steps.map do |step|
      step.fetch('run', '').match(/case\s+"\$#{variable}"\s+in\s+([a-z|]+)\)/)&.captures&.first
    end
    gates = gates.compact
    raise "cannot read #{variable} gate" unless gates.length == 1
    gates.first.split('|').sort
  end

  def self.check(root)
    policy = File.read(File.join(root, 'docs/releases/RELEASE_POLICY.md'))
    installer = File.read(File.join(root, 'scripts/install.sh'))
    defaults = installer.scan(/^version=([^\s]+)$/).flatten
    raise 'expected one explicit installer default' unless defaults.length == 1
    coordinates = table(policy, 'Coordinate')
    raise 'policy installer default differs from scripts/install.sh' unless coordinates['Installer default'] == "`#{defaults.first}`"
    link = coordinates.fetch('Acceptance record').match(/\A\[[^\]]+\]\(([A-Za-z0-9_-]+\.md)\)\z/)
    raise 'invalid or missing acceptance link' unless link && File.file?(File.join(root, 'docs/releases', link[1]))

    acceptance = File.read(File.join(root, 'docs/releases', link[1]))
    versions = acceptance.scan(/^Published native version: `([^`]+)`\.$/).flatten
    raise 'acceptance record native version differs from installer default' unless versions == defaults

    workflow = YAML.load_file(File.join(root, '.github/workflows/release.yml'))
    { 'Validation mode' => ['validate', 'VALIDATION_MODE'],
      'Native package mode' => ['package', 'PACKAGE_MODE'] }.each do |heading, (job, variable)|
      documented = table(policy, heading).keys
      actual = gate_modes(workflow, job, variable).map { |mode| "`#{mode}`" }
      raise "#{heading} differs from release workflow gate" unless documented.sort == actual
    end
    events = workflow.fetch('on', workflow[true])
    profile = events.fetch('workflow_dispatch').fetch('inputs').fetch('validation_profile')
    documented = table(policy, 'Validation profile').keys
    actual = profile.fetch('options').map { |name| "`#{name}`" }
    raise 'Validation profile differs from release workflow inputs' unless documented.sort == actual.sort
    raise 'undocumented default validation profile' unless documented.include?("`#{profile.fetch('default')}`")
    true
  end
end

if $PROGRAM_NAME == __FILE__
  begin
    ReleasePolicy.check(File.expand_path('..', __dir__))
    puts 'Release policy published default and workflow routes agree.'
  rescue StandardError => error
    warn "release policy: #{error.message}"
    exit 1
  end
end
