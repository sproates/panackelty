const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {spawnSync} = require('node:child_process');
const lowerer = path.resolve(process.argv[2]);
const native = path.resolve(process.argv[3]);
const work = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-'));
function run(command, args, expected = 0) {
  const result = spawnSync(command, args, {encoding:'utf8', timeout:90000, maxBuffer:4 * 1024 * 1024});
  assert.ifError(result.error);
  assert.equal(result.status, expected, result.stderr + result.stdout);
  return result.stdout;
}
try {
  const source = path.join(work, 'typed.panack');
  const fixture = fs.readFileSync(path.join(__dirname, 'typed_fixture.panack'), 'utf8');
  fs.writeFileSync(source, fixture);
  const output = run('./panack-vm', ['run', lowerer, source]).trim();
  assert.match(output, /^(?:[0-9a-f]{2})+$/);
  const artifact = path.join(work, 'typed.bc');
  fs.writeFileSync(artifact, Buffer.from(output, 'hex'));
  fs.unlinkSync(source);
  assert.equal(run('./panack-vm', ['run', artifact]), '');
  assert.match(run(native, ['typed', artifact]), /saved typed lowering:/);
  const negatives = [
    [fixture.replace('name: Str }', 'name: Str, extra: Str }'), 3, 'fixture rejected'],
    [fixture.replace('pure make_nat()', 'make_nat()'), 3, 'fixture rejected'],
    [fixture.replace('forwarded[Nat]()', 'pass[Nat]("wrong")'), 3, 'fixture rejected'],
    [fixture + '\npure unsupported(): [Str] { ["x"] }\n', 4, 'unsupported array'],
    [fixture + '\npure unsupported(): Str { "x" + "y" }\n', 4, 'unsupported binary'],
    [fixture + '\nordinary(): Str { "x" }\n', 4, 'unsupported function'],
    [fixture.replace('record Catalogue[T] { name: Str }', 'record Catalogue[T] { name: Str, extra: Str }')
      .replace('{ { name: name } }', '{ { name: name, extra: "extra" } }'), 4, 'unsupported record layout'],
  ];
  for (const [text, status, diagnostic] of negatives) {
    fs.writeFileSync(source, text);
    assert.equal(run('./panack-vm', ['run', lowerer, source], status).trim(), diagnostic);
  }
  console.log('typed lowering: source-free execution and fail-closed source/subset rejection passed');
} finally {
  fs.rmSync(work, {recursive:true, force:true});
}
