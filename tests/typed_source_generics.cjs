const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer = path.resolve(process.argv[2]);
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-source-'));
const input = path.join(dir, 'input.panack'), artifact = path.join(dir, 'output.bc');
const source = `record Message[T] { text: Str }
record Envelope[T] { message: T }
pure factory[T](text: Str): Message[T] { { text: text } }
pure identity[T](value: T): T { value }
pure forward[T](text: Str): Message[T] { identity(factory[T](text)) }
pure other(): Message[Nat] { factory[Nat]("hello") }
pure pass(value: Envelope[Message[Str]]): Envelope[Message[Str]] { value }
pure read(value: Envelope[Message[Str]]): Str { value.message.text }
pure main(): Envelope[Message[Str]] { pass(Envelope(forward[Str]("hello"))) }
`;
function run(command, args, status = 0) {
  const result = spawnSync(command, args, {encoding: 'utf8', timeout: 90000});
  assert.ifError(result.error); assert.equal(result.status, status, result.stderr + result.stdout);
  return result.stdout;
}
function compile(text) {
  fs.writeFileSync(input, text);
  const hex = run('./panack-vm', ['run', writer, input]).trim();
  assert.match(hex, /^(?:[0-9a-f]{2})+$/);
  return Buffer.from(hex, 'hex');
}
try {
  const bytes = compile(source);
  assert.equal(bytes.readUInt16BE(9), 10);
  assert.deepEqual(compile(source), bytes);
  assert.deepEqual(compile(source.replace('identity(factory[T](text))', 'identity[Message[T]](factory[T](text))')), bytes);
  fs.writeFileSync(artifact, bytes); fs.unlinkSync(input);
  run('./panack-vm', ['run', artifact]);
  assert.match(run(path.resolve(process.argv[3]), [artifact]), /typed saved execution:/);
  if (process.argv[4]) assert.match(run(path.resolve(process.argv[4]), ['typed-artifact', artifact]), /allocation failures: ok/);
  for (const text of [
    source.replace('{ identity(factory[T](text)) }', '{ local = factory[T](text); identity(local) }'),
    source.replace('{ value }', '{ return value }'),
    'pure id[T](x: T): T { x }\npure main(): Int { id[Nat](1) }',
    'record Box[T] { value: T }\npure box[T](x: T): Box[T] { Box(x) }\npure main(): Box[Box[Nat]] { box(box(1)) }',
    'record Pair[A,B] { first: A, second: B }\npure pair[A,B](a: A,b: B): Pair[A,B] { Pair(a,b) }\npure main(): Pair[Nat,Str] { pair(1,"two") }',
    'record Box[T] { value: T }\npure main(): Box[Int] { {value: 1} }',
    'record Box[T] { value: T }\npure main(): Box[Int] { original = Box(1); original }',
    'record Box[T] { value: T }\npure use(x: Box[Int]): Box[Int] { x }\npure main(): Box[Int] { original = Box(1); use(original) }',
    'record Box[T] { value: T }\npure main(): Box[Int] { original = Box(1); widened: Box[Int] = original; widened }',
  ]) {
    fs.writeFileSync(artifact, compile(text)); fs.unlinkSync(input);
    run('./panack-vm', ['run', artifact]);
  }
  for (const invalid of [
    source.replace('factory[T](text)', 'factory[Nat](text)'),
    source.replace('factory[Nat]("hello")', 'factory[Str]("hello")'),
    source.replace('forward[Str]("hello")', 'forward[Str](1)'),
    source.replace('identity(factory[T](text))', 'identity[T](factory[T](text))'),
    source.replace('pure main()', 'pure main[T]()'),
    source.replace('pure factory[T]', 'factory[T]'),
    'record Box[T] { value: T }\npure main(): Box[Nat] { original: Box[Int] = {value:1}; original }',
  ]) {
    fs.writeFileSync(input, invalid);
    assert.match(run('./panack-vm', ['run', writer, input], 4), /typed|unsupported/);
  }
  for (const count of [64, 65]) {
    const names = Array.from({length: count}, (_, i) => `T${i}`).join(',');
    const args = Array(count).fill('Nat').join(',');
    const text = `record Marker[${names}] { text: Str }\npure make[${names}](s: Str): Marker[${names}] { {text:s} }\npure main(): Marker[${args}] { make[${args}]("x") }`;
    if (count === 64) {
      fs.writeFileSync(artifact, compile(text)); run('./panack-vm', ['run', artifact]);
    } else {
      fs.writeFileSync(input, text);
      assert.match(run('./panack-vm', ['run', writer, input], 4), /typed.*limit|unsupported typed/);
    }
  }
  for (const depth of [31, 32]) {
    const type = 'Box['.repeat(depth) + 'Nat' + ']'.repeat(depth);
    const value = 'Box('.repeat(depth) + '1' + ')'.repeat(depth);
    const text = `record Box[T] { value: T }\npure main(): ${type} { ${value} }`;
    if (depth === 31) {
      fs.writeFileSync(artifact, compile(text)); run('./panack-vm', ['run', artifact]);
    } else {
      fs.writeFileSync(input, text);
      assert.match(run('./panack-vm', ['run', writer, input], 4), /typed.*depth limit/);
    }
  }
  console.log('typed source generics: checked inference, explicit arguments, saved execution and rejection passed');
} finally { fs.rmSync(dir, {recursive: true, force: true}); }
