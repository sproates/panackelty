const { test } = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const os = require('node:os');
const path = require('node:path');
const execFile = require('node:util').promisify(require('node:child_process').execFile);
const { inside, findProject, parseDiagnostics, utf16Column, runCheck } = require('../src/check.cjs');
async function fixture(t) {
  const directory = await fs.mkdtemp(path.join(os.tmpdir(), 'panack editor ; '));
  t.after(() => fs.rm(directory, { recursive: true, force: true }));
  return directory;
}
test('compiler headers preserve paths and reject excerpts, invalid positions and package prose', () => {
  const cwd = '/project with spaces';
  assert.deepEqual(parseDiagnostics('error: src/a:b.panack:2:4: unknown name x\n  2 | error: fake:1:1: no\npanack: error[PKG]: missing\nerror: bad:0:1: no\nerror: bad:1:9999999999999999999: no', cwd), [
    { file: '/project with spaces/src/a:b.panack', line: 1, column: 3, message: 'unknown name x' }
  ]);
  assert.equal(utf16Column('a😀x', 2), 3);
  assert.equal(utf16Column('\t😀x', 1), 1);
  assert.equal(utf16Column('éx', 2), 2);
  assert.equal(utf16Column('😀', 2), undefined);
});
test('nearest manifest, workspace boundary, and sibling-prefix handling', async t => {
  const root = await fixture(t);
  await fs.mkdir(path.join(root, 'nested', 'src'), { recursive: true });
  await fs.writeFile(path.join(root, 'panack.json'), '{}');
  assert.equal(await findProject(path.join(root, 'nested', 'src'), root), path.join(root, 'panack.json'));
  await fs.writeFile(path.join(root, 'nested', 'panack.json'), '{}');
  assert.equal(await findProject(path.join(root, 'nested', 'src'), root), path.join(root, 'nested', 'panack.json'));
  assert.equal(await findProject(path.join(root, 'nested', 'src'), path.join(root, 'nested', 'src')), undefined);
  assert.equal(inside(root, root + '-other/file'), false);
});
async function executable(root, body) {
  const file = path.join(root, 'compiler tool');
  await fs.writeFile(file, `#!${process.execPath}\n${body}\n`, { mode: 0o700 });
  return file;
}
test('process receives literal arguments, working directory and both output streams', async t => {
  const root = await fixture(t), manifest = path.join(root, 'panack.json');
  const tool = await executable(root, 'console.log(JSON.stringify({args:process.argv.slice(2),cwd:process.cwd()})); console.error("error: src/main.panack:1:1: bad"); process.exitCode=1;');
  const result = await runCheck(tool, manifest);
  assert.equal(result.code, 1);
  assert(result.output.includes(JSON.stringify({ args: ['check', '--project', manifest], cwd: await fs.realpath(root) })));
  assert.equal(parseDiagnostics(result.output, root).length, 1);
});
test('missing compiler, timeout, cancellation and output limit fail explicitly', async t => {
  const root = await fixture(t), manifest = path.join(root, 'panack.json');
  await assert.rejects(runCheck(path.join(root, 'missing'), manifest), { code: 'ENOENT' });
  const wait = await executable(root, 'setInterval(()=>{},1000);');
  await assert.rejects(runCheck(wait, manifest, { timeout: 100 }), /timed out/);
  const controller = new AbortController();
  const pending = runCheck(wait, manifest, { signal: controller.signal });
  controller.abort();
  await assert.rejects(pending, /cancelled/);
  const loud = await executable(root, 'console.log("x".repeat(10000));');
  await assert.rejects(runCheck(loud, manifest, { limit: 100 }), /output exceeded/);
});
test('real compiler contract: type error, syntax error, imported error and success', { skip: !process.env.PANACK_EDITOR_COMPILER }, async t => {
  const root = await fixture(t);
  await fs.mkdir(path.join(root, 'src'));
  const manifest = path.join(root, 'panack.json');
  const { stdout: versionOutput } = await execFile(process.env.PANACK_EDITOR_COMPILER, ['--version'], { timeout: 10000, maxBuffer: 65536 });
  const version = /^panack (\S+) \(bytecode \d+\)$/.exec(versionOutput.trim());
  assert(version, `unexpected compiler version: ${versionOutput}`);
  await fs.writeFile(manifest, JSON.stringify({schema:1,package:'editor.contract',version:'0.1.0',language:'modules-v1',toolchain:version[1],source:'src',entry:'main.panack',exports:{},dependencies:{}}));
  const main = path.join(root, 'src', 'main.panack');
  for (const source of ['main(): Void { value: Nat = "bad" }\n', 'main(): Void { text = "😀"; value: Nat = "bad" }\n', 'main(): Void {\n', 'import project/bad::{value}\nmain(): Void {}\n']) {
    await fs.writeFile(main, source);
    await fs.writeFile(path.join(root, 'src', 'bad.panack'), 'pub pure value(): Nat { "bad" }\n');
    const result = await runCheck(process.env.PANACK_EDITOR_COMPILER, manifest);
    assert.notEqual(result.code, 0);
    assert.doesNotMatch(result.output, /\x1b\[/, 'captured compiler diagnostics must stay plain');
    const records = parseDiagnostics(result.output, root);
    assert(records.length > 0, result.output);
    if (source.includes('😀')) assert.equal(utf16Column(source, records[0].column), source.indexOf('"bad"'), result.output);
    if (source.includes('import project/bad')) assert.equal(await fs.realpath(records[0].file), await fs.realpath(path.join(root, 'src', 'bad.panack')));
  }
  await fs.writeFile(main, 'main(): Void {}\n');
  const result = await runCheck(process.env.PANACK_EDITOR_COMPILER, manifest);
  assert.equal(result.code, 0, result.output);
  assert.deepEqual(parseDiagnostics(result.output, root), []);
});
test('secondary headers, absolute paths and unlocated failures retain their meaning', () => {
  const records = parseDiagnostics('error: /tmp/a.panack:1:1: first\n/tmp/a.panack:2:2: second\nerror: manifest is invalid\n', '/elsewhere');
  assert.equal(records.length, 2);
  assert.equal(records[1].file, '/tmp/a.panack');
  assert.equal(records[1].line, 1);
  assert.deepEqual(parseDiagnostics('panack: error[PKG_MANIFEST_INVALID]: invalid settings', '/tmp'), []);
});
