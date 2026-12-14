const legacyBaseline = require('./legacy_baseline.cjs');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {spawnSync} = require('node:child_process');

const writer = path.resolve(process.argv[2]);
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-retention-'));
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
  // Retain 262,143 distinct nominal values together, not repeated references.
  // The tree stays shallow and no collection exceeds the independent work limit.
  fs.writeFileSync(input, `import stdlib/host as host
enum Tree { Leaf, Branch(Tree, Tree) }
pure tree(depth: Nat): Tree {
  if depth > 0 { Branch(tree(depth - 1), tree(depth - 1)) } else { Leaf() }
}
pure leaves(value: Tree): Nat {
  match value {
    Leaf() => 1,
    Branch(left, right) => leaves(left) + leaves(right)
  }
}
main(): Void {
  for iteration in 0..2 {
    retained = tree(17)
    if leaves(retained) != 131072 { host.exit(1) }
  }
  print("typed retention passed")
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
    assert.equal(run(['run', artifact], process.env.PANACK_RETENTION_VM || './panack-vm'),
      'typed retention passed\n');
  }
  console.log('typed retention: distinct live nominal trees above the former 8 MiB quota, repeated release and saved v9/v10 execution passed');
} finally {
  fs.rmSync(root, {recursive: true, force: true});
}
