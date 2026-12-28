const vscode = require('vscode');
const path = require('node:path');
const os = require('node:os');
const fs = require('node:fs');
const { inside, findProject, parseDiagnostics, utf16Column, runCheck } = require('./check.cjs');

exports.activate = context => {
  const diagnostics = vscode.languages.createDiagnosticCollection('panackelty');
  const output = vscode.window.createOutputChannel('Panackelty');
  let revision = 0, running, activeRoot;
  function invalidate(uri) {
    if (!activeRoot || uri.scheme !== 'file') return;
    revision++;
    diagnostics.clear();
  }
  const watcher = vscode.workspace.createFileSystemWatcher('**/*.{panack,json}');
  context.subscriptions.push(diagnostics, output, watcher,
    watcher.onDidChange(invalidate), watcher.onDidCreate(invalidate), watcher.onDidDelete(invalidate),
    vscode.workspace.onDidChangeTextDocument(event => invalidate(event.document.uri)),
    vscode.workspace.onDidSaveTextDocument(document => invalidate(document.uri)),
    vscode.workspace.onDidDeleteFiles(event => event.files.forEach(invalidate)),
    vscode.workspace.onDidRenameFiles(event => event.files.forEach(file => { invalidate(file.oldUri); invalidate(file.newUri); })),
    { dispose() { running?.abort(); } },
    vscode.commands.registerCommand('panackelty.checkProject', async () => {
      if (!vscode.workspace.isTrusted) return void vscode.window.showWarningMessage('Trust this workspace before running the Panackelty compiler.');
      if (process.platform === 'win32') return void vscode.window.showWarningMessage('Check project currently requires a Linux or macOS Panackelty toolchain.');
      if (running) return void vscode.window.showInformationMessage('A Panackelty check is already running. Cancel it before starting another.');
      running = new AbortController();
      try {
        const active = vscode.window.activeTextEditor?.document.uri;
        let folder = active && vscode.workspace.getWorkspaceFolder(active);
        if (!folder) {
          const folders = vscode.workspace.workspaceFolders || [];
          folder = folders.length === 1 ? folders[0] : await vscode.window.showWorkspaceFolderPick();
        }
        if (!folder) return;
        if (folder.uri.scheme !== 'file') return void vscode.window.showWarningMessage('Check project requires a workspace on the extension host filesystem.');
        const root = folder.uri.fsPath;
        const start = active?.scheme === 'file' && inside(root, active.fsPath) ? path.dirname(active.fsPath) : root;
        const manifest = await findProject(start, root);
        if (!manifest) return void vscode.window.showWarningMessage('No panack.json found. Open a Panackelty project or a file inside it.');
        if (vscode.workspace.textDocuments.some(doc => doc.isDirty && (doc.isUntitled || (doc.uri.scheme === 'file' && inside(root, doc.uri.fsPath))))) {
          return void vscode.window.showWarningMessage('Save your edited files before running Check project. The compiler checks files on disk.');
        }
        activeRoot = root;
        diagnostics.clear();
        const checkedRevision = ++revision;
        const configured = vscode.workspace.getConfiguration('panackelty', folder.uri).get('compilerPath', '');
        if (configured && !path.isAbsolute(configured)) throw new Error('panackelty.compilerPath must be an absolute executable path.');
        const installed = path.join(os.homedir(), '.local', 'bin', 'panack');
        const executable = configured || (fs.existsSync(installed) ? installed : 'panack');
        output.clear();
        output.appendLine(`Checking ${manifest}`);
        const controller = running;
        const result = await vscode.window.withProgress({ location: vscode.ProgressLocation.Notification, title: 'Checking Panackelty project', cancellable: true }, async (_, token) => {
          const subscription = token.onCancellationRequested(() => controller.abort());
          try { return await runCheck(executable, manifest, { signal: controller.signal }); }
          finally { subscription.dispose(); }
        });
        output.append(result.output);
        output.appendLine(`\nCompiler exit status: ${result.code}`);
        if (checkedRevision !== revision) {
          output.show(true);
          return void vscode.window.showWarningMessage('Files changed during the check. Run Check project again for current diagnostics.');
        }
        const entries = new Map();
        if (result.code !== 0) {
          for (const item of parseDiagnostics(result.output, path.dirname(manifest))) {
            let document;
            try { document = await vscode.workspace.openTextDocument(vscode.Uri.file(item.file)); }
            catch { continue; } // Preserve inaccessible-source errors in Output.
            if (document.isDirty || item.line >= document.lineCount) continue;
            const column = utf16Column(document.lineAt(item.line).text, item.column);
            if (column === undefined) continue;
            const position = new vscode.Position(item.line, column);
            const diagnostic = new vscode.Diagnostic(new vscode.Range(position, position), item.message, vscode.DiagnosticSeverity.Error);
            diagnostic.source = 'Panackelty';
            const key = document.uri.toString();
            if (!entries.has(key)) entries.set(key, [document.uri, []]);
            entries.get(key)[1].push(diagnostic);
          }
        }
        if (checkedRevision !== revision) return;
        diagnostics.set([...entries.values()]);
        if (result.code === 0) vscode.window.showInformationMessage('Panackelty project check passed.');
        else {
          output.show(true);
          if (entries.size) await vscode.commands.executeCommand('workbench.actions.view.problems');
          else vscode.window.showWarningMessage('Panackelty check failed. See the Panackelty Output channel for details.');
        }
      } catch (error) {
        output.appendLine(error.message);
        output.show(true);
        vscode.window.showErrorMessage(`Panackelty check: ${error.code === 'ENOENT' ? 'compiler not found. Install Panackelty or set panackelty.compilerPath.' : error.message}`);
      } finally { running = undefined; }
    })
  );
};
