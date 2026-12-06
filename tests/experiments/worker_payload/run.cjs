// Literal fixture expectations; no alternate compiler or value interpreter.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {spawnSync} = require('node:child_process');
const schema = path.resolve(process.argv[2]);
const work = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-payload-'));
function run(command, args) {
  const result = spawnSync(command, args, {encoding: 'utf8', timeout: 90000, maxBuffer: 4 * 1024 * 1024});
  assert.ifError(result.error);
  assert.equal(result.status, 0, result.stderr + result.stdout);
  return result.stdout;
}
try {
  const fixture = path.join(work, 'main.panack');
  fs.copyFileSync(path.join(__dirname, 'fixture.panack'), fixture);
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
  const before = run('./panack-vm', ['run', artifact]);
  assert.equal(before, 'catalogue\nproduct\n');
  fs.unlinkSync(fixture);
  assert.equal(run('./panack-vm', ['run', artifact]), before);
  assert.equal(fs.readFileSync(artifact).readUInt16BE(9), 9);
  console.log('compiler metadata: concrete nominal/generic fields, recursion and callable rejection passed; ordinary v9 artifact runs without source');
} finally {
  fs.rmSync(work, {recursive: true, force: true});
}
