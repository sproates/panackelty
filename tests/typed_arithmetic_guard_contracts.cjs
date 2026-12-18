// Arithmetic guard contracts assembled independently of compiler emission.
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
const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-arithmetic-guards-wire-'));
const file = path.join(directory, 'guard.bc');
function run(nodes, value, accepted, label, extra = {}, command = 'run') {
  fs.writeFileSync(file, artifact({nodes, value, ...extra}));
  const result = spawnSync('./panack-vm', [command, file], {encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, accepted ? 0 : 1, label + ': ' + result.stdout + result.stderr);
  if (!accepted) assert.match(result.stdout + result.stderr, /error:/);
}
const candidate = () => node(15);
const literal = n => node(16, String(n));
const binary = (tag, a, b) => node(tag, '', a, b);
const unary = (tag, a) => node(tag, '', a);
const divide = (a, n) => node(21, String(n), a);
const remainder = (a, n) => node(22, String(n), a);
try {
  // Each arithmetic result is checked against a separately computed exact oracle.
  for (const value of [0n, 1n, 7n, 999999999999999999999999999n]) {
    for (const [tag, result] of [[18, value + 3n], [20, value * 3n]]) {
      run([candidate(), literal(3), binary(tag, 0, 1), literal(result), binary(27, 2, 3)],
        value, true, 'exact integer operation ' + tag);
      run([candidate(), literal(3), binary(tag, 0, 1), literal(result + 1n), binary(27, 2, 3)],
        value, false, 'integer operation mismatch ' + tag);
    }
  }
  run([candidate(), literal(3), binary(19, 0, 1), literal(4), binary(27, 2, 3)],
    7, true, 'Nat subtraction');
  run([candidate(), literal(3), binary(19, 0, 1), literal(0), binary(25, 2, 3)],
    1, false, 'executed Nat subtraction underflow');
  run([candidate(), unary(17, 0), literal(3), binary(18, 1, 2), literal(2), unary(17, 4), binary(27, 3, 5)],
    5, true, 'negative intermediate remains Int');
  // Exact non-integral intermediates, including cross-denominator addition and subtraction.
  for (const [tag, numerator] of [[18, 25], [19, 5]]) {
    run([candidate(), divide(0, 2), divide(0, 3), binary(tag, 1, 2), literal(numerator), divide(4, 6), binary(27, 3, 5)],
      5, true, 'rational arithmetic ' + tag);
  }
  run([candidate(), divide(0, 3), divide(1, 7), literal(5), divide(3, 21), binary(27, 2, 4)],
    5, true, 'nested division');
  run([candidate(), divide(0, 3), binary(20, 1, 1), literal(25), divide(3, 9), binary(27, 2, 4)],
    5, true, 'shared rational multiplication');
  run([candidate(), divide(0, 2), unary(17, 1), binary(18, 2, 1), literal(0), binary(27, 3, 4)],
    5, true, 'Rat negation preserves shared fractional operand');
  run([candidate(), divide(0, 2), divide(0, 3), binary(18, 1, 2), literal(25), unary(17, 4),
    divide(5, 6), binary(27, 3, 6)], -5, true, 'negative rational addition', {core: 1});
  run([candidate(), divide(0, 2), divide(0, 3), binary(19, 1, 2), literal(5), unary(17, 4),
    divide(5, 6), binary(27, 3, 6)], -5, true, 'negative rational subtraction', {core: 1});
  for (const value of [-100000000000000000000001n, -5n, 0n, 5n, 100000000000000000000001n]) {
    for (const divisor of [3n, 999999999999999999n]) {
      const expected = ((value % divisor) + divisor) % divisor;
      run([candidate(), remainder(0, divisor), literal(expected), unary(17, 2), unary(17, 3), binary(27, 1, 4)],
        value, true, 'Euclidean remainder', {core: 1});
    }
  }
  for (const [tag, yes, no] of [[23, 6, 7], [24, 7, 8], [25, 8, 7], [26, 7, 6], [27, 7, 8], [28, 8, 7]]) {
    const nodes = [candidate(), literal(7), binary(tag, 0, 1)];
    run(nodes, yes, true, 'arithmetic comparison ' + tag);
    run(nodes, no, false, 'arithmetic comparison boundary ' + tag);
  }
  run([candidate(), remainder(0, 2), literal(0), binary(27, 1, 2), node(29, '', 1), binary(27, 3, 4)],
    4, true, 'Boolean equality');
  run([node(29), node(29, '', 1), binary(28, 0, 1)], 4, true, 'Boolean inequality');
  for (const value of [0, 7]) {
    run([node(4, String(value))], value, true, 'legacy comparison remains mathematical', {core: 1});
    run([candidate(), literal(value), binary(27, 0, 1)], value, false,
      'term equality distinguishes actual Int from Nat', {core: 1});
    run([candidate(), literal(value), binary(28, 0, 1)], value, true,
      'term inequality distinguishes actual Int from Nat', {core: 1});
    run([candidate(), divide(0, 1), literal(value), binary(27, 1, 2)], value, true,
      'Rat equality compares mathematical value', {core: 1});
  }
  run([candidate(), literal(0), unary(17, 1), binary(27, 0, 2)], 0, true,
    'negative zero term retains Int representation', {core: 1});
  // Laziness is observable: the right side contains an invalid Nat subtraction.
  const underflow = [candidate(), literal(3), binary(19, 0, 1), literal(0), binary(25, 2, 3)];
  run([...underflow, node(29, '', 1), binary(7, 5, 4)], 1, true, 'OR skips underflow');
  run([...underflow, node(29), binary(6, 5, 4), unary(8, 6)], 1, true, 'AND skips underflow');
  run([...underflow, node(29), binary(7, 5, 4)], 1, false, 'OR evaluates required underflow');
  run([...underflow, node(29, '', 1), binary(6, 5, 4)], 1, false, 'AND evaluates required underflow');
  const costly = [candidate()];
  for (let i = 0; i < 16; i++) costly.push(binary(20, i, i));
  costly.push(literal(0), binary(25, 16, 17));
  run(costly, 999999999, false, 'repeated squaring reaches bounded work or scratch');
  run([...costly, node(29, '', 1), binary(7, 19, 18)], 999999999, true,
    'OR skips work-exhausting subtree');
  run([...costly, node(29), binary(6, 19, 18), unary(8, 20)], 999999999, true,
    'AND skips work-exhausting subtree');
  // An Int schema may admit a Nat representation; do not erase its arithmetic kind.
  run([...underflow, node(29), binary(7, 5, 4)], 1, false, 'Int contract retains dynamic Nat underflow',
    {core: 1, code: [integer(1), ret]});
  run([candidate(), literal(3), binary(19, 0, 1), literal(2), unary(17, 3), binary(27, 2, 4)],
    1, true, 'actual Int subtraction', {core: 1});
  const square = [candidate(), binary(20, 0, 0), literal(49), binary(27, 1, 2)];
  run(square, 7, false, 'arithmetic requires numeric guard base', {core: 5}, 'check');
  run([node(3, '1')], 7, true, 'second guard uses local arithmetic indexes',
    {secondNodes: square, result: 4});
  run([node(3, '1')], 8, false, 'second arithmetic guard checks its own result',
    {secondNodes: square, result: 4});
  const deep = [candidate()];
  for (let i = 0; i < 61; i++) deep.push(unary(17, i));
  run([...deep, literal(0), binary(24, 61, 62)], 0, true, '64-node arithmetic graph');
  run([...deep, unary(17, 61), literal(0), binary(27, 62, 63)], 0, false,
    '65-node arithmetic graph rejected', {}, 'check');
  run(square, 7, true, 'checked guarded State',
    {code: [integer(7), cat(u8(33), name('state_create'), u32(2)), call('state_read', 1), ret]});
  run(square, 8, false, 'State rejects false arithmetic guard',
    {code: [integer(8), cat(u8(33), name('state_create'), u32(2)), call('state_read', 1), ret]});
  for (const [nodes, label] of [
    [[candidate()], 'numeric root'],
    [[node(15, '1'), literal(0), binary(27, 0, 1)], 'candidate literal'],
    [[node(15, '', 1), literal(0), binary(27, 0, 1)], 'candidate reserved index'],
    [[literal('-1'), literal(0), binary(27, 0, 1)], 'negative natural literal'],
    [[literal('01'), literal(0), binary(27, 0, 1)], 'noncanonical natural literal'],
    [[node(29, '', 2)], 'Boolean outside zero/one'],
    [[node(29, '1')], 'Boolean literal text'],
    [[node(29, '', 1, 1)], 'Boolean reserved right'],
    [[candidate(), unary(17, 1), literal(0), binary(27, 1, 2)], 'self reference'],
    [[candidate(), unary(17, 4), literal(0), binary(27, 1, 2)], 'forward reference'],
    [[candidate(), node(29), binary(18, 0, 1), literal(0), binary(27, 2, 3)], 'arithmetic Boolean operand'],
    [[candidate(), node(29), binary(27, 0, 1)], 'mixed Boolean numeric equality'],
    [[node(29), node(29, '', 1), binary(23, 0, 1)], 'Boolean ordering'],
    [[candidate(), literal(1), binary(6, 0, 1)], 'Boolean numeric operand'],
    [[candidate(), divide(0, 0), literal(0), binary(27, 1, 2)], 'zero divisor'],
    [[candidate(), divide(0, '-2'), literal(0), binary(27, 1, 2)], 'negative divisor'],
    [[candidate(), node(21, '2', 0, 1), literal(0), binary(27, 1, 2)], 'division reserved right'],
    [[candidate(), divide(0, 2), remainder(1, 3), literal(0), binary(27, 2, 3)], 'Rat remainder'],
    [[candidate(), literal(1), node(29, '', 1)], 'unreachable arithmetic nodes']
  ]) {
    run(nodes, 1, false, label, {}, 'check');
    run(nodes, 1, false, 'unused ' + label, {result: 0}, 'check');
  }
  console.log('typed arithmetic guards: exact arithmetic, fractions, remainder, lazy evaluation and metadata passed');
} finally {
  fs.rmSync(directory, {recursive: true, force: true});
}
