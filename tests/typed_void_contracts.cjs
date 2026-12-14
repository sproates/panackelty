// Independent typed Void vectors: completion is distinct from Unit and stored data.
const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const cat = (...parts) => Buffer.concat(parts.flat());
const u8 = n => Buffer.from([n]);
const u16 = n => {const b = Buffer.alloc(2); b.writeUInt16BE(n); return b;};
const u32 = n => {const b = Buffer.alloc(4); b.writeUInt32BE(n); return b;};
const name = s => cat(u16(Buffer.byteLength(s)), Buffer.from(s));
const closed = 0xffffffff;
const type = (kind, target, start = 0, count = 0, binder = closed) =>
  cat(u8(kind), u32(target), u32(binder), u32(start), u32(count));
const fn = (label, params, code) => cat(name(label), u8(1), u8(params.length), params.map(name), u32(code.length), code);
const ret = u8(20), pop = u8(3), voidValue = cat(u8(0), u8(5)), truth = cat(u8(0), u8(4), u8(1));
const natValue = cat(u8(0), u8(0), u16(1), u8(7));
const load = s => cat(u8(1), name(s));
function artifact(o = {}) {
  // Nat0 Bool1 Unit2 Void3 PureFn[Void]4 parameterT5 PureFn[T]6.
  const types = [type(0, 0), type(0, 4), type(0, 8), type(0, o.unknownCore ? 13 : 12),
    type(5, 1, 0, 1), type(2, 0, 0, 0, 3), type(5, 1, 1, 1)];
  const args = [3, 5];
  if (o.composite !== undefined) {
    args.push(o.callableData ? 4 : 3);
    types.push(type(o.composite, o.composite === 5 ? 1 : 0, 2, o.composite === 5 ? 2 : 1));
    if (o.composite === 5) args.push(0); // Void parameter, Nat result.
  }
  if (o.nominal) {
    types.push(type(2, 0, 0, 0, 0), type(5, 1, 2, 1), type(1, 0, 3, 1));
    args.push(7, 3);
  }
  const field = o.field ? 3 : o.nominal === 'callback' ? 8 : o.nominal === 'data' ? 7 : 0;
  const payload = o.payload ? 3 : 0;
  const records = cat(u8(1), name('pkg'), name('1'), name('main.panack'), name('Holder'), u32(0), u32(0), u32(1),
    u8(1), name('pkg'), name('1'), name('main.panack'), name('Choice'), u32(1), u32(0), u32(0));
  const schema = cat([2, types.length, args.length, 1, 6].map(u32), records, types, args.map(u32),
    name('value'), u32(field), [o.nominal ? 1 : 0, 0, 0, 1, 0, 0].map(u32));
  const param = o.parameter ? 3 : 4;
  const generic = o.generic ?? false;
  const result = o.nominal ? 9 : o.collectionResult ? 7 : o.unitResult ? 2 : generic ? 5 : 3;
  const contract = (index, binder, start, count, result) => cat([index, binder, start, count, result].map(u32), u8(1));
  const inputs = o.genericParameter ? [5, param] : [param];
  const contracts = cat(u32(4), u32(inputs.length),
    contract(0, 4, o.genericParameter ? 1 : 0, 1, 3), contract(1, 5, inputs.length, 0, 3),
    contract(2, 3, 0, o.genericParameter ? 1 : 0, result), contract(3, 2, 0, 0, 1), inputs.map(u32));
  const variants = cat([1, 1, 1, 1, 0, 1].map(u32), name('Item'), u32(0), u32(1), u32(payload));
  const call = cat(u8(25), name('finish'), u8(o.genericParameter ? 1 : 0), u8(1), u32(o.genericNat ? 0 : 3));
  // finish always has a binder; the result need not mention its parameter.
  const reference = cat(u8(31), name('done'), u32(4));
  const finish = o.nominal ? [o.nominal === 'callback' ? reference : o.nominal === 'data' ? voidValue : natValue,
    cat(u8(24), u32(9), u16(1)), ret] : o.collectionResult ?
    [...(o.element ? [voidValue] : []), cat(u8(7), u16(o.element ? 1 : 0)), ret] :
    [o.unitValue ? cat(u8(17), name('$unit'), u8(0)) : o.wrongValue ? truth : voidValue, ret];
  let main = o.indirect ? [reference, cat(u8(21), u8(0)), pop, truth, ret] :
    o.higherOrder ? [reference, cat(u8(25), name('apply'), u8(1), u8(0)), pop, truth, ret] :
    [...(o.genericParameter ? [o.genericNat ? natValue : voidValue] : []), call, pop, truth, ret];
  const native = (label, arity) => cat(u8(17), name(label), u8(arity));
  if (o.store === 'array') main = [voidValue, cat(u8(7), u16(1)), pop, truth, ret];
  if (o.store === 'append') main = [cat(u8(7), u16(0)), voidValue, native('append', 2), pop, truth, ret];
  if (o.store === 'map') main = [native('map', 0), natValue, voidValue, native('map_put', 3), pop, truth, ret];
  if (o.store === 'set') main = [native('set', 0), voidValue, native('set_add', 2), pop, truth, ret];
  if (o.legacy) return cat(Buffer.from('PANACKBC\0'), u16(9), u16(1), fn('main', [], main));
  const apply = [load('callback'), cat(u8(21), u8(0)), ret];
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(4),
    [schema, contracts, variants].map(s => cat(u32(s.length), s)),
    fn('apply', ['callback'], apply), fn('done', [], [voidValue, ret]),
    fn('finish', o.genericParameter ? ['x'] : [], finish), fn('main', [], main));
}
const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-void-wire-'));
const file = path.join(directory, 'void.bc');
function check(options, accepted, command = 'check') {
  fs.writeFileSync(file, artifact(options));
  const result = spawnSync('./panack-vm', [command, file], {encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, accepted ? 0 : 1, JSON.stringify(options) + ': ' + result.stdout + result.stderr);
  if (!accepted) assert.match(result.stdout + result.stderr, /error:/);
  if (options.legacy) assert.equal(result.stderr, 'error: unsupported bytecode version\n');
}
try {
  check({}, true, 'run');
  check({generic: true}, true, 'run');
  check({indirect: true}, true, 'run'); check({higherOrder: true}, true, 'run');
  check({composite: 3, callableData: true}, true, 'run');
  check({composite: 3, collectionResult: true}, true, 'run');
  check({composite: 3, collectionResult: true, element: true}, false, 'run');
  check({nominal: 'callback'}, true, 'run'); check({nominal: 'phantom'}, true, 'run');
  check({nominal: 'data'}, true); check({nominal: 'data'}, false, 'run');
  check({genericParameter: true, genericNat: true}, true, 'run');
  check({genericParameter: true}, false, 'run');
  check({generic: true, genericNat: true}, false, 'run');
  check({wrongValue: true}, false, 'run');
  check({unitValue: true}, false, 'run');
  check({unitResult: true}, false, 'run');
  check({field: true}, false); check({payload: true}, false); check({parameter: true}, false);
  // Inert descriptors can arise through inference; actual data admission is separate.
  for (const composite of [4, 5, 6]) check({composite}, true);
  check({unknownCore: true}, false);
  for (const store of ['array', 'append', 'map', 'set']) {
    check({store}, false, 'run');
    check({store, legacy: true}, false, 'run');
  }
  console.log('typed Void: result-only identity, generic completion and invalid data roles passed');
} finally { fs.rmSync(directory, {recursive: true, force: true}); }
