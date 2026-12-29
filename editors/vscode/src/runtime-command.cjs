const path = require('node:path');
const os = require('node:os');
const fs = require('node:fs');
const { inside, findProject } = require('./check.cjs');
const { supportsRuntime, runtimeArguments, parseLocation, resolveLocation, sourceRootFor, utf16Column } = require('./runtime.cjs');

exports.registerRuntime = (vscode, context) => {
  const terminalScript = "trap \":\" INT; \"$@\"; result=$?; printf \"\\n[Panackelty exit status: %s]\\nPress Enter to close this terminal.\\n\" \"$result\"; read -r answer; exit \"$result\"";
  const sessions = new Map();
  let starting = false, disposed = false;
  function invalidate() { for (const session of sessions.values()) session.stale = true; }
  const watcher = vscode.workspace.createFileSystemWatcher('**/{*.panack,panack.json,panack.lock.json}');
  context.subscriptions.push(watcher,
    watcher.onDidChange(invalidate), watcher.onDidCreate(invalidate), watcher.onDidDelete(invalidate),
    vscode.workspace.onDidChangeTextDocument(event => { if (event.contentChanges.length) invalidate(); }),
    vscode.window.onDidCloseTerminal(terminal => sessions.delete(terminal)),
    { dispose() { disposed = true; invalidate(); for (const terminal of sessions.keys()) terminal.dispose(); sessions.clear(); } },
    vscode.window.registerTerminalLinkProvider({
      async provideTerminalLinks({ terminal, line }, token) {
        const session = sessions.get(terminal), location = parseLocation(line);
        if (!session || session.stale || !location || token.isCancellationRequested) return [];
        const resolved = await resolveLocation(location, session.sourceRoot, session.root);
        if (!resolved || session.stale || token.isCancellationRequested) return [];
        return [{ startIndex: 10, length: line.length - 10, tooltip: 'Open Panackelty runtime location', location: resolved, session }];
      },
      async handleTerminalLink(link) {
        try {
          if (!vscode.workspace.isTrusted || link.session.stale) throw new Error('Files changed since this run. Run again for current locations.');
          const resolved = await resolveLocation({ ...link.location, file: path.relative(link.session.sourceRoot, link.location.file) }, link.session.sourceRoot, link.session.root);
          if (!resolved) throw new Error('Runtime source is no longer available inside this workspace.');
          const document = await vscode.workspace.openTextDocument(vscode.Uri.file(resolved.file));
          if (!vscode.workspace.isTrusted || link.session.stale || document.isDirty || resolved.line >= document.lineCount) throw new Error('Runtime location no longer matches the saved document.');
          const column = utf16Column(document.lineAt(resolved.line).text, resolved.column);
          if (column === undefined) throw new Error('Runtime column is outside the saved source line.');
          const position = new vscode.Position(resolved.line, column);
          await vscode.window.showTextDocument(document, { selection: new vscode.Range(position, position) });
        } catch (error) { vscode.window.showWarningMessage(error.message); }
      }
    }),
    vscode.commands.registerCommand('panackelty.runSourceDiagnostics', async () => {
      if (!vscode.workspace.isTrusted) return void vscode.window.showWarningMessage('Trust this workspace before running a Panackelty program.');
      if (process.platform === 'win32') return void vscode.window.showWarningMessage('Run with source diagnostics requires a Linux or macOS toolchain.');
      if (starting || [...sessions.keys()].some(terminal => terminal.exitStatus === undefined)) return void vscode.window.showInformationMessage('A Panackelty program is already running. Stop or close its terminal first.');
      starting = true;
      try {
        const active = vscode.window.activeTextEditor?.document.uri;
        let folder = active && vscode.workspace.getWorkspaceFolder(active);
        if (!folder) {
          const folders = vscode.workspace.workspaceFolders || [];
          folder = folders.length === 1 ? folders[0] : await vscode.window.showWorkspaceFolderPick();
        }
        if (!folder) return;
        if (folder.uri.scheme !== 'file') throw new Error('Run requires a filesystem workspace on the extension host.');
        const root = folder.uri.fsPath;
        const file = active?.scheme === 'file' && inside(root, active.fsPath) ? active.fsPath : undefined;
        const manifest = await findProject(file ? path.dirname(file) : root, root);
        if (!manifest && (!file || !file.endsWith('.panack'))) throw new Error('Open a saved .panack file or a Panackelty project.');
        if (vscode.workspace.textDocuments.some(doc => doc.isDirty && (doc.isUntitled || (doc.uri.scheme === 'file' && inside(root, doc.uri.fsPath))))) throw new Error('Save your edited files before running. Panackelty executes files on disk.');
        const configuration = vscode.workspace.getConfiguration('panackelty', folder.uri);
        const configured = configuration.get('compilerPath', '');
        if (configured && !path.isAbsolute(configured)) throw new Error('panackelty.compilerPath must be an absolute executable path.');
        const installed = path.join(os.homedir(), '.local', 'bin', 'panack');
        const executable = configured || (fs.existsSync(installed) ? installed : 'panack');
        const args = runtimeArguments(configuration.get('runtimeArguments', []));
        if (!await supportsRuntime(executable)) throw new Error('This toolchain does not support --source-errors. Select a toolchain containing runtime diagnostics; the program was not started.');
        const sourceRoot = await sourceRootFor(manifest, file, root);
        // Recheck after the asynchronous probe. Never execute after trust is revoked.
        if (disposed || !vscode.workspace.isTrusted || vscode.workspace.textDocuments.some(doc => doc.isDirty)) throw new Error('Workspace trust or saved files changed during preparation. Run again.');
        const terminal = vscode.window.createTerminal({
          name: 'Panackelty: Run with source diagnostics', shellPath: '/bin/sh',
          shellArgs: ['-c', terminalScript, 'panackelty-run', executable, 'run', '--source-errors', ...(manifest ? ['--project', manifest] : [file]), '--', ...args],
          cwd: manifest ? path.dirname(manifest) : path.dirname(file),
          env: { PANACKELTY_BOOTSTRAP_ROOT: null }, isTransient: true,
          strictEnv: false
        });
        sessions.set(terminal, { root, sourceRoot, stale: false });
        terminal.show();
      } catch (error) { vscode.window.showErrorMessage(`Panackelty run: ${error.code === 'ENOENT' ? 'compiler or source not found. Check the project and panackelty.compilerPath.' : error.message}`); return { error: error.message }; }
      finally { starting = false; }
    })
  );
};
