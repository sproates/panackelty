// Independent metadata checks; these artifacts never execute nested code.
const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const cat = (...parts) => Buffer.concat(parts.flat());
const u8 = n => Buffer.from([n]);
const u16 = n => {const b = Buffer.alloc(2); b.writeUInt16BE(n); return b;};
const u32 = n => {const b = Buffer.alloc(4); b.writeUInt32BE(n); return b;};
const name = s => cat(u16(Buffer.byteLength(s)), Buffer.from(s));
const nat = 0, str = 1, bytes = 2, bool = 3, voidType = 4, unit = 5, strings = 6, numbers = 7;
function artifact(o = {}) {
  const inputs = o.withArgs ? [bytes, strings] : [bytes], operands = [...inputs];
  if (o.badBytes) operands[0] = str;
  if (o.badArray) operands[1] = numbers;
  if (o.notArray) operands[1] = str;
  if (o.unknownArgument) operands[0] = 999;
  if (o.extraArgument) operands.push(bool);
  if (o.missingArgument) operands.pop();
  const types = [0, 5, 6, 4, 12, 8].map(core => cat(u8(0), [core, 0xffffffff, 0, 0].map(u32)));
  types.push(cat(u8(3), [0, 0xffffffff, 0, 1].map(u32)), cat(u8(3), [0, 0xffffffff, 1, 1].map(u32)));
  const schema = cat([0, types.length, 2, 0, 2].map(u32), types, [str, nat, 0, 0].map(u32));
  const effect = o.effect ?? 0;
  const contract = (index, start, count, effect) => cat([index, index, start, count, bool].map(u32), u8(effect));
  const contracts = cat(u32(2), u32(inputs.length), contract(0, 0, inputs.length, effect),
    contract(1, inputs.length, 0, 1), inputs.map(u32));
  const label = o.withArgs ? 'run_bytecode_args' : 'run_bytecode';
  const result = o.unknownResult ? 999 : o.unitResult ? unit : voidType;
  const call = o.legacy ? cat(u8(o.await ? 22 : 17), name(label), u8(inputs.length)) :
    cat(u8(o.opcode ?? 36), name(label), u8(operands.length), operands.map(u32), u32(result));
  const params = inputs.map((_, i) => 'p' + i), truth = cat(u8(0), u8(4), u8(1));
  const fn = (label, params, code, effect) => cat(name(label), u8(effect), u8(params.length),
    params.map(name), u32(code.length), code);
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(2),
    [schema, contracts, cat(u32(0), u32(0), u32(0))].map(section => cat(u32(section.length), section)),
    fn('entry', params, [...params.map(p => cat(u8(1), name(p))), call, u8(3), truth, u8(20)], effect),
    fn('main', [], [truth, u8(20)], 1));
}
const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-nested-wire-'));
const file = path.join(directory, 'nested.bc');
function check(options, accepted) {
  fs.writeFileSync(file, artifact(options));
  const result = spawnSync('./panack-vm', ['check', file], {encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, accepted ? 0 : 1, JSON.stringify(options) + ': ' + result.stdout + result.stderr);
  if (!accepted) assert.match(result.stdout + result.stderr, /error:/);
}
try {
  for (const withArgs of [false, true]) {
    check({withArgs}, true);
    for (const mutation of [{badBytes: true}, {unknownArgument: true}, {extraArgument: true},
      {missingArgument: true}, {unitResult: true}, {unknownResult: true}, {effect: 1}, {effect: 2},
      {legacy: true}, {legacy: true, await: true, effect: 2}, {opcode: 35}]) {
      check({withArgs, ...mutation}, false);
    }
  }
  check({withArgs: true, badArray: true}, false);
  check({withArgs: true, notArray: true}, false);
  console.log('typed nested invocation: Bytes, Array[Str], Void, effect and opcode contracts passed');
} finally {
  fs.rmSync(directory, {recursive: true, force: true});
}
