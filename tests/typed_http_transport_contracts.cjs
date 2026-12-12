// Independent metadata vectors for the existing outbound HTTP APIs. No network I/O.
const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const cat = (...parts) => Buffer.concat(parts.flat());
const u8 = n => Buffer.from([n]);
const u16 = n => { const b = Buffer.alloc(2); b.writeUInt16BE(n); return b; };
const u32 = n => { const b = Buffer.alloc(4); b.writeUInt32BE(n); return b; };
const name = s => cat(u16(Buffer.byteLength(s)), Buffer.from(s));
const closed = 0xffffffff;
const operations = ['http_transport_exchange', 'http_stream_open', 'http_stream_read', 'http_stream_close',
  'http_stream_open_typed', 'http_stream_read_typed', 'http_stream_close_typed',
  'http_stream_open_async', 'http_stream_read_async', 'http_stream_close_async'];

function artifact(options = {}) {
  const types = [], arguments_ = [];
  function type(kind, target, children = [], binder = closed) {
    const index = types.length, start = kind === 0 || kind === 2 ? 0 : arguments_.length;
    arguments_.push(...children);
    types.push(cat(u8(kind), u32(target), u32(binder), u32(start), u32(children.length)));
    return index;
  }
  const nat = type(0, 0), bool = type(0, 4), str = type(0, 5), bytes = type(0, 6);
  const unit = type(0, 8), duration = type(0, 9);
  const success = type(2, 0, [], 0), failure = type(2, 1, [], 0);
  const stream = type(8, options.hostTarget ?? 3, options.hostArgument ? [nat] : [], options.hostBinder ?? closed);
  const results = new Map([nat, bytes, unit, stream].map(payload => [payload,
    type(1, 0, [payload, options.errorBool ? bool : str])]));
  const legacyOpen = [str, nat, bool, bytes, nat, nat];
  const typedOpen = [str, nat, bool, bytes, nat, duration];
  const signatures = [
    [legacyOpen, bytes, 2], [legacyOpen, nat, 0], [[nat], bytes, 0], [[nat], unit, 0],
    [typedOpen, stream, 0], [[stream], bytes, 0], [[stream], unit, 0],
    [typedOpen, stream, 2], [[stream], bytes, 2], [[stream], unit, 2]
  ];
  const operation = options.operation ?? 7;
  const [inputs, payload, nativeEffect] = signatures[operation];
  const effect = options.effect ?? nativeEffect, operands = [...inputs];
  const alternatives = {nat, duration, bool, stream, bytes, unit};
  if (options.argumentIndex !== undefined) operands[options.argumentIndex] = alternatives[options.argumentType] ?? 999;
  if (options.extraArgument) operands.push(nat);
  const result = options.bareResult ? payload : options.resultType === 'unknown' ? 999 :
    results.get(alternatives[options.resultType] ?? payload);
  const declaration = cat(u8(options.package ?? 2), name(''), name(''), name(options.module ?? 'core.panack'),
    name('Result'), u32(0), u32(0), u32(0));
  const schema = cat([1, types.length, arguments_.length, 0, 3].map(u32), declaration,
    types, arguments_.map(u32), [2, 0, 0].map(u32));
  const contract = (index, binder, start, count, result, effect) =>
    cat([index, binder, start, count, result].map(u32), u8(effect));
  const contracts = cat(u32(2), u32(inputs.length), contract(0, 1, 0, inputs.length, bool, effect),
    contract(1, 2, inputs.length, 0, bool, 1), inputs.map(u32));
  const variants = cat([1, 2, 2, 0, 0, 2].map(u32), name(options.okName ?? 'Ok'), u32(0), u32(1),
    name('Error'), u32(1), u32(1), u32(options.swapPayloads ? failure : success), u32(options.swapPayloads ? success : failure));
  const operationName = options.name ?? operations[operation];
  const instruction = options.legacy ? cat(u8(nativeEffect === 2 ? 22 : 17), name(operationName), u8(inputs.length)) :
    cat(u8(35), name(operationName), u8(options.arity ?? operands.length), operands.map(u32), u32(result));
  const params = inputs.map((_, i) => 'p' + i);
  const fn = (label, parameters, instructions, flags) => cat(name(label), u8(flags), u8(parameters.length),
    parameters.map(name), u32(instructions.length), instructions);
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(2),
    [schema, contracts, variants].map(section => cat(u32(section.length), section)),
    fn('entry', params, [...params.map(p => cat(u8(1), name(p))), instruction, u8(3), cat(u8(0), u8(4), u8(1)), u8(20)], effect),
    fn('main', [], [cat(u8(0), u8(4), u8(1)), u8(20)], 1));
}

