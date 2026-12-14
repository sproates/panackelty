const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer = path.resolve(process.argv[2]), harness = path.resolve(process.argv[3]);
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-decimal-guards-'));
let sequence = 0;
function run(command, args, env = process.env, status = 0) {
  const result = spawnSync(command, args, {encoding: 'utf8', timeout: 90000, env});
  assert.ifError(result.error);
  assert.equal(result.status, status, result.stdout + result.stderr);
  return result.stdout;
}
function compile(source, mode = 'answer', modules = {}, parity = true) {
  const dir = path.join(root, String(sequence++)); fs.mkdirSync(dir);
  fs.writeFileSync(path.join(dir, 'main.panack'), source);
  for (const [name, text] of Object.entries(modules)) fs.writeFileSync(path.join(dir, name), text);
  const env = {...process.env, PANACKELTY_STDLIB_PATH: path.resolve('src/stdlib'), PANACKELTY_BOOTSTRAP_ROOT: dir};
  if (parity) {
    const baseline=path.join(dir,'ordinary.bc'), ordinary=path.join(dir,'ordinary-main.panack');
    fs.writeFileSync(ordinary,source.replace('main():Answer','check_equality():Answer')+
      '\nmain():Void {print(if check_equality().value==1 {"decimal guard parity passed"} else {"decimal guard parity failed"})}');
    run('./panack-vm',['run',path.resolve('bootstrap/compiler-v10.bc'),'compile',ordinary,'-o',baseline],env);
    assert.equal(run('./panack-vm',['run',baseline]),'decimal guard parity passed\n');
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
type Price=Dec where value=>value>=0.00 && value<=10.000
type Shift=Dec where value=>value*2.00+0.50<5.00 && -value<=0.0
type Difference=Dec where value=>value-3.00<0.0
type Zero=Dec where value=>value==0.0
type SameScale=Dec where value=>value==001.2300
type DecimalSide=Nat where value=>value>0 && 1.20+0.30==1.500 && -0.00==0.0 && -(-0.00)==0.000 && 1.0==1.00
type Skip=Dec where value=>value==0.0 || (value*value<4.0 && !(value==1.50))
pure main():Answer {
 Answer(if match validate[Price](1.2300) {Ok(value)=>{plain:Dec=value;plain==1.23 && "\${plain}"=="1.2300"},Error(problem)=>false} &&
  match validate[Price](-0.00) {Ok(value)=>{plain:Dec=value;plain==0.0 && "\${plain}"=="0.00"},Error(problem)=>false} &&
  match validate[Price](10.001) {Ok(value)=>false,Error(problem)=>problem.failures.len()==1} &&
  match validate[Shift](2.00) {Ok(value)=>{plain:Dec=value;plain==2.0},Error(problem)=>false} &&
  match validate[Difference](1.00) {Ok(value)=>true,Error(problem)=>false} &&
  match validate[Zero](-0.00) {Ok(value)=>{plain:Dec=value;plain==0.00},Error(problem)=>false} &&
  match validate[SameScale](1.23) {Ok(value)=>true,Error(problem)=>false} &&
  match validate[DecimalSide](1) {Ok(value)=>true,Error(problem)=>false} &&
  match validate[Price](if true {1.00} else {1.0/3.0}) {Ok(value)=>true,Error(problem)=>false} &&
  match validate[Skip](0.00) {Ok(value)=>true,Error(problem)=>false} &&
  match validate[Skip](1.50) {Ok(value)=>false,Error(problem)=>true} {1} else {9})
}`);
 compile(`import stdlib/validation::{ValidationConstraint.NumericPredicate,ValidationFacts.PredicateNotSatisfied}
record Answer {value:Nat}
type Selected=Dec where value=>value>=1.00 && value*2.0<=4.00 && (value==1.25 || value==1.50)
main():Answer {
 mut count=0
 result=validate[Selected](if true {count+=1; 3.00} else {1.25})
 Answer(if count==1 && match result {Ok(value)=>false,Error(problem)=>problem.failures.len()==2 &&
  problem.failures[0].constraint==NumericPredicate("((value * 2.0) <= 4.00)") &&
  problem.failures[1].constraint==NumericPredicate("((value == 1.25) || (value == 1.50))") &&
  problem.failures[0].facts==PredicateNotSatisfied()} {1} else {9})
}`);
 compile(`import stdlib/state as state
record Answer {value:Nat}
record Box[T] {value:T}
type Price=Dec where value=>value>=0.00 && value<=10.00
pure saved[T](value:T):PureFn[T] {pure ():T=>value}
pure unchanged(value:Price):Price {value}
pure grow(value:Box[Price]):Box[Price] {plain:Dec=value.value;match validate[Price](plain+1.00) {Ok(next)=>Box(next),Error(problem)=>value}}
main():Answer {
 match validate[Price](1.2300) {
  Error(problem)=>Answer(9),Ok(value)=>{
   callback=saved(value)
   array=[callback.call(),value].map(@unchanged)
   cell=state.create(Box(array[0]))
   snapshot=state.read(cell)
   next=state.update(cell,@grow)
   plain:Dec=next.value
   old:Dec=snapshot.value
   current:Dec=state.read(cell).value
   Answer(if old==1.23 && plain==2.2300 && current==2.23 {1} else {9})
  }
 }
}`);
 const maximum='1'.repeat(255)+'.0';
 compile(`record Answer {value:Nat}
type Exact=Dec where value=>value==${maximum}
pure main():Answer {Answer(if match validate[Exact](${maximum}) {Ok(value)=>true,Error(problem)=>false} {1} else {9})}`);
 // Decimal syntax keeps a fractional part; the wire limit counts both sides of the point.
 const tooLarge='1'.repeat(256)+'.0';
 {
  const dir=path.join(root,'limit-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');
  fs.writeFileSync(input,`type Exact=Dec where value=>value==${tooLarge}
pure main():Bool {true}`);
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
  assert.match(run('./panack-vm',['run',writer,'--project',input],env,4),/typed guard decimal constant limit/);
 }
 for(const body of ['checked:Price=2.00;checked','Price(2.00)','if value>=1.0 {value} else {2.00}']) {
  const dir=path.join(root,'proof-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');
  fs.writeFileSync(input,'type Price=Dec where value=>value>=1.0\npure bad(value:Dec):Price {'+body+'}\npure main():Bool {true}');
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
  assert.match(run('./panack-vm',['run',writer,'--project',input],env,4),/checked|deferred|proof/);
  const ordinary=spawnSync('./panack-vm',['run','bootstrap/compiler-v10.bc','compile',input,'-o',path.join(dir,'ordinary.bc')],{env,encoding:'utf8'});
  assert.equal(ordinary.status,1);assert.match(ordinary.stdout+ordinary.stderr,/not completely checked for identity emission.*deferred/);
 }
 {
  const dir=path.join(root,'trap-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');
  fs.writeFileSync(input,'type Price=Dec where value=>value>=0.0\npure main():Bool {match validate[Price](1.0/3.0) {Ok(value)=>true,Error(problem)=>false}}');
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
  const ordinary=path.join(dir,'ordinary.bc');run('./panack-vm',['run','bootstrap/compiler-v10.bc','compile',input,'-o',ordinary],env);
  const typed=path.join(dir,'typed.bc');fs.writeFileSync(typed,Buffer.from(run('./panack-vm',['run',writer,'--project',input],env).trim(),'hex'));
  for(const artifact of [ordinary,typed]) {
   const result=spawnSync('./panack-vm',['run',artifact],{encoding:'utf8'});
   assert.equal(result.status,1);assert.match(result.stdout+result.stderr,/non-terminating decimal division requires explicit rounding/);
  }
 }
 for(const [source,diagnostic] of [
  ['type Bad=Dec where value=>value+1>1.0',/operator \+ does not accept Dec and Nat/],
  ['type Bad=Dec where value=>value==1',/operator == does not accept Dec and Nat/],
  ['type Bad=Dec where value=>value/2>1.0',/operator \/ does not accept Dec and Nat/],
  ['type Bad=Rat where value=>value>0',/unsupported guarded type base Rat/],
  ['type Bad=Dec where value=>value/2.0>1.0\npure check():Bool {match validate[Bad](3.0) {Ok(v)=>true,Error(e)=>false}}',/Runtime validation does not support the guard declared for Bad/],
  ['type Bad=Dec where value=>value%2.0>1.0\npure check():Bool {match validate[Bad](3.0) {Ok(v)=>true,Error(e)=>false}}',/Runtime validation does not support the guard declared for Bad/],
 ]) {
  const dir=path.join(root,'negative-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source+'\npure main():Bool {true}');
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
  assert.match(run('./panack-vm',['run',writer,'--project',input],env,4),diagnostic);
  const ordinary=spawnSync('./panack-vm',['run','bootstrap/compiler-v10.bc','compile',input,'-o',path.join(dir,'ordinary.bc')],{env,encoding:'utf8'});
  assert.equal(ordinary.status,1);assert.match(ordinary.stdout+ordinary.stderr,diagnostic);
 }
 console.log('typed decimal guards: ordinary parity, exact values, validation and retained contracts passed');
} finally {fs.rmSync(root,{recursive:true,force:true});}
