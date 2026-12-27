const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { spawnSync } = require('node:child_process');
const { runTests, downloadAndUnzipVSCode, resolveCliArgsFromVSCodeExecutablePath } = require('@vscode/test-electron');

async function main() {
  const root = path.resolve(__dirname, '..');
  const vsix = path.join(root, 'panackelty-0.1.0.vsix');
  if (!fs.existsSync(vsix)) throw new Error('Run npm run package first.');
  const temporary = fs.mkdtempSync(path.join(os.tmpdir(), 'panackelty-editor-'));
  try {
    const workspace = path.join(temporary, 'workspace');
    const userSettings = path.join(temporary, 'user', 'User');
    fs.mkdirSync(workspace);
    fs.mkdirSync(userSettings, { recursive: true });
    fs.writeFileSync(path.join(userSettings, 'settings.json'), JSON.stringify({
      'workbench.startupEditor': 'none',
      'chat.disableAIFeatures': true,
      'extensions.ignoreRecommendations': true,
      'workbench.editor.enablePreview': false
    }));
    const executable = process.env.VSCODE_EXECUTABLE_PATH || await downloadAndUnzipVSCode({ version: process.env.VSCODE_TEST_VERSION || '1.96.4', cachePath: path.resolve(root, '../../build/vscode-test') });
    const isolation = ['--user-data-dir', path.join(temporary, 'user'), '--extensions-dir', path.join(temporary, 'extensions')];
    const [cli, ...args] = resolveCliArgsFromVSCodeExecutablePath(executable);
    const installed = spawnSync(cli, [...args, ...isolation, '--install-extension', vsix, '--force'], { encoding: 'utf8' });
    if (installed.status !== 0) throw new Error(`VSIX installation failed: ${installed.error || installed.stdout + installed.stderr}`);
    console.log(installed.stdout);
    await runTests({
      vscodeExecutablePath: executable,
      extensionDevelopmentPath: path.join(__dirname, 'host'),
      extensionTestsPath: path.join(__dirname, 'editor.cjs'),
      extensionTestsEnv: { PANACKELTY_EDITOR_TEST_ROOT: workspace },
      launchArgs: [workspace, ...isolation, '--skip-welcome', '--skip-release-notes', '--disable-workspace-trust', '--disable-gpu']
    });
  } finally {
    fs.rmSync(temporary, { recursive: true, force: true });
  }
}
main().catch(error => { console.error(error); process.exitCode = 1; });
