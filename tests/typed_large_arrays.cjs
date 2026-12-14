const legacyBaseline = require('./legacy_baseline.cjs');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {spawnSync} = require('node:child_process');

const writer = path.resolve(process.argv[2]);
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-large-arrays-'));
const env = {...process.env, PANACKELTY_STDLIB_PATH: path.resolve('src/stdlib'),
  PANACKELTY_BOOTSTRAP_ROOT: root};
function run(args, vm = './panack-vm') {
  const result = spawnSync(vm, args, {env, encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, 0, result.stdout + result.stderr);
  return result.stdout;
}
try {
  const input = path.join(root, 'main.panack');
  const typed = path.join(root, 'typed.bc');
  const legacy = path.join(root, 'legacy.bc');
  fs.writeFileSync(input, `import stdlib/host as host
record Cell { value: Nat }
enum Flag { Ready, Busy(Nat) }
pure count(values: [Cell]): Nat { values.len() }
pure flags(values: [Flag]): Nat { values.len() }
main(): Void {
  mut aliases = [Cell(1)]
  for index in 0..16 { aliases = aliases.concat(aliases) }
  if count(aliases) != 65536 { host.exit(1) }
  mut distinct: [Cell] = []
  for index in 0..70000 { distinct = distinct.append(Cell(index)) }
  for index in 0..100 {
    if count(distinct) != 70000 { host.exit(2) }
  }
  if distinct[0].value != 0 || distinct[69999].value != 69999 { host.exit(3) }
  prefix = distinct
  extended = distinct.append(Cell(70000))
  if count(prefix) != 70000 || count(extended) != 70001 { host.exit(4) }
  joined = prefix.concat(extended)
  if count(joined) != 140001 { host.exit(5) }
  mut variants = [Ready(), Busy(1)]
  for index in 0..15 { variants = variants.concat(variants) }
  if flags(variants) != 65536 || flags([]) != 0 || count([]) != 0 { host.exit(6) }
  print("large typed arrays passed")
}
`);
  const hex = run(['run', writer, '--project', input]).trim();
  assert.match(hex, /^(?:[0-9a-f]{2})+$/);
  fs.writeFileSync(typed, Buffer.from(hex, 'hex'));
  legacyBaseline(input, legacy, env);
  assert.equal(fs.readFileSync(typed).readUInt16BE(9), 10);
  assert.equal(fs.readFileSync(legacy).readUInt16BE(9), 9);
  fs.unlinkSync(input);
  for (const artifact of [legacy, typed]) {
    run(['check', artifact]);
    assert.equal(run(['run', artifact], process.env.PANACK_LARGE_ARRAY_VM || './panack-vm'),
      'large typed arrays passed\n');
  }
  console.log('large typed arrays: aliases, distinct records, repeated calls, prefix/append/concat, variants and saved v9/v10 parity passed');
} finally {
  fs.rmSync(root, {recursive: true, force: true});
}
