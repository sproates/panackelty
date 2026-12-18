// TCP bridge signatures assembled independently of source compilation. No sockets opened.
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
function artifact(options = {}) {
  const types = [], arguments_ = [], fields = [], records = [];
  function type(kind, target, args = [], binder = closed) {
    const index = types.length, start = kind === 0 || kind === 2 ? 0 : arguments_.length;
    arguments_.push(...args);
    types.push(cat(u8(kind), u32(target), u32(binder), u32(start), u32(args.length)));
    return index;
  }
  function record(label, module, binder, members = [], package_ = 2) {
    records.push(cat(u8(package_), name(''), name(''), name(module), name(label),
      u32(binder), u32(fields.length), u32(members.length)));
    fields.push(...members.map(([n, t]) => cat(name(n), u32(t))));
  }
  const nat = type(0, 0), str = type(0, 5), bytes = type(0, 6), unit = type(0, 8), bool = type(0, 4), integer = type(0, 1);
  const success = type(2, 0, [], 0), error = type(2, 1, [], 0);
  const result = payload => type(1, 0, [payload, options.errorBool ? bool : str]);
  const byteResult = result(bytes), unitResult = result(unit);
  const outcomes = type(3, 0, [unitResult]), outcomesResult = result(outcomes);
  const limits = type(1, 1), serviceLimits = type(1, 2), ready = type(1, 3), summary = type(1, 4);
  const summaryResult = result(summary);
  const context = options.generic ? type(2, 0, [], options.foreignBinder ? 0 : 5) : nat;
  const callback = (argument, returns) => type(5, options.callbackEffect ?? 2, [argument, returns]);
  const byteWorker = callback(bytes, byteResult);
  const streamWorker = callback(context, byteResult);
  const readyWorker = type(5, options.readyEffect ?? options.callbackEffect ?? 2,
    [ready, options.readyResultBytes ? byteResult : unitResult]);
  record(options.resultName ?? 'Result', 'core.panack', 0, [], options.resultPackage ?? 2);
  const boundedNames = ['clients', 'concurrency', 'request_limit', 'response_limit', 'client_timeout_ms', 'admission_timeout_ms', 'drain_ms'];
  record('TcpServerLimits', options.limitsModule ?? 'tcp.panack', 1,
    boundedNames.map((n, i) => [i === 0 ? options.firstLimitName ?? n : n, options.limitStr && i === 0 ? str : nat]), options.limitsPackage ?? 2);
  record('TcpServiceLimits', 'tcp_service.panack', 2,
    ['concurrency', 'request_limit', 'response_limit', 'client_timeout_ms', 'drain_ms'].map(n => [n, nat]));
  record('TcpServiceReady', options.readyModule ?? 'tcp_service.panack', 3,
    [['address', str], ['port', options.readyPortStr ? str : nat]]);
  record('TcpServiceSummary', options.summaryModule ?? 'tcp_service.panack', 4,
    ['accepted', 'succeeded', options.summaryField ?? 'failed'].map(n => [n, nat]));
  const operation = options.operation ?? 'tcp_serve_stream';
  const signatures = {
    tcp_exchange: [[str, nat, bytes, nat, nat], byteResult],
    tcp_serve: [[str, nat, byteWorker, limits], outcomesResult],
    tcp_serve_stream: [[str, nat, streamWorker, options.wrongContext ? str : options.wideContext ? integer : context, limits], outcomesResult],
    tcp_server_read_chunk: [[nat], byteResult],
    tcp_service: [[str, nat, streamWorker, options.wrongContext ? str : context, serviceLimits, readyWorker], summaryResult]
  };
  const [inputs, returns] = signatures[operation] ?? signatures.tcp_exchange;
  const instructionArgs = [...inputs];
  if (options.argumentIndex !== undefined) instructionArgs[options.argumentIndex] = options.argumentType ?? bool;
  if (options.extraArgument) instructionArgs.push(nat);
  const nativeResult = options.resultBool ? bool : options.resultBytes ? byteResult : returns;
  const schema = cat([records.length, types.length, arguments_.length, fields.length, 7].map(u32),
    records, types, arguments_.map(u32), fields, [2, 0, 0, 0, 0, options.generic ? 1 : 0, 0].map(u32));
  const effect = options.effect ?? 2;
  const contracts = cat(u32(2), u32(inputs.length), contract(0, 5, 0, inputs.length, bool, effect),
    contract(1, 6, inputs.length, 0, bool, 1), inputs.map(u32));
  const variants = cat([1, 2, 2, 0, 0, 2].map(u32),
    name(options.okName ?? 'Ok'), u32(0), u32(1), name('Error'), u32(1), u32(1),
    u32(options.swapPayloads ? error : success), u32(options.swapPayloads ? success : error));
  const awaitCode = options.legacyCall ? cat(u8(22), name(operation), u8(inputs.length)) :
    cat(u8(options.opcode ?? 34), name(operation), u8(options.arity ?? instructionArgs.length),
      instructionArgs.map(u32), u32(options.unknownResult ? 999 : nativeResult));
  const parameters = inputs.map((_, i) => 'p' + i);
  const entry = [...parameters.map(n => cat(u8(1), name(n))), awaitCode, u8(3), cat(u8(0), u8(4), u8(1)), u8(20)];
  return cat(Buffer.from('PANACKBC\0'), u16(options.version ?? 10), u16(2),
    [schema, contracts, variants].map(s => cat(u32(s.length), s)),
    fn('entry', parameters, entry, effect), fn('main', [], [cat(u8(0), u8(4), u8(1)), u8(20)], 1));
}
if (require.main === module) {
const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-tcp-wire-'));
const file = path.join(directory, 'tcp.bc');
function check(bytes, accepted, label) {
  fs.writeFileSync(file, bytes);
  const result = spawnSync('./panack-vm', ['check', file], {encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, accepted ? 0 : 1, label + ': ' + result.stdout + result.stderr);
  if (!accepted) assert.match(result.stdout + result.stderr, /error:/);
}
try {
  for (const operation of ['tcp_exchange', 'tcp_serve', 'tcp_serve_stream', 'tcp_server_read_chunk', 'tcp_service']) {
    check(artifact({operation}), true, operation + ' exact signature');
  }
  check(artifact({generic: true}), true, 'caller-bound worker and context');
  check(artifact({operation: 'tcp_service', generic: true}), true, 'generic service with concrete readiness contract');
  for (const [options, label] of [
    [{operation: '$tcp_exchange'}, 'legacy alias'], [{operation: 'print'}, 'unrelated native'],
    [{opcode: 30}, 'result-only instruction cannot carry argument contracts'],
    [{legacyCall: true}, 'legacy await cannot bypass typed TCP contracts'],
    [{argumentIndex: 0}, 'address type'], [{argumentIndex: 1}, 'port type'],
    [{argumentIndex: 2}, 'callback type'], [{argumentIndex: 4}, 'limits type'],
    [{argumentIndex: 0, argumentType: 999}, 'unknown argument schema'],
    [{unknownResult: true}, 'unknown result schema'], [{resultBool: true}, 'result shape'],
    [{resultBytes: true}, 'wrong nested result'], [{extraArgument: true}, 'extra native argument'],
    [{arity: 65}, 'argument count bound'], [{effect: 0}, 'ordinary caller'], [{effect: 1}, 'pure caller'],
    [{callbackEffect: 0}, 'ordinary worker'], [{callbackEffect: 1}, 'pure worker'],
    [{wrongContext: true}, 'worker context mismatch'], [{wideContext: true}, 'worker context cannot widen'],
    [{generic: true, foreignBinder: true}, 'foreign binder'],
    [{resultPackage: 0}, 'Result package identity'], [{resultName: 'PretendResult'}, 'Result declaration identity'],
    [{okName: 'Success'}, 'Result variant identity'], [{errorBool: true}, 'Result error type'],
    [{swapPayloads: true}, 'canonical Result payload parameter order'],
    [{limitsPackage: 0}, 'limits package identity'], [{limitsModule: 'pretend.panack'}, 'limits module identity'],
    [{firstLimitName: 'wrong'}, 'limits field name'], [{limitStr: true}, 'limits field type'],
    [{operation: 'tcp_service', readyModule: 'pretend.panack'}, 'ready module identity'],
    [{operation: 'tcp_service', readyPortStr: true}, 'ready field type'],
    [{operation: 'tcp_service', readyResultBytes: true}, 'ready result type'],
    [{operation: 'tcp_service', readyEffect: 0}, 'ordinary readiness callback'],
    [{operation: 'tcp_service', readyEffect: 1}, 'pure readiness callback'],
    [{operation: 'tcp_service', summaryModule: 'pretend.panack'}, 'summary module identity'],
    [{operation: 'tcp_service', summaryField: 'wrong'}, 'summary field identity'],
  ]) check(artifact(options), false, label);
  const wire = artifact(), operation = 'tcp_serve_stream';
  const offset = wire.indexOf(cat(u8(34), name(operation)));
  assert.ok(offset > 0);
  const operands = offset + 1 + 2 + Buffer.byteLength(operation) + 1;
  for (let n = 0; n < 24; n++) check(wire.subarray(0, operands + n), false, 'truncated schema operand ' + n);
  check(cat(Buffer.from('PANACKBC\0'), u16(9), u16(1), fn('main', [], [
    cat(u8(34), name('tcp_server_read_chunk'), u8(1), u32(0), u32(0)), u8(20)], 2)), false, 'v9 opcode rejection');
  console.log('typed TCP: independent operation, callback, nominal identity, generic scope and wire contracts passed');
} finally { fs.rmSync(directory, {recursive: true, force: true}); }

}
module.exports = {artifact};
