// Independent captured-environment wire vectors, without the source compiler.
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
const fn = (n, params, code, effect = 1) =>
  cat(name(n), u8(effect), u8(params.length), params.map(name), u32(code.length), code);
const contract = (index, binder, start, count, result, effect = 1) =>
  cat(u32(index), u32(binder), u32(start), u32(count), u32(result), u8(effect));
const load = n => cat(u8(1), name(n));
const ret = u8(20);
const nat = cat(u8(0), u8(0), u16(1), u8(7));
const str = cat(u8(0), u8(3), u32(3), Buffer.from('bad'));
const closure = (options = {}) => cat(u8(32), name(options.target ?? 'lambda'),
  u8(options.captures ?? 1), u8((options.generics ?? [0]).length),
  (options.generics ?? [0]).map(u32), u32(options.callable ?? 3));
function artifact(options = {}) {
  const schema = cat([0, 6, 4, 0, 3].map(u32),
    type(0, 0), type(0, 5), type(2, 0, 0),
    type(5, options.effect ?? 1, closed, 0, 2), type(5, 1, closed, 2, 2),
    type(2, 0, 2), [0, 0, 1, 0].map(u32), [1, 0, 1].map(u32));
  const contracts = cat(u32(2), u32(2),
    contract(0, 0, 0, 2, 2, options.targetEffect ?? 1),
    contract(1, 1, 2, 0, 0), [2, 2].map(u32));
  const main = options.main ?? [options.capture ?? nat, closure(options), nat,
    cat(u8(options.invoke ?? 21), u8(1)), ret];
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(2),
    [schema, contracts, cat(u32(0), u32(0), u32(0))].map(s => cat(u32(s.length), s)),
    fn('lambda', ['saved', 'argument'], options.body ?? [load('saved'), ret], options.targetEffect ?? 1),
    fn('main', [], main));
}
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-closure-wire-'));
const file = path.join(dir, 'closure.bc');
function run(bytes, accepted, label, command = 'run') {
  fs.writeFileSync(file, bytes);
  const result = spawnSync('./panack-vm', [command, file], {encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, accepted ? 0 : 1, label + ': ' + result.stdout + result.stderr);
  if (!accepted) assert.match(result.stdout + result.stderr, /error:/);
}
try {
  run(artifact(), true, 'retained generic capture contract');
  for (const [options, label] of [
    [{target: 'missing'}, 'missing target'], [{target: 'print'}, 'native target'],
    [{captures: 65}, 'capture limit'], [{captures: 0}, 'capture/explicit arity mismatch'],
    [{generics: []}, 'missing generic environment'], [{generics: [0, 0]}, 'extra generic argument'],
    [{generics: [5]}, 'foreign generic binder'], [{generics: [999]}, 'unknown generic expression'],
    [{callable: 0}, 'noncallable result schema'], [{callable: 999}, 'unknown callable schema'],
    [{callable: 4}, 'wrong explicit parameter schema'], [{capture: str}, 'wrong captured value'],
    [{targetEffect: 0}, 'ordinary target advertised as pure'],
    [{targetEffect: 2}, 'async target advertised as pure'],
    [{effect: 2, targetEffect: 2}, 'async closure called synchronously'],
    [{body: [str, ret]}, 'closure result checked'],
    [{main: [closure(), ret]}, 'capture stack underflow'],
  ]) run(artifact(options), false, label);
  const legacy = cat(Buffer.from('PANACKBC\0'), u16(9), u16(1), fn('main', [], [closure(), ret]));
  run(legacy, false, 'v9 closure opcode rejected', 'check');
  const bytes = artifact(), offset = bytes.indexOf(closure());
  assert.ok(offset > 0);
  for (let n = 1; n < closure().length; n++)
    run(bytes.subarray(0, offset + n), false, 'truncated closure operand ' + n, 'check');
  console.log('typed closures: independent capture, generic environment, effect and wire contracts passed');
} finally { fs.rmSync(dir, {recursive: true, force: true}); }
