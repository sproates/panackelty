// Compile once, then exercise only the saved typed artifact without its source.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {spawnSync} = require('node:child_process');

assert.equal(process.argv.length, 5, 'usage: worker_application.cjs typed-writer.bc module-binary vm-binary');
const root = path.resolve(__dirname, '..');
const writer = path.resolve(process.argv[2]);
const modules = path.resolve(process.argv[3]);
const vm = path.resolve(process.argv[4]);
const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-worker-application-'));
const staged = path.join(directory, 'source');
const execution = path.join(directory, 'execution');
const artifact = path.join(directory, 'application.bc');
const env = {...process.env, PANACKELTY_STDLIB_PATH: path.join(root, 'src/stdlib'),
  PANACKELTY_BOOTSTRAP_ROOT: staged};

function run(binary, args, cwd, environment = env) {
  const result = spawnSync(binary, args, {cwd, env: environment, encoding: 'utf8',
    timeout: 120000, maxBuffer: 16 * 1024 * 1024});
  assert.ifError(result.error);
  assert.equal(result.signal, null, `${binary}: ${result.signal}\n${result.stdout}\n${result.stderr}`);
  assert.equal(result.status, 0, `${binary}: exit ${result.status}\n${result.stdout}\n${result.stderr}`);
  assert.equal(result.stderr, '', `${binary}: unexpected stderr`);
  return result.stdout;
}

try {
  fs.mkdirSync(staged, {mode: 0o700});
  fs.mkdirSync(execution, {mode: 0o700});
  const source = path.join(staged, 'main.panack');
  fs.copyFileSync(path.join(root, 'tests/fixtures/workers/application_completion.panack'), source);
  const hex = run(vm, ['run', writer, '--project', source], root).trim();
  assert.match(hex, /^(?:[0-9a-fA-F]{2})+$/, 'writer must emit complete hexadecimal bytecode');
  const wire = Buffer.from(hex, 'hex');
  assert.ok(wire.length >= 11, 'truncated bytecode header');
  assert.equal(wire.subarray(0, 9).toString('ascii'), 'PANACKBC\0');
  assert.equal(wire.readUInt16BE(9), 10, 'fixture must use typed v10 bytecode');
  fs.writeFileSync(artifact, wire, {flag: 'wx', mode: 0o600});
  fs.rmSync(staged, {recursive: true});
  assert.equal(fs.existsSync(source), false);
  // Neither the original source nor a project/stdlib fallback is available in
  // this unrelated working directory. The native fixture reads only artifact.
  const savedEnv = {...env, PANACKELTY_BOOTSTRAP_ROOT: staged,
    PANACKELTY_STDLIB_PATH: path.join(directory, 'absent-stdlib')};
  run(vm, ['check', artifact], execution, savedEnv);
  assert.equal(run(modules, ['worker-application', artifact], execution, savedEnv),
    'typed worker file backend: 10 cases passed\ntyped worker application completion: ok\n');
  assert.deepEqual(fs.readFileSync(artifact), wire, 'saved artifact changed during execution');
  // Exercise the new owner using independently compiled generic async handlers.
  fs.mkdirSync(staged, {mode: 0o700});
  fs.copyFileSync(path.join(root, 'tests/fixtures/workers/scoped_outcomes.panack'), source);
  const scopedHex = run(vm, ['run', writer, '--project', source], root).trim();
  assert.match(scopedHex, /^(?:[0-9a-fA-F]{2})+$/);
  const scopedArtifact = path.join(directory, 'scoped.bc');
  fs.writeFileSync(scopedArtifact, Buffer.from(scopedHex, 'hex'), {flag: 'wx', mode: 0o600});
  fs.rmSync(staged, {recursive: true});
  run(vm, ['check', scopedArtifact], execution, savedEnv);
  assert.equal(run(modules, ['worker-scope-artifact', scopedArtifact], execution, savedEnv),
    'scoped typed async artifact: 42\n');
  console.log('typed worker application completion: saved v10 source-free contracts passed');
} finally {
  fs.rmSync(directory, {recursive: true, force: true});
}
