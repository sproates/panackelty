const { test } = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs/promises');
const path = require('node:path');
const os = require('node:os');
const { parseLocation, resolveLocation, sourceRootFor, runtimeArguments, supportsRuntime, utf16Column } = require('../src/runtime.cjs');

test('runtime locations retain escaped paths and reject malformed or non-project locations', () => {
  assert.deepEqual(parseLocation('location: project/a b:c\\u{e9}.panack:3:7'), { file: 'a b:cé.panack', line: 2, column: 6 });
  for (const line of ['expression: location: project/a.panack:1:1', 'location: stdlib/a.panack:1:1', 'location: project/a.panack:0:1', 'location: project/a.panack:1:999999999999999999', 'location: project/a\\u{0}.panack:1:1', 'location: project/a\\u{d800}.panack:1:1', 'location: project/a\\x.panack:1:1', 'location: project//a.panack:1:1']) assert.equal(parseLocation(line), undefined, line);
  assert.equal(utf16Column('a😀b', 2), 3);
  assert.equal(utf16Column('a😀b', 4), undefined);
  assert.deepEqual(runtimeArguments(['', 'two words', '$(touch nope)', '--x']), ['', 'two words', '$(touch nope)', '--x']);
  assert.throws(() => runtimeArguments('text'));
  assert.throws(() => runtimeArguments(['\0']));
});

test('portable source paths are confined by real workspace identity, including symlinks', async t => {
  const temporary = await fs.mkdtemp(path.join(os.tmpdir(), 'panack-runtime-links-'));
  t.after(() => fs.rm(temporary, { recursive: true }));
  const root = path.join(temporary, 'workspace'), src = path.join(root, 'src');
  await fs.mkdir(src, { recursive: true });
  await fs.writeFile(path.join(src, 'a.panack'), 'main(): Void {}');
  await fs.writeFile(path.join(temporary, 'outside.panack'), 'private');
  await fs.symlink(path.join(temporary, 'outside.panack'), path.join(src, 'link.panack'));
  const manifest = path.join(root, 'panack.json');
  await fs.writeFile(manifest, JSON.stringify({ source: 'src' }));
  assert.equal(await sourceRootFor(manifest, undefined, root), await fs.realpath(src));
  const location = { file: 'a.panack', line: 0, column: 0 };
  assert.equal((await resolveLocation(location, src, root)).file, await fs.realpath(path.join(src, 'a.panack')));
  for (const file of ['../../outside.panack', 'link.panack', 'missing.panack']) assert.equal(await resolveLocation({ ...location, file }, src, root), undefined);
  await fs.writeFile(manifest, JSON.stringify({ source: '../../' }));
  await assert.rejects(sourceRootFor(manifest, undefined, root));
});

test('capability probe refuses older tools and does not run an application', async t => {
  const root = await fs.mkdtemp(path.join(os.tmpdir(), 'panack-runtime-capability-'));
  t.after(() => fs.rm(root, { recursive: true }));
  const executable = path.join(root, 'tool with spaces');
  await fs.writeFile(executable, '#!/bin/sh\n[ "$#" = 1 ] && [ "$1" = --help ] || exit 99\nprintf "old help\\n"\n', { mode: 0o700 });
  assert.equal(await supportsRuntime(executable), false);
  await fs.writeFile(executable, '#!/bin/sh\n[ "$1" = --help ] || exit 99\nprintf "panack run --source-errors SOURCE\\n"\n');
  assert.equal(await supportsRuntime(executable), true);
  await assert.rejects(supportsRuntime(path.join(root, 'missing')));
});

test('candidate CLI locations resolve through the editor adapter', { skip: !process.env.PANACK_EDITOR_RUNTIME_COMPILER }, async t => {
  const { execFile } = require('node:child_process');
  const root = await fs.mkdtemp(path.join(os.tmpdir(), 'panack-runtime-contract-'));
  t.after(() => fs.rm(root, { recursive: true }));
  const file = path.join(root, 'é space.panack');
  const source = 'main(): Void { print("😀"); values: [Nat] = []; print(values[0]) }';
  await fs.writeFile(file, source);
  const executable = process.env.PANACK_EDITOR_RUNTIME_COMPILER;
  assert.equal(await supportsRuntime(executable), true);
  const environment = { ...process.env }; delete environment.PANACKELTY_BOOTSTRAP_ROOT;
  const result = await new Promise(resolve => execFile(executable, ['run','--source-errors',file], { timeout:30000, env:environment }, (error,stdout,stderr) => resolve({error,stdout,stderr})));
  assert.equal(result.error?.code,1,result.stderr);
  const location = result.stderr.split('\n').map(parseLocation).find(Boolean);
  assert(location,result.stderr);
  const resolved = await resolveLocation(location,root,root);
  assert.equal(resolved.file,await fs.realpath(file));
  assert.equal(resolved.line,0);
  assert.equal(utf16Column(source,resolved.column),source.indexOf('values[0]'));
});
