// Independent saved-format checks for string, collection and record guards.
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
const node = (tag, literal = '', left = 0, right = 0) => cat(u8(tag), u32(left), u32(right), name(literal));
const integer = (n, signed = false) => {
  const value = BigInt(n), negative = value < 0n;
  assert.ok(signed || !negative);
  let hex = (negative ? -value : value).toString(16);
  if (hex.length % 2) hex = '0' + hex;
  const bytes = value === 0n ? Buffer.alloc(0) : Buffer.from(hex, 'hex');
  return cat(u8(0), u8(signed ? 1 : 0), signed ? u8(negative ? 1 : 0) : [], u16(bytes.length), bytes);
};
const decimal = (coefficient, exponent) => {
  const text = String(coefficient), negative = text.startsWith('-'), digits = text.replace(/^-/, '');
  const packed = Buffer.from(digits + (digits.length % 2 ? 'f' : ''), 'hex');
  const exp = Buffer.alloc(2); exp.writeInt16BE(exponent);
  return cat(u8(0), u8(2), u8(negative ? 1 : 0), exp, u16(digits.length), packed);
};
const string = s => cat(u8(0), u8(3), u32(Buffer.byteLength(s)), Buffer.from(s));
const call = (n, arity) => cat(u8(17), name(n), u8(arity));
const convert = (from, to) => cat(u8(26), u32(from), u32(to));
const record = (schema = 9, fields = 2) => cat(u8(24), u32(schema), u16(fields));
const ret = u8(20), divide = cat(u8(5), u8(3));
const ratio = (n, d) => [integer(n, BigInt(n) < 0n), integer(d), divide];
function artifact(options = {}) {
  const nodes = options.nodes ?? [node(10, '3')];
  const declaration = (n, binder, count, start = 0) => cat(u8(0), name(''), name(''), name('main'), name(n),
    u32(binder), u32(start), u32(count));
  const types = [type(0, 0), type(0, 5), type(7, 0), type(3, 0, closed, 0, 1),
    type(3, 1, closed, 1, 2), type(3, 2, closed, 3, 1), type(0, 1), type(0, 2), type(0, 3),
    type(1, 1, closed, 4, 1), type(2, 0, 1), type(1, 1, closed, 5, 1),
    type(1, 1, closed, 6, 1), type(1, 1, closed, 7, 1), type(6, 0, closed, 8, 1), type(1, 2),
    type(3, 0, closed, 9, 1)];
  const schema = cat([3, types.length, 10, 3, 4].map(u32), declaration('Checked', 0, 0),
    declaration('Bounds', 1, 2), declaration('Holder', 2, 1, 2), types,
    [options.arrayMember ?? 0, 1, 0, 0, 0, 6, 7, 8, 2, 9].map(u32),
    name('lower'), u32(10), name('upper'), u32(options.secondField ?? 10), name('value'), u32(2), [0, 1, 0, 0].map(u32),
    Buffer.from('GRD1'), u32(1), u32(nodes.length), u32(0), u32(options.base ?? 1), u32(0), u32(nodes.length), nodes);
  const contracts = cat(u32(1), u32(0), u32(0), u32(3), u32(0), u32(0), u32(options.result ?? 2), u8(0));
  const code = options.code ?? [string(options.text ?? 'abc'), ret];
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(1),
    [schema, contracts, cat(u32(0), u32(0), u32(0))].map(s => cat(u32(s.length), s)),
    name('main'), u8(0), u8(0), u32(code.length), code);
}
const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-domain-guard-wire-'));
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
function depthArtifact(baseDepth, outer) {
  const types = [type(0, 0), type(7, 0)], args = [];
  let base = 0;
  for (let level = 1; level < baseDepth; level++) {
    args.push(base);
    base = types.length;
    types.push(type(3, 0, closed, args.length - 1, 1));
  }
  if (outer) { args.push(1); types.push(type(3, 0, closed, args.length - 1, 1)); }
  const schema = cat([1, types.length, args.length, 0, 2].map(u32), u8(0), name(''), name(''), name('main'),
    name('Nested'), u32(0), u32(0), u32(0), types, args.map(u32), u32(0), u32(0),
    Buffer.from('GRD1'), u32(1), u32(1), u32(0), u32(base), u32(0), u32(1), node(10, '0'));
  const contracts = cat(u32(1), u32(0), u32(0), u32(1), u32(0), u32(0), u32(0), u8(0));
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(1),
    [schema, contracts, cat(u32(0), u32(0), u32(0))].map(s => cat(u32(s.length), s)),
    name('main'), u8(0), u8(0), u32(2), integer(1), ret);
}
try {
  runBytes(depthArtifact(31, false), true, '32-level hidden base chain', 'check');
  runBytes(depthArtifact(32, false), false, '33-level hidden base chain rejected', 'check');
  runBytes(depthArtifact(30, true), true, '32-level chain includes outer collection', 'check');
  runBytes(depthArtifact(31, true), false, 'outer collection cannot hide 33rd level', 'check');
  run({}, true, 'string length boundary');
  run({text: 'abcd'}, false, 'string length violation');
  for (const text of ['😀', 'é']) run({text, nodes: [node(10, '1')]}, true, 'one Unicode scalar ' + text);
  run({text: 'e\u0301', nodes: [node(10, '1')]}, false, 'combining mark is a separate scalar');
  run({text: '', nodes: [node(9, '1')]}, false, 'nonempty requirement');
  run({text: 'x', nodes: [node(11)]}, true, 'nonblank text');
  for (const text of [' ', '\t', '\u00a0', '\u0085', '\u202f', '\u3000']) {
    run({text, nodes: [node(11)]}, false, 'Unicode whitespace rejected');
  }
  run({text: '\u200b', nodes: [node(11)]}, true, 'zero width space is not Unicode White_Space');
  for (const text of ['\0', '\u001f', '\u007f', '\u0080', '\u009f']) {
    run({text, nodes: [node(12)]}, false, 'C0/C1 control rejected');
  }
  run({text: '\u00a0😀', nodes: [node(12)]}, true, 'non-control Unicode accepted');
  const exactTwo = [node(9, '2'), node(10, '2'), node(6, '', 0, 1)];
  run({base: 3, nodes: exactTwo, code: [integer(1), integer(2), cat(u8(7), u16(2)), ret]}, true, 'array cardinality');
  run({base: 3, nodes: exactTwo, code: [integer(1), cat(u8(7), u16(1)), ret]}, false, 'array lower bound');
  const exactOne = [node(9, '1'), node(10, '1'), node(6, '', 0, 1)];
  run({base: 4, nodes: exactOne, code: [call('map', 0), string('key'), integer(1), call('map_put', 3),
    string('key'), integer(2), call('map_put', 3), ret]}, true, 'map counts entries after replacement');
  run({base: 5, nodes: exactOne, code: [call('set', 0), integer(1), call('set_add', 2),
    integer(1), call('set_add', 2), ret]}, true, 'set counts distinct members');
  run({base: 3, nodes: [node(10, '1')], code: [string('wrong'), cat(u8(7), u16(1)), ret]}, false,
    'collection base element contract is checked');
  run({base: 9, nodes: [node(13, '', 0, 1)], code: [integer(1), integer(2), record(), ret]}, true,
    'concrete generic record field order');
  run({base: 9, nodes: [node(13, '', 0, 1)], code: [integer(2), integer(1), record(), ret]}, false,
    'record order violation');
  run({base: 9, nodes: [node(13, '', 0, 1)], result: 15,
    code: [integer(1), integer(2), record(), record(15, 1), ret]}, true, 'guarded nominal record member');
  run({base: 9, nodes: [node(13, '', 0, 1)], result: 15,
    code: [integer(2), integer(1), record(), record(15, 1), ret]}, false, 'member guard is checked');
  run({base: 16, nodes: [node(9, '1')], result: 15,
    code: [integer(1), integer(2), record(), cat(u8(7), u16(1)), record(15, 1), ret]}, true,
    'member guard over collection of nominal children');
  run({base: 9, nodes: [node(14, '', 0, 0)], code: [integer(2), integer(1), record(), ret]}, true,
    'same field non-strict comparison');
  run({base: 9, nodes: [node(14, '', 0, 1)], code: [integer(1), integer(2), record(11), ret]}, false,
    'base nominal type arguments must match');
  run({base: 12, nodes: [node(14, '', 0, 1)], code: [decimal(20, -1), decimal(200, -2), record(12), ret]}, true,
    'decimal comparison preserves exact scale equality');
  run({base: 12, nodes: [node(13, '', 0, 1)], code: [decimal(-1, 0), decimal(1, -10), record(12), ret]}, true,
    'decimal signs and exponents');
  run({base: 12, nodes: [node(13, '', 0, 1)], code: [decimal(20, -1), decimal(200, -2), record(12), ret]}, false,
    'equal decimals do not satisfy strict ordering');
  run({base: 12, nodes: [node(13, '', 0, 1)], code: [decimal(119, -2), decimal(12, -1), record(12), ret]}, true,
    'decimal comparison pads unequal coefficient lengths');
  run({base: 12, nodes: [node(13, '', 0, 1)], code: [decimal(12, -1), decimal(119, -2), record(12), ret]}, false,
    'reversed padded decimal comparison');
  run({base: 13, nodes: [node(13, '', 0, 1)], code: [...ratio(1, 2), ...ratio(2, 3), record(13), ret]}, true,
    'exact rational field comparison');
  run({base: 13, nodes: [node(13, '', 0, 1)], code: [...ratio(2, 3), ...ratio(1, 2), record(13), ret]}, false,
    'rational ordering rejection');
  run({base: 13, nodes: [node(14, '', 0, 1)], code: [...ratio(-2, 3), ...ratio(-1, 2), record(13), ret]}, true,
    'negative rational ordering');
  const largerDenominator = ratio('999999999999999999', '999999999999999998');
  const smallerDenominator = ratio('999999999999999998', '999999999999999997');
  run({base: 13, nodes: [node(13, '', 0, 1)], code: [...largerDenominator, ...smallerDenominator, record(13), ret]}, true,
    'rational limb carries distinguish nearly equal values');
  run({base: 13, nodes: [node(13, '', 0, 1)], code: [...smallerDenominator, ...largerDenominator, record(13), ret]}, false,
    'reversed rational limb carry comparison');
  run({base: 13, nodes: [node(14, '', 0, 1)], code: [...ratio(0, 1), ...ratio(0, 2), record(13), ret]}, true,
    'rational zero equality');
  run({base: 13, nodes: [node(13, '', 0, 1)], code: [...ratio(1, 2), ...ratio(2, 4), record(13), ret]}, false,
    'equal rational values fail strict comparison');
  run({base: 9, nodes: [node(13, '', 0, 1)], code: [integer(1), integer(2), record(), convert(9, 2),
    convert(2, 11), ret], result: 11}, true, 'guard removal performs underlying generic widening');
  run({base: 9, nodes: [node(13, '', 0, 1)], code: [integer(1), integer(2), record(),
    cat(u8(33), name('state_create'), u32(14)), call('state_read', 1), ret]}, true, 'guarded record State read');
  for (const [options, label] of [
    [{base: 1, nodes: [node(3, '1')]}, 'numeric comparison requires numeric base'],
    [{base: 0, nodes: [node(9, '1')]}, 'length requires sized base'],
    [{base: 3, nodes: [node(11)]}, 'nonblank requires string'],
    [{base: 5, nodes: [node(12)]}, 'control-free requires string'],
    [{nodes: [node(9, '-1')]}, 'length bound cannot be negative'],
    [{nodes: [node(10, '3', 1)]}, 'length indexes reserved'],
    [{nodes: [node(11, 'x')]}, 'string predicate literal reserved'],
    [{nodes: [node(12, '', 0, 1)]}, 'string predicate indexes reserved'],
    [{nodes: [node(13, '', 0, 1)]}, 'field relation requires record'],
    [{base: 9, nodes: [node(14, '', 0, 2)]}, 'field index must exist'],
    [{base: 9, nodes: [node(13, '1', 0, 1)]}, 'field relation literal reserved'],
    [{base: 9, secondField: 6, nodes: [node(13, '', 0, 1)]}, 'field numeric kinds must agree'],
    [{base: 10}, 'guard base must be closed'],
    [{base: 2}, 'guard base cannot directly cycle'],
    [{base: 3, arrayMember: 2}, 'guard base cannot cycle through a collection'],
  ]) run(options, false, label, 'check');
  for (const options of [
    {base: 3, nodes: [node(11)]}, {base: 9, nodes: [node(13, '', 0, 2)]},
    {base: 9, secondField: 6, nodes: [node(14, '', 0, 1)]},
  ]) run({...options, result: 1, code: [string('ordinary'), ret]}, false, 'unused malformed guard still rejected', 'check');
  console.log('typed domain guards: independent Unicode, collection, generic record, conversion and metadata contracts passed');
} finally { fs.rmSync(directory, {recursive: true, force: true}); }
