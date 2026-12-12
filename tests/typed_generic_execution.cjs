// Independent v10 wire vectors: no compiler type inference is assumed here.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {spawnSync} = require('node:child_process');
const cat = (...parts) => Buffer.concat(parts.flat());
const u8 = n => Buffer.from([n]);
const u16 = n => { const b = Buffer.alloc(2); b.writeUInt16BE(n); return b; };
const u32 = n => { const b = Buffer.alloc(4); b.writeUInt32BE(n); return b; };
const name = s => cat(u16(Buffer.byteLength(s)), Buffer.from(s));
const closed = 0xffffffff;
const type = (kind, target, binder = closed, start = 0, count = 0) =>
  cat(u8(kind), u32(target), u32(binder), u32(start), u32(count));
const record = (n, binder, field) => cat(u8(0), name(''), name(''), name('main'), name(n),
  u32(binder), u32(field), u32(1));
const contract = (fn, binder, start, count, result, effect = 1) =>
  cat(u32(fn), u32(binder), u32(start), u32(count), u32(result), u8(effect));
const load = n => cat(u8(1), name(n));
const field = n => cat(u8(13), name(n));
const construct = t => cat(u8(24), u32(t), u16(1));
const call = (n, types, arity = 1, op = 25) => cat(u8(op), name(n), u8(arity),
  (op === 25 || op === 29) ? cat(u8(types.length), types.map(u32)) : Buffer.alloc(0));
const fn = (n, parameters, code, flags = 1) => cat(name(n), u8(flags), u8(parameters.length),
  parameters.map(name), u32(code.length), code);
