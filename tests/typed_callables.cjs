const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer = path.resolve(process.argv[2]), harness = path.resolve(process.argv[3]);
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-callables-'));
let sequence = 0;
function run(command, args, env = process.env, status = 0) {
  const result = spawnSync(command, args, {encoding: 'utf8', timeout: 90000, env});
  assert.ifError(result.error);
  assert.equal(result.status, status, result.stdout + result.stderr);
  return result.stdout;
}
function compile(source, mode = 'answer', modules = {}) {
  const dir = path.join(root, String(sequence++)); fs.mkdirSync(dir);
  fs.writeFileSync(path.join(dir, 'main.panack'), source);
  for (const [name, text] of Object.entries(modules)) fs.writeFileSync(path.join(dir, name), text);
  const env = {...process.env, PANACKELTY_STDLIB_PATH: path.resolve('src/stdlib'), PANACKELTY_BOOTSTRAP_ROOT: dir};
  const hex = run('./panack-vm', ['run', writer, '--project', path.join(dir, 'main.panack')], env).trim();
  assert.match(hex, /^(?:[0-9a-f]{2})+$/);
  const artifact = path.join(root, 'saved.bc'), wire = Buffer.from(hex, 'hex');
  assert.equal(wire.readUInt16BE(9), 10);
  fs.writeFileSync(artifact, wire); fs.rmSync(dir, {recursive: true});
  run('./panack-vm', ['check', artifact]);
  run('./panack-vm', ['run', artifact]);
  run(harness, [artifact, mode]);
  if (process.argv[4] && mode === 'answer') {
    assert.match(run(path.resolve(process.argv[4]), ['typed-artifact', artifact]), /allocation failures: ok/);
  }
  return wire;
}
try {
  compile(`record Answer {value:Nat}
record Holder {function:PureFn[Nat,Nat], functions:[PureFn[Nat,Nat]]}
pure increment(value:Nat):Nat {value + 1}
pure zero():Nat {0}
pure factory():PureFn[Nat,Nat] {@increment}
pure apply[T](function:PureFn[T,T],value:T):T {function.call(value)}
pure main():Answer {
  reference = @increment
  empty = @zero
  pending:[PureFn[Nat,Nat]] = []
  joined = if true {[]} else {[reference]}
  optional = if true {None()} else {Some(reference)}
  holder = Holder(reference,[factory()])
  Answer(if holder.function.call(2) == 3 && holder.functions[0].call(3) == 4 &&
    apply(reference,4) == 5 && empty.call() == 0 && pending.len() == 0 && joined.len() == 0 &&
    match optional {None()=>true,Some(function)=>function.call(0)==1} {1} else {9})
}`);
  compile(`record Answer {value:Nat}
record Box {value:Nat}
pure change(value:Box):Box {Box(value.value + 1)}
ordinary(value:Box):Box {value}
use(function:Fn[Box,Box],value:Box):Box {function.call(value)}
main():Answer {
  widened:Fn[Box,Box] = @change
  ordinary_ref = @ordinary
  Answer(if use(widened,Box(3)).value == 4 && ordinary_ref.call(Box(8)).value == 8 {1} else {9})
}`);
  const imported = compile(`import project/library as library
record Answer {value:Nat}
pure main():Answer {function = @library.increment; Answer(function.call(0))}`,
    'answer', {'library.panack': 'pub pure increment(value:Nat):Nat {value+1}\npub pure unused():Nat {9}'});
  assert.equal(imported.readUInt16BE(11), 2, 'reference-only imported target is reached and unused functions are pruned');
  compile(`record Box[T] {value:T}
async identity(value:Box[Nat]):Box[Nat] {value}
async apply[T](function:AsyncFn[T,T],value:T):T {await function.call(value)}
async entry():Box[Nat] {function = @identity; await apply(function,Box(7))}
pure main():Bool {true}`, 'async-generic');
  compile(`import stdlib/internal/worker/async as workers
record Endpoints {one:WorkerEndpoint, many:[WorkerEndpoint], optional:Option[WorkerEndpoint]}
pure wrap(endpoint:WorkerEndpoint):Endpoints {Endpoints(endpoint,[endpoint],Some(endpoint))}
async send(endpoint:WorkerEndpoint,data:Bytes):Result[Unit,Str] {await workers.send(endpoint,data)}
async receive(endpoint:WorkerEndpoint):Result[Bytes,Str] {await workers.receive(endpoint)}
async produce(endpoint:WorkerEndpoint,data:Bytes):Result[Unit,Str] {
  function = @send
  await function.call(endpoint,data)
}
async consume(endpoint:WorkerEndpoint):Bool {
  function = @receive
  match await function.call(endpoint) {Ok(data)=>data.length()==5,Error(problem)=>false}
}
pure main():Bool {true}`, 'worker-source');
  // A terminal argument must unwind the stacked callable and prior arguments.
  compile(`record Answer {value:Nat}
pure pair(a:Nat,b:Nat):Nat {a+b}
pure choose():Nat {function=@pair; function.call(2,if true {return 1} else {3})}
pure main():Answer {Answer(choose())}`);
  // Numeric fields may widen when stored callable slots stay unchanged.
  compile(`record Answer {value:Nat}
record Holder[T] {function:PureFn[Nat,Nat], count:T}
pure increment(value:Nat):Nat {value+1}
pure widen(value:Holder[Nat]):Holder[Int] {value}
pure main():Answer {
  original=Holder(@increment,2)
  wider=widen(original)
  joined=if true {original} else {wider}
  array=[original,wider]
  Answer(if joined.function.call(0)==1 && array[1].count==2 {1} else {9})
}`);
  compile(`record Answer {value:Nat}
record Holder[T] {function:T}
pure identity(value:Nat):Nat {value}
widen(value:Holder[PureFn[Nat,Nat]]):Holder[Fn[Nat,Nat]] {value}
main():Answer {holder=widen(Holder(@identity)); Answer(holder.function.call(1))}`);
  const holder = 'record Holder[T] {function:PureFn[T,T]} ';
  const nested = 'record Holder[T] {function:PureFn[T,T]} record Outer[T] {values:[Option[Holder[T]]]} ';
  for (const [invalid, diagnostic] of [
    [holder + 'pure bad(value:Holder[Nat]):Holder[Int] {value}', /return of bad is main:Holder\[Nat\], expected main:Holder\[Int\]/],
    [holder + 'pure bad(a:Holder[Nat],b:Holder[Int]):Bool {joined=if true {a} else {b}; true}', /incompatible callable types main:Holder\[Nat\] and main:Holder\[Int\]/],
    [holder + 'pure bad(a:Holder[Nat],b:Holder[Int]):Bool {joined=[a,b]; true}', /incompatible callable types main:Holder\[Nat\] and main:Holder\[Int\]/],
    [nested + 'pure bad(value:Outer[Nat]):Outer[Int] {value}', /return of bad is main:Outer\[Nat\], expected main:Outer\[Int\]/],
    [nested + 'pure bad(a:Outer[Nat],b:Outer[Int]):Bool {joined=if true {a} else {b}; true}', /incompatible callable types main:Outer\[Nat\] and main:Outer\[Int\]/],
    [nested + 'pure bad(a:Outer[Nat],b:Outer[Int]):Bool {joined=[a,b]; true}', /incompatible callable types main:Outer\[Nat\] and main:Outer\[Int\]/],
    ['record Switch[A,B] {next:Option[Switch[B,A]], function:PureFn[A,A]} pure bad(value:Switch[Nat,Nat]):Switch[Nat,Int] {value}', /return of bad is main:Switch\[Nat,Nat\], expected main:Switch\[Nat,Int\]/],
    ['enum Chain[T] {End(),Next(Chain[PureFn[T,T]])} pure bad(value:Chain[Nat]):Chain[Int] {value}', /return of bad is main:Chain\[Nat\], expected main:Chain\[Int\]/],
    ['pure identity[T](value:T):T {value} pure main():PureFn[Nat,Nat] {@identity}', /generic function references require a non-generic wrapper/],
    ['pure main():PureFn[Nat,Nat] {offset=1; pure (value:Nat):Nat => value+offset}', /unsupported typed closure/],
    ['pure main():PureFn[Str,Nat] {@len}', /module main has no binding len/],
    ['ordinary(value:Nat):Nat {value} pure main():PureFn[Nat,Nat] {@ordinary}', /return of main is Fn\[Nat,Nat\], expected PureFn\[Nat,Nat\]/],
    ['async work(value:Nat):Nat {value} main():Fn[Nat,Nat] {@work}', /return of main is AsyncFn\[Nat,Nat\], expected Fn\[Nat,Nat\]/],
    ['pure work(value:Nat):Nat {value} pure main():PureFn[Int,Int] {@work}', /return of main is PureFn\[Nat,Nat\], expected PureFn\[Int,Int\]/],
    ['pure work(value:Nat):Nat {value} pure main():Nat {function=@work; function.call("wrong")}', /argument 1 to call is Str, expected Nat/],
    ['pure main():Nat {function="work"; function.call(1)}', /unknown owned method Str.call/],
    ['pure main():PureFn[Nat,Nat] {"work"}', /return of main is Str, expected PureFn\[Nat,Nat\]/],
    ['pure work(value:Nat):Nat {value} pure main():[Nat] {[1].map(@work)}', /unsupported typed owned operation/],
  ]) {
    const input = path.join(root, 'invalid.panack'); fs.writeFileSync(input, invalid);
    assert.match(run('./panack-vm', ['run', writer, input], process.env, 4), diagnostic);
  }
  console.log('typed callables: named references, indirect calls, conversion, generic frames, suspension and rejection boundaries passed');
} finally { fs.rmSync(root, {recursive: true, force: true}); }
