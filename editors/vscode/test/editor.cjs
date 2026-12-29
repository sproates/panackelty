const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vscode = require('vscode');

async function open(text) {
  const file = path.join(process.env.PANACKELTY_EDITOR_TEST_ROOT, `example-${sequence++}.panack`);
  fs.writeFileSync(file, text);
  const document = await vscode.workspace.openTextDocument(file);
  assert.equal(document.languageId, 'panackelty');
  const editor = await vscode.window.showTextDocument(document);
  editor.options = { insertSpaces: true, tabSize: 2 };
  await vscode.commands.executeCommand('workbench.action.focusActiveEditorGroup');
  return editor;
}
let sequence = 0;
async function change(command, args) {
  const document = vscode.window.activeTextEditor.document;
  let subscription;
  let timer;
  const changed = new Promise((resolve, reject) => {
    subscription = vscode.workspace.onDidChangeTextDocument(event => {
      if (event.document === document && event.contentChanges.length) resolve();
    });
    timer = setTimeout(() => reject(new Error('No document change for ' + command)), 5000);
  });
  try {
    await vscode.commands.executeCommand(command, args);
    await changed;
  } finally { clearTimeout(timer); subscription.dispose(); }
}
async function type(text) { await change('type', { text }); }
exports.run = async () => {
  const extension = vscode.extensions.getExtension('sproates.panackelty');
  assert(extension, 'packaged extension was not discovered');
  assert.equal(extension.packageJSON.version, process.env.PANACKELTY_EDITOR_EXPECT_VERSION);
  for (const file of ['language-configuration.json', 'syntaxes/panackelty.tmLanguage.json', 'src/extension.cjs', 'src/check.cjs', 'src/runtime.cjs', 'src/runtime-command.cjs']) {
    assert.deepEqual(fs.readFileSync(path.join(extension.extensionPath, file)), fs.readFileSync(path.join(process.env.PANACKELTY_EDITOR_SOURCE_ROOT, file)), 'installed payload differs: ' + file);
  }
  assert.equal(vscode.workspace.getConfiguration('editor', { languageId: 'panackelty' }).get('tabSize'), 4, 'user indentation preference lost');
  assert.equal(extension.packageJSON.main, './src/extension.cjs');
  assert(!extension.extensionPath.includes('/editors/vscode'), 'test must use the installed VSIX');
  assert(!fs.existsSync(path.join(extension.extensionPath, 'node_modules')));
  assert(!fs.existsSync(path.join(extension.extensionPath, 'test')));
  const editor = await open('value = 1');
  editor.selection = new vscode.Selection(0, 0, 0, 0);
  await change('editor.action.commentLine');
  assert.equal(editor.document.getText(), '// value = 1');
  await change('editor.action.commentLine');
  assert.equal(editor.document.getText(), 'value = 1');
  for (const [start, end] of [['(', ')'], ['[', ']'], ['{', '}'], ['"', '"']]) {
    const paired = await open('');
    await type(start);
    assert.equal(paired.document.getText(), start + end, `pair ${start}`);
  }
  const comment = await open('// comment ');
  comment.selection = new vscode.Selection(0, 11, 0, 11);
  await type('(');
  assert.equal(comment.document.getText(), '// comment (');
  for (const source of ['message = "text"', 'message = "${"text"}"']) {
    const quoted = await open(source);
    const cursor = source.indexOf('text') + 4;
    quoted.selection = new vscode.Selection(0, cursor, 0, cursor);
    await type('(');
    assert.equal(quoted.document.getText(), source.slice(0, cursor) + '(' + source.slice(cursor));
  }
  const outdented = await open('main(): Void {\n  value = 1\n  ');
  outdented.selection = new vscode.Selection(2, 2, 2, 2);
  await type('}');
  assert.equal(outdented.document.lineAt(2).text, '}');
  const indented = await open('main(): Void {}');
  indented.selection = new vscode.Selection(0, 14, 0, 14);
  await type('\n');
  assert.equal(indented.document.getText(), 'main(): Void {\n  \n}');
  const interpolation = await open('message = "${}"');
  interpolation.selection = new vscode.Selection(0, 13, 0, 13);
  await type('(');
  assert.equal(interpolation.document.getText(), 'message = "${()}"');
  // Exercise the installed command and real VS Code diagnostics, not only a mock API.
  await vscode.workspace.saveAll(false);
  const root = process.env.PANACKELTY_EDITOR_TEST_ROOT;
  fs.mkdirSync(path.join(root, 'src'));
  fs.writeFileSync(path.join(root, 'panack.json'), JSON.stringify({source:'src'}));
  const source = 'text = "😀"; missing';
  const file = path.join(root, 'src', 'main.panack');
  const imported = path.join(root, 'src', 'imported.panack');
  fs.writeFileSync(file, source);
  fs.writeFileSync(imported, 'value = 1');
  const document = await vscode.workspace.openTextDocument(file);
  await vscode.window.showTextDocument(document);
  const observed = new Promise((resolve, reject) => {
    const subscription = vscode.languages.onDidChangeDiagnostics(() => {
      if (vscode.languages.getDiagnostics(document.uri).some(d => d.source === 'Panackelty')) {
        clearTimeout(timer); subscription.dispose(); resolve();
      }
    });
    const timer = setTimeout(() => {
      subscription.dispose();
      const output = vscode.workspace.textDocuments.filter(d => d.uri.scheme === 'output').map(d => d.getText()).join('\n');
      reject(new Error('No compiler diagnostics delivered: ' + output));
    }, 10000);
  });
  // Attach rejection handling immediately while the command is still running.
  const command = vscode.commands.executeCommand('panackelty.checkProject');
  await Promise.all([command, observed]);
  const problems = vscode.languages.getDiagnostics(document.uri).filter(d => d.source === 'Panackelty');
  assert.equal(problems.length, 1);
  assert.equal(problems[0].message, 'unknown name missing');
  assert.equal(problems[0].range.start.character, source.indexOf('missing'), 'Unicode position must be UTF-16');
  const importedUri = vscode.Uri.file(imported);
  assert.equal(vscode.languages.getDiagnostics(importedUri).length, 1, 'secondary unprefixed header lost');
  await vscode.window.showTextDocument(document, { selection: problems[0].range });
  assert.equal(vscode.window.activeTextEditor.selection.start.character, source.indexOf('missing'));
  const edit = new vscode.WorkspaceEdit();
  edit.replace(document.uri, new vscode.Range(0, 0, 0, source.length), 'main(): Void {}');
  await vscode.workspace.applyEdit(edit);
  assert.equal(vscode.languages.getDiagnostics(document.uri).length, 0, 'stale diagnostics survived editing');
  await vscode.commands.executeCommand('panackelty.checkProject');
  assert.equal(vscode.languages.getDiagnostics(importedUri).length, 0, 'dirty check must not recreate disk diagnostics');
  await document.save();
  await vscode.commands.executeCommand('panackelty.checkProject');
  assert.equal(vscode.languages.getDiagnostics(importedUri).length, 0, 'successful check retained old errors');
  await vscode.window.showTextDocument(document);
  async function waitFor(predicate, message) {
    const deadline = Date.now() + 10000;
    while (!predicate()) { if (Date.now() > deadline) throw new Error(message); await new Promise(resolve => setTimeout(resolve, 50)); }
  }
  assert.equal((await vscode.commands.executeCommand('panackelty.runSourceDiagnostics'))?.error, undefined);
  await waitFor(() => fs.existsSync(path.join(root,'runtime-ready')), 'Runtime terminal did not launch');
  const runtimeTerminal = vscode.window.terminals.find(t => t.name === 'Panackelty: Run with source diagnostics');
  assert(runtimeTerminal, 'No native runtime terminal');
  assert.deepEqual(JSON.parse(fs.readFileSync(path.join(root,'runtime-ready'),'utf8')), ['run','--source-errors','--project',path.join(root,'panack.json'),'--']);
  runtimeTerminal.sendText('interactive runtime input');
  await waitFor(() => fs.existsSync(path.join(root,'runtime-input')), 'Runtime stdin was not delivered');
  assert.equal(fs.readFileSync(path.join(root,'runtime-input'),'utf8').trim(),'interactive runtime input');
  assert(vscode.window.terminals.includes(runtimeTerminal), 'Failure output terminal was lost');
  runtimeTerminal.dispose();
  await waitFor(() => !vscode.window.terminals.includes(runtimeTerminal), 'Runtime terminal did not close');
  fs.unlinkSync(path.join(root,'runtime-ready'));
  await vscode.commands.executeCommand('panackelty.runSourceDiagnostics');
  await waitFor(() => fs.existsSync(path.join(root,'runtime-ready')), 'Second runtime did not launch');
  const cancelledTerminal = vscode.window.terminals.find(t => t.name === 'Panackelty: Run with source diagnostics');
  cancelledTerminal.sendText('\x03', false);
  await waitFor(() => fs.existsSync(path.join(root,'runtime-cancelled')), 'Ctrl+C did not reach runtime child');
  cancelledTerminal.dispose();
  console.log('Installed runtime command: exact argv, interactive stdin, retained failure terminal and Ctrl+C passed.');
  console.log('Installed Check project: command, primary/imported errors, Unicode navigation, edit invalidation and successful recheck passed.');
  console.log('Installed VSIX: language recognition, comments, pairing, comment suppression, interpolation and indentation passed.');
};
