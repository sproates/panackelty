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
  for (const file of ['language-configuration.json', 'syntaxes/panackelty.tmLanguage.json']) {
    assert.deepEqual(fs.readFileSync(path.join(extension.extensionPath, file)), fs.readFileSync(path.join(process.env.PANACKELTY_EDITOR_SOURCE_ROOT, file)), 'installed payload differs: ' + file);
  }
  assert.equal(vscode.workspace.getConfiguration('editor', { languageId: 'panackelty' }).get('tabSize'), 4, 'user indentation preference lost');
  assert.equal(extension.packageJSON.main, undefined, 'runtime code unexpectedly packaged');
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
  console.log('Installed VSIX: language recognition, comments, pairing, comment suppression, interpolation and indentation passed.');
};
