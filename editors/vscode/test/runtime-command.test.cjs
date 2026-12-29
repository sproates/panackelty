const { test } = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const { spawn } = require('node:child_process');
const os = require('node:os');

test('runtime command gates launch, preserves argv and bounds clickable locations', async t => {
  let command, provider, options, terminal, opened, supported = true, selected = false, manifest = '/workspace/panack.json';
  const events = {}, warnings = [], subscriptions = [];
  const disposable = { dispose() {} };
  const folder = { uri: { scheme: 'file', fsPath: '/workspace' } };
  const uri = { scheme: 'file', fsPath: '/workspace/src/main.panack' };
  const workspace = { isTrusted: true, textDocuments: [], workspaceFolders: [folder],
    getWorkspaceFolder: () => folder, getConfiguration: () => ({ get: (key) => key === 'compilerPath' ? '/tool with spaces' : ['', 'two words', '$(touch nope)'] }),
    createFileSystemWatcher: () => ({ ...disposable, ...Object.fromEntries(['Change','Create','Delete'].map(name => ['onDid'+name, callback => { events[name] = callback; return disposable; }])) }),
    onDidChangeTextDocument: callback => { events.edit = callback; return disposable; },
    openTextDocument: async target => { opened = target; return { isDirty: false, lineCount: 1, lineAt: () => ({ text: 'a😀b' }) }; }
  };
  const vscode = { workspace, Uri: { file: file => file }, Position: class { constructor(line,character) { Object.assign(this,{line,character}); } }, Range: class { constructor(start,end) { Object.assign(this,{start,end}); } },
    commands: { registerCommand: (_, handler) => { command = handler; return disposable; } },
    window: { activeTextEditor: { document: { uri } },
      registerTerminalLinkProvider: value => { provider = value; return disposable; },
      onDidCloseTerminal: callback => { events.close = callback; return disposable; },
      createTerminal: value => { options = value; terminal = { show() {}, dispose() {} }; return terminal; },
      showTextDocument: async (_, value) => { selected = value; },
      showErrorMessage: text => warnings.push(text), showWarningMessage: text => warnings.push(text), showInformationMessage: text => warnings.push(text)
    }
  };
  const helpers = { ...require('../src/runtime.cjs'), supportsRuntime: async () => supported, sourceRootFor: async () => '/workspace/src', resolveLocation: async location => ({ ...location, file: '/workspace/src/main.panack' }) };
  const exports = {};
  vm.runInNewContext(fs.readFileSync(path.join(__dirname,'../src/runtime-command.cjs'),'utf8'), { exports, process: {platform:'linux'}, require: name => name === './runtime.cjs' ? helpers : name === './check.cjs' ? {...require('../src/check.cjs'),findProject:async()=>manifest} : require(name) });
  exports.registerRuntime(vscode,{subscriptions});
  workspace.isTrusted = false; await command(); assert.equal(options,undefined);
  workspace.isTrusted = true; supported = false; await command(); assert.equal(options,undefined);
  supported = true; workspace.textDocuments = [{ isDirty:true,uri }]; await command(); assert.equal(options,undefined);
  workspace.textDocuments=[]; await command();
  assert.equal(options.shellPath,'/bin/sh');
  assert.deepEqual(Array.from(options.shellArgs.slice(3)), ['/tool with spaces','run','--source-errors','--project','/workspace/panack.json','--','','two words','$(touch nope)']);
  assert.equal(options.env.PANACKELTY_BOOTSTRAP_ROOT,null);
  const links=await provider.provideTerminalLinks({terminal,line:'location: project/main.panack:1:3'},{});
  assert.equal(links.length,1); await provider.handleTerminalLink(links[0]);
  assert.equal(opened,'/workspace/src/main.panack'); assert.equal(selected.selection.start.character,3);
  assert.deepEqual(Array.from(await provider.provideTerminalLinks({terminal:{},line:'location: project/main.panack:1:3'},{})),[]);
  events.Change(); selected=false; await provider.handleTerminalLink(links[0]); assert.equal(selected,false);
  assert.equal((await provider.provideTerminalLinks({terminal,line:'location: project/main.panack:1:3'},{})).length,0);
  const previous=options;await command();assert.equal(options,previous,'no overlapping runtime terminal');
  events.close(terminal); workspace.isTrusted=false; await command(); assert.equal(options,previous);
  workspace.isTrusted=true; folder.uri.scheme='virtual'; await command(); assert.equal(options,previous);
  folder.uri.scheme='file'; manifest=undefined; await command();
  assert.deepEqual(Array.from(options.shellArgs.slice(3,8)), ['/tool with spaces','run','--source-errors','/workspace/src/main.panack','--']);
  events.close(terminal);

  // Run the actual fixed wrapper against a real child: shell metacharacters stay data,
  // stdin reaches the child, and the original failure status survives the retention prompt.
  const temp=fs.mkdtempSync(path.join(os.tmpdir(),'panack-terminal-wrapper-'));
  t.after(()=>fs.rmSync(temp,{recursive:true}));
  const childScript=path.join(temp,'child with spaces.cjs');
  fs.writeFileSync(childScript,'process.stdin.once("data", data => { console.log(JSON.stringify([process.argv.slice(2),data.toString()]));process.exit(23); });');
  const child=spawn('/bin/sh',['-c',options.shellArgs[1],'wrapper',process.execPath,childScript,'','two words','$(touch nope)'],{stdio:['pipe','pipe','pipe']});
  let output=''; child.stdout.on('data',data=>{output+=data;if(output.includes('Press Enter')) child.stdin.end('\n');});
  child.stdin.write('interactive input\n');
  const timer=setTimeout(()=>child.kill('SIGKILL'),5000);
  const code=await new Promise(resolve=>child.on('close',resolve));clearTimeout(timer);
  assert.equal(code,23);assert(output.includes('[["","two words","$(touch nope)"],"interactive input\\n"]'));assert(output.includes('exit status: 23'));
});
