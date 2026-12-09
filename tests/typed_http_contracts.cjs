// Independent HTTP host-schema and native-operation vectors. No listeners opened.
const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const cat = (...parts) => Buffer.concat(parts.flat());
const u8 = n => Buffer.from([n]);
const u16 = n => { const b = Buffer.alloc(2); b.writeUInt16BE(n); return b; };
const u32 = n => { const b = Buffer.alloc(4); b.writeUInt32BE(n); return b; };
const name = s => cat(u16(Buffer.byteLength(s)), Buffer.from(s));
const closed = 0xffffffff;
const fn = (n, params, code, flags) => cat(name(n), u8(flags), u8(params.length),
  params.map(name), u32(code.length), code);
const contract = (index, binder, start, count, result, effect) =>
  cat(u32(index), u32(binder), u32(start), u32(count), u32(result), u8(effect));
const operations = [
  'http_state_create', 'http_state_context', 'http_state_setup_error', 'http_state_fail_setup', 'http_state_register',
  'http_writer_get_status', 'http_writer_get_headers', 'http_writer_reject', 'http_writer_status', 'http_writer_headers',
  'http_writer_commit', 'http_connection_writer', 'http_connection_routes', 'http_connection_fallback', 'http_connection_admit',
  'http_connection_invoke', 'http_listen_ordinary', 'http_listen_contextual', 'http_close', 'http_destroy',
  'http_body', 'http_body_size', 'http_body_append', 'http_connection_continue'
];
function artifact(options = {}) {
  const types = [], args = [];
  function type(kind, target, arguments_ = [], binder = closed) {
    const index = types.length, start = kind === 0 || kind === 2 ? 0 : args.length;
    args.push(...arguments_);
    types.push(cat(u8(kind), u32(target), u32(binder), u32(start), u32(arguments_.length)));
    return index;
  }
  const nat = type(0, 0), str = type(0, 5), bytes = type(0, 6), unit = type(0, 8), bool = type(0, 4), integer = type(0, 1);
  const success = type(2, 0, [], 0), error = type(2, 1, [], 0), optionParam = type(2, 0, [], 1);
  const result = type(1, 0, [unit, options.errorBool ? bool : str]);
  const bytesResult = type(1, 0, [bytes, str]);
  const optionStr = type(1, 1, [str]), optionNat = type(1, 1, [nat]);
  const strings = type(3, 0, [str]), headers = type(3, 0, [strings]);
  const response = type(8, options.responseTarget ?? 2, options.responseArgument ? [nat] : [], options.hostBinder ?? closed);
  const context = options.generic ? type(2, 0, [], options.foreignBinder ? 0 : 2) : nat;
  const handler = type(5, options.handlerEffect ?? 2, [bytes, response, result]);
  const contextual = type(5, options.handlerEffect ?? 2, [options.handlerContextInt ? integer : context, bytes, response, result]);
  const ordinaryState = type(8, 0, [unit, handler]);
  const state = type(8, options.serverTarget ?? 0,
    options.serverArity === 1 ? [context] : [context, options.handlerBool ? bool : contextual]);
  const connection = type(8, 1, options.connectionArity === 1 ? [bytes] : [bytes, response]);
  const workerConnection = options.workerRequestNat ? type(8, 1, [nat, response]) : connection;
  const worker = type(5, options.workerEffect ?? 2, [workerConnection, options.workerResultBool ? bool : result]);
  let nestedHost = nat;
  for (let depth = 1; depth < (options.hostDepth ?? 1); depth++) nestedHost = type(8, 0, [nestedHost, nat]);
  const record = (label, binder, package_) => cat(u8(package_), name(''), name(''), name('core.panack'), name(label), u32(binder), u32(0), u32(0));
  const schema = cat([2, types.length, args.length, 0, 4].map(u32),
    record('Result', 0, options.resultPackage ?? 2), record('Option', 1, options.optionPackage ?? 2),
    types, args.map(u32), [2, 1, options.generic ? 1 : 0, 0].map(u32));
  const signatures = {
    http_state_create: [[str, nat, context], state, 0],
    http_state_context: [[state], context, 1],
    http_state_setup_error: [[state], optionStr, 0],
    http_state_fail_setup: [[state], unit, 0],
    http_state_register: [[state, str, str, contextual], unit, 0],
    http_writer_get_status: [[response], nat, 0],
    http_writer_get_headers: [[response], headers, 0],
    http_writer_reject: [[response], unit, 0],
    http_writer_status: [[response, nat], unit, 0],
    http_writer_headers: [[response, headers], unit, 0],
    http_writer_commit: [[response, bytes], unit, 0],
    http_connection_writer: [[connection], response, 0],
    http_connection_routes: [[connection], headers, 0],
    http_connection_fallback: [[connection], bool, 0],
    http_connection_admit: [[connection], bool, 0],
    http_connection_invoke: [[connection, optionNat, bytes, response], result, 2],
    http_listen_ordinary: [[ordinaryState, worker], result, 2],
    http_listen_contextual: [[state, worker], result, 2],
    http_close: [[state], result, 2],
    http_destroy: [[state], result, 2],
    http_body: [[connection], bytes, 0],
    http_body_size: [[connection], nat, 0],
    http_body_append: [[connection, bytes, nat, nat], bool, 0],
    http_connection_continue: [[connection], bytesResult, 2]
  };
  const operation = options.operation ?? 'http_listen_contextual';
  const [inputs, returns, nativeEffect] = signatures[operation] ?? signatures.http_close;
  const effect = options.effect ?? nativeEffect, operands = [...inputs];
  if (options.argumentIndex !== undefined) operands[options.argumentIndex] = options.argumentType ?? bool;
  if (options.extraArgument) operands.push(nat);
  const contracts = cat(u32(2), u32(inputs.length), contract(0, 2, 0, inputs.length, bool, effect),
    contract(1, 3, inputs.length, 0, bool, 1), inputs.map(u32));
  const variants = cat([2, 4, 3, 0, 0, 2, 1, 2, 2].map(u32),
    name(options.okName ?? 'Ok'), u32(0), u32(1), name('Error'), u32(1), u32(1),
    name('None'), u32(2), u32(0), name(options.someName ?? 'Some'), u32(2), u32(1),
    u32(options.swapResult ? error : success), u32(options.swapResult ? success : error), u32(optionParam));
  const instruction = options.legacy ? cat(u8(nativeEffect === 2 ? 22 : 17), name(operation), u8(inputs.length)) :
    cat(u8(35), name(operation), u8(options.arity ?? operands.length), operands.map(u32),
      u32(options.unitResult ? result : options.resultType ?? returns));
  const params = inputs.map((_, i) => 'p' + i);
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(2),
    [schema, contracts, variants].map(s => cat(u32(s.length), s)),
    fn('entry', params, [...params.map(n => cat(u8(1), name(n))), instruction, u8(3), cat(u8(0), u8(4), u8(1)), u8(20)], effect),
    fn('main', [], [cat(u8(0), u8(4), u8(1)), u8(20)], 1));
}
const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-http-wire-'));
const file = path.join(directory, 'http.bc');
function check(bytes, accepted, label) {
  fs.writeFileSync(file, bytes);
  const result = spawnSync('./panack-vm', ['check', file], {encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, accepted ? 0 : 1, label + ': ' + result.stdout + result.stderr);
  if (!accepted) assert.match(result.stdout + result.stderr, /error:/);
}
try {
  for (const operation of operations) {
    check(artifact({operation}), true, operation + ' signature');
    check(artifact({operation, legacy: true}), false, operation + ' cannot bypass host contracts');
    check(artifact({operation, resultType: 999}), false, operation + ' result scope');
  }
  check(artifact({generic: true}), true, 'generic context and handler agree');
  check(artifact({operation: 'http_state_context', generic: true}), true, 'pure generic context projection');
  check(artifact({operation: 'http_state_create', handlerBool: true}), true, 'server H remains generic until listen');
  check(artifact({hostDepth: 32}), true, 'host argument depth 32');
  check(artifact({hostDepth: 33}), false, 'host argument depth 33 exceeds schema bound');
  for (const [options, label] of [
    [{operation: 'print'}, 'unrelated native'], [{operation: 'http_bytes_slice'}, 'existing scalar helper stays separate'],
    [{responseTarget: 6}, 'unknown host target'], [{responseArgument: true}, 'response host arity'],
    [{hostBinder: 0}, 'host cannot name binder'], [{serverArity: 1}, 'server host arity'],
    [{connectionArity: 1}, 'connection host arity'], [{serverTarget: 1}, 'server operation rejects connection'],
    [{handlerEffect: 0}, 'ordinary route handler'], [{handlerEffect: 1}, 'pure route handler'],
    [{workerEffect: 0}, 'ordinary connection worker'], [{workerEffect: 1}, 'pure connection worker'],
    [{workerRequestNat: true}, 'connection worker request mismatch'], [{workerResultBool: true}, 'connection worker result mismatch'],
    [{handlerContextInt: true}, 'handler context cannot widen'], [{handlerBool: true}, 'listen requires callable H'],
    [{generic: true, foreignBinder: true}, 'foreign generic binder'],
    [{argumentIndex: 0}, 'server argument schema'], [{argumentIndex: 1}, 'worker argument schema'],
    [{argumentIndex: 0, argumentType: 999}, 'unknown argument schema'], [{extraArgument: true}, 'native arity'],
    [{arity: 65}, 'operand bound'], [{effect: 0}, 'ordinary function cannot listen'], [{effect: 1}, 'pure function cannot listen'],
    [{operation: 'http_writer_status', effect: 1}, 'pure function cannot mutate writer'],
    [{operation: 'http_connection_continue', unitResult: true}, 'continue native returns bytes before wrapper maps to Unit'],
    [{resultPackage: 0}, 'canonical Result package'], [{okName: 'Success'}, 'canonical Result variant'],
    [{swapResult: true}, 'canonical Result parameter layout'], [{errorBool: true}, 'canonical error type'],
    [{operation: 'http_state_setup_error', optionPackage: 0}, 'canonical Option package'],
    [{operation: 'http_state_setup_error', someName: 'Present'}, 'canonical Option variant'],
  ]) check(artifact(options), false, label);
  const wire = artifact(), operation = 'http_listen_contextual';
  const offset = wire.indexOf(cat(u8(35), name(operation)));
  assert.ok(offset > 0);
  const operands = offset + 1 + 2 + Buffer.byteLength(operation) + 1;
  for (let n = 0; n < 12; n++) check(wire.subarray(0, operands + n), false, 'truncated schema operand ' + n);
  check(cat(Buffer.from('PANACKBC\0'), u16(9), u16(1), fn('main', [], [
    cat(u8(35), name('http_close'), u8(1), u32(0), u32(0)), u8(20)], 2)), false, 'v9 opcode rejection');
  console.log('typed HTTP: independent host types, native signatures, callback relations, effects and wire contracts passed');
} finally { fs.rmSync(directory, {recursive: true, force: true}); }
