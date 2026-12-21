const compileDirect = require('./compile_direct.cjs');
const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer = path.resolve(process.argv[2]), harness = path.resolve(process.argv[3]);
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-arithmetic-guards-'));
let sequence = 0;
function run(command, args, env = process.env, status = 0) {
  const result = spawnSync(command, args, {encoding: 'utf8', timeout: 90000, env});
  assert.ifError(result.error);
  assert.equal(result.status, status, result.stdout + result.stderr);
  return result.stdout;
}
function compile(source, mode = 'answer', modules = {}, parity = false) {
  const dir = path.join(root, String(sequence++)); fs.mkdirSync(dir);
  fs.writeFileSync(path.join(dir, 'main.panack'), source);
  for (const [name, text] of Object.entries(modules)) fs.writeFileSync(path.join(dir, name), text);
  const env = {...process.env, PANACKELTY_STDLIB_PATH: path.resolve('src/stdlib'), PANACKELTY_BOOTSTRAP_ROOT: dir};
  if (parity) {
    const baseline=path.join(dir,'ordinary.bc'), ordinary=path.join(dir,'ordinary-main.panack');
    fs.writeFileSync(ordinary,source.replace('main():Answer','check_equality():Answer')+
      '\nmain():Void {print(if check_equality().value==1 {"arithmetic equality parity passed"} else {"arithmetic equality parity failed"})}');
    compileDirect(ordinary, baseline, env);
    assert.equal(run('./panack-vm',['run',baseline]),'arithmetic equality parity passed\n');
  }
  const hex = run('./panack-vm', ['run', writer, '--project', path.join(dir, 'main.panack')], env).trim();
  assert.match(hex, /^(?:[0-9a-f]{2})+$/);
  const artifact = path.join(root, 'saved.bc'), wire = Buffer.from(hex, 'hex');
  assert.equal(wire.readUInt16BE(9), 10);
  fs.writeFileSync(artifact, wire); fs.rmSync(dir, {recursive: true});
  run('./panack-vm', ['check', artifact]);
  const output=run('./panack-vm', ['run', artifact]);
  if (parity) assert.equal(output,''); // The native harness checks the typed Answer(1).
  run(harness, [artifact, mode]);
  if (process.argv[4] && mode === 'answer') {
    assert.match(run(path.resolve(process.argv[4]), ['typed-artifact', artifact]), /allocation failures: ok/);
  }
  return wire;
}
try {
  compile(`record Answer {value:Nat}
type Even = Nat where value=>value%2==0
type Affine = Int where value=>value*3+2<=20
type Square = Int where value=>-value+5>=2 && value*value<100
type Fraction = Nat where value=>value/3+value/6==value/2
type Remainder = Int where value=>value%2 == -(-1)
type MixedRemainder = Int where value=>value%2==1
type Difference = Int where value=>value-(-3)>=0
type Boolean = Nat where value=>(value%2==0)==true && (true!=false)
pure main():Answer {
  Answer(if match validate[Even](4) {Ok(v)=>v==4,Error(e)=>false} &&
    match validate[Even](3) {Ok(v)=>false,Error(e)=>e.failures.len()==1} &&
    match validate[Affine](-2) {Ok(v)=>v == -2,Error(e)=>false} &&
    match validate[Affine](7) {Ok(v)=>false,Error(e)=>true} &&
    match validate[Square](-3) {Ok(v)=>v == -3,Error(e)=>false} &&
    match validate[Square](-11) {Ok(v)=>false,Error(e)=>true} &&
    match validate[Fraction](5) {Ok(v)=>v==5,Error(e)=>false} &&
    match validate[Remainder](-3) {Ok(v)=>v == -3,Error(e)=>false} &&
    match validate[MixedRemainder](-3) {Ok(v)=>false,Error(e)=>true} &&
    match validate[Difference](-2) {Ok(v)=>v == -2,Error(e)=>false} &&
    match validate[Boolean](4) {Ok(v)=>v==4,Error(e)=>false} {1} else {9})
}`);
  compile(`import stdlib/validation::{ValidationConstraint.NumericPredicate,ValidationFacts.PredicateNotSatisfied}
record Answer {value:Nat}
type Selected = Nat where value=>value%2==1 && value*2+1<10 && (value/2>1 || value==0)
type Skip = Int where value=>value==0 || value-1==3
type NotEven = Nat where value=>!(value%2==0)
main():Answer {
  mut visits=0
  success=validate[Selected](if true {visits+=1; 3} else {5})
  failed=validate[Selected](6)
  alternative=validate[Selected](2)
  Answer(if visits==1 && match success {Ok(v)=>v==3,Error(e)=>false} &&
    match failed {Ok(v)=>false,Error(e)=>e.failures.len()==2 &&
      e.failures[0].constraint==NumericPredicate("((value % 2) == 1)") &&
      e.failures[1].constraint==NumericPredicate("(((value * 2) + 1) < 10)") &&
      e.failures[0].facts==PredicateNotSatisfied() && e.failures[0].target_type==e.target_type} &&
    match alternative {Ok(v)=>false,Error(e)=>e.failures.len()==2 &&
      e.failures[1].constraint==NumericPredicate("(((value / 2) > 1) || (value == 0))")} &&
    match validate[Skip](0) {Ok(v)=>v==0,Error(e)=>false} &&
    match validate[Skip](4) {Ok(v)=>v==4,Error(e)=>false} &&
    match validate[Skip](5) {Ok(v)=>false,Error(e)=>true} &&
    match validate[NotEven](3) {Ok(v)=>v==3,Error(e)=>false} {1} else {9})
}`);
  compile(`import stdlib/state as state
record Answer {value:Nat}
type Odd = Nat where value=>value%2==1
record Box[T] {value:T}
pure saved[T](value:T):PureFn[T] {():T=>value}
pure unchanged(value:Odd):Odd {value}
pure grow(value:Box[Odd]):Box[Odd] {
  match validate[Odd](value.value+2) {Ok(next)=>Box(next),Error(problem)=>value}
}
main():Answer {
  match validate[Odd](3) {
    Error(problem)=>Answer(9),
    Ok(checked)=>{
      callback=saved(checked)
      values=[callback.call(),checked].map(@unchanged)
      cell=state.create(Box(values[0]))
      old=state.read(cell)
      changed=state.update(cell,@grow)
      Answer(if old.value==3 && changed.value==5 && state.read(cell).value==5 {1} else {9})
    }
  }
}`);
  compile(`import stdlib/state/async as state
record Box[T] {value:T}
type Odd = Nat where value=>value==3 || value%2==1
pure grow(value:Odd):Odd {match validate[Odd](value+4) {Ok(next)=>next,Error(problem)=>value}}
async entry():Box[Nat] {
  initial:Odd=3
  cell=await state.create(initial)
  updated=await state.update(cell,@grow)
  plain:Nat=updated
  Box(plain)
}
pure main():Bool {true}`, 'async-generic');
  compile(`import stdlib/internal/worker/typed as workers
type Odd = Nat where value=>value==3 || value%2==1
record Batch[T] {items:[T],optional:Option[T]}
record Endpoints[T] {one:WorkerEndpoint[T],many:[WorkerEndpoint[T]],optional:Option[WorkerEndpoint[T]]}
pure payload():Batch[Odd] {
  first:Odd=3
  next=match validate[Odd](5) {Ok(value)=>value,Error(problem)=>first}
  Batch([first,next],Some(next))
}
pure wrap(endpoint:WorkerEndpoint[Batch[Odd]]):Endpoints[Batch[Odd]] {Endpoints(endpoint,[endpoint],Some(endpoint))}
async produce(endpoint:WorkerEndpoint[Batch[Odd]],data:Batch[Odd]):Result[Unit,Str] {await workers.send(endpoint,data)}
async consume(endpoint:WorkerEndpoint[Batch[Odd]]):Bool {
  match await workers.receive(endpoint) {
    Ok(data)=>data.items[0]==3 && data.items[1]==5 && match data.optional {Some(value)=>value==5,None()=>false},
    Error(problem)=>false
  }
}
pure main():Bool {true}`, 'worker-composite');
  compile(`import project/library as library
record Answer {value:Nat}
pure main():Answer {match validate[library.Small](4) {Ok(value)=>Answer(if library.read(value)==4 {1} else {9}),Error(e)=>Answer(9)}}`,
    'answer',{'library.panack':'pub type Small = Nat where value=>value*2+1<=9\npub pure read(value:Small):Nat {value}'});
  compile(`record Answer {value:Nat}
type Direct = Int where value=>value==7
type Arithmetic = Int where value=>value+0==7
type Unequal = Int where value=>value!=7
type Zero = Int where value=>value == -0
type Rational = Int where value=>value/1==7
main():Answer {
  actual=-(-7)
  widened:Int=7
  zero=-0
  passed=actual!=7 && actual+0!=7 && actual/1==7 && zero!=0 &&
    match validate[Direct](actual) {Ok(v)=>false,Error(e)=>true} &&
    match validate[Arithmetic](actual) {Ok(v)=>false,Error(e)=>true} &&
    match validate[Unequal](actual) {Ok(v)=>v==actual,Error(e)=>false} &&
    match validate[Direct](widened) {Ok(v)=>v==7,Error(e)=>false} &&
    match validate[Zero](zero) {Ok(v)=>v==zero,Error(e)=>false} &&
    match validate[Zero](0) {Ok(v)=>false,Error(e)=>true} &&
    match validate[Rational](actual) {Ok(v)=>v==actual,Error(e)=>false}
  Answer(if passed {1} else {9})
}`, 'answer', {}, true);
  for (const [source,diagnostic] of [
    ['type Odd = Nat where value=>value%2==1; pure main():Odd {3}', /expected .*Odd|unsupported typed checked function: main/],
    ['type Odd = Nat where value=>value%2==1; pure bad(value:Nat):Odd {Odd(value)} pure main():Bool {true}', /requires .*Odd|unsupported typed checked function: bad/],
    ['type Unsafe = Nat where value=>value-1>=0; pure main():Bool {true}', /typed guard checking failed: Nat subtraction may underflow/],
    ['type Wrong = Nat where value=>value+true>0; pure main():Bool {true}', /typed guard checking failed: operator \+ does not accept/],
    ['type RationalBase = Rat where value=>value<1; pure main():Bool {true}', /unsupported guarded type base Rat/],
    ['type Dynamic = Nat where value=>value/(value+1)>0; pure main():Bool {true}', /typed arithmetic guard requires a positive literal divisor/],
    ['type Zero = Nat where value=>value/0>0; pure main():Bool {true}', /positive literal divisor|division by zero/],
    ['type NonLiteral = Nat where value=>value%(1+1)==0; pure main():Bool {true}', /typed arithmetic guard requires a positive literal divisor/],
  ]) {
    const input=path.join(root,'invalid.panack');fs.writeFileSync(input,source);
    assert.match(run('./panack-vm',['run',writer,input],process.env,4),diagnostic);
  }
  for (const unsafe of [false,true]) {
    const source=unsafe ? 'type Unsafe = Nat where value=>value-1>=0; pure main():Bool {true}' :
      'type Odd = Nat where value=>value%2==1; pure main():Bool {match validate[Odd](3) {Ok(value)=>value==3,Error(error)=>false}}';
    const input=path.join(root,'parity.panack');fs.writeFileSync(input,source);
    const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:root};
    assert.equal(run('./panack-vm',['run',writer,'--ordinary-check',input],env),
      (unsafe?'guard diagnostic: Nat subtraction may underflow; prove the left side is large enough or use Int\n':'')+
      'ordinary:\nmain: checked\nexplained:\nmain: checked\n');
  }
  for (const [nodes,additions,negative] of [[64,30,true],[65,31,false]]) {
    const sum='value'+'+1'.repeat(additions), expression=(negative?'-( '+sum+' )':sum)+'<0';
    const source='record Answer {value:Nat} type Bounded = Nat where value=>'+expression+'; '+
      (nodes===64?'pure main():Answer {match validate[Bounded](0) {Ok(value)=>Answer(1),Error(error)=>Answer(9)}}':'pure main():Answer {Answer(1)}');
    if (nodes===64) compile(source);
    else {
      const input=path.join(root,'limit.panack');fs.writeFileSync(input,source);
      assert.equal(run('./panack-vm',['run',writer,input],process.env,4),'typed guard node limit\n');
    }
  }
  {
    const input=path.join(root,'proof.panack'), baseline=path.join(root,'proof-direct.bc'), typed=path.join(root,'proof-v10.bc');
    const source='type Direct = Int where value=>value==7; main():Void {actual=-(-7); if actual>=7 && actual<=7 {'+
      'value:Direct=actual; print(if value==7 {"guard equality true"} else {"guard equality false"})}}';
    const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:root};
    // Distinguish ordinary mixed-number equality from admission to the guarded type.
    const equality=path.join(root,'equality.bc');
    fs.writeFileSync(input,'main():Void {actual=-(-7); print(actual==7)}');
    compileDirect(input, equality, env);
    assert.equal(run('./panack-vm',['run',equality]),'false\n');
    fs.writeFileSync(input,source);
    compileDirect(input, baseline, env);
    const direct=spawnSync('./panack-vm',['run',baseline],{encoding:'utf8',timeout:90000});
    assert.ifError(direct.error);
    assert.equal(direct.status,1);
    assert.match(direct.stderr,/VM trap: invalid typed conversion/);
    assert.equal(direct.stdout,'');
    fs.writeFileSync(input,'type Direct = Int where value=>value==7; main():Bool {actual=-(-7); '+
      'if actual>=7 && actual<=7 {value:Direct=actual; value==7} else {false}}');
    const hex=run('./panack-vm',['run',writer,'--project',input],env).trim();
    fs.writeFileSync(typed,Buffer.from(hex,'hex'));fs.rmSync(input);
    run('./panack-vm',['check',typed]);
    const rejected=spawnSync('./panack-vm',['run',typed],{encoding:'utf8',timeout:90000});
    assert.ifError(rejected.error);assert.notEqual(rejected.status,0);
    assert.match(rejected.stdout+rejected.stderr,/VM trap: invalid typed conversion/);
    assert.doesNotMatch(rejected.stdout,/guard equality/);
  }
  console.log('typed arithmetic guards: exact terms, canonical validation, State, callbacks and worker transport passed');
} finally {fs.rmSync(root,{recursive:true,force:true});}
