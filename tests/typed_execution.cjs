const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer = path.resolve(process.argv[2]);
const probe = path.resolve(process.argv[3]);
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-execution-'));
const source = `record Message { text: Str }
record Envelope { message: Message }
record Unused { value: Str }
pure make(): Message { Message("hello") }
pure pass(value: Envelope): Envelope { value }
pure read(value: Envelope): Str { value.message.text }
pure main(): Envelope { pass(Envelope(make())) }
`;
function run(command, args, status = 0) {
  const result = spawnSync(command, args, {encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, status, result.stderr + result.stdout);
  return result.stdout;
}
try {
  const input = path.join(dir, 'input.panack'), artifact = path.join(dir, 'output.bc');
  fs.writeFileSync(input, source);
  const encoded = run('./panack-vm', ['run', writer, input]).trim();
  assert.match(encoded, /^(?:[0-9a-f]{2})+$/);
  const bytes = Buffer.from(encoded, 'hex');
  assert.equal(bytes.readUInt16BE(9), 10);
  fs.writeFileSync(artifact, bytes);
  fs.unlinkSync(input);
  run('./panack-vm', ['run', artifact]);
  assert.match(run(probe, [artifact]), /typed saved execution:/);
  if (process.argv[4]) assert.match(run(path.resolve(process.argv[4]), ['typed-artifact', artifact]), /allocation failures: ok/);
  // v11 preserves ordinary v10 programs; scoped operations have separate contracts.
  const v11 = Buffer.from(bytes); v11.writeUInt16BE(11, 9);
  fs.writeFileSync(artifact, v11);
  run('./panack-vm', ['run', artifact]);
  // Parse only the public envelope and function-contract layout, independently
  // of the writer, to corrupt valid saved programs at the runtime boundaries.
  let cursor = 13;
  const sections = [];
  for (let i = 0; i < 3; i++) {
    const length = bytes.readUInt32BE(cursor); cursor += 4;
    sections.push({start: cursor, length}); cursor += length;
  }
  const names = ['main', 'make', 'pass', 'read'];
  const contracts = sections[1].start;
  assert.equal(bytes.readUInt32BE(contracts), names.length);
  function rejectChanged(change, diagnostic) {
    const bad = Buffer.from(bytes); change(bad);
    rejectBytes(bad, diagnostic);
  }
  function rejectBytes(bad, diagnostic) {
    fs.writeFileSync(artifact, bad);
    const result = spawnSync('./panack-vm', ['run', artifact], {encoding:'utf8', timeout:90000});
    assert.ifError(result.error); assert.notEqual(result.status, 0);
    assert.match(result.stderr + result.stdout, diagnostic);
  }
  // pass claims a Str result while returning the valid Envelope.
  const passContract = contracts + 8 + names.indexOf('pass') * 21;
  const messageType = bytes.readUInt32BE(contracts + 8 + names.indexOf('make') * 21 + 16);
  const envelopeType = bytes.readUInt32BE(contracts + 8 + names.indexOf('main') * 21 + 16);
  assert.notEqual(messageType, envelopeType);
  rejectChanged(b => b.writeUInt32BE(5, passContract + 16), /typed return mismatch/);
  // pass expects Message instead of Envelope: rejection happens on entry.
  const parameterStart = bytes.readUInt32BE(passContract + 8);
  const parameterOffset = contracts + 8 + names.length * 21 + parameterStart * 4;
  rejectChanged(b => b.writeUInt32BE(messageType, parameterOffset), /typed argument mismatch/);
  // Unknown versions and profiles cannot inherit typed-profile permission.
  rejectChanged(b => b.writeUInt16BE(0xffff, 9), /unsupported bytecode version/);
  rejectChanged(b => b.writeUInt32BE(0xffffffff, 13), /typed section exceeds limit/);
  const constructors = [], executableNames = [];
  function readName() {
    const at = cursor, length = bytes.readUInt16BE(cursor); cursor += 2;
    executableNames.push({at, length}); cursor += length;
  }
  for (let f = 0; f < names.length; f++) {
    readName(); cursor++; const arity = bytes[cursor++];
    for (let i = 0; i < arity; i++) readName();
    const count = bytes.readUInt32BE(cursor); cursor += 4;
    for (let i = 0; i < count; i++) {
      const at = cursor, op = bytes[cursor++];
      if (op === 0) {
        assert.equal(bytes[cursor++], 3);
        const length = bytes.readUInt32BE(cursor); cursor += 4 + length;
      } else if ([1, 2, 13].includes(op)) readName();
      else if (op === 17) { readName(); cursor++; }
      else if (op === 24) { constructors.push(at); cursor += 6; }
      else assert.ok([3, 20].includes(op));
    }
  }
  assert.equal(cursor, bytes.length);
  for (const count of [65, 65535])
    rejectChanged(b => b.writeUInt16BE(count, constructors[0] + 5), /typed constructor arity exceeds limit/);
  const messageConstructor = constructors.find(at => bytes.readUInt32BE(at + 1) === messageType);
  assert.notEqual(messageConstructor, undefined);
  rejectChanged(b => b.writeUInt32BE(envelopeType, messageConstructor + 1), /invalid typed record construction/);
  // Literal Str data may contain NUL; only executable names forbid it.
  const nulLiteral = Buffer.from(bytes); nulLiteral[nulLiteral.indexOf(Buffer.from('hello')) + 1] = 0;
  fs.writeFileSync(artifact, nulLiteral); run('./panack-vm', ['run', artifact]);
  // Unused declaration metadata is still subject to schema arity bounds.
  let table = sections[0].start + 20;
  const records = bytes.readUInt32BE(sections[0].start);
  for (let i = 0; i < records; i++) {
    table++;
    for (let n = 0; n < 4; n++) table += 2 + bytes.readUInt16BE(table);
    table += 12;
  }
  const typeTable = table, typeCount = bytes.readUInt32BE(sections[0].start + 4);
  table += typeCount * 17;
  const fieldCount = bytes.readUInt32BE(sections[0].start + 12);
  for (let i = 0; i < fieldCount; i++) table += 2 + bytes.readUInt16BE(table) + 4;
  rejectChanged(b => {
    b[typeTable + 14 * 17] = 0; b.writeUInt32BE(5, typeTable + 14 * 17 + 1);
    b.writeUInt32BE(65, table + 2 * 4);
  }, /schema/);
  for (const name of executableNames) {
    const prefix = Buffer.from(bytes.subarray(0, name.at + 2)); prefix.writeUInt16BE(name.length + 2, name.at);
    rejectBytes(Buffer.concat([prefix, bytes.subarray(name.at + 2, name.at + 2 + name.length),
      Buffer.from([0, 120]), bytes.subarray(name.at + 2 + name.length)]), /invalid executable name/);
  }
  // Retired v9 artifacts are rejected before opcode decoding.
  const legacy = Buffer.concat([Buffer.from('PANACKBC\0'), Buffer.from([0,9,0,1,0,4]),
    Buffer.from('main'), Buffer.from([0,0,0,0,0,1,24,0,0,0,0,255,255])]);
  rejectBytes(legacy, /unsupported bytecode version/);
  fs.writeFileSync(input, source.replace('Message("hello")', 'Message("hel" + "lo")'));
  fs.writeFileSync(artifact, Buffer.from(run('./panack-vm', ['run', writer, input]).trim(), 'hex'));
  fs.unlinkSync(input);
  run('./panack-vm', ['run', artifact]);
  assert.match(run(probe, [artifact]), /typed saved execution:/);
  // Void completion is supported; it remains distinct from a Unit return.
  fs.writeFileSync(input, source.replace('pure main(): Envelope { pass(Envelope(make())) }', 'main(): Void {}'));
  fs.writeFileSync(artifact, Buffer.from(run('./panack-vm', ['run', writer, input]).trim(), 'hex'));
  fs.unlinkSync(input);
  run('./panack-vm', ['run', artifact]);
  for (const invalid of [
    source.replace('Message("hello")', 'Message(1)'),
    source.replace('pure make(): Message', 'pure make[T](): Message'),
    source.replace('pure main(): Envelope { pass(Envelope(make())) }', 'main(): Unit {}'),
  ]) {
    fs.writeFileSync(input, invalid);
    assert.match(run('./panack-vm', ['run', writer, input], 4), /typed|unsupported/);
  }
  for (const length of [1024, 1025]) {
    const local = 'x'.repeat(length);
    fs.writeFileSync(input, `pure main(): Nat { ${local} = 1\n ${local} }`);
    const result = run('./panack-vm', ['run', writer, input], length === 1024 ? 0 : 4).trim();
    if (length === 1024) { fs.writeFileSync(artifact, Buffer.from(result, 'hex')); run('./panack-vm', ['run', artifact]); }
    else assert.match(result, /name limit/);
  }
  for (const length of [4096, 4097]) {
    fs.writeFileSync(input, `pure main(): Nat { ${'9'.repeat(length)} }`);
    const result = run('./panack-vm', ['run', writer, input], length === 4096 ? 0 : 4).trim();
    if (length === 4096) { fs.writeFileSync(artifact, Buffer.from(result, 'hex')); run('./panack-vm', ['run', artifact]); }
    else assert.match(result, /constant or limit/);
  }
  for (const count of [0, 64, 65]) {
    const fields = Array.from({length: count}, (_, i) => `f${i}: Str`).join(',');
    const values = Array.from({length: count}, () => '"x"').join(',');
    fs.writeFileSync(input, `record R { ${fields} } pure main(): R { R(${values}) }`);
    const result = run('./panack-vm', ['run', writer, input], count === 65 ? 4 : 0).trim();
    if (count !== 65) { fs.writeFileSync(artifact, Buffer.from(result, 'hex')); run('./panack-vm', ['run', artifact]); }
    else assert.match(result, /record limit/);
  }
  fs.writeFileSync(input, 'pure only(): Nat { 1 }');
  assert.match(run('./panack-vm', ['run', writer, input], 4), /main missing|checking failed/);
  console.log('typed execution: compiler output, source-free native execution and rejected source profiles passed');
} finally { fs.rmSync(dir, {recursive: true, force: true}); }
