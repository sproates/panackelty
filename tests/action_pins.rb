require_relative '../scripts/check_action_pins'

class ActionPinsTest
  def assert_equal(expected, actual)
    raise "Expected #{expected.inspect}, got #{actual.inspect}" unless expected == actual
  end
  def assert_empty(value)
    raise 'Expected no external references' unless value.empty?
  end
  def assert_raises(kind)
    begin
      yield
    rescue kind
      return
    end
    raise 'Invalid action configuration was accepted'
  end
  def assert_match(pattern, text)
    raise "Missing #{pattern.inspect}" unless pattern.match?(text)
  end
  def refute_match(pattern, text)
    raise "Unexpected #{pattern.inspect}" if pattern.match?(text)
  end
  def assert_includes(text, expected)
    raise "Missing #{expected}" unless text.include?(expected)
  end
  SHA = 'a' * 40
  def yaml(ref, comment = '# v6')
    "runs:\n  using: composite\n  steps:\n    - uses: #{ref} #{comment}\n"
  end
  def test_full_commit_and_local_actions
    assert_equal 1, ActionPins.references('action.yml', yaml("actions/checkout@#{SHA}")).length
    assert_empty ActionPins.references('action.yml', yaml('./.github/actions/local', ''))
  end
  def test_mutable_short_and_dynamic_references_fail
    ['actions/checkout@v6', 'actions/checkout@main', 'actions/checkout@abcdef0', '${{ inputs.action }}', 'docker://image:latest'].each do |ref|
      assert_raises(RuntimeError) { ActionPins.references('action.yml', yaml(ref)) }
    end
    assert_raises(RuntimeError) { ActionPins.references('action.yml', yaml("actions/checkout@#{SHA}", '')) }
  end
  def test_nested_composite_is_not_missed
    text = "jobs:\n  job:\n    steps:\n      - uses: actions/checkout@#{SHA} # v6\n      - uses: actions/cache/save@v4\n"
    assert_raises(RuntimeError) { ActionPins.references('workflow.yml', text) }
  end
  def test_weekly_grouped_maintenance_is_required
    text = File.read('.github/dependabot.yml')
    dirs = Dir.glob('.github/actions/**/action.{yml,yaml}').map { |p| File.dirname(p) }.uniq
    ActionPins.maintenance(text, dirs)
    [['weekly', 'monthly'], ['target-branch: main', 'target-branch: next'], ['patterns: ["*"]', 'patterns: ["actions/checkout"]'], ['open-pull-requests-limit: 1', 'open-pull-requests-limit: 10']].each do |old, replacement|
      assert_raises(RuntimeError) { ActionPins.maintenance(text.sub(old, replacement), dirs) }
    end
    assert_raises(RuntimeError) { ActionPins.maintenance(text, dirs + ['.github/actions/new']) }
  end
  def test_product_fixture_workflows_use_shared_fail_closed_routing
    %w[http-tls native-filesystem].each do |name|
      text = File.read(".github/workflows/#{name}.yml")
      assert_includes text, 'bash scripts/ci_scope.sh "$CI_BASE_SHA" "$CI_HEAD_SHA"'
      assert_includes text, "needs.changes.result == 'success' && needs.changes.outputs.route == 'full'"
      assert_includes text, 'case "$route" in docs|workflow|maintenance|full) ;; *) exit 1 ;; esac'
      assert_includes text, 'fetch-depth: 0'
    end
  end
  def test_publication_permissions_and_safeguards_remain_separate
    smoke = File.read('.github/workflows/action-pins.yml')
    refute_match(/pages: write|id-token: write|contents: write|actions\/deploy-pages@/, smoke)
    assert_includes smoke, 'contents: read'
    assert_includes smoke, 'fail-on-cache-miss: true'
    recovery = File.read('.github/workflows/website-recovery.yml')
    assert_includes recovery, 'main.commit.sha !== context.sha'
    assert_includes recovery, "pages.cname !== 'panackelty.com'"
    assert_match(/actions\/deploy-pages@[0-9a-f]{40}/, recovery)
    release = File.read('.github/workflows/release.yml')
    assert_includes release, 'needs: [validate, package, macos_installer]'
    assert_includes release, 'sh scripts/release_request.sh'
  end
  def test_artifact_reads_have_one_retry_and_fail_on_exhaustion
    steps = Psych.safe_load(File.read('.github/workflows/action-pins.yml')).fetch('jobs').fetch('smoke').fetch('steps')
    %w[named pattern].each do |version|
      first = steps.find { |step| step['id'] == "download_#{version}" }
      retry_step = steps.find { |step| step['id'] == "retry_download_#{version}" }
      assert_equal true, first.fetch('continue-on-error')
      assert_equal false, !!retry_step['continue-on-error']
      assert_equal "steps.download_#{version}.outcome == 'failure'", retry_step.fetch('if')
      assert_equal first.fetch('uses'), retry_step.fetch('uses')
      assert_equal first.fetch('with'), retry_step.fetch('with')
      selector = version == 'named' ? 'name' : 'pattern'
      assert_includes first.fetch('with').fetch(selector), "pins-#{version}-${{ matrix.runner }}"
      assert_equal true, first.fetch('with').fetch('merge-multiple') if version == 'pattern'
      reads = steps.select { |step| step.fetch('uses', '').start_with?('actions/download-artifact@') && step.fetch('with')[selector] == first.fetch('with').fetch(selector) }
      assert_equal 2, reads.length
      wait = steps[steps.index(retry_step) - 1]
      assert_equal retry_step.fetch('if'), wait.fetch('if')
      assert_equal 'sleep 3', wait.fetch('run')
      raise 'retry precedes initial read' unless steps.index(first) < steps.index(wait)
    end
    verify = steps.find { |step| step['name'] == 'Verify exact restored bytes' }
    assert_equal false, !!verify['continue-on-error']
    assert_equal nil, verify['if']
    assert_includes verify.fetch('run'), 'cmp pin-payload/expected.txt downloaded-named/expected.txt'
    assert_includes verify.fetch('run'), 'cmp pin-payload/expected.txt downloaded-pattern/expected.txt'
    assert_includes verify.fetch('run'), 'cmp pin-payload/second.txt downloaded-pattern/second.txt'
    raise 'verification precedes retry' unless steps.index(verify) > steps.index(steps.find { |step| step['id'] == 'retry_download_pattern' })
  end
end

tests = ActionPinsTest.new
ActionPinsTest.instance_methods(false).grep(/^test_/).sort.each { |name| tests.public_send(name) }
puts 'Action pin, composite, maintenance and publication-boundary mutations passed.'
