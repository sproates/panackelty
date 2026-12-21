const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer = path.resolve(process.argv[2]), harness = path.resolve(process.argv[3]);
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-state-'));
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
  compile(`import stdlib/state as state
record Answer {value:Nat}
record Box[T] {value:T}
reader[T](cell:State[T]):Fn[T] {():T => state.read(cell)}
pure transform(offset:Nat):PureFn[Box[Nat],Box[Nat]] {
  (value:Box[Nat]):Box[Nat] => Box(value.value+offset)
}
main():Answer {
  cell=state.create(Box(1))
  alias=cell
  read=reader(cell)
  updated=state.update(alias,transform(2))
  snapshot:Box[Int]=state.read(cell)
  later=state.update(cell,transform(4))
  current=read.call()
  other=state.create(Box(7))
  Answer(if updated.value==3 && snapshot.value==3 && later.value==7 && current.value==7 &&
    cell==alias && cell!=other {1} else {9})
}`);
  compile(`import stdlib/state as state
record Answer {value:Nat}
record Holder[T] {cell:State[Nat], count:T}
pure widen(value:Holder[Nat]):Holder[Int] {value}
pure increment(value:Nat):Nat {value+1}
main():Answer {
  cell=state.create(2)
  original=Holder(cell,3)
  wider=widen(original)
  joined=if true {original} else {wider}
  values=[original,wider]
  updated=state.update(joined.cell,@increment)
  Answer(if updated==3 && state.read(values[1].cell)==3 && wider.count==3 {1} else {9})
}`);
  compile(`import stdlib/state as state
record Answer {value:Nat}
record Chain[T] {cell:State[Nat], next:Option[Chain[T]], count:T}
pure widen(value:Chain[Nat]):Chain[Int] {value}
pure increment(value:Nat):Nat {value+1}
main():Answer {
  cell=state.create(2)
  tail:Chain[Nat]=Chain(cell,None(),4)
  head:Chain[Nat]=Chain(cell,Some(tail),3)
  wider=widen(head)
  updated=state.update(wider.cell,@increment)
  nested=match wider.next {Some(value)=>value.cell==cell && value.count==4,None()=>false}
  Answer(if updated==3 && state.read(cell)==3 && wider.cell==cell && wider.count==3 && nested {1} else {9})
}`);
  compile(`import stdlib/state/async as state
record Box[T] {value:T}
pure reader[T](cell:State[T]):AsyncFn[T] {async ():T => await state.read(cell)}
pure transform(offset:Nat):PureFn[Box[Nat],Box[Nat]] {
  (value:Box[Nat]):Box[Nat] => Box(value.value+offset)
}
async entry():Box[Nat] {
  cell=await state.create(Box(5))
  function=reader(cell)
  updated=await state.update(cell,transform(2))
  await function.call()
}
pure main():Bool {true}`, 'async-generic');
  const holder='record Holder[T] {cell:State[T]} ';
  for (const source of [
    'pure bad(value:State[Nat]):State[Int] {value}',
    'pure bad(value:State[Nat]):Bool {alias:State[Int]=value; true}',
    'pure identity[T](cell:State[T]):State[T] {cell} pure bad(value:State[Nat]):State[Int] {identity[Int](value)}',
    'pure bad(a:State[Nat],b:State[Int]):Bool {joined=if true {a} else {b}; true}',
    'pure bad(a:State[Nat],b:State[Int]):Bool {joined=[a,b]; true}',
    holder+'pure bad(value:Holder[Nat]):Holder[Int] {value}',
    holder+'pure bad(a:Holder[Nat],b:Holder[Int]):Bool {joined=if true {a} else {b}; true}',
    holder+'pure bad(a:Holder[Nat],b:Holder[Int]):Bool {joined=[a,b]; true}',
    'record Switch[A,B] {next:Option[Switch[B,A]], cell:State[A]} pure bad(value:Switch[Nat,Nat]):Switch[Nat,Int] {value}',
    'enum Chain[T] {End(),Next(Chain[State[T]])} pure bad(value:Chain[Nat]):Chain[Int] {value}',
  ]) {
    const input=path.join(root,'invalid.panack');fs.writeFileSync(input,source+' pure main():Bool {true}');
    assert.match(run('./panack-vm',['run',writer,input],process.env,4),/typed State payload types are invariant/);
  }
  for (const [source,diagnostic] of [
    ['import stdlib/state as state\npure wrong(value:Int):Int {value} bad(cell:State[Nat]):Int {state.update(cell,@wrong)} pure main():Bool {true}', /typed State payload types are invariant/],
    ['import stdlib/state as state\nwrong(value:Nat):Nat {value} bad(cell:State[Nat]):Nat {state.update(cell,@wrong)} pure main():Bool {true}', /argument 2 to update is Fn\[Nat,Nat\], expected PureFn\[Nat,Nat\]/],
  ]) {
    const dir=path.join(root,String(sequence++));fs.mkdirSync(dir);
    const input=path.join(dir,'main.panack');fs.writeFileSync(input,source);
    const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
    assert.match(run('./panack-vm',['run',writer,'--project',input],env,4),diagnostic);
  }
  console.log('typed State: canonical sync/async operations, captured aliases, snapshots and payload invariance passed');
} finally {fs.rmSync(root,{recursive:true,force:true});}
