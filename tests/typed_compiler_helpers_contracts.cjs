// Independent compiler-service metadata: check admission without invoking host I/O.
const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const cat = (...parts) => Buffer.concat(parts.flat());
const u8 = n => Buffer.from([n]);
const u16 = n => {const b = Buffer.alloc(2); b.writeUInt16BE(n); return b;};
const u32 = n => {const b = Buffer.alloc(4); b.writeUInt32BE(n); return b;};
const name = s => cat(u16(Buffer.byteLength(s)), Buffer.from(s));
const names = ['path_resolve', 'read_file', 'read_bytes', 'write_bytes',
  'file_exists', 'print', 'eprint', 'process_exit'];
const nat = 0, str = 1, bytes = 2, bool = 3, voidType = 4, unit = 5, array = 6;
function artifact(o = {}) {
  const operation = o.operation ?? 0;
  const signatures = [[[str], str], [[str], str], [[str], bytes], [[str, bytes], voidType],
    [[str], bool], [[o.printed ?? str], voidType], [[o.printed ?? str], voidType], [[nat], voidType]];
  const [inputs, output] = signatures[operation], operands = [...inputs];
  if (o.badArgument !== undefined) operands[o.badArgument] = o.unknownArgument ? 999 : bool;
  if (o.argumentType !== undefined) operands[0] = o.argumentType;
  if (o.extraArgument) operands.push(bool);
  const types = [0, 5, 6, 4, 12, 8].map(core => cat(u8(0), [core, 0xffffffff, 0, 0].map(u32)));
  types.push(cat(u8(3), [0, 0xffffffff, 0, 1].map(u32)));
  const schema = cat([0, types.length, 1, 0, 2].map(u32), types, u32(nat), u32(0), u32(0));
  const effect = o.effect ?? 0;
  const contract = (index, start, count, result, effect) =>
    cat([index, index, start, count, result].map(u32), u8(effect));
  const contracts = cat(u32(2), u32(inputs.length), contract(0, 0, inputs.length, bool, effect),
    contract(1, inputs.length, 0, bool, 1), inputs.map(u32));
  const result = o.unknownResult ? 999 : o.wrongResult ? unit : output;
  const call = o.legacy ? cat(u8(17), name(names[operation]), u8(inputs.length)) :
    cat(u8(o.opcode ?? 36), name(o.name ?? names[operation]), u8(operands.length), operands.map(u32), u32(result));
  const params = inputs.map((_, i) => 'p' + i);
  const truth = cat(u8(0), u8(4), u8(1));
  const fn = (label, params, code, effect) =>
    cat(name(label), u8(effect), u8(params.length), params.map(name), u32(code.length), code);
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(2),
    [schema, contracts, cat(u32(0), u32(0), u32(0))].map(section => cat(u32(section.length), section)),
    fn('entry', params, [...params.map(p => cat(u8(1), name(p))), call, u8(3), truth, u8(20)], effect),
    fn('main', [], [truth, u8(20)], 1));
}
const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-compiler-wire-'));
const file = path.join(directory, 'helpers.bc');
function check(options, accepted) {
  fs.writeFileSync(file, artifact(options));
  const result = spawnSync('./panack-vm', ['check', file], {encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, accepted ? 0 : 1, JSON.stringify(options) + ': ' + result.stdout + result.stderr);
  if (!accepted) assert.match(result.stdout + result.stderr, /error:/);
}
try {
  for (let operation = 0; operation < names.length; operation++) {
    check({operation}, true);
    for (const mutation of [{legacy: true}, {effect: 1}, {effect: 2}, {unknownResult: true},
      {wrongResult: true}, {extraArgument: true}, {opcode: 35}, {name: 'unlisted_compiler_helper'},
      {badArgument: 0, unknownArgument: true}]) check({operation, ...mutation}, false);
    if (operation !== 5 && operation !== 6) check({operation, badArgument: 0}, false);
  }
  check({operation: 3, badArgument: 1}, false);
  for (const operation of [5, 6]) {
    for (const printed of [nat, bytes, bool, unit, array]) check({operation, printed}, true);
    check({operation, printed: voidType}, false);
    // Keep the function parameter valid so this reaches the print signature check.
    check({operation, argumentType: voidType}, false);
  }
  console.log('typed compiler helpers: independent argument/result, effect and opcode contracts passed');
} finally {
  fs.rmSync(directory, {recursive: true, force: true});
}
