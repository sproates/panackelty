'use strict';

// Run fault-injected copies of the complete temporary-note example. The shipped
// success case also runs through the ordinary functional example inventory.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {spawnSync} = require('node:child_process');
const root = path.resolve(__dirname, '..');
const command = path.join(root, 'bin/panack');
const work = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-ergonomic-examples-'));
const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !key.startsWith('PANACK')));
function run(args, status = 0) {
  const result = spawnSync(command, args, {cwd: work, env, encoding: 'utf8', timeout: 30000});
  assert.equal(result.status, status, `${args.join(' ')}: ${result.error || ''}\n${result.stdout}\n${result.stderr}`);
  return result;
}
function replaceOnce(source, before, after) {
  assert.equal(source.split(before).length, 2, `injection requires one ${before}`);
  return source.replace(before, () => after);
}
const original = fs.readFileSync(path.join(root, 'examples/async_temporary_note.panack'), 'utf8');
try {
  for (const scenario of ['success', 'create', 'write', 'read', 'decode', 'cleanup', 'write-cleanup', 'stdout', 'stderr']) {
    const fail = name => scenario === name || (scenario === 'write-cleanup' && ['write', 'cleanup'].includes(name)) ||
      (scenario === 'stderr' && name === 'write');
    let source = original;
    for (const [before, after] of [
      ['files.create_temp_file(', 'probe_create('], ['files.write(', 'probe_write('],
      ['files.read(', 'probe_read('], ['files.remove_file(', 'probe_remove('],
      ['utf8.decode(', 'await probe_decode('], ['console.write_line(', 'probe_output('],
      ['console.write_error_line(', 'probe_report(']
    ]) source = replaceOnce(source, before, after);
    source += `
record ProbeError { message: Str }
impl ProbeError { pure render(): Str { self.message } }
async trace(stage: Str): Unit {
  ignored = await console.write_error_line("TRACE " + stage)
  ()
}
async probe_create(parent: Path): Result[Path,ProbeError] {
  await trace("create")
  ${fail('create') ? 'Error(ProbeError("create failed"))' : 'Ok(parent)'}
}
async probe_write(file: Path, bytes: Bytes): Result[Unit,ProbeError] {
  await trace("write")
  ${fail('write') ? 'Error(ProbeError("write failed"))' : 'Ok(())'}
}
async probe_read(file: Path, limit: Nat): Result[Bytes,ProbeError] {
  await trace("read")
  ${fail('read') ? 'Error(ProbeError("read failed"))' : 'Ok("remember the milk".encode_utf8())'}
}
async probe_decode(bytes: Bytes): Result[Str,ProbeError] {
  await trace("decode")
  ${fail('decode') ? 'Error(ProbeError("decode failed"))' : 'Ok("remember the milk")'}
}
async probe_remove(file: Path): Result[Unit,ProbeError] {
  await trace("cleanup")
  ${fail('cleanup') ? 'Error(ProbeError("cleanup failed"))' : 'Ok(())'}
}
async probe_output(message: Str): Result[Unit,ProbeError] {
  await trace("stdout")
  ${fail('stdout') ? 'Error(ProbeError("stdout failed"))' : 'ignored = await console.write_line(message); Ok(())'}
}
async probe_report(message: Str): Result[Unit,ProbeError] {
  await trace("stderr")
  ${fail('stderr') ? 'Error(ProbeError("stderr failed"))' : 'ignored = await console.write_error_line(message); Ok(())'}
}
`;
    const file = path.join(work, scenario + '.panack'), artifact = path.join(work, scenario + '.bc');
    fs.writeFileSync(file, source);
    run(['compile', file, '-o', artifact]);
    const stages = ['create'];
    let message = '';
    if (fail('create')) message = 'create failed';
    else {
      stages.push('write');
      if (fail('write')) message = 'write failed';
      else {
        stages.push('read');
        if (fail('read')) message = 'read failed';
        else {
          stages.push('decode');
          if (fail('decode')) message = 'The note is not valid UTF-8.';
        }
      }
      stages.push('cleanup');
      if (fail('cleanup')) message = message ? message + '\nCleanup also failed: cleanup failed' : 'cleanup failed';
    }
    stages.push(message ? 'stderr' : 'stdout');
    const expectedError = stages.map(stage => `TRACE ${stage}\n`).join('') + (message && !fail('stderr') ? message + '\n' : '');
    const expectedOutput = message || fail('stdout') ? '' : 'remember the milk\n';
    for (const input of [file, artifact]) {
      const result = run(['run', input], scenario === 'success' ? 0 : 1);
      assert.equal(result.stdout, expectedOutput, scenario);
      assert.equal(result.stderr, expectedError, scenario);
    }
    console.log(`Temporary note ${scenario}: source and bytecode passed`);
  }
} finally { fs.rmSync(work, {recursive: true, force: true}); }
