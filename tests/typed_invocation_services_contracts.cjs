// Independent invocation/time/environment bytecode vectors. Check performs no host calls.
const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const cat = (...parts) => Buffer.concat(parts.flat());
const u8 = n => Buffer.from([n]);
const u16 = n => {const b = Buffer.alloc(2); b.writeUInt16BE(n); return b;};
const u32 = n => {const b = Buffer.alloc(4); b.writeUInt32BE(n); return b;};
const name = s => cat(u16(Buffer.byteLength(s)), Buffer.from(s));
const names = ['host_sleep', 'host_sleep_async', 'instant_now', 'instant_now_async',
  'environment_get', 'environment_has', 'environment_lookup_async', 'command_args',
  'host_arguments_async', 'host_stdout_async', 'host_stderr_async', 'host_exit_async', 'host_decode_utf8'];
const asynchronous = new Set([1, 3, 6, 8, 9, 10, 11]);
function artifact(o = {}) {
  const types = [], args = [], fields = [], records = [];
  function type(kind, target, children = [], binder = 0xffffffff) {
    const index = types.length, start = kind === 0 || kind === 2 ? 0 : args.length;
    args.push(...children);
    types.push(cat(u8(kind), u32(target), u32(binder), u32(start), u32(children.length)));
    return index;
  }
  function record(label, module, members = []) {
    const index = records.length, start = members.length ? fields.length : 0;
    for (let [field, expression] of members) {
      if (o.badField === field) field += '_wrong';
      if (o.badFieldType === field) expression = bool;
      fields.push(cat(name(field), u32(expression)));
    }
    records.push(cat(u8(o.badPackage === label ? 0 : 2), name(o.packageName === label ? 'other' : ''),
      name(o.packageVersion === label ? '1.0' : ''), name(o.badModule === label ? 'other.panack' : module),
      name(o.badName === label ? label + 'Other' : label), u32(index), u32(start), u32(members.length)));
    return index;
  }
  const nat = type(0, 0), bool = type(0, 4), str = type(0, 5), bytes = type(0, 6);
  const unit = type(0, 8), duration = type(0, 9), instant = type(0, 10);
  record('Result', 'core.panack'); record('Option', 'core.panack');
  const success = type(2, 0, [], 0), failure = type(2, 1, [], 0), optionParam = type(2, 0, [], 1);
  const error = type(1, record('HostError', 'host.panack', [['operation', str], ['code', str], ['native_code', nat]]));
  const clock = type(1, record('ClockError', 'time.panack'));
  const strings = type(3, 0, [o.wrongElement ? bytes : str]);
  const optional = type(1, 1, [o.wrongElement ? bytes : str]);
  const sleepResult = type(1, 0, [unit, o.wrongError ? clock : error]);
  const clockResult = type(1, 0, [instant, o.wrongError ? error : clock]);
  const signatures = [[[duration], sleepResult], [[duration], sleepResult], [[], clockResult], [[], clockResult],
    [[str], str], [[str], bool], [[str], optional], [[], strings], [[], strings], [[str], sleepResult], [[str], sleepResult],
    [[nat], unit], [[bytes], type(1, 0, [str, o.wrongError ? clock : error])]];
  const operation = o.operation ?? 0, [inputs, output] = signatures[operation];
  const effect = o.effect ?? (asynchronous.has(operation) ? 2 : 0), operands = [...inputs];
  if (o.badArgument !== undefined) operands[o.badArgument] = o.unknownArgument ? 999 : operation === 11 ? str : nat;
  if (o.extraArgument) operands.push(bool);
  const result = o.unknownResult ? 999 : o.wrongResult ? bytes : output;
  const schema = cat([records.length, types.length, args.length, fields.length, 6].map(u32),
    records, types, args.map(u32), fields, [2, 1, 0, 0, 0, 0].map(u32));
  const contract = (index, binder, start, count, output, effect) => cat([index, binder, start, count, output].map(u32), u8(effect));
  const contracts = cat(u32(2), u32(inputs.length), contract(0, 4, 0, inputs.length, bool, effect),
    contract(1, 5, inputs.length, 0, bool, 1), inputs.map(u32));
  const variants = cat([3, 5, 3, 0, 0, 2, 1, 2, 2, 3, 4, 1].map(u32),
    name(o.badOk ? 'Success' : 'Ok'), u32(0), u32(1), name('Error'), u32(1), u32(1),
    name(o.badNone ? 'Absent' : 'None'), u32(2), u32(0), name(o.badSome ? 'Present' : 'Some'), u32(2), u32(1),
    name(o.badClock ? 'Unavailable' : 'ClockUnavailable'), u32(3), u32(0),
    u32(o.swapResult ? failure : success), u32(o.swapResult ? success : failure), u32(optionParam));
  const operationName = o.name ?? names[operation];
  const instruction = o.legacy ? cat(u8(asynchronous.has(operation) ? 22 : 17), name(operationName), u8(inputs.length)) :
    cat(u8(o.opcode ?? 36), name(operationName), u8(o.arity ?? operands.length), operands.map(u32), u32(result));
  const params = inputs.map((_, i) => 'p' + i);
  const fn = (label, params, code, effect) => cat(name(label), u8(effect), u8(params.length), params.map(name), u32(code.length), code);
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(2),
    [schema, contracts, variants].map(section => cat(u32(section.length), section)),
    fn('entry', params, [...params.map(p => cat(u8(1), name(p))), instruction, u8(3), cat(u8(0), u8(4), u8(1)), u8(20)], effect),
    fn('main', [], [cat(u8(0), u8(4), u8(1)), u8(20)], 1));
}
if (require.main === module) {
const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-invocation-wire-'));
const file = path.join(directory, 'host.bc');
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
    // Pure decoding is legal in ordinary, pure and async functions.
    const pure = names[operation] === 'host_decode_utf8';
    check({operation, effect: 1}, pure);
    check({operation, effect: asynchronous.has(operation) ? 0 : 2}, pure);
    for (const mutation of [{legacy: true},
      {unknownResult: true}, {wrongResult: true}, {extraArgument: true}, {arity: 65}, {opcode: 35}])
      check({operation, ...mutation}, false);
    if (![2, 3, 7, 8].includes(operation)) {
      check({operation, badArgument: 0}, false);
      check({operation, badArgument: 0, unknownArgument: true}, false);
    }
  }
  for (const [declaration, operation] of [['Result', 0], ['HostError', 0], ['ClockError', 2], ['Option', 6]])
    for (const key of ['badPackage', 'badModule', 'badName', 'packageName', 'packageVersion'])
      check({operation, [key]: declaration}, false);
  for (const field of ['operation', 'code', 'native_code'])
    for (const key of ['badField', 'badFieldType']) check({[key]: field}, false);
  for (const operation of [0, 1, 2, 3, 9, 10, 12])
    for (const key of ['badOk', 'swapResult', 'wrongError']) check({operation, [key]: true}, false);
  for (const operation of [2, 3]) check({operation, badClock: true}, false);
  for (const operation of [6, 7, 8]) check({operation, wrongElement: true}, false);
  check({operation: 6, badNone: true}, false); check({operation: 6, badSome: true}, false);
  check({name: 'run_bytecode_args'}, false); check({name: 'process_exit'}, false);
  check({operation: 6, name: 'environment_get_async'}, false);
  check({operation: 8, name: 'command_args_async'}, false);
  console.log('typed invocation services: thirteen signatures, effects, operands and canonical clock/environment contracts passed');
} finally { fs.rmSync(directory, {recursive: true, force: true}); }

}
module.exports = {artifact};
