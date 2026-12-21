// Independent console/process metadata vectors. Verification performs no I/O.
const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const cat = (...parts) => Buffer.concat(parts.flat());
const u8 = n => Buffer.from([n]);
const u16 = n => { const b = Buffer.alloc(2); b.writeUInt16BE(n); return b; };
const u32 = n => { const b = Buffer.alloc(4); b.writeUInt32BE(n); return b; };
const name = s => cat(u16(Buffer.byteLength(s)), Buffer.from(s));
const closed = 0xffffffff;
const stems = ['console_input', 'console_output', 'process_run', 'process_run_isolated'];
const fn = (label, params, instructions, effect) => cat(name(label), u8(effect), u8(params.length),
  params.map(name), u32(instructions.length), instructions);
function artifact(options = {}) {
  const types = [], args = [], fields = [], records = [];
  function type(kind, target, children = [], binder = closed) {
    const index = types.length, start = kind === 0 || kind === 2 ? 0 : args.length;
    args.push(...children);
    types.push(cat(u8(kind), u32(target), u32(binder), u32(start), u32(children.length)));
    return index;
  }
  function record(label, module, members = []) {
    const index = records.length, start = members.length ? fields.length : 0;
    for (let [field, expression] of members) {
      if (options.badField === label + '.' + field) field += '_wrong';
      if (options.badFieldType === label + '.' + field) expression = bool;
      fields.push(cat(name(field), u32(expression)));
    }
    records.push(cat(u8(options.badPackage === label ? 0 : 2), name(options.packageName === label ? 'other' : ''),
      name(options.packageVersion === label ? '1.0' : ''), name(options.badModule === label ? 'other.panack' : module),
      name(options.badName === label ? label + 'Other' : label), u32(index), u32(start), u32(members.length)));
    return index;
  }
  const nat = type(0, 0), bool = type(0, 4), str = type(0, 5), bytes = type(0, 6), file = type(0, 7), unit = type(0, 8), duration = type(0, 9);
  record('Result', 'core.panack'); record('Option', 'core.panack');
  const success = type(2, 0, [], 0), failure = type(2, 1, [], 0), optionParam = type(2, 0, [], 1);
  const error = type(1, record('HostError', 'host.panack', [['operation', str], ['code', str], ['native_code', nat]]));
  const outputFields = [['exit_code', nat], ['signal', nat], ['stdout', bytes], ['stderr', bytes]];
  if (options.shortOutput) outputFields.pop();
  if (options.extraOutput) outputFields.push(['extra', nat]);
  if (options.swapOutput) [outputFields[0], outputFields[1]] = [outputFields[1], outputFields[0]];
  const output = type(1, record('ProcessOutput', options.modernOutput ? 'process/types.panack' : 'process/legacy.panack', outputFields));
  const strings = type(3, 0, [options.stringElementsBytes ? bytes : str]);
  const optionBytes = type(1, 1, [options.optionString ? str : bytes]);
  const resultTypes = new Map([optionBytes, unit, output, bytes, str].map(payload =>
    [payload, type(1, 0, [payload, options.errorString ? str : error])]));
  const signatures = [[[nat], optionBytes], [[str, bool, bool], unit],
    [[file, strings, bytes, file, strings, duration, nat], output],
    [[file, strings, bytes, file, strings, duration, nat], output]];
  const operation = options.operation ?? 2, async = options.async ?? false;
  const [inputs, payload] = signatures[operation], effect = options.effect ?? (async ? 2 : 0);
  const operands = [...inputs];
  if (options.argumentIndex !== undefined) operands[options.argumentIndex] = options.unknownArgument ? 999 :
    options.natArgument ? nat : (inputs[options.argumentIndex] === bool ? str : bool);
  if (options.extraArgument) operands.push(nat);
  const result = options.unknownResult ? 999 : options.bareResult ? payload : resultTypes.get(options.wrongPayload ? bytes : payload);
  const schema = cat([records.length, types.length, args.length, fields.length, 6].map(u32),
    records, types, args.map(u32), fields, [2, 1, 0, 0, 0, 0].map(u32));
  const contract = (index, binder, start, count, result, effect) => cat([index, binder, start, count, result].map(u32), u8(effect));
  const contracts = cat(u32(2), u32(inputs.length), contract(0, 4, 0, inputs.length, bool, effect),
    contract(1, 5, inputs.length, 0, bool, 1), inputs.map(u32));
  const variants = cat([2, 4, 3, 0, 0, 2, 1, 2, 2].map(u32),
    name(options.badOk ? 'Success' : 'Ok'), u32(0), u32(1), name('Error'), u32(1), u32(1),
    name(options.badNone ? 'Absent' : 'None'), u32(2), u32(0), name(options.badSome ? 'Present' : 'Some'), u32(2), u32(1),
    u32(options.swapResult ? failure : success), u32(options.swapResult ? success : failure), u32(options.badOptionPayload ? success : optionParam));
  const operationName = options.name ?? stems[operation] + (async ? '_async' : '');
  const instruction = options.legacy ? cat(u8(async ? 22 : 17), name(operationName), u8(inputs.length)) :
    cat(u8(options.opcode ?? 36), name(operationName), u8(options.arity ?? operands.length), operands.map(u32), u32(result));
  const params = inputs.map((_, i) => 'p' + i);
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(2),
    [schema, contracts, variants].map(section => cat(u32(section.length), section)),
    fn('entry', params, [...params.map(p => cat(u8(1), name(p))), instruction, u8(3), cat(u8(0), u8(4), u8(1)), u8(20)], effect),
    fn('main', [], [cat(u8(0), u8(4), u8(1)), u8(20)], 1));
}
if (require.main === module) {
const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-console-process-wire-'));
const file = path.join(directory, 'host.bc');
function check(options, accepted, label) {
  fs.writeFileSync(file, artifact(options));
  const result = spawnSync('./panack-vm', ['check', file], {encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, accepted ? 0 : 1, label + ': ' + result.stdout + result.stderr);
  if (!accepted) assert.match(result.stdout + result.stderr, /error:/);
}
try {
  for (let operation = 0; operation < stems.length; operation++) for (const async of [false, true]) {
    const base = {operation, async}, label = stems[operation] + (async ? '_async' : '');
    check(base, true, label);
    for (const mutation of [{legacy: true}, {effect: 1}, {effect: async ? 0 : 2},
      {unknownResult: true}, {bareResult: true}, {wrongPayload: true}, {extraArgument: true},
      {errorString: true}, {badModule: 'HostError'}, {badOk: true}, {swapResult: true}, {arity: 65}]) {
      check({...base, ...mutation}, false, label + ': ' + JSON.stringify(mutation));
    }
    for (let argumentIndex = 0; argumentIndex < [1, 3, 7, 7][operation]; argumentIndex++)
      check({...base, argumentIndex}, false, label + ' argument ' + argumentIndex);
  }
  for (const [declaration, operation] of [['Result', 0], ['Option', 0], ['HostError', 0], ['ProcessOutput', 2]]) {
    for (const key of ['badPackage', 'badModule', 'badName', 'packageName', 'packageVersion'])
      check({operation, [key]: declaration}, false, declaration + ' ' + key);
  }
  for (const field of ['HostError.operation', 'HostError.code', 'HostError.native_code',
    'ProcessOutput.exit_code', 'ProcessOutput.signal', 'ProcessOutput.stdout', 'ProcessOutput.stderr']) {
    for (const key of ['badField', 'badFieldType']) check({[key]: field}, false, key + ' ' + field);
  }
  for (const mutation of [{modernOutput: true}, {shortOutput: true}, {extraOutput: true}, {swapOutput: true},
    {stringElementsBytes: true}, {argumentIndex: 5, natArgument: true},
    {operation: 0, optionString: true}, {operation: 0, badNone: true}, {operation: 0, badSome: true},
    {operation: 0, badOptionPayload: true}, {argumentIndex: 0, unknownArgument: true},
    {name: 'process_exit'}, {name: '$process_run'}, {opcode: 35}]) check(mutation, false, JSON.stringify(mutation));
  console.log('typed console/process: eight signatures, all operands, effects, canonical Option and ProcessOutput passed');
} finally { fs.rmSync(directory, {recursive: true, force: true}); }

}
module.exports = {artifact};
