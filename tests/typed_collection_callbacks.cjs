const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer = path.resolve(process.argv[2]), harness = path.resolve(process.argv[3]);
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-collection-callbacks-'));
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
  if (process.argv[4] && (mode === 'answer' || mode === 'collection-callbacks')) {
    assert.match(run(path.resolve(process.argv[4]), [mode === 'collection-callbacks' ? 'typed-collection-artifact' : 'typed-artifact', artifact]), /allocation failures: ok/);
  }
  return wire;
}
try {
  compile(`record Answer {value:Nat}
pure increment(value:Nat):Nat {value+1}
pure add(total:Nat,value:Nat):Nat {total+value}
pure main():Answer {
  mapped=[1,2,3].map(@increment)
  total=mapped.reduce(0,@add)
  Answer(if mapped[0]==2 && mapped[2]==4 && total==9 {1} else {9})
}`, 'collection-callbacks');
  compile(`record Answer {value:Nat}
record Box[T] {value:T}
pure mapper[T](saved:T):PureFn[T,T] {(value:T):T => saved}
pure reducer[T](saved:T):PureFn[T,T,T] {(acc:T,value:T):T => saved}
pure map_values[T,R](values:[T],function:PureFn[T,R]):[R] {values.map(function)}
pure fold_values[T,R](values:[T],seed:R,function:PureFn[R,T,R]):R {values.reduce(seed,function)}
pure main():Answer {
  function=mapper(Box(7))
  mapped=map_values([Box(1),Box(2)],function)
  reduced=fold_values(mapped,Box(0),reducer(Box(8)))
  Answer(if mapped[0].value==7 && mapped[1].value==7 && reduced.value==8 {1} else {9})
}`, 'collection-callbacks');
  compile(`record Answer {value:Nat}
record Box[T] {value:T}
pure mapped(value:Box[Int]):Box[Int] {Box(value.value+1)}
pure reduced(acc:Box[Int],value:Box[Int]):Box[Nat] {Box(7)}
pure main():Answer {
  values=[Box(1),Box(2)].map(@mapped)
  seed:Box[Int]=Box(0)
  result=[Box(3)].reduce(seed,@reduced)
  Answer(if values[0].value==2 && values[1].value==3 && result.value==7 {1} else {9})
}`);
  compile(`record Answer {value:Nat}
record Box[T] {value:T}
pure mapped(value:Nat):Box[Nat] {Box(value)}
pure reduced(acc:Box[Nat],value:Nat):Box[Nat] {Box(acc.value+value)}
pure empty():[Nat] {[]}
pure main():Answer {
  mapped_values=empty().map(@mapped)
  reduced_value=empty().reduce(Box(4),@reduced)
  Answer(if mapped_values.len()==0 && reduced_value.value==4 {1} else {9})
}`);
  compile(`record Answer {value:Nat}
pure identity(value:Nat):Nat {value}
pure add(acc:Nat,value:Nat):Nat {acc+value}
pure empty():[Nat] {[]}
main():Answer {
  mut order=0
  mapped=(if true {order=order*10+1; empty()} else {[9]}).map(
    if true {order=order*10+2; @identity} else {@identity})
  map_order=order
  order=0
  reduced=(if true {order=order*10+1; empty()} else {[9]}).reduce(
    if true {order=order*10+2; 7} else {9},
    if true {order=order*10+3; @add} else {@add})
  Answer(if map_order==12 && order==123 && mapped.len()==0 && reduced==7 {1} else {9})
}`);
  compile(`record Answer {value:Nat}
pure main():Answer {
  offset=2
  values=[1,2].map((value:Nat):Nat => [value].map((inner:Nat):Nat => inner+offset)[0])
  result=values.reduce(0,(acc:Nat,value:Nat):Nat => acc+value)
  Answer(if result==7 {1} else {9})
}`);
  compile(`record Answer {value:Nat}
pure main():Answer {
  values=[[1],[2]].map((items:[Nat]):Nat => items[0]+1).map((value:Nat):Nat => value+2)
  Answer(if values[0]==4 && values[1]==5 {1} else {9})
}`);
  compile(`record Answer {value:Nat}
pure identity(value:Nat):Nat {value}
pure add(acc:Nat,value:Nat):Nat {acc+value}
pure returned():Nat {9+[1].map(if true {return 1} else {@identity}).len()}
pure looped():Nat {
  mut total=0
  for value in [1,2] {
    total += [value].map(if value==1 {continue} else {@identity})[0]
  }
  for value in [1,2] {
    total += [value].reduce(if value==2 {break} else {0},@add)
  }
  total
}
main():Answer {
  mut values=[1,2]
  retained=values.map(if true {values=[9]; @identity} else {@identity})
  Answer(if returned()==1 && looped()==3 && retained[1]==2 && values[0]==9 {1} else {9})
}`);
  for (const [invalid,diagnostic] of [
    // Callback input types do not currently resolve a bare empty receiver's hole.
    ['pure mapped(value:Nat):Nat {value} pure main():[Nat] {[].map(@mapped)}', /unsupported typed checked function: main/],
    ['record Box {value:Nat} pure reduced(acc:Box,value:Nat):Box {acc} pure main():Box {[].reduce(Box(4),@reduced)}', /unsupported typed checked function: main/],
    ['work(value:Nat):Nat {value} main():[Nat] {[1].map(@work)}', /array_map requires a pure callable/],
    ['pure work(value:Nat):Nat {value} main():[Nat] {function:Fn[Nat,Nat]=@work; [1].map(function)}', /array_map requires a pure callable/],
    ['async work(value:Nat):Nat {value} main():[Nat] {[1].map(@work)}', /array_map requires a pure callable/],
    ['pure work(value:Str):Str {value} pure main():[Str] {[1].map(@work)}', /array_map callback is Nat, expected Str/],
    ['pure work(acc:Nat,value:Nat):Str {"bad"} pure main():Nat {[1].reduce(0,@work)}', /reduce callback result is Str, expected Nat/],
    ['record Left {value:Nat} record Right {value:Nat} pure work(value:Nat):Left {Left(value)} pure main():[Right] {[1].map(@work)}', /return of main is Array\[main:Left\], expected Array\[main:Right\]/],
    ['pure work(acc:Nat,value:Str):Nat {acc} pure main():Nat {[1].reduce(0,@work)}', /reduce callback is Nat, expected Str/],
    ['pure main():[Nat] {[1].map("work")}', /array_map requires a callable/],
  ]) {
    const input=path.join(root,'invalid.panack');fs.writeFileSync(input,invalid);
    assert.match(run('./panack-vm',['run',writer,input],process.env,4),diagnostic);
  }
  console.log('typed collection callbacks: map/reduce, retained generics, conversions, empty results and evaluation order passed');
} finally {fs.rmSync(root,{recursive:true,force:true});}
