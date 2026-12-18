// Verify fixed wire fixtures, or refresh them explicitly with --write.
const fs = require('node:fs'), assert = require('node:assert/strict');
const {spawnSync} = require('node:child_process');
const files = require('../typed_filesystem_contracts.cjs').artifact;
const invocation = require('../typed_invocation_services_contracts.cjs').artifact;
const processWire = require('../typed_console_process_contracts.cjs').artifact;
const tcp = require('../typed_tcp_contracts.cjs').artifact;
function check(bytes, error) {
  assert.equal(bytes.readUInt16BE(9), 10);
  const r = spawnSync('./panack-vm', ['check', '-'], {input:bytes});
  assert.ifError(r.error); assert.equal(r.signal, null);
  assert.equal(r.status, error ? 1 : 0);
  assert.equal(r.stdout.toString(), error ? '' : 'ok\n');
  assert.equal(r.stderr.toString(), error ? 'error: ' + error + '\n' : '');
}
function fixture(file, bytes, error) {
  check(bytes, error);
  const hex = bytes.toString('hex') + '\n';
  if (process.argv.includes('--write')) fs.writeFileSync(file, hex);
  else assert.equal(fs.readFileSync(file, 'utf8'), hex, file);
}
const stems = ['fs_metadata','fs_read','fs_write','fs_list','fs_remove_file',
  'fs_remove_directory','fs_create_directory','fs_temp_directory','fs_temp_file'];
for (const [name, build, options] of [
  ...stems.map((name,i) => [name, files, {operation:i+6}]),
  ['host_sleep', invocation, {operation:0}], ['instant_now', invocation, {operation:2}],
  ['process_run', processWire, {operation:2}]
]) {
  check(build(options));
  fixture('tests/fixtures/host_runtime/pure_' + name + '.hex', build({...options,effect:1}),
    'pure function calls impure function');
}
for (const [name, mutation, error] of [
  ['server-arity',{extraArgument:true},'unsupported typed execution profile'],
  ['server-ordinary',{effect:0},'invalid async call effect'],
  ['server-pure-await',{effect:1},'pure function calls impure function']
]) {
  check(tcp({operation:'tcp_serve'}));
  fixture('tests/fixtures/tcp/' + name + '.hex', tcp({operation:'tcp_serve',...mutation}), error);
}
// Keep the raw environment_get trap, which the public Option API avoids.
const cat = (...parts) => Buffer.concat(parts.flat());
const u8 = n => Buffer.from([n]);
const u16 = n => { const b=Buffer.alloc(2); b.writeUInt16BE(n); return b; };
const u32 = n => { const b=Buffer.alloc(4); b.writeUInt32BE(n); return b; };
const name = s => cat(u16(Buffer.byteLength(s)), Buffer.from(s));
let bytes = invocation({operation:4});
const contracts = 17 + bytes.readUInt32BE(13);
// Mark main impure in its second function contract and body.
bytes[contracts + 4 + 8 + 21 + 20] = 0;
const main = bytes.lastIndexOf(name('main'));
assert(main > contracts);
bytes = cat(bytes.subarray(0,main),name('main'),u8(0),u8(0),u32(5),
  u8(0),u8(3),u32(14),Buffer.from('PANACK_MISSING'),
  u8(36),name('environment_get'),u8(1),u32(2),u32(2),
  u8(3),u8(0),u8(4),u8(1),u8(20));
fixture('tests/fixtures/host_runtime/environment_missing.hex', bytes);
console.log('v10 host/TCP fixtures and repaired rejection cases passed');
