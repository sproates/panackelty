# Offline guard for direct action references. Upstream identity is reviewed when
# accepting a dependency update; this check never gives a moved tag authority.
require 'psych'

module ActionPins
  def self.references(path, text)
    root = Psych.parse(text)&.root
    raise "#{path}: empty YAML" unless root
    entries = []
    visit = lambda do |node|
      if node.is_a?(Psych::Nodes::Mapping)
        node.children.each_slice(2) do |key, value|
          if key.is_a?(Psych::Nodes::Scalar) && key.value == 'uses'
            raise "#{path}: uses must be a scalar" unless value.is_a?(Psych::Nodes::Scalar)
            reference = value.value
            unless reference.start_with?('./')
              unless reference.match?(%r{\A[A-Za-z0-9_.-]+/[A-Za-z0-9_./-]+@[0-9a-f]{40}\z})
                raise "#{path}: external action must use a full commit SHA: #{reference}"
              end
              line = text.lines[value.start_line]
              raise "#{path}: missing readable version comment" unless line.match?(/#\s+v\d+(?:\.\d+)*(?:\s|$)/)
              entries << [path, value.start_line + 1, reference]
            end
          end
          visit.call(value)
        end
      elsif node.respond_to?(:children) && node.children
        node.children.each { |child| visit.call(child) }
      end
    end
    visit.call(root)
    entries
  end

  def self.maintenance(text, action_dirs)
    data = Psych.safe_load(text, aliases: false)
    raise 'Dependabot version must be 2' unless data['version'] == 2
    updates = data.fetch('updates')
    raise 'Expected one grouped Actions update configuration' unless updates.length == 1
    entry = updates.first
    raise 'Expected GitHub Actions ecosystem' unless entry['package-ecosystem'] == 'github-actions'
    raise 'Workflow updates must target main' unless entry['target-branch'] == 'main'
    raise 'Expected weekly updates' unless entry.dig('schedule', 'interval') == 'weekly'
    raise 'Expected bounded update PRs' unless entry['open-pull-requests-limit'] == 1
    raise 'Expected one group covering all actions' unless entry.dig('groups', 'github-actions', 'patterns') == ['*']
    expected = (['/'] + action_dirs.map { |dir| '/' + dir }).sort
    raise 'Dependabot omits workflow/composite directories' unless entry.fetch('directories').sort == expected
    raise 'Unexpected registry credentials' if data.key?('registries') || entry.key?('registries')
  end

  def self.check(root = '.')
    workflows = Dir.glob(File.join(root, '.github/workflows/*.{yml,yaml}')).sort
    actions = Dir.glob(File.join(root, '.github/actions/**/action.{yml,yaml}')).sort
    raise 'No workflows found' if workflows.empty?
    refs = (workflows + actions).flat_map { |path| references(path, File.read(path)) }
    dirs = actions.map { |p| File.dirname(p).delete_prefix(root + '/') }.uniq
    maintenance(File.read(File.join(root, '.github/dependabot.yml')), dirs)
    puts "Verified #{refs.length} SHA-pinned references across #{workflows.length} workflows and #{actions.length} local actions."
    refs.map { |_, _, reference| reference }.uniq.sort.each { |reference| puts "  #{reference}" }
    refs
  end
end

ActionPins.check(ARGV.fetch(0, '.')) if $PROGRAM_NAME == __FILE__
