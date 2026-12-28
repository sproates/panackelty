// Local lifecycle fixture only: never publishes or changes the real manifest.
const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const { spawnSync } = require('node:child_process');
const root = path.resolve(__dirname, '..');
const temporary = fs.mkdtempSync(path.join(os.tmpdir(), 'panackelty-vsix-release-'));
function run(command, args, options = {}) {
  const result = spawnSync(command, args, { stdio: 'inherit', ...options });
  if (result.status !== 0) throw new Error(`Release fixture failed: ${result.error || result.status}`);
}
try {
  const manifest = JSON.parse(fs.readFileSync(path.join(root, 'package.json')));
  const fixture = path.join(temporary, 'older');
  fs.mkdirSync(fixture);
  // Build a deliberately different, unpublished older version of the same ID.
  manifest.version = '0.0.0';
  manifest.description = 'Synthetic update-test fixture; never publish.';
  delete manifest.devDependencies;
  delete manifest.overrides;
  delete manifest.scripts;
  delete manifest.main;
  delete manifest.contributes.commands;
  delete manifest.contributes.configuration;
  fs.writeFileSync(path.join(fixture, 'package.json'), JSON.stringify(manifest));
  fs.writeFileSync(path.join(fixture, 'README.md'), '# Synthetic update-test fixture\nNever publish.\n');
  fs.copyFileSync(path.join(root, 'LICENSE'), path.join(fixture, 'LICENSE'));
  fs.writeFileSync(path.join(fixture, 'language-configuration.json'), '{}');
  fs.mkdirSync(path.join(fixture, 'syntaxes'));
  fs.writeFileSync(path.join(fixture, 'syntaxes/panackelty.tmLanguage.json'), JSON.stringify({ scopeName: 'source.panackelty', patterns: [] }));
  const vsix = path.join(temporary, 'synthetic-0.0.0.vsix');
  run(process.execPath, [path.join(root, 'node_modules/@vscode/vsce/vsce'), 'package', '--no-dependencies', '--out', vsix], { cwd: fixture });
  run(process.execPath, [path.join(__dirname, 'run-editor.cjs')], { env: { ...process.env, PANACKELTY_EDITOR_UPGRADE_FIXTURE: vsix } });
} finally {
  fs.rmSync(temporary, { recursive: true, force: true });
}
