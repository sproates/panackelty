const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer = path.resolve(process.argv[2]), harness = path.resolve(process.argv[3]);
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-closures-'));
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
record Box {value:Nat}
record Holder {function:PureFn[Nat,Nat], functions:[PureFn[Nat,Nat]]}
pure factory(offset:Nat):PureFn[Nat,Nat] {
  box=Box(3)
  values=[4,5]
  (argument:Nat):Nat => offset+box.value+values[0]+argument
}
pure main():Answer {
  zero=():Nat => 7
  plain=(value:Nat):Nat => value+1
  retained=factory(2)
  holder=Holder(retained,[retained])
  Answer(if zero.call()==7 && plain.call(1)==2 && holder.function.call(1)==10 &&
    holder.functions[0].call(2)==11 {1} else {9})
}`);
  compile(`record Answer {value:Nat}
pure retain[T](value:T):PureFn[PureFn[T]] {():PureFn[T] => ():T => value}
pure main():Answer {
  outer=retain([3,5])
  inner=outer.call()
  values=inner.call()
  Answer(if values[0]==3 && values[1]==5 {1} else {9})
}`);
  // Both parameters have lexical path [0,0], but belong to distinct owners.
  compile(`record Answer {value:Nat}
pure factory(a:Nat):PureFn[Nat,PureFn[Nat]] {
  (b:Nat):PureFn[Nat] => ():Nat => a+b
}
pure main():Answer {
  parent=factory(3)
  nested=parent.call(5)
  Answer(if nested.call()==8 {1} else {9})
}`);
  compile(`record Answer {value:Nat}
pure main():Answer {
  mut callbacks:[PureFn[Nat]]=[]
  for value in [1,2] {callbacks=callbacks.append(():Nat => value)}
  Answer(if callbacks[0].call()==1 && callbacks[1].call()==2 {1} else {9})
}`);
  compile(`record Answer {value:Nat}
record Tag[T] {value:Nat}
pure phantom[T]():PureFn[Tag[T]] {():Tag[T] => {result:Tag[T]={value:7}; result}}
pure main():Answer {
  number=phantom[Nat]()
  text=phantom[Str]()
  Answer(if number.call().value==7 && text.call().value==7 {1} else {9})
}`);
  compile(`record Answer {value:Nat}
pure factory(values:[Nat]):PureFn[Nat] {():Nat => values[0]}
main():Answer {
  mut values=[3,5]
  snapshot=values
  function:Fn[Nat]=factory(snapshot)
  values=[9,10]
  Answer(if function.call()==3 && values[0]==9 {1} else {9})
}`);
  compile(`record Answer {value:Nat}
pure increment(value:Nat):Nat {value+1}
pure factory[T](function:PureFn[T,T],value:T):PureFn[T] {():T => function.call(value)}
pure forward[T](function:PureFn[T]):PureFn[T] {():T => function.call()}
main():Answer {
  captured=factory(@increment,4)
  weakened:Fn[Nat]=forward(captured)
  Answer(if weakened.call()==5 {1} else {9})
}`);
  const imported=compile(`import project/library as library
record Answer {value:Nat}
pure main():Answer {function=library.factory(3); Answer(function.call(4))}`,
    'answer', {'library.panack': `pub pure factory(value:Nat):PureFn[Nat,Nat] {
  (other:Nat):Nat => if helper(value+other)==7 {1} else {9}
}
pure helper(value:Nat):Nat {value}
pub pure unused():Nat {9}`});
  assert.equal(imported.readUInt16BE(11),4,'main, factory, lifted closure and closure-only helper are reached');
  compile(`import stdlib/internal/worker/async as workers
record Endpoints {one:WorkerEndpoint, many:[WorkerEndpoint], optional:Option[WorkerEndpoint]}
pure wrap(endpoint:WorkerEndpoint):Endpoints {Endpoints(endpoint,[endpoint],Some(endpoint))}
pure sender(data:Bytes):AsyncFn[WorkerEndpoint,Result[Unit,Str]] {
  async (endpoint:WorkerEndpoint):Result[Unit,Str] => await workers.send(endpoint,data)
}
pure receiver(length:Nat):AsyncFn[WorkerEndpoint,Bool] {
  async (endpoint:WorkerEndpoint):Bool => {
    match await workers.receive(endpoint) {Ok(data)=>data.length()==length,Error(problem)=>false}
  }
}
async produce(endpoint:WorkerEndpoint,data:Bytes):Result[Unit,Str] {
  function=sender(data)
  await function.call(endpoint)
}
async consume(endpoint:WorkerEndpoint):Bool {
  function=receiver(5)
  await function.call(endpoint)
}
pure main():Bool {true}`, 'worker-source');
  for (const [invalid, diagnostic] of [
    ['pure main():PureFn[Nat] {mut value=1; ():Nat => value}', /cannot capture mutable binding value/],
    ['pure bad(endpoint:WorkerEndpoint):PureFn[WorkerEndpoint] {():WorkerEndpoint => endpoint}', /cannot capture endpoint.*contains a native resource/],
    ['pure main():[Nat] {[1].map((value:Nat):Nat => value+1)}', /unsupported typed owned operation/],
    ['pure main():PureFn[Str] {():Nat => 1}', /expected PureFn\[Str\]|anonymous function result is Nat, expected Str/],
  ]) {
    const input=path.join(root,'invalid.panack');fs.writeFileSync(input,invalid);
    assert.match(run('./panack-vm',['run',writer,input],process.env,4),diagnostic);
  }
  console.log('typed closures: captured values, generic environments, nested retention, source-free calls and suspension passed');
} finally {fs.rmSync(root,{recursive:true,force:true});}
