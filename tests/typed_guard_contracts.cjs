// Guard schema contracts exercised independently of source compilation.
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
const node = (tag, literal = '', left = 0, right = 0) =>
  cat(u8(tag), u32(left), u32(right), name(literal));
const descriptor = (declaration = 0, base = 0, start = 0, count = 1) =>
  cat(u32(declaration), u32(base), u32(start), u32(count));
const integer = (value, signed = false) => {
  const number = BigInt(value), negative = number < 0n;
  assert.ok(signed || !negative);
  let hex = (negative ? -number : number).toString(16);
  if (hex.length % 2) hex = '0' + hex;
  const magnitude = number === 0n ? Buffer.alloc(0) : Buffer.from(hex, 'hex');
  return cat(u8(0), u8(signed ? 1 : 0), signed ? u8(negative ? 1 : 0) : [], u16(magnitude.length), magnitude);
};
const convert = (source, target) => cat(u8(26), u32(source), u32(target));
const call = (target, count) => cat(u8(17), name(target), u8(count));
const ret = u8(20);
function artifact(options = {}) {
  const first = options.nodes ?? [node(3, '1')];
  const second = options.secondNodes;
  const nodes = [...first, ...(second ?? [])];
  const descriptors = options.descriptors ?? [descriptor(0, options.base ?? 0, 0, first.length),
    ...(second ? [descriptor(1, 0, first.length, second.length)] : [])];
  const trailer = options.trailer ?? cat(Buffer.from('GRD1'), u32(descriptors.length), u32(nodes.length), descriptors, nodes);
  const declaration = (label, binder) => cat(u8(0), name(''), name(''), name('main'), name(label),
    u32(binder), u32(0), u32(0));
  const schema = cat([second ? 2 : 1, second ? 5 : 4, 1, 0, second ? 3 : 2].map(u32), declaration('Positive', 0),
    second ? declaration('Range', 1) : [],
    type(0, options.core ?? 0), type(options.guardKind ?? 7, options.target ?? 0,
      options.guardBinder ?? closed, 0, options.guardArity ?? 0),
    type(6, 0, closed, 0, 1), type(0, 5), second ? type(7, 1) : [], u32(1),
    u32(options.declarationArity ?? 0), u32(0), second ? u32(0) : [], trailer);
  const contracts = cat(u32(1), u32(0), u32(0), u32(second ? 2 : 1), u32(0), u32(0),
    u32(options.result ?? 1), u8(0));
  const code = options.code ?? [integer(options.value ?? 7, options.core === 1), ret];
  const fn = cat(name('main'), u8(0), u8(0), u32(code.length), code);
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(1),
    [schema, contracts, cat(u32(0), u32(0), u32(0))].map(s => cat(u32(s.length), s)), fn);
}
function manyLiterals() {
  // Above the names budget, below the independently bounded schema-section size.
  const declarations = [], types = [type(0, 0)], descriptors = [], nodes = [];
  for (let guard = 0; guard < 10; guard++) {
    declarations.push(cat(u8(0), name(''), name(''), name('main'), name('Guard' + guard),
      u32(guard), u32(0), u32(0)));
    types.push(type(7, guard));
    const local = [node(0, '9'.repeat(256))];
    for (let i = 0; i < 31; i++) {
      const previous = local.length - 1, comparison = local.length;
      local.push(node(0, '9'.repeat(256)), node(6, '', previous, comparison));
    }
    descriptors.push(descriptor(guard, 0, nodes.length, local.length));
    nodes.push(...local);
  }
  const schema = cat([10, 11, 0, 0, 11].map(u32), declarations, types,
    Array(11).fill(u32(0)), Buffer.from('GRD1'), u32(10), u32(nodes.length), descriptors, nodes);
  const contracts = cat(u32(1), u32(0), u32(0), u32(10), u32(0), u32(0), u32(10), u8(0));
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(1),
    [schema, contracts, cat(u32(0), u32(0), u32(0))].map(s => cat(u32(s.length), s)),
    name('main'), u8(0), u8(0), u32(2), integer(7), ret);
}
const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-guards-wire-'));
const file = path.join(directory, 'guard.bc');
function run(options, accepted, label, command = 'run') {
  runBytes(artifact(options), accepted, label, command);
}
function runBytes(bytes, accepted, label, command = 'run') {
  fs.writeFileSync(file, bytes);
  const result = spawnSync('./panack-vm', [command, file], {encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, accepted ? 0 : 1, label + ': ' + result.stdout + result.stderr);
  if (!accepted) assert.match(result.stdout + result.stderr, /error:/);
}
try {
  run({}, true, 'guarded result independently checked');
  runBytes(manyLiterals(), true, 'literal storage independent of declaration name budget');
  run({value: 0}, false, 'false result predicate');
  for (const [tag, good, bad] of [[0, 6, 7], [1, 7, 8], [2, 8, 7], [3, 7, 6], [4, 7, 6], [5, 6, 7]]) {
    run({nodes: [node(tag, '7')], value: good}, true, 'comparison success ' + tag);
    run({nodes: [node(tag, '7')], value: bad}, false, 'comparison boundary ' + tag);
  }
  run({core: 1, nodes: [node(0, '-1')], value: -2}, true, 'negative Int guard');
  run({core: 1, nodes: [node(0, '-1')], value: -1}, false, 'negative Int boundary');
  const large = '9'.repeat(256);
  run({nodes: [node(4, large)], value: large}, true, 'maximum literal digit count');
  const conjunction = [node(3, '1'), node(1, '10'), node(6, '', 0, 1)];
  run({nodes: conjunction}, true, 'conjunction');
  run({nodes: conjunction, value: 11}, false, 'conjunction upper boundary');
  run({secondNodes: conjunction, result: 4}, true, 'second guard uses local node indexes');
  run({secondNodes: conjunction, result: 4, value: 11}, false, 'second guard checks its own range');
  run({secondNodes: [node(3, '1'), node(1, '10'), node(6, '', 1, 2)], result: 4}, false,
    'second guard rejects absolute predecessor indexes', 'check');
  const disjunction = [node(4, '0'), node(4, '7'), node(7, '', 0, 1)];
  run({nodes: disjunction}, true, 'disjunction');
  run({nodes: disjunction, value: 1}, false, 'disjunction failure');
  run({nodes: [node(4, '0'), node(8, '', 0)]}, true, 'negation');
  run({nodes: [node(4, '0'), node(8, '', 0)], value: 0}, false, 'negation failure');
  const deepest = [node(4, '0'), ...Array.from({length: 63}, (_, i) => node(8, '', i))];
  run({nodes: deepest}, true, 'maximum predicate depth is separate from type depth');
  run({nodes: [...deepest, node(8, '', 63)]}, false, 'predicate node limit', 'check');
  run({code: [integer(7), convert(0, 1), convert(1, 0), ret], result: 0}, true, 'guard admission and base conversion');
  run({code: [integer(0), convert(0, 1), ret]}, false, 'conversion checks predicate');
  run({code: [cat(u8(0), u8(3), u32(3), Buffer.from('bad')), ret]}, false, 'guard requires numeric value');
  run({code: [integer(7), cat(u8(33), name('state_create'), u32(2)), call('state_read', 1), ret]}, true, 'guarded State round trip');
  run({code: [integer(0), cat(u8(33), name('state_create'), u32(2)), call('state_read', 1), ret]}, false, 'State creation checks predicate');
  for (const [options, label] of [
    [{guardKind: 1}, 'guard cannot masquerade as record'],
    [{target: 1}, 'guard declaration required'],
    [{guardBinder: 0}, 'guard expression cannot bind parameters'],
    [{guardArity: 1}, 'guard has no type arguments'],
    [{declarationArity: 1}, 'generic guarded declaration unsupported'],
    [{base: 1}, 'guard cannot be its own base'],
    [{base: 3}, 'numeric predicate cannot use string base'],
    [{core: 2}, 'decimal base unsupported'],
    [{nodes: []}, 'empty predicate'],
    [{nodes: [node(9)]}, 'unknown predicate'],
    [{nodes: [node(9)], result: 0}, 'unused guard metadata still checked'],
    [{nodes: [node(3, '1', 1)]}, 'comparison cannot reference nodes'],
    [{nodes: [node(6, '', 0, 0)]}, 'Boolean cannot reference itself'],
    [{nodes: [node(3, '1'), node(8, '1', 0)]}, 'Boolean cannot carry literal'],
    [{nodes: [node(3, '1'), node(8, '', 0, 1)]}, 'NOT right slot reserved'],
    [{nodes: [node(3, '1'), node(3, '2')]}, 'unused predicate rejected'],
    [{descriptors: [descriptor(0, 0, 1, 1)]}, 'predicate ranges partition table'],
    [{descriptors: [descriptor(), descriptor()]}, 'duplicate declaration rejected'],
    [{trailer: Buffer.from('GRD')}, 'partial trailer'],
    [{trailer: cat(Buffer.from('GRD2'), u32(0), u32(0))}, 'unknown trailer'],
    [{trailer: Buffer.alloc(0)}, 'guard requires descriptor'],
    [{trailer: cat(Buffer.from('GRD1'), u32(1), u32(1), descriptor(), node(3, '1'), u8(0))}, 'trailing extension bytes'],
  ]) run(options, false, label, 'check');
  for (const literal of ['', '+1', '-0', '01', '-01', ' 1', '1 ', '1.0', '1e2', '9'.repeat(257)]) {
    run({nodes: [node(3, literal)]}, false, 'noncanonical or oversized literal ' + literal.slice(0, 20), 'check');
  }
  console.log('typed guards: independent predicate, conversion, State and metadata contracts passed');
} finally {
  fs.rmSync(directory, {recursive: true, force: true});
}
