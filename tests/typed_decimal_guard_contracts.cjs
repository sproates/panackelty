// Decimal guard contracts assembled independently of compiler emission.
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
    type(0, options.core ?? 2), type(options.guardKind ?? 7, options.target ?? 0,
      options.guardBinder ?? closed, 0, options.guardArity ?? 0),
    type(6, 0, closed, 0, 1), type(0, 5), second ? type(7, 1) : [], u32(1),
    u32(options.declarationArity ?? 0), u32(0), second ? u32(0) : [], trailer);
  const contracts = cat(u32(1), u32(0), u32(0), u32(second ? 2 : 1), u32(0), u32(0),
    u32(options.result ?? 1), u8(0));
  const code = options.code ?? [decimal(options.value ?? '7.0'), ret];
  const fn = cat(name('main'), u8(0), u8(0), u32(code.length), code);
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(1),
    [schema, contracts, cat(u32(0), u32(0), u32(0))].map(s => cat(u32(s.length), s)), fn);
}
const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-decimal-guards-wire-'));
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
function decimal(text) {
  const negative = text.startsWith('-');
  const unsigned = negative ? text.slice(1) : text;
  const [whole, fraction = ''] = unsigned.split('.');
  const digits = (whole + fraction).replace(/^0+(?=.)/, '');
  const exponent = Buffer.alloc(2); exponent.writeInt16BE(-fraction.length);
  const packed = Buffer.from((digits.length % 2 ? digits + 'f' : digits), 'hex');
  return cat(u8(0), u8(2), u8(negative ? 1 : 0), exponent, u16(digits.length), packed);
}
const dec = text => node(30, text);
// A fixed-point BigInt oracle computes results independently of VM arithmetic.
function fixed(coefficient, scale) {
  const negative = coefficient < 0n;
  const digits = (negative ? -coefficient : coefficient).toString().padStart(scale + 1, '0');
  return (negative ? '-' : '') + digits.slice(0, -scale) + '.' + digits.slice(-scale);
}
function equalityOperation(tag, input, operand, expected) {
  const nodes = [candidate(), dec(operand), binary(tag, 0, 1)];
  const negative = expected.startsWith('-');
  nodes.push(dec(negative ? expected.slice(1) : expected));
  if (negative) nodes.push(unary(17, 3));
  nodes.push(binary(27, 2, nodes.length - 1));
  run(nodes, input, true, 'exact decimal operation ' + tag + ': ' + input);
  run([...nodes.slice(0, -1), binary(28, 2, nodes.length - 2)], input, false,
    'exact decimal inequality ' + tag);
}
try {
  for (const coefficient of [-999999999999999999999999n, -123n, 0n, 123n, 999999999999999999999999n]) {
    const input = fixed(coefficient, 2);
    equalityOperation(18, input, '0.007', fixed(coefficient * 10n + 7n, 3));
    equalityOperation(19, input, '0.007', fixed(coefficient * 10n - 7n, 3));
    equalityOperation(20, input, '0.007', fixed(coefficient * 7n, 5));
  }
  for (const value of ['0.0', '-0.000', '0.000000']) {
    run([candidate(), dec('0.000'), binary(27, 0, 1)], value, true, 'signed/scaled zero equality');
    run([candidate(), unary(17, 0), dec('0.0'), binary(27, 1, 2)], value, true, 'zero negation');
  }
  for (const [tag, yes, no] of [[23, '6.99', '7.0'], [24, '7.000', '7.01'],
    [25, '7.01', '7.0'], [26, '7.00', '6.99'], [27, '7.0000', '7.01'], [28, '7.01', '7.000']]) {
    const nodes = [candidate(), dec('7.0'), binary(tag, 0, 1)];
    run(nodes, yes, true, 'decimal comparison ' + tag);
    run(nodes, no, false, 'decimal comparison boundary ' + tag);
  }
  run([candidate(), binary(20, 0, 0), dec('2.25'), binary(27, 1, 2)], '-1.50', true,
    'shared negative candidate multiplication');
  run([dec('0.10'), dec('0.1000'), binary(27, 0, 1)], '2.0', true, 'constant scale comparison');
  run([dec('0.10'), dec('0.1000'), binary(27, 0, 1)], 2, true, 'decimal constants in Nat guard',
    {core: 0, code: [integer(2), ret]});
  const maximum = '9'.repeat(255) + '.0';
  run([candidate(), dec(maximum), binary(27, 0, 1)], maximum, true, '256-digit decimal literal');
  for (const literal of ['', '.5', '1.', '01.0', '+1.0', '-1.0', '1e2', 'NaN', '1.2.3',
    ' 1.0', '1.0 ', '1.a', '9'.repeat(256) + '.0']) {
    run([candidate(), dec(literal), binary(27, 0, 1)], '1.0', false,
      'invalid decimal literal ' + literal.slice(0, 20), {}, 'check');
  }
  const malformed = [
    [node(30, '1.0', 1), dec('1.0'), binary(27, 0, 1)],
    [node(30, '1.0', 0, 1), dec('1.0'), binary(27, 0, 1)],
    [node(31)], [dec('1.0')], [node(3, '1')],
    [candidate(), literal(1), binary(27, 0, 1)],
    [candidate(), literal(1), binary(18, 0, 1), dec('1.0'), binary(27, 2, 3)],
    [candidate(), divide(0, 2), dec('1.0'), binary(27, 1, 2)],
    [candidate(), remainder(0, 2), dec('1.0'), binary(27, 1, 2)],
    [candidate(), node(29), binary(27, 0, 1)],
    [dec('1.0'), node(29, '', 1)],
  ];
  for (const [i, nodes] of malformed.entries()) {
    run(nodes, '1.0', false, 'invalid decimal metadata ' + i, {}, 'check');
    run(nodes, '1.0', false, 'unused invalid decimal metadata ' + i, {result: 0}, 'check');
  }
  run([dec('1.0'), dec('1.0'), binary(27, 0, 1)], '1.0', false,
    'decimal terms require numeric base', {core: 5}, 'check');
  const costly = [candidate()];
  for (let i = 0; i < 16; i++) costly.push(binary(20, i, i));
  costly.push(dec('0.0'), binary(25, 16, 17));
  run(costly, '999999999.0', false, 'decimal squaring reaches bounded work or scratch');
  run([...costly, node(29, '', 1), binary(7, 19, 18)], '999999999.0', true,
    'OR skips expensive decimal subtree');
  run([...costly, node(29), binary(6, 19, 18), unary(8, 20)], '999999999.0', true,
    'AND skips expensive decimal subtree');
  console.log('typed decimal guards: exact fixed-point oracle, scale, signs, lazy limits and metadata passed');
} finally {
  fs.rmSync(directory, {recursive: true, force: true});
}
