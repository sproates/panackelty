// Literal fixture expectations; no alternate compiler or value interpreter.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {spawnSync} = require('node:child_process');
const {createHash} = require('node:crypto');
const schema = path.resolve(process.argv[2]);
const native = path.resolve(process.argv[3]);
const work = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-payload-'));
function run(command, args, status = 0) {
  const result = spawnSync(command, args, {encoding: 'utf8', timeout: 90000, maxBuffer: 4 * 1024 * 1024});
  assert.ifError(result.error);
  assert.equal(result.status, status, result.stderr + result.stdout);
  return result.stdout + (status ? result.stderr : '');
}
function ownerPin(code, descriptor) {
  const digest = createHash('sha256');
  for (const bytes of [code, descriptor]) {
    const length = Buffer.alloc(4); length.writeUInt32BE(bytes.length);
    digest.update(length); digest.update(bytes);
  }
  return digest.digest('hex');
}
// Independent assertion reader for the first exported concrete identity.
// This consumes compiler test output, not production/untrusted descriptors.
function catalogueIdentity(bytes) {
  let cursor = 0;
  const byte = () => { assert(cursor < bytes.length); return bytes[cursor++]; };
  const count = () => { assert(cursor + 4 <= bytes.length); const n = bytes.readUInt32BE(cursor); cursor += 4; return n; };
  const text = () => { const n = count(); assert(cursor + n <= bytes.length); const result = new TextDecoder('utf-8', {fatal:true}).decode(bytes.subarray(cursor, cursor + n)); cursor += n; return result; };
  assert.equal(count(), 2);
  assert.match(text(), /_payload_catalogue$/);
  assert.match(text(), /_make_catalogue$/);
  const size = count(), end = cursor + size;
  assert(end <= bytes.length);
  function type(depth) {
    assert(depth > 0);
    const tag = byte();
    let result;
    if (tag === 0) result = {kind:'core', name:text()};
    else {
      assert.equal(tag, 1);
      const packageTag = byte();
      assert(packageTag <= 2);
      const packageIdentity = packageTag === 1 ? {kind:'manifest', name:text(), version:text()} :
        {kind:packageTag === 0 ? 'standalone' : 'toolchain'};
      result = {kind:'nominal', package:packageIdentity, path:text(), name:text()};
    }
    const length = count(); assert(length <= 32);
    result.arguments = Array.from({length}, () => type(depth - 1));
    return result;
  }
  const result = type(32);
  assert.equal(cursor, end);
  return result;
}
try {
  const fixture = path.join(work, 'main.panack');
  fs.copyFileSync(path.join(__dirname, 'fixture.panack'), fixture);
  const originalSource = fs.readFileSync(fixture, 'utf8');
  const declarations = originalSource.slice(0, originalSource.indexOf('main(): Void')) + 'main(): Void {}\n';
  const exportCases = [
    ['missing-handler', declarations.replaceAll('payload_product', 'other_product'), /exactly one binding declaration/],
    ['missing-factory', declarations.replaceAll('make_product', 'other_factory'), /exactly one binding declaration/],
    ['ordinary-handler', declarations.replace('pure payload_product', 'payload_product'), /concrete pure function/],
    ['ordinary-factory', declarations.replace('pure make_product', 'make_product'), /concrete pure function/],
    ['handler-arity', declarations.replace('payload_product(value: Product)', 'payload_product(value: Product, extra: Str)'), /arity mismatch/],
    ['factory-arity', declarations.replace('make_product()', 'make_product(extra: Str)'), /arity mismatch/],
    ['generic-function', declarations.replace('payload_product(value:', 'payload_product[T](value:'), /concrete pure function/],
    ['wrong-kind', declarations.replace(/pure payload_product[^\n]+/, 'record payload_product { name: Str }'), /concrete pure function/],
    ['phantom-mismatch', `record Catalogue[T] { name: Str }
record Product { name: Str }
pure payload_catalogue(value: Catalogue[Str]): Catalogue[Str] { value }
pure payload_product(value: Product): Product { value }
pure make_catalogue(): Catalogue[Product] { { name: "catalogue" } }
pure make_product(): Product { Product("product") }
main(): Void {}
`, /factory result does not match handler input/]
  ];
  for (const [name, source, expected] of exportCases) {
    const candidate = path.join(work, name + '.panack');
    fs.writeFileSync(candidate, source);
    run('./bin/panack', ['check', candidate]); // Valid source, inconsistent binding contract.
    const rejection = run('./panack-vm', ['run', schema, candidate, 'export'], 5);
    assert.match(rejection, expected);
    assert(!/^(?:[0-9a-f]{2})+$/m.test(rejection), 'rejection emitted no partial descriptor');
  }
  const matchingPhantom = path.join(work, 'phantom-match.panack');
  fs.writeFileSync(matchingPhantom, exportCases.find(([name]) => name === 'phantom-mismatch')[1]
    .replace('make_catalogue(): Catalogue[Product]', 'make_catalogue(): Catalogue[Str]'));
  run('./bin/panack', ['check', matchingPhantom]);
  const matchingExport = run('./panack-vm', ['run', schema, matchingPhantom, 'export']).trim();
  assert.match(matchingExport, /^(?:[0-9a-f]{2})+$/);
  assert.equal(Buffer.from(matchingExport, 'hex').readUInt32BE(0), 2);
  const report = run('./panack-vm', ['run', schema, fixture]);
  process.stdout.write(report);
  const roots = new Map(report.trim().split('root\t').filter(Boolean).map(section => {
    const [name, ...lines] = section.trim().split('\n');
    return [name, lines];
  }));
  assert.equal(roots.size, 6);
  for (const [root, nominal] of [['payload_catalogue', 'Catalogue'], ['payload_product', 'Product']]) {
    const lines = roots.get(root);
    assert.equal(lines.length, 5);
    assert.match(lines[0], new RegExp('^record\\t.*::' + nominal + '$'));
    assert.match(lines[1], /^field\tname\t.*::Box\[Str\]$/);
    assert.match(lines[2], /^record\t.*::Box\[Str\]$/);
    assert.equal(lines[3], 'field\tvalue\tStr');
    assert.equal(lines[4], 'scalar\tStr');
  }
  const recursive = roots.get('payload_recursive');
  assert.equal(recursive.length, 3);
  assert.match(recursive[2], /^reference\t.*::Chain$/);
  const nested = roots.get('payload_nested');
  assert.equal(nested.length, 5);
  assert.match(nested[0], /^record\t.*::Box\[.*::Box\[Str\]\]$/);
  assert.match(nested[1], /^field\tvalue\t.*::Box\[Str\]$/);
  assert.match(nested[2], /^record\t.*::Box\[Str\]$/);
  assert.equal(nested[3], 'field\tvalue\tStr');
  assert.equal(nested[4], 'scalar\tStr');
  assert.deepEqual(roots.get('payload_expanding'), ['rejected\tschema depth limit']);
  assert.deepEqual(roots.get('payload_callable'), ['rejected\tcallable payload']);

  // Ordinary saved-bytecode compatibility only, not schema/artifact binding.
  const artifact = path.join(work, 'fixture.bc');
  run('./bin/panack', ['compile', fixture, '-o', artifact]);
  const exported = run('./panack-vm', ['run', schema, fixture, 'export']).trim();
  assert.match(exported, /^(?:[0-9a-f]{2})+$/);
  const descriptor = Buffer.from(exported, 'hex');
  const identities = run('./panack-vm', ['run', schema, fixture, 'identities']).trim().split('\n');
  assert.equal(identities.length, 5);
  assert.equal(new Set(identities).size, 5, 'package kind, name and version distinguish nominal identities');
  const descriptorPath = path.join(work, 'fixture.schema');
  fs.writeFileSync(descriptorPath, descriptor);
  const code = fs.readFileSync(artifact), pin = ownerPin(code, descriptor);
  const before = run('./panack-vm', ['run', artifact]);
  assert.equal(before, 'catalogue\nproduct\n');
  fs.unlinkSync(fixture);
  assert.equal(run('./panack-vm', ['run', artifact]), before);
  assert.equal(fs.readFileSync(artifact).readUInt16BE(9), 9);
  assert.match(run(native, [artifact, descriptorPath, pin]), /bound descriptor: saved factories/);
  // Find the first root identity independently of native decoding.
  let at = 4;
  for (let i = 0; i < 2; i++) { const size = descriptor.readUInt32BE(at); at += 4 + size; }
  const identitySize = descriptor.readUInt32BE(at); at += 4;
  assert(identitySize > 2);
  assert.equal(descriptor[at], 1); // nominal
  assert.equal(descriptor[at + 1], 0); // standalone package
  const changedIdentity = Buffer.from(descriptor);
  changedIdentity[at + 1] = 2; // a coherent, but false, toolchain identity
  fs.writeFileSync(descriptorPath, changedIdentity);
  assert.match(run(native, [artifact, descriptorPath, pin], 2), /owner pin/);
  // Deliberately pinning the lie demonstrates the limit: the native decoder
  // checks structure and the external pin, not compiler provenance.
  assert.match(run(native, [artifact, descriptorPath, ownerPin(code, changedIdentity)]), /bound descriptor/);
  // Owner retains the original pin independently of the supplied files.
  const changed = Buffer.from(descriptor); changed[changed.length - 1] ^= 1;
  fs.writeFileSync(descriptorPath, changed);
  assert.match(run(native, [artifact, descriptorPath, pin], 2), /owner pin/);
  const brokenCode = Buffer.from(code); brokenCode[0] ^= 1;
  fs.writeFileSync(artifact, brokenCode);
  fs.writeFileSync(descriptorPath, descriptor);
  assert.match(run(native, [artifact, descriptorPath, pin], 2), /owner pin/);
  assert.match(run(native, [artifact, descriptorPath, ownerPin(brokenCode, descriptor)], 3), /bytecode/);
  // Valid v9 encoding, but main pops an empty stack: decoding must succeed and
  // semantic verification must reject it before descriptor lookup or execution.
  const invalidProgram = Buffer.concat([Buffer.from('PANACKBC\0'),
    Buffer.from([0, 9, 0, 1, 0, 4]), Buffer.from('main'),
    Buffer.from([1, 0, 0, 0, 0, 1, 3])]);
  fs.writeFileSync(artifact, invalidProgram);
  assert.match(run(native, [artifact, descriptorPath, ownerPin(invalidProgram, descriptor)], 3), /bytecode verification/);
  fs.writeFileSync(artifact, code);
  // Even explicitly pinned malformed descriptors must fail bounded decoding.
  const badIdentity = Buffer.from(descriptor); badIdentity[at] = 255;
  const hugeIdentity = Buffer.from(descriptor); hugeIdentity.writeUInt32BE(4097, at - 4);
  const badPackage = Buffer.from(descriptor); badPackage[at + 1] = 255;
  const badUtf8 = Buffer.from(descriptor); badUtf8[8] = 255;
  // Identity module path is decoded structurally but never used for symbol
  // lookup. Removing UTF-8 validation would therefore accept this mutation.
  const badIdentityUtf8 = Buffer.from(descriptor); badIdentityUtf8[at + 2 + 4] = 255;
  const missingHandler = Buffer.from(descriptor); missingHandler[8] = 33;
  const badTag = Buffer.from(descriptor); badTag[at + identitySize] = 255;
  for (const bad of [descriptor.subarray(0, descriptor.length - 1),
    Buffer.concat([descriptor, Buffer.from([0])]), Buffer.from([0, 0, 0, 255]),
    changed, badIdentity, hugeIdentity, badPackage, badUtf8, badIdentityUtf8, missingHandler, badTag]) {
    fs.writeFileSync(descriptorPath, bad);
    assert.match(run(native, [artifact, descriptorPath, ownerPin(code, bad)], 4), /descriptor/);
  }
  fs.writeFileSync(descriptorPath, descriptor);
  // Two honestly checked source contracts can erase to identical v9 code.
  // A verifier cannot recover the missing generic distinction from those bytes.
  const erasedSource = `record Catalogue[T] { name: Str }
record Product { name: Str }
record CatalogueHandled { tag: Str, payload: Catalogue[Str] }
record ProductHandled { tag: Str, payload: Product }
pure payload_catalogue(value: Catalogue[Str]): CatalogueHandled { CatalogueHandled("catalogue-handler", value) }
pure payload_product(value: Product): ProductHandled { ProductHandled("product-handler", value) }
pure make_catalogue(): Catalogue[Str] { { name: "catalogue" } }
pure make_product(): Product { Product("product") }
main(): Void { print(payload_catalogue(make_catalogue()).payload.name) }
`;
  const erasedFile = path.join(work, 'erased.panack');
  const erasedBuilds = [];
  for (const argument of ['Str', 'Product']) {
    fs.writeFileSync(erasedFile, erasedSource.replaceAll('Catalogue[Str]', `Catalogue[${argument}]`));
    const artifactPath = path.join(work, `erased-${argument}.bc`);
    run('./bin/panack', ['compile', erasedFile, '-o', artifactPath]);
    const bytes = fs.readFileSync(artifactPath);
    const exportedHex = run('./panack-vm', ['run', schema, erasedFile, 'export']).trim();
    assert.match(exportedHex, /^(?:[0-9a-f]{2})+$/);
    const schemas = Buffer.from(exportedHex, 'hex');
    const concreteArgument = argument === 'Str' ? {kind:'core', name:'Str', arguments:[]} :
      {kind:'nominal', package:{kind:'standalone'}, path:'erased.panack', name:'Product', arguments:[]};
    assert.deepEqual(catalogueIdentity(schemas), {
      kind:'nominal', package:{kind:'standalone'}, path:'erased.panack', name:'Catalogue', arguments:[concreteArgument]
    });
    const schemaPath = path.join(work, `erased-${argument}.schema`);
    fs.writeFileSync(schemaPath, schemas);
    erasedBuilds.push({artifactPath, schemaPath, bytes, schemas});
  }
  fs.unlinkSync(erasedFile);
  assert(erasedBuilds[0].bytes.equals(erasedBuilds[1].bytes), 'phantom arguments erase from v9');
  assert(!erasedBuilds[0].schemas.equals(erasedBuilds[1].schemas), 'checked descriptors retain phantom arguments');
  for (const build of erasedBuilds) {
    assert.equal(run('./panack-vm', ['run', build.artifactPath]), 'catalogue\n');
    assert.match(run(native, [build.artifactPath, build.schemaPath, ownerPin(build.bytes, build.schemas)]), /bound descriptor/);
  }
  // Preserve the existing legal widening and equality baseline. Runtime tags
  // must accommodate this conversion without changing the original alias.
  const widenedFile = path.join(work, 'widened.panack');
  const widenedSource = erasedSource.replaceAll('Catalogue[Str]', 'Catalogue[Int]')
    .replace('pure make_catalogue(): Catalogue[Int] { { name: "catalogue" } }',
      'pure make_catalogue(): Catalogue[Int] { original: Catalogue[Nat] = { name: "catalogue" }\n original }')
    .replace('main(): Void { print(payload_catalogue(make_catalogue()).payload.name) }',
      `main(): Void {
  original: Catalogue[Nat] = { name: "catalogue" }
  widened: Catalogue[Int] = original
  print(original == widened)
  print(original.name)
  print(widened.name)
  print(payload_catalogue(make_catalogue()).payload.name)
}`);
  fs.writeFileSync(widenedFile, widenedSource);
  const widenedArtifact = path.join(work, 'widened.bc'), widenedSchema = path.join(work, 'widened.schema');
  run('./bin/panack', ['compile', widenedFile, '-o', widenedArtifact]);
  const widenedHex = run('./panack-vm', ['run', schema, widenedFile, 'export']).trim();
  assert.match(widenedHex, /^(?:[0-9a-f]{2})+$/);
  const widenedBytes = Buffer.from(widenedHex, 'hex');
  assert.deepEqual(catalogueIdentity(widenedBytes), {
    kind:'nominal', package:{kind:'standalone'}, path:'widened.panack', name:'Catalogue',
    arguments:[{kind:'core', name:'Int', arguments:[]}]
  });
  fs.writeFileSync(widenedSchema, widenedBytes);
  fs.unlinkSync(widenedFile);
  assert.equal(run('./panack-vm', ['run', widenedArtifact]), 'true\ncatalogue\ncatalogue\ncatalogue\n');
  assert.match(run(native, [widenedArtifact, widenedSchema, ownerPin(fs.readFileSync(widenedArtifact), widenedBytes)]), /bound descriptor/);
  console.log('compiler metadata: concrete nominal/generic fields, recursion and callable rejection passed; ordinary v9 artifact runs without source');
  console.log('binding: compiler descriptors consumed by native snapshots and saved handlers; stale pins and malformed inputs rejected');
  console.log('erasure: distinct honestly checked phantom contracts produce identical v9 code and distinct descriptors');
  console.log('widening: Nat-to-Int phantom aliases retain existing equality and source-free factory/handler behaviour');
} finally {
  fs.rmSync(work, {recursive: true, force: true});
}