const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-http-transport-wire-'));
const file = path.join(directory, 'transport.bc');
function check(options, accepted, label) {
  fs.writeFileSync(file, artifact(options));
  const result = spawnSync('./panack-vm', ['check', file], {encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, accepted ? 0 : 1, label + ': ' + result.stdout + result.stderr);
  if (!accepted) assert.match(result.stdout + result.stderr, /error:/);
}
try {
  for (let operation = 0; operation < operations.length; operation++) {
    const label = operations[operation];
    check({operation}, true, label);
    check({operation, legacy: true}, false, label + ' requires explicit contracts');
    check({operation, effect: 1}, false, label + ' is impure');
    check({operation, effect: operation === 0 || operation >= 7 ? 0 : 2}, false, label + ' blocking/async boundary');
    check({operation, resultType: 'unknown'}, false, label + ' unknown result schema');
    check({operation, bareResult: true}, false, label + ' requires canonical Result');
    check({operation, argumentIndex: 0, argumentType: 'bool'}, false, label + ' argument type');
    check({operation, extraArgument: true}, false, label + ' native arity');
    check({operation, errorBool: true}, false, label + ' string error');
  }
  for (const [options, label] of [
    [{operation: 0, argumentIndex: 5, argumentType: 'duration'}, 'exchange timeout stays Nat'],
    [{operation: 1, argumentIndex: 5, argumentType: 'duration'}, 'legacy timeout stays Nat'],
    [{operation: 4, argumentIndex: 5, argumentType: 'nat'}, 'ordinary public timeout is Duration'],
    [{operation: 7, argumentIndex: 5, argumentType: 'nat'}, 'async public timeout is Duration'],
    [{operation: 1, resultType: 'stream'}, 'legacy open returns Nat'],
    [{operation: 7, resultType: 'nat'}, 'public open returns opaque stream'],
    [{operation: 2, argumentIndex: 0, argumentType: 'stream'}, 'legacy read takes Nat'],
    [{operation: 8, argumentIndex: 0, argumentType: 'nat'}, 'public read takes opaque stream'],
    [{operation: 9, resultType: 'bytes'}, 'close returns Unit'],
    [{hostTarget: 2}, 'response writer is not a stream'], [{hostTarget: 4}, 'digest context is not a stream'], [{hostTarget: 5}, 'gzip decoder is not a stream'], [{hostTarget: 6}, 'directory stage is not a stream'], [{hostTarget: 7}, 'unknown host target'],
    [{hostArgument: true}, 'stream is nullary'], [{hostBinder: 0}, 'stream cannot name binder'],
    [{package: 0}, 'Result package identity'], [{module: 'other.panack'}, 'Result module identity'],
    [{okName: 'Success'}, 'Result variant identity'], [{swapPayloads: true}, 'Result payload slots'],
    [{arity: 65}, 'operand bound'], [{argumentIndex: 0}, 'unknown argument schema'],
    [{operation: 0, name: '$http_transport_exchange'}, 'legacy alias rejected'],
    [{name: 'http_bytes_slice'}, 'scalar helper stays separate']
  ]) check(options, false, label);
  console.log('typed HTTP transport: all ten native signatures, effects, stream identity and canonical result contracts passed');
} finally { fs.rmSync(directory, {recursive: true, force: true}); }