const ret = u8(20);
function artifact(options = {}) {
  // Message[T] stores only Str: its T is phantom. Envelope[T] stores T.
  // factory[T] constructs Message[T]; forward[T] forwards T to factory.
  const schemas = cat([2, 12, 5, 2, 8].map(u32), record('Message', 0, 0), record('Envelope', 1, 1),
    type(0, 5), type(0, 0), type(2, 0, 0), type(2, 0, 1), type(2, 0, 2), type(2, 0, 3),
    type(1, 0, closed, 0, 1), type(1, 0, closed, 1, 1), type(1, 1, closed, 2, 1),
    type(1, 0, closed, 3, 1), type(1, 0, closed, 4, 1), type(2, 0, 7),
    [0, 1, 6, 4, 5].map(u32), name('text'), u32(0), name('message'), u32(3),
    [1, 1, options.factoryGenerics ?? 1, 1, options.mainGeneric ?? 0, 0, 0, options.identityGenerics ?? 2].map(u32));
  const contracts = cat(u32(6), u32(5),
    contract(0, 2, 0, 1, 9, options.factoryEffect ?? 1), contract(1, 3, 1, 1, 10, options.forwardEffect ?? 1), contract(2, 7, 2, 1, 11),
    contract(3, 4, 3, 0, 8), contract(4, 5, 3, 1, 8), contract(5, 6, 4, 1, 0), [0, 0, 11, 8, 8].map(u32));
  const variants = cat(u32(0), u32(0), u32(0));
  return cat(Buffer.from('PANACKBC\0'), u16(options.version ?? 10), u16(6),
    [schemas, contracts, variants].map(s => cat(u32(s.length), s)),
    fn('factory', ['text'], [load('text'), construct(options.factoryType ?? 9), ret], options.factoryFlags ?? 1),
    fn('forward', ['text'], [load('text'), call(options.forwardTarget ?? 'factory', options.forwardTypes ?? [5],
      options.forwardArity ?? 1, options.forwardOpcode ?? 25),
      call('identity', options.identityTypes ?? [10, 0]), ret], options.forwardFlags ?? 1),
    fn('identity', ['value'], [load('value'), ret]),
    fn('main', [], [cat(u8(0), u8(3), u32(5), Buffer.from('hello')),
      options.mainDirect ? construct(6) : call('forward', options.mainTypes ?? [0]), construct(8), call('pass', []), ret]),
    fn('pass', ['value'], [load('value'), ret]),
    fn('read', ['value'], [load('value'), field('message'), field('text'), ret]));
}
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-generic-execution-'));
const file = path.join(dir, 'generic.bc');
function run(command, args, success = true, diagnostic) {
  const result = spawnSync(command, args, {encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  if (success) assert.equal(result.status, 0, result.stderr + result.stdout);
  else { assert.notEqual(result.status, 0); assert.match(result.stderr + result.stdout, diagnostic); }
  return result.stdout;
}
try {
  fs.writeFileSync(file, artifact());
  run('./panack-vm', ['run', file]);
  assert.match(run(path.resolve(process.argv[2]), [file]), /typed saved execution:/);
  if (process.argv[3]) assert.match(run(path.resolve(process.argv[3]), ['typed-artifact', file]), /allocation failures: ok/);
  fs.writeFileSync(file, artifact({identityGenerics: 64, identityTypes: [10, ...Array(63).fill(0)]}));
  run('./panack-vm', ['run', file]);
  assert.match(run(path.resolve(process.argv[2]), [file]), /typed saved execution:/);
  for (const [options, diagnostic] of [
    [{forwardTypes: []}, /unsupported typed execution profile/],
    [{forwardTypes: [5, 5]}, /unsupported typed execution profile/],
    [{forwardTypes: [4]}, /unsupported typed execution profile/], // another function's T
    [{forwardTypes: [2]}, /unsupported typed execution profile/], // declaration's T
    [{forwardTypes: [999]}, /unsupported typed execution profile/],
    [{identityTypes: [7, 0]}, /typed argument mismatch/],
    [{identityTypes: [10]}, /unsupported typed execution profile/],
    [{identityTypes: [10, 11]}, /unsupported typed execution profile/],
    [{forwardTypes: Array(65).fill(5)}, /typed call arity exceeds limit/],
    [{forwardArity: 65}, /typed call arity exceeds limit/],
    [{forwardArity: 0}, /call arity mismatch/],
    [{forwardOpcode: 17}, /unsupported typed execution profile/],
    [{factoryType: 10}, /unsupported typed execution profile/], // foreign binder in constructor
    [{factoryType: 7}, /typed return mismatch/], // same data, wrong phantom argument
    [{mainTypes: [1]}, /invalid typed record construction/], // Message[Nat] is not Message[Str]
    [{mainTypes: [4]}, /unsupported typed execution profile/],
    [{mainGeneric: 1}, /unsupported typed execution profile/],
    [{factoryFlags: 0}, /schema function signature mismatch/],
    [{factoryFlags: 0, factoryEffect: 0}, /pure function calls impure function/],
  ]) {
    fs.writeFileSync(file, artifact(options));
    run('./panack-vm', ['run', file], false, diagnostic);
  }
  const asyncBase = {factoryFlags:2, factoryEffect:2, forwardFlags:2, forwardEffect:2,
    forwardOpcode:29, mainDirect:true};
  fs.writeFileSync(file, artifact(asyncBase)); run('./panack-vm', ['check',file]);
  fs.writeFileSync(file, artifact({...asyncBase,factoryGenerics:64,forwardTypes:[5,...Array(63).fill(0)]}));
  run('./panack-vm',['check',file]);
  for (const [options, diagnostic] of [
    [{forwardTypes:[]}, /unsupported typed execution profile/],
    [{forwardTypes:[5,5]}, /unsupported typed execution profile/],
    [{forwardTypes:[4]}, /unsupported typed execution profile/],
    [{forwardTypes:[999]}, /unsupported typed execution profile/],
    [{forwardTypes:Array(65).fill(5)}, /typed call arity exceeds limit/],
    [{forwardArity:0}, /call arity mismatch/],
    [{forwardTarget:'print'}, /unsupported typed execution profile/],
    [{forwardFlags:1,forwardEffect:1}, /pure function calls impure function/],
    [{factoryFlags:1,factoryEffect:1}, /invalid async call effect/],
    [{forwardOpcode:25}, /invalid async call effect/],
  ]) {
    fs.writeFileSync(file, artifact({...asyncBase,...options}));
    run('./panack-vm', ['check',file], false, diagnostic);
  }
  // v9 cannot consume the extra call operands, even without schema sections.
  for (const opcode of [25,29]) {
    const legacy = cat(Buffer.from('PANACKBC\0'), u16(9), u16(1), fn('main', [], [call('main', [],0,opcode)]));
    fs.writeFileSync(file, legacy);
    run('./panack-vm', ['run', file], false, /unknown bytecode opcode/);
  }
  console.log('typed generic execution: saved calls, hidden environments, phantom identity and rejection passed');
} finally { fs.rmSync(dir, {recursive: true, force: true}); }
