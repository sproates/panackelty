const legacyBaseline = require('./legacy_baseline.cjs');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {createHash} = require('node:crypto');
const {spawnSync} = require('node:child_process');

const writer = path.resolve(process.argv[2]);
const root = fs.mkdtempSync(path.resolve('build', '.compiler-digest-'));
const env = {...process.env, PANACKELTY_STDLIB_PATH: path.resolve('src/stdlib'),
  PANACKELTY_BOOTSTRAP_ROOT: process.cwd()};
function run(args) {
  const result = spawnSync('./panack-vm', args, {env, encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, 0, result.stdout + result.stderr);
  return result.stdout;
}
const hash = text => createHash('sha256').update(text).digest('hex');
const digestBytes = text => [...createHash('sha256').update(text).digest()]
  .reduce((expression, byte) => expression + `.push(${byte})`, 'buffers.empty()');
try {
  const input = path.join(root, 'main.panack');
  const typed = path.join(root, 'typed.bc');
  const legacy = path.join(root, 'legacy.bc');
  fs.writeFileSync(input, `import project/src/compiler/compilation_cache::{cache_digest}
import project/src/packages/sha256::{Sha256, sha256_new, sha256_feed, sha256_finish, sha256_close, sha256_bytes}
import stdlib/bytes as buffers
import stdlib/host as host

main(): Void {
  empty = buffers.empty()
  large = "${'x'.repeat(65537)}".encode_utf8()
  checks = [
    sha256_bytes(empty) == Ok("${hash('')}"),
    sha256_bytes("abc".encode_utf8()) == Ok("${hash('abc')}"),
    sha256_bytes(large) == Ok("${hash('x'.repeat(65537))}"),
    sha256_finish(sha256_feed(sha256_feed(sha256_new(), "a".encode_utf8()), "bc".encode_utf8())) == Ok("${hash('abc')}"),
    cache_digest([]) == Some(${digestBytes('')}),
    cache_digest([empty, "a".encode_utf8(), empty, "bc".encode_utf8()]) == Some(${digestBytes('abc')}),
    cache_digest([large, "abc".encode_utf8()]) == Some(${digestBytes('x'.repeat(65537) + 'abc')})
  ]
  for index in 0..checks.len() {
    if !checks[index] { print(index); host.exit(1) }
  }
  state = sha256_new()
  alias = sha256_feed(state, "abc".encode_utf8())
  if sha256_finish(alias) != Ok("${hash('abc')}") { host.exit(2) }
  if sha256_finish(state) != Error("Cannot obtain the package checksum because the SHA-256 operation failed: the system reported invalid_handle") { host.exit(3) }
  failed = sha256_feed(state, "x".encode_utf8())
  if sha256_finish(failed) != Error("Cannot calculate the package checksum because the SHA-256 operation failed: the system reported invalid_handle") { host.exit(4) }
  if sha256_finish(sha256_feed(failed, large)) != sha256_finish(failed) { host.exit(5) }
  closed = sha256_new()
  unused = sha256_close(closed)
  if sha256_finish(closed) != Error("Cannot obtain the package checksum because the SHA-256 operation failed: the system reported invalid_handle") { host.exit(6) }
  preserved = Sha256(Error("original failure"))
  if sha256_finish(sha256_feed(preserved, large)) != Error("original failure") { host.exit(7) }
  unused_again = sha256_close(preserved)
  print("compiler digest passed")
}
`);
  const report = run(['run', writer, '--ordinary-check', input]);
  assert.doesNotMatch(report, /diagnostic:|invalid|deferred/);
  const hex = run(['run', writer, '--project', input]).trim();
  assert.match(hex, /^(?:[0-9a-f]{2})+$/);
  fs.writeFileSync(typed, Buffer.from(hex, 'hex'));
  legacyBaseline(input, legacy, env);
  assert.equal(fs.readFileSync(typed).readUInt16BE(9), 10);
  assert.equal(fs.readFileSync(legacy).readUInt16BE(9), 9);
  fs.unlinkSync(input);
  for (const artifact of [legacy, typed]) {
    run(['check', artifact]);
    assert.equal(run(['run', artifact]), 'compiler digest passed\n');
  }
  console.log('compiler digest: cache/package hashes, chunk boundaries, aliases, explicit close and sticky errors passed in saved v9/v10');
} finally {
  fs.rmSync(root, {recursive: true, force: true});
}
