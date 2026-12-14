const legacyBaseline = require('./legacy_baseline.cjs');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const {spawnSync} = require('node:child_process');

const writer = path.resolve(process.argv[2]);
const root = fs.mkdtempSync(path.resolve('build', '.cache-intrinsics-'));
const env = {...process.env, PANACKELTY_STDLIB_PATH: path.resolve('src/stdlib'),
  PANACKELTY_BOOTSTRAP_ROOT: process.cwd()};
function run(args) {
  const result = spawnSync('./panack-vm', args, {env, encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error);
  assert.equal(result.status, 0, result.stdout + result.stderr);
  return result.stdout;
}
// Append a test entry to the exact generated module, so private codec functions
// remain private in production and the fixture executes their actual bodies.
const codec = fs.readFileSync('src/compiler/body_cache_codec.panack', 'utf8');
// Independent persisted tag order: changing the declaration/generator order must
// not silently make this compatibility assertion agree with changed wire bytes.
const variants = [
  'ArrayMap', 'ArrayReduce', 'PureCallableCall', 'OrdinaryCallableCall', 'AsyncCallableCall',
  'MapPut', 'MapGet', 'MapHas', 'SetAdd', 'SetHas', 'ArrayAppend', 'ArrayConcat',
  'MapLength', 'SetLength', 'ArrayLength', 'StringLength', 'StringSlice', 'StringReverse',
  'StringStartsWith', 'StringStartsWithAt', 'StringIsDigit', 'StringIsLetter',
  'StringIsWhitespace', 'StringParseNat', 'StringEncodeUtf8', 'BytesPush', 'BytesAt',
  'BytesLength', 'BytesJoin', 'BytesDecodeUtf8', 'NaturalDivide', 'RationalNat', 'RationalDec',
  'DurationTicks', 'InstantAdd', 'InstantDifference', 'InstantBefore',
];
try {
  const input = path.join(root, 'main.panack');
  const typed = path.join(root, 'typed.bc');
  const legacy = path.join(root, 'legacy.bc');
  fs.writeFileSync(input, codec + `
import stdlib/host as test_host
main(): Void {
  values = [${variants.map(name => name + '()').join(', ')}]
  pool = CachePool(map(), [], map(), [])
  for index in 0..values.len() {
    encoded = encode_OwnedIntrinsic(pool, values[index])
    if encoded != encode_u32(index) { test_host.exit(1) }
    reader = CacheReader(encoded, 0, true, 7, CacheTexts(["retained"]), [], 11)
    decoded = decode_OwnedIntrinsic(reader)
    expected = CacheReader(encoded, 4, true, 7, CacheTexts(["retained"]), [], 11)
    if decoded.value != values[index] || decoded.reader != expected { test_host.exit(2) }
  }
  for tag in [${variants.length}, ${variants.length + 1}, 4294967295] {
    encoded = encode_u32(tag)
    decoded = decode_OwnedIntrinsic(CacheReader(encoded, 0, true, 7, CacheTexts([]), [], 11))
    if decoded.value != ArrayMap() || decoded.reader != CacheReader(encoded, 4, false, 7, CacheTexts([]), [], 11) {
      test_host.exit(3)
    }
  }
  for length in 0..4 {
    data = byte_buffer.slice(encode_u32(0), 0, length)
    reader = CacheReader(data, 0, true, 7, CacheTexts([]), [], 11)
    decoded = decode_OwnedIntrinsic(reader)
    if decoded.value != ArrayMap() || decoded.reader != failed(reader) { test_host.exit(4) }
  }
  invalid = CacheReader(encode_u32(36), 0, false, 7, CacheTexts([]), [], 11)
  decoded = decode_OwnedIntrinsic(invalid)
  if decoded.value != ArrayMap() || decoded.reader != invalid { test_host.exit(5) }
  // Keep the last string distinct so a stale or off-by-one lookup fails.
  mut entries: [Str] = []
  for index in 0..65529 { entries = entries.append("first") }
  texts = CacheTexts(entries.append("last"))
  start = encode_u32(0).join(encode_u32(1)).join(encode_u32(2)).join(encode_u32(3))
  finish = encode_u32(65529).join(encode_u32(4)).join(encode_u32(5)).join(encode_u32(6))
  input = CacheReader(start.join(finish), 0, true, 7, texts, [], 11)
  position = decode_SourcePos(input)
  if !position.reader.valid || position.reader.offset != 16 ||
      position.value != SourcePos("first", 1, 2, 3) { test_host.exit(6) }
  span = decode_SourceSpan(input)
  if !span.reader.valid || span.reader.offset != 32 ||
      span.value != SourceSpan(position.value, SourcePos("last", 4, 5, 6)) { test_host.exit(7) }
  last = decode_Str(position.reader)
  if !last.reader.valid || last.value != "last" { test_host.exit(8) }
  bad = encode_u32(65530).join(encode_u32(1)).join(encode_u32(2)).join(encode_u32(3))
  if decode_SourcePos(CacheReader(bad, 0, true, 0, texts, [], 0)).reader.valid ||
      decode_SourceSpan(CacheReader(start.join(bad), 0, true, 0, texts, [], 0)).reader.valid {
    test_host.exit(9)
  }
  truncated = encode_u32(1).join(encode_u32(3)).join("ab".encode_utf8())
  match decode_checked_bodies("PANACK-BODIES-3\\n".encode_utf8().join(truncated)) {
    Some(bodies) => test_host.exit(10),
    None() => {}
  }
  print("intrinsic cache tags passed")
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
    assert.equal(run(['run', artifact]), 'intrinsic cache tags passed\n');
  }
  console.log('typed cache intrinsics: all tags, wire compatibility, invalid/truncated input and retained reader state passed in source-free v9/v10 execution');
} finally {
  fs.rmSync(root, {recursive: true, force: true});
}
