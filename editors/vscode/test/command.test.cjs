const { test } = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');

test('command gates execution and invalidates only actual editor changes', async () => {
  let command, runs = 0, cleared = 0;
  const events = {};
  const disposable = { dispose() {} };
  const uri = { scheme: 'file', fsPath: '/project/src/main.panack' };
  const folder = { uri: { scheme: 'file', fsPath: '/project' } };
  const workspace = {
    isTrusted: true, textDocuments: [], workspaceFolders: [folder],
    getWorkspaceFolder: () => folder,
    getConfiguration: () => ({ get: () => '/installed/panack' })
  };
  for (const name of ['ChangeTextDocument', 'SaveTextDocument', 'DeleteFiles', 'RenameFiles']) {
    workspace['onDid' + name] = callback => { events[name] = callback; return disposable; };
  }
  const vscode = {
    workspace,
    languages: { createDiagnosticCollection: () => ({ ...disposable, clear() { cleared++; }, set() {} }) },
    window: {
      activeTextEditor: { document: { uri } },
      createOutputChannel: () => ({ ...disposable, clear() {}, append() {}, appendLine() {}, show() {} }),
      showWarningMessage() {}, showInformationMessage() {}, showErrorMessage(message) { throw new Error(message); },
      withProgress: (_, callback) => callback({}, { onCancellationRequested: () => disposable })
    },
    ProgressLocation: { Notification: 1 },
    commands: { registerCommand: (_, callback) => { command = callback; return disposable; } }
  };
  const helpers = { ...require('../src/check.cjs'), findProject: async () => '/project/panack.json', runCheck: async () => { runs++; return { code: 0, output: '' }; } };
  const exports = {};
  vm.runInNewContext(fs.readFileSync(path.join(__dirname, '../src/extension.cjs'), 'utf8'), {
    exports, process: { platform: 'linux' }, AbortController,
    require: name => name === './runtime-command.cjs' ? { registerRuntime() {} } : name === 'vscode' ? vscode : name === './check.cjs' ? helpers : require(name)
  });
  exports.activate({ subscriptions: [] });
  await command();
  assert.equal(runs, 1);
  const before = cleared;
  events.ChangeTextDocument({ document: { uri }, contentChanges: [] });
  assert.equal(cleared, before, 'metadata-only events must not discard diagnostics');
  events.ChangeTextDocument({ document: { uri }, contentChanges: [{ text: 'changed' }] });
  assert.equal(cleared, before + 1);
  events.SaveTextDocument({ uri });
  assert.equal(cleared, before + 2);
  workspace.isTrusted = false;
  await command();
  workspace.isTrusted = true;
  workspace.textDocuments = [{ isDirty: true, uri }];
  await command();
  workspace.textDocuments = [];
  folder.uri.scheme = 'virtual';
  await command();
  assert.equal(runs, 1, 'untrusted, dirty or virtual workspaces must not execute a compiler');
});
