'use strict';

const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {execFileSync} = require('node:child_process');
const {validateManifest} = require('../../scripts/source_coverage_manifest.cjs');
const {writeReport} = require('../../scripts/source_coverage.cjs');

test('the reviewed manifest accounts for every tracked production source', () => {
  const manifest = JSON.parse(fs.readFileSync('tests/source_coverage/manifest.json', 'utf8'));
  const tracked = execFileSync('git', ['ls-files', 'src', 'packages/html/src'], {encoding: 'utf8'}).trim().split('\n').filter(p => p.endsWith('.panack')).sort();
  const inventory = JSON.parse(fs.readFileSync('docs/STDLIB_COVERAGE_INVENTORY.json', 'utf8'));
  assert.deepEqual(inventory.modules.map(entry => entry.path).sort(),
    tracked.filter(file => file.startsWith('src/stdlib/')), 'Stdlib inventory differs from tracked modules');
  assert.deepEqual(validateManifest(manifest, tracked).unmeasured.map(entry => entry.path), [
    'src/stdlib/internal/crawl/async.panack',
    'src/stdlib/internal/worker/async.panack',
    'src/stdlib/internal/worker/typed.panack',
    'src/stdlib/runtime/bytecode.panack',
    'src/packages/command_diagnostic.panack',
    'src/packages/diagnostic.panack',
    'src/packages/input_diagnostic.panack',
    'src/packages/git_acquisition.panack',
    'src/packages/git_cache.panack',
    'src/packages/git_refs.panack',
    'src/packages/git_inventory.panack',
    'src/packages/git_links.panack',
    'src/packages/git_process.panack',
    'src/packages/git_snapshot.panack',
    'src/compiler/owned_intrinsics.panack',
    'src/packages/main.panack',
    'src/packages/project_graph.panack',
    'src/project_model/package_manifest.panack',
    'src/project_model/package_project.panack',
    'src/project_model/resolved_project.panack',
    'src/project_model/utf8.panack',
    'src/packages/manifest.panack',
    'src/packages/remote_archive.panack',
    'src/packages/acquisition.panack',
    'src/packages/archive.panack',
    'src/packages/case_fold.panack',
    'src/packages/local_lock.panack',
    'src/packages/lock.panack',
    'src/packages/selective_update.panack',
    'src/packages/sha256.panack',
    'src/packages/tar_header.panack',
    'src/packages/tar_stream.panack',
    'src/packages/tree_digest.panack',
    'packages/html/src/comment.panack',
    'packages/html/src/comment_test.panack',
    'packages/html/src/document.panack',
    'packages/html/src/document_test.panack',
    'packages/html/src/diagnostics.panack',
    'packages/html/src/entities.panack',
    'packages/html/src/html.panack',
    'packages/html/src/query.panack',
    'packages/html/src/references.panack',
    'packages/html/src/selector_names.panack',
    'packages/html/src/text_edits.panack',
    'packages/html/src/topology.panack',
    'packages/html/src/topology_slots.panack',
    'packages/html/src/tools/entity_data.panack',
    'src/stdlib/json.panack',
    'src/packages/application_metadata.panack',
    'src/packages/applications.panack',
    'src/packages/toolchain_versions.panack',
    'src/packages/http_release.panack',
    'src/packages/application_sources.panack',
    'src/packages/project_init.panack',
    'src/packages/project_commands.panack',
    'src/packages/project_transaction.panack',
    'src/packages/project_guard.panack',
  ]);
});

test('HTML and text reports visibly identify unmeasured production sources', t => {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'source-report-'));
  const output = path.join(root, 'report');
  t.after(() => fs.rmSync(root, {recursive: true, force: true}));
  const report = {
    commit: 'a'.repeat(40), generatedAt: '2026-10-14T00:00:00Z',
    manifest: {unmeasured: [{path: 'src/project_model/package_manifest.panack', reason: 'not in corpus'}]},
    components: {}, files: []
  };
  writeReport(output, report);
  assert.match(fs.readFileSync(path.join(output, 'html/index.html'), 'utf8'), /src\/project_model\/package_manifest\.panack/);
  assert.match(fs.readFileSync(path.join(output, 'summary.txt'), 'utf8'), /excluded from denominators/);
  assert.match(fs.readFileSync(path.join(output, 'summary.txt'), 'utf8'), /not in corpus/);
});

test('manifest rejects missing, duplicate, overlapping, and unexplained paths', () => {
  const manifest = {schema: 1, eligible: ['src/compiler/a.panack'], unmeasured: [{path: 'src/compiler/b.panack', reason: 'out of scope'}]};
  assert.doesNotThrow(() => validateManifest(manifest, ['src/compiler/a.panack', 'src/compiler/b.panack']));
  for (const invalid of [
    {...manifest, unmeasured: []},
    {...manifest, eligible: [...manifest.eligible, 'src/compiler/a.panack']},
    {...manifest, unmeasured: [{path: manifest.eligible[0], reason: 'overlap'}]},
    {...manifest, unmeasured: [{path: 'src/compiler/b.panack', reason: ' '}]}
  ]) assert.throws(() => validateManifest(invalid, ['src/compiler/a.panack', 'src/compiler/b.panack']));
});

test('HTML sources are accounted for without claiming collection support', () => {
  const file = 'packages/html/src/comment.panack';
  const manifest = {schema: 1, eligible: [], unmeasured: [{path: file, reason: 'Assertions run outside collection'}]};
  assert.doesNotThrow(() => validateManifest(manifest, [file]));
  assert.throws(() => validateManifest({...manifest, eligible: [file], unmeasured: []}, [file]), /Invalid measured/);
});
