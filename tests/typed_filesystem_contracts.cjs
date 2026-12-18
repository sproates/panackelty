// Independently assembled filesystem contracts. Verification performs no file I/O.
const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const cat = (...parts) => Buffer.concat(parts.flat());
const u8 = n => Buffer.from([n]);
const u16 = n => { const b = Buffer.alloc(2); b.writeUInt16BE(n); return b; };
const u32 = n => { const b = Buffer.alloc(4); b.writeUInt32BE(n); return b; };
const name = s => cat(u16(Buffer.byteLength(s)), Buffer.from(s));
const closed = 0xffffffff;
const stems = ['fs_read_chunk', 'fs_atomic_write', 'fs_read_link', 'fs_root_identity',
  'fs_read_beneath', 'fs_directories_overlap', 'fs_metadata', 'fs_read', 'fs_write',
  'fs_list', 'fs_remove_file', 'fs_remove_directory', 'fs_create_directory', 'fs_temp_directory', 'fs_temp_file'];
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
  const nat = type(0, 0), bool = type(0, 4), str = type(0, 5), bytes = type(0, 6), file = type(0, 7), unit = type(0, 8);
  record('Result', 'core.panack');
  const success = type(2, 0, [], 0), failure = type(2, 1, [], 0);
  const error = type(1, record('HostError', 'host.panack', [['operation', str], ['code', str], ['native_code', nat]]));
  const kindDeclaration = record('FileKind', 'filesystem.panack');
  const kind = type(1, kindDeclaration);
  const metadata = type(1, record('FileMetadata', 'filesystem.panack', [['kind', kind], ['size', nat]]));
  const identity = type(1, record('FilesystemRootIdentity', 'package_filesystem.panack', [['device', nat], ['inode', nat]]));
  const rootRead = type(1, record('FilesystemRootRead', 'package_filesystem.panack', [['identity', identity], ['contents', bytes]]));
  const paths = type(3, 0, [options.listStrings ? str : file]);
  const resultTypes = new Map([bytes, unit, identity, rootRead, bool, metadata, paths, file].map(payload =>
    [payload, type(1, 0, [payload, options.errorString ? str : error])]));
  const signatures = [
    [[file, nat, nat], bytes], [[file, bytes], unit], [[file, file], bytes], [[file], identity],
    [[file, file, nat], rootRead], [[file, file], bool], [[file], metadata], [[file, nat], bytes],
    [[file, bytes], unit], [[file], paths], [[file], unit], [[file], unit], [[file], unit], [[file], file], [[file], file]
  ];
  const operation = options.operation ?? 6, async = options.async ?? false;
  const [inputs, payload] = signatures[operation], effect = options.effect ?? (async ? 2 : 0);
  const operands = [...inputs];
  if (options.argumentIndex !== undefined) operands[options.argumentIndex] = options.unknownArgument ? 999 : bool;
  if (options.extraArgument) operands.push(nat);
  const result = options.unknownResult ? 999 : options.bareResult ? payload : resultTypes.get(options.wrongPayload ? str : payload);
  const resultExpression = result === undefined ? type(1, 0, [str, error]) : result;
  const schema = cat([records.length, types.length, args.length, fields.length, records.length + 2].map(u32),
    records, types, args.map(u32), fields, [2, 0, 0, 0, 0, 0, 0, 0].map(u32));
  const contract = (index, binder, start, count, output, effect) => cat([index, binder, start, count, output].map(u32), u8(effect));
  const contracts = cat(u32(2), u32(inputs.length), contract(0, 6, 0, inputs.length, bool, effect),
    contract(1, 7, inputs.length, 0, bool, 1), inputs.map(u32));
  const kindNames = ['RegularFile', 'Directory', 'SymbolicLink', 'OtherFile'];
  if (options.badKind) kindNames[options.badKind - 1] += 'Wrong';
  const variants = cat([2, 6, 2, 0, 0, 2, kindDeclaration, 2, 4].map(u32),
    name(options.badOk ? 'Success' : 'Ok'), u32(0), u32(1), name('Error'), u32(1), u32(1),
    kindNames.map(label => cat(name(label), u32(2), u32(0))),
    u32(options.swapResult ? failure : success), u32(options.swapResult ? success : failure));
  const operationName = options.name ?? stems[operation] + (async ? '_async' : '');
  const instruction = options.legacy ? cat(u8(async ? 22 : 17), name(operationName), u8(inputs.length)) :
    cat(u8(options.opcode ?? 36), name(operationName), u8(options.arity ?? operands.length), operands.map(u32), u32(resultExpression));
  const params = inputs.map((_, i) => 'p' + i);
  return cat(Buffer.from('PANACKBC\0'), u16(10), u16(2),
    [schema, contracts, variants].map(section => cat(u32(section.length), section)),
    fn('entry', params, [...params.map(p => cat(u8(1), name(p))), instruction, u8(3), cat(u8(0), u8(4), u8(1)), u8(20)], effect),
    fn('main', [], [cat(u8(0), u8(4), u8(1)), u8(20)], 1));
}
if (require.main === module) {
const directory = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-filesystem-wire-'));
const file = path.join(directory, 'filesystem.bc');
function check(wire, accepted, label) {
  fs.writeFileSync(file, wire);
  const result = spawnSync('./panack-vm', ['check', file], {encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, accepted ? 0 : 1, label + ': ' + result.stdout + result.stderr);
  if (!accepted) assert.match(result.stdout + result.stderr, /error:/);
}
try {
  for (let operation = 0; operation < stems.length; operation++) for (const async of [false, true]) {
    const base = {operation, async}, label = stems[operation] + (async ? '_async' : '');
    check(artifact(base), true, label);
    for (const mutation of [{legacy: true}, {effect: 1}, {effect: async ? 0 : 2},
      {unknownResult: true}, {bareResult: true}, {wrongPayload: true}, {argumentIndex: 0},
      {extraArgument: true}, {errorString: true}, {badModule: 'HostError'}, {badOk: true}, {swapResult: true}]) {
      check(artifact({...base, ...mutation}), false, label + ': ' + JSON.stringify(mutation));
    }
  }
  for (const [declaration, operation] of [['Result', 0], ['HostError', 0], ['FileKind', 6],
    ['FileMetadata', 6], ['FilesystemRootIdentity', 4], ['FilesystemRootRead', 4]]) {
    for (const key of ['badPackage', 'badModule', 'badName', 'packageName', 'packageVersion'])
      check(artifact({operation, [key]: declaration}), false, declaration + ' ' + key);
  }
  for (const [field, operation] of [['HostError.operation', 0], ['HostError.code', 0], ['HostError.native_code', 0],
    ['FileMetadata.kind', 6], ['FileMetadata.size', 6], ['FilesystemRootIdentity.device', 4],
    ['FilesystemRootIdentity.inode', 4], ['FilesystemRootRead.identity', 4], ['FilesystemRootRead.contents', 4]]) {
    for (const key of ['badField', 'badFieldType']) check(artifact({operation, [key]: field}), false, key + ' ' + field);
  }
  for (let badKind = 1; badKind <= 4; badKind++) check(artifact({badKind}), false, 'FileKind variant ' + badKind);
  for (const mutation of [{operation: 9, listStrings: true}, {arity: 65}, {argumentIndex: 0, unknownArgument: true},
    {name: 'console_input'}, {name: '$fs_read'}, {opcode: 35}]) check(artifact(mutation), false, JSON.stringify(mutation));
  const wire = artifact(), offset = wire.indexOf(cat(u8(36), name('fs_metadata')));
  assert.ok(offset > 0);
  for (let n = 0; n < 8; n++) check(wire.subarray(0, offset + 1 + name('fs_metadata').length + 1 + n), false, 'truncated contracts ' + n);
  check(cat(Buffer.from('PANACKBC\0'), u16(9), u16(1), fn('main', [], [
    cat(u8(36), name('fs_metadata'), u8(1), u32(0), u32(0)), u8(20)], 0)), false, 'v9 rejects opcode36');
  console.log('typed filesystem: 30 signatures, effects, canonical nested types and wire bounds passed');
} finally { fs.rmSync(directory, {recursive: true, force: true}); }

}
module.exports = {artifact};
