const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer = path.resolve(process.argv[2]), harness = path.resolve(process.argv[3]);
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-guards-'));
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
  for (const body of ['Small(7)', 'if value<=10 {value} else {1}', '[1,2,3]']) {
    const input=path.join(root,'parity.panack');
    const array=body.startsWith('[');
    fs.writeFileSync(input, 'type Small = Nat where value => value<=10; pure proven(value:Nat):'+(array?'[Small]':'Small')+' {'+body+'} pure main():Bool {true}');
    const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:root};
    assert.equal(run('./panack-vm',['run',writer,'--ordinary-check',input],env),
      'ordinary:\nproven: deferred\nmain: checked\nexplained:\nproven: deferred\nmain: checked\n');
    assert.match(run('./panack-vm',['run',writer,'--project',input],env).trim(),/^(?:[0-9a-f]{2})+$/);
  }
  for (const body of ['Small(value)', 'if value<=10 {value} else {11}', '[1,11]', '[value]']) {
    const input=path.join(root,'parity.panack');
    fs.writeFileSync(input,'type Small = Nat where value => value<=10; pure bad(value:Nat):'+
      (body.startsWith('[')?'[Small]':'Small')+' {'+body+'} pure main():Bool {true}');
    const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:root};
    assert.equal(run('./panack-vm',['run',writer,'--ordinary-check',input],env),
      'ordinary:\nbad: deferred\nmain: checked\nexplained:\nbad: deferred\nmain: checked\n');
    assert.equal(run('./panack-vm',['run',writer,'--project',input],env,4),
      body==='Small(value)' ? 'unsupported typed checked function: bad\n' :
      'typed body checking failed: return of bad requires '+(body.startsWith('[')?'Array[parity.panack:Small]':'parity.panack:Small')+
      '. This value requires parity.panack:Small.\n');
  }
  compile(`record Answer {value:Nat}
type Port = Nat where value => value >= 1 && value <= 65535
type Positive = Int where value => value > 0
pure identity[T](value:T):T {value}
pure choose(value:Nat):Port {if value>=1 && value<=65535 {value} else {1}}
pure main():Answer {
  port:Port=8080
  constructed=Port(80)
  positive:Positive=7
  values:[Port]=[1,2,3]
  widened:Nat=values[2]
  mut updated:Port=4
  updated=5
  Answer(if identity(port)==8080 && constructed==80 && positive==7 && widened==3 &&
    choose(0)==1 && updated==5 {1} else {9})
}`);
  compile(`import stdlib/state as state
record Answer {value:Nat}
type Small = Nat where value => value <= 10
record Box[T] {value:T}
pure retain[T](value:T):PureFn[T] {():T => value}
pure transform(value:Small):Small {value}
main():Answer {
  small:Small=7
  box=Box(small)
  saved=retain(box)
  mapped=[small].map(@transform)
  cell=state.create(small)
  updated=state.update(cell,@transform)
  widened:Nat=saved.call().value
  Answer(if widened==7 && mapped[0]==7 && updated==7 {1} else {9})
}`);
  compile(`record Answer {value:Nat}
type Range = Int where value => value >= 1 && value <= 10 && (value < 3 || value > 7)
pure check(value:Int):Bool {
  match validate[Range](value) {
    Ok(valid)=>valid==2,
    Error(error)=>error.failures.len()==1 && error.failures[0].target_type==error.target_type
  }
}
pure main():Answer {
  first=validate[Range](2)
  failed=validate[Range](5)
  Answer(if check(2) && check(5) && match first {Ok(value)=>value==2,Error(e)=>false} &&
    match failed {Ok(v)=>false,Error(e)=>e.failures.len()==1} {1} else {9})
}`);
  compile(`import stdlib/validation::{ValidationConstraint.NumericPredicate}
record Answer {value:Nat}
type Impossible = Int where value => value > 10 && value < 0 && (value == 2 || value == 3)
type Negative = Int where value => 0 > value && !(value < -10)
main():Answer {
  errors=validate[Impossible](5)
  mut observed=0
  negative=validate[Negative](if true {observed+=1; -3} else {-4})
  Answer(if match errors {Ok(value)=>false,Error(error)=>error.failures.len()==3 &&
    error.failures[0].constraint==NumericPredicate("(value > 10)") &&
    error.failures[1].constraint==NumericPredicate("(value < 0)") &&
    error.failures[2].constraint==NumericPredicate("((value == 2) || (value == 3))")} && observed==1 &&
    match negative {Ok(value)=>value == -3,Error(error)=>false} {1} else {9})
}`);
  compile(`import project/library as library
record Answer {value:Nat}
pure main():Answer {value:library.Port=9; Answer(if library.read(value)==9 {1} else {9})}`,
    'answer', {'library.panack':'pub type Port = Nat where value => value >= 1 && value <= 10\npub pure read(value:Port):Nat {value}'});
  compile(`import stdlib/internal/worker/typed as workers
type Small = Nat where value => value >= 1 && value <= 10
record Batch[T] {items:[T], label:Str, optional:Option[T]}
record Endpoints[T] {one:WorkerEndpoint[T], many:[WorkerEndpoint[T]], optional:Option[WorkerEndpoint[T]]}
pure payload():Batch[Small] {
  items:[Small]=[3,5]
  optional:Option[Small]=Some(Small(8))
  Batch(items,"batch",optional)
}
pure wrap(endpoint:WorkerEndpoint[Batch[Small]]):Endpoints[Batch[Small]] {Endpoints(endpoint,[endpoint],Some(endpoint))}
async produce(endpoint:WorkerEndpoint[Batch[Small]],data:Batch[Small]):Result[Unit,Str] {await workers.send(endpoint,data)}
async consume(endpoint:WorkerEndpoint[Batch[Small]]):Bool {
  match await workers.receive(endpoint) {
    Ok(data)=>data.items[0]==3 && data.items[1]==5 && data.label=="batch" &&
      match data.optional {Some(value)=>value==8,None()=>false},
    Error(problem)=>false
  }
}
pure main():Bool {true}`, 'worker-composite');
  for (const [source,diagnostic] of [
    ['type Positive = Int where value => value > 0; pure main():Positive {-1}', /unsupported typed checked function: main/],
    ['type Positive = Int where value => value > 0; pure bad(value:Int):Positive {value} pure main():Bool {true}', /unsupported typed checked function: bad/],
    ['type Positive = Int where value => value > 0; pure bad(value:Int):Positive {Positive(value)} pure main():Bool {true}', /unsupported typed checked function: bad/],
    ['type Positive = Int where value => value > 0; pure bad(value:Int):Positive {if value>0 {value} else {0}} pure main():Bool {true}', /return of bad requires main:Positive/],
    ['type Port = Nat where value => value>=1 && value<=10; pure bad(value:Nat):Port {if value>=1 {value} else {1}} pure main():Bool {true}', /return of bad requires main:Port/],
    ['type Small = Nat where value => value<=10; record Box[T] {value:T} pure bad(value:Box[Small]):Box[Nat] {value} pure main():Bool {true}', /unsupported typed checked function: bad/],
    ['type Small = Nat where value => value<=10; pure bad(value:[Small]):[Nat] {value} pure main():Bool {true}', /unsupported typed checked function: bad/],
    ['type Odd = Nat where value => value % 2 == 1; pure main():Bool {true}', /unsupported typed (numeric guard|guard constant)/],
    ['type Label = Str where value => value.len() <= 10; pure main():Bool {true}', /unsupported typed guard base/],
    ['type Small = Dec where value => value < 10; pure main():Bool {true}', /unsupported typed guard base/],
  ]) {
    const input=path.join(root,'invalid.panack');fs.writeFileSync(input,source);
    assert.match(run('./panack-vm',['run',writer,input],process.env,4),diagnostic);
  }
  console.log('typed guards: scalar proofs, constructors, generic values, State and canonical validation passed');
} finally {fs.rmSync(root,{recursive:true,force:true});}
