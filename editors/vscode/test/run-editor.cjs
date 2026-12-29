const fs = require('node:fs');
const assert = require('node:assert/strict');
const os = require('node:os');
const path = require('node:path');
const { spawnSync } = require('node:child_process');
const { runTests, downloadAndUnzipVSCode, resolveCliArgsFromVSCodeExecutablePath } = require('@vscode/test-electron');

async function main() {
  const root = path.resolve(__dirname, '..');
  const manifest = JSON.parse(fs.readFileSync(path.join(root, 'package.json')));
  const vsix = path.join(root, manifest.name + '-' + manifest.version + '.vsix');
  const installSource = process.env.PANACKELTY_EDITOR_INSTALL_SOURCE || vsix;
  if (!process.env.PANACKELTY_EDITOR_INSTALL_SOURCE && !fs.existsSync(vsix)) throw new Error('Run npm run package first.');
  const temporary = fs.mkdtempSync(path.join(os.tmpdir(), 'panackelty-editor-'));
  try {
    const workspace = path.join(temporary, 'workspace');
    const userSettings = path.join(temporary, 'user', 'User');
    fs.mkdirSync(workspace);
    const compiler = path.join(temporary, 'fake compiler');
    fs.writeFileSync(compiler, '#!' + process.execPath + '\n' + `
const fs = require('node:fs'), path = require('node:path');
if (process.argv[2] === '--help') { console.log('panack run --source-errors SOURCE'); process.exit(0); }
if (process.argv[2] === 'run') {
 const root = path.dirname(process.argv[5]);
 process.on('SIGINT', () => { fs.writeFileSync(path.join(root,'runtime-cancelled'),'SIGINT'); process.exit(130); });
 process.stdin.once('data', data => {
  fs.writeFileSync(path.join(root,'runtime-input'),data.toString());
  console.error('error: VM trap: index is out of bounds');
  console.error('location: project/main.panack:1:1');
  process.exit(1);
 });
 fs.writeFileSync(path.join(root,'runtime-ready'), JSON.stringify(process.argv.slice(2)));
 return;
}
if (process.argv[2] !== 'check' || process.argv[3] !== '--project') process.exit(9);
const root = path.dirname(process.argv[4]);
const file = path.join(root, 'src', 'main.panack');
const source = fs.readFileSync(file, 'utf8');
if (source.includes('missing')) {
 const column = Array.from(source.slice(0, source.indexOf('missing'))).length + 1;
 console.error('error: ' + file + ':1:' + column + ': unknown name missing');
 console.error(path.join(root, 'src', 'imported.panack') + ':1:1: imported error');
 process.exitCode = 1;
}
`, {mode: 0o700});
    fs.mkdirSync(userSettings, { recursive: true });
    fs.writeFileSync(path.join(userSettings, 'settings.json'), JSON.stringify({
      'workbench.startupEditor': 'none',
      'panackelty.compilerPath': compiler,
      'chat.disableAIFeatures': true,
      'extensions.ignoreRecommendations': true,
      'workbench.editor.enablePreview': false,
      '[panackelty]': { 'editor.tabSize': 4 }
    }));
    const executable = process.env.VSCODE_EXECUTABLE_PATH || await downloadAndUnzipVSCode({ version: process.env.VSCODE_TEST_VERSION || '1.96.4', cachePath: path.resolve(root, '../../build/vscode-test') });
    const isolation = ['--user-data-dir', path.join(temporary, 'user'), '--extensions-dir', path.join(temporary, 'extensions')];
    const [cliPath, ...args] = resolveCliArgsFromVSCodeExecutablePath(executable);
    function cli(...command) {
      const result = spawnSync(cliPath, [...args, ...isolation, ...command], { encoding: 'utf8' });
      if (result.status !== 0) throw new Error(result.error || result.stdout + result.stderr);
      return result.stdout;
    }
    const identity = manifest.publisher + '.' + manifest.name;
    function expectVersion(version) {
      const lines = cli('--list-extensions', '--show-versions').split(/\r?\n/).filter(line => line.startsWith(identity + '@'));
      assert.deepEqual(lines, version ? [identity + '@' + version] : []);
      const settings = JSON.parse(fs.readFileSync(path.join(userSettings, 'settings.json')));
      assert.equal(settings['[panackelty]']['editor.tabSize'], 4, 'installation changed user preference');
    }
    console.log(cli('--install-extension', installSource));
    expectVersion(manifest.version);
    if (process.env.PANACKELTY_EDITOR_UPGRADE_FIXTURE) {
      cli('--uninstall-extension', identity);
      expectVersion(null);
      cli('--install-extension', process.env.PANACKELTY_EDITOR_UPGRADE_FIXTURE);
      expectVersion(process.env.PANACKELTY_EDITOR_UPGRADE_VERSION || '0.0.0');
      cli('--install-extension', installSource);
      expectVersion(manifest.version);
    }
    await runTests({
      vscodeExecutablePath: executable,
      extensionDevelopmentPath: path.join(__dirname, 'host'),
      extensionTestsPath: path.join(__dirname, 'editor.cjs'),
      extensionTestsEnv: { PANACKELTY_EDITOR_TEST_ROOT: workspace, PANACKELTY_EDITOR_EXPECT_VERSION: manifest.version, PANACKELTY_EDITOR_SOURCE_ROOT: root },
      launchArgs: [workspace, ...isolation, '--skip-welcome', '--skip-release-notes', '--disable-workspace-trust', '--disable-gpu']
    });
    expectVersion(manifest.version);
    if (process.env.PANACKELTY_EDITOR_UPGRADE_FIXTURE) {
      cli('--install-extension', installSource, '--force');
      expectVersion(manifest.version);
      cli('--uninstall-extension', identity);
      expectVersion(null);
      console.log('VSIX lifecycle: fresh install, selected previous-version upgrade, reinstall, preference preservation and uninstall passed.');
    }
  } finally {
    fs.rmSync(temporary, { recursive: true, force: true });
  }
}
main().catch(error => { console.error(error); process.exitCode = 1; });
