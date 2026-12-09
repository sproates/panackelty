// Independent wire vectors for native-await result contracts, without a source compiler.
const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const cat = (...parts) => Buffer.concat(parts.flat());
const u8 = n => Buffer.from([n]);
const u16 = n => { const b = Buffer.alloc(2); b.writeUInt16BE(n); return b; };
const u32 = n => { const b = Buffer.alloc(4); b.writeUInt32BE(n); return b; };
const name = s => cat(u16(Buffer.byteLength(s)), Buffer.from(s));
const closed = 0xffffffff;
const type = (kind, target, binder = closed, start = 0, count = 0) =>
  cat(u8(kind), u32(target), u32(binder), u32(start), u32(count));
const fn = (n, params, code, flags) => cat(name(n), u8(flags), u8(params.length),
  params.map(name), u32(code.length), code);
const contract = (index, binder, count, result, effect) =>
  cat(u32(index), u32(binder), u32(0), u32(count), u32(result), u8(effect));
function artifact(options = {}) {
  const operation = options.operation ?? 'worker_receive_value_async';
  const send = operation.includes('send');
  const schema = cat([1, 13, 8, 0, 4].map(u32),
    u8(options.package ?? 2), name(''), name(''), name('core.panack'), name('Result'),
    u32(0), u32(0), u32(0),
    type(0, 8), type(0, 5), type(0, 4), type(0, 6),
    type(2, 0, 0), type(2, 1, 0),
    type(1, 0, closed, 0, 2), type(1, 0, closed, 2, 2),
    type(4, 0, closed, 4, 1), type(2, 0, 1),
    type(1, 0, closed, 5, 2), type(4, 0, closed, 7, 1), type(2, 0, 3),
    [0, 1, 3, 1, 3, options.genericPayload ?? 9, options.errorType ?? 1, 9].map(u32),
    [2, 1, 0, 1].map(u32));
  const effect = options.effect ?? 2;
  const contracts = cat(u32(2), u32(1), contract(0, 1, 1, 2, effect),
    contract(1, 2, 0, 2, 1), u32(options.endpoint ?? 8));
  const variants = cat([1, 2, 2, 0, 0, 2].map(u32),
    name(options.okName ?? 'Ok'), u32(0), u32(1), name('Error'), u32(1), u32(1), u32(4), u32(5));
  const awaitCode = cat(u8(options.opcode ?? 30), name(operation), u8(options.arity ?? (send ? 2 : 1)),
    u32(options.result ?? (send ? 6 : 7)));
  const entry = [cat(u8(1), name('endpoint'))];
  if (send) entry.push(cat(u8(0), u8(3), u32(0))); // Value shape is checked at runtime, not by this wire verifier.
  entry.push(awaitCode, u8(3), cat(u8(0), u8(4), u8(1)), u8(20));
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(2),
    [schema, contracts, variants].map(section => cat(u32(section.length), section)),
    fn('entry', ['endpoint'], entry, effect), fn('main', [], [cat(u8(0), u8(4), u8(1)), u8(20)], 1));
}
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-native-await-'));
const file = path.join(dir, 'await.bc');
function check(bytes, accepted, label) {
  fs.writeFileSync(file, bytes);
  const result = spawnSync('./panack-vm', ['check', file], {encoding:'utf8', timeout:90000});
  assert.ifError(result.error);
  assert.equal(result.status, accepted ? 0 : 1, label + ': ' + result.stdout + result.stderr);
  if (!accepted) assert.match(result.stdout + result.stderr, /invalid|unsupported|truncated|arity|async|typed|pure function|opcode/i);
}
try {
  for (const operation of ['worker_send_async', 'worker_receive_async', 'worker_send_value_async', 'worker_receive_value_async']) {
    check(artifact({operation}), true, operation);
  }
  check(artifact({endpoint:11, result:10}), true, 'caller-bound generic result');
  for (const operation of ['worker_send_async', 'worker_send_value_async']) {
    check(artifact({operation,result:7}),false,operation+' requires Unit success, not Bytes');
    check(artifact({operation,result:10}),false,operation+' requires Unit success, not generic T');
  }
  for (const [options, label] of [
    [{result:999}, 'unknown result expression'],
    [{result:2}, 'Bool is not canonical Result'],
    [{result:8}, 'endpoint is not canonical Result'],
    [{result:10, genericPayload:12}, 'foreign binder result'],
    [{result:10, errorType:2}, 'error payload must be Str'],
    [{result:10, genericPayload:4}, 'declaration binder is not caller binder'],
    [{operation:'entry'}, 'native await cannot target a source function'],
    [{operation:'print'}, 'native await cannot target ordinary native'],
    [{arity:0}, 'wrong ordinary argument count'],
    [{arity:65}, 'bounded argument count'],
    [{effect:0}, 'ordinary function cannot await'],
    [{effect:1}, 'pure function cannot await'],
    [{package:0}, 'same-spelled Result is not canonical'],
    [{okName:'No'}, 'canonical Result variant layout'],
  ]) check(artifact(options), false, label);
  const legacy = cat(Buffer.from('PANACKBC\0'),u16(9),u16(1),fn('main',[],[
    cat(u8(30),name('worker_receive_async'),u8(1),u32(0)),u8(20)],2));
  check(legacy,false,'v9 opcode rejection');
  const wire = artifact();
  const offset = wire.indexOf(cat(u8(30),name('worker_receive_value_async')));
  assert.ok(offset > 0);
  const resultOffset = offset + 1 + 2 + Buffer.byteLength('worker_receive_value_async') + 1;
  for (let n = 0; n < 4; n++) check(wire.subarray(0,resultOffset+n),false,'truncated result operand '+n);
  console.log('typed native await: independent result, scope, effect and wire boundaries passed');
} finally { fs.rmSync(dir,{recursive:true,force:true}); }
