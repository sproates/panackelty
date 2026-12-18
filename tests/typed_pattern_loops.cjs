const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-pattern-loops-'));
function run(cmd,args,status=0){
  const r=spawnSync(cmd,args,{encoding:'utf8',timeout:90000});
  assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;
}
try {
  const input=path.join(dir,'input.panack'),artifact=path.join(dir,'saved.bc');
  function compile(program,mode="answer"){
    fs.writeFileSync(input,'record Answer {value:Nat}\n'+program);
    let bytes;
    try {bytes=Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),input]).trim(),'hex');}
    catch(error){throw new Error(program,{cause:error});}
    fs.writeFileSync(artifact,bytes);fs.unlinkSync(input);
    run('./panack-vm',['run',artifact]);
    if(process.argv[3]){try {run(path.resolve(process.argv[3]),[artifact,mode]);} catch(error) {throw new Error(program,{cause:error});}}
    if(process.argv[4])assert.match(run(path.resolve(process.argv[4]),['typed-artifact',artifact]),/allocation failures: ok/);
    return bytes;
  }
  for(const program of [
    'pure main():Answer {mut n:Nat=0; while Some(value) <- (if n<3 {Some(n)} else {None()}) {n++}; Answer(if n==3 {1} else {9})}',
    'pure main():Answer {mut n:Nat=0; while Some(value) <- (if n<3 {Some(n)} else {None()}) {n++} or {n+=10}; Answer(if n==13 {1} else {9})}',
    'pure main():Answer {mut n:Nat=0; absent:Option[Nat]=None(); while Some(value) <- absent {n=9} or {n++}; Answer(n)}',
    'pure main():Answer {mut n:Nat=0; while Some(value) <- Some(9) {n=1; break} or {n=9}; Answer(n)}',
    'pure main():Answer {mut n:Nat=0; while Some(value) <- (if n<3 {Some(n)} else {None()}) {n++; continue; n=9} or {n+=10}; Answer(if n==13 {1} else {9})}',
    'pure main():Answer {while Some(value) <- Some(1) {return Answer(value)} or {return Answer(9)}; Answer(9)}',
    'pure main():Answer {absent:Option[Nat]=None(); while Some(value) <- absent {return Answer(9)} or {return Answer(1)}; Answer(9)}',
    'pure main():Answer {mut n:Nat=0; result:Result[Nat,Str]=Error("stop"); while Ok(value) <- result {n=9} or problem {n=if problem=="stop" {1} else {9}}; Answer(n)}',
    'pure main():Answer {mut n:Nat=0; while Ok(value) <- (if n<3 {Ok(n)} else {Error("done")}) {n++} or problem {n=if problem=="done" && n==3 {1} else {9}}; Answer(n)}',
    'pure main():Answer {mut n:Nat=0; absent:Option[Nat]=None(); for outer in [1,2,3] {while Some(value) <- absent {n=9} or {n+=outer; if outer==2 {break}; continue}; n=99}; Answer(if n==3 {1} else {9})}',
    'pure take(a:Answer,n:Nat):Answer {a} pure main():Answer {take(Answer(1),if true {while Some(value) <- Some(1) {take(Answer(9),if true {break} else {0})}; 1} else {9})}',
    'pure take(a:Answer,n:Nat):Answer {a} pure main():Answer {take(Answer(1),if true {mut n:Nat=0; while Some(value) <- (if n<2 {Some(n)} else {None()}) {n++; take(Answer(9),if true {continue} else {0})}; 1} else {9})}',
    'pure take(a:Answer,n:Nat):Answer {a} pure main():Answer {absent:Option[Nat]=None(); take(Answer(1),if true {for outer in [1] {while Some(value) <- absent {} or {take(Answer(9),if true {break} else {0})}}; 1} else {9})}',
    'pure take(a:Answer,n:Nat):Answer {a} pure main():Answer {absent:Option[Nat]=None(); take(Answer(1),if true {for outer in [1,2] {while Some(value) <- absent {} or {take(Answer(9),if true {continue} else {0})}}; 1} else {9})}',
    'pure main():Answer {mut n:Nat=0; while Some(outer) <- (if n<2 {Some(n)} else {None()}) {n++; while Some(inner) <- Some(1) {break}; continue}; Answer(if n==2 {1} else {9})}',
    'pure main():Answer {mut n:Nat=0; for outer in [1,2] {while Some(value) <- (if outer==1 {continue} else {Some(1)}) {n++; break}}; Answer(n)}',
    'pure main():Answer {mut n:Nat=0; match Some(1) {Some(value)=>{n=value},None()=>{}}; Answer(n)}',
    'pure main():Answer {mut n:Nat=0; Some(value) <- Some(1) {n=value} or {n=9}; Answer(n)}',
    'record Box[T] {value:T} pure first[T](input:Option[T],fallback:T):T {while Some(value) <- input {return value}; fallback} pure main():Answer {Answer(first(Some(Box(1)),Box(9)).value)}',
    'pure take(a:Answer,n:Nat):Answer {a} pure subject(a:Answer,n:Nat):Option[Nat] {Some(n)} pure main():Answer {take(Answer(1),if true {for outer in [1] {while Some(value) <- subject(Answer(9),if true {break} else {0}) {}}; 1} else {9})}',
    'pure main():Answer {while Some(value) <- (if true {return Answer(1)} else {Some(9)}) {return Answer(value)}; Answer(9)}',
    'pure main():Answer {mut n:Nat=0; while Some(value) <- (if n<2 {Some(n)} else {None()}) {n++; 99} or {88}; Answer(if n==2 {1} else {9})}',
    'enum Choice {Start(Str,Nat), Item(Nat), End(Str)} pure main():Answer {mut n:Nat=0; while Choice.Item(value) <- Choice.Start("skip",9) {n=9} or {n++}; Answer(n)}',
    'enum Choice {Start(Str,Nat), Item(Nat), End(Str)} pure main():Answer {mut n:Nat=0; while Choice.Item(value) <- Choice.End("done") {n=9} or {n++}; Answer(n)}',
    'enum Choice {Start(Str,Nat), Item(Nat), End(Str)} pure main():Answer {mut n:Nat=0; mut state:Choice=Choice.Item(1); while Choice.Item(value) <- state {n+=value; state=Choice.End("done")} or {n+=10}; Answer(if n==11 {1} else {9})}',
    'enum Choice {Item(Nat,Nat), Empty} pure main():Answer {mut n:Nat=0; while Choice.Item(a,b) <- Choice.Item(1,2) {n=a; break}; Answer(n)}'
  ])compile(program);
  for(const program of [
    'pure main():Nat {while Some(value) <- Some(1) {} or {break}; 1}',
    'pure main():Nat {while Some(value) <- Some(1) {} or {continue}; 1}',
    'pure main():Nat {while Some(value) <- Some(1) {} or problem {}; 1}',
    'pure main():Nat {while Some(value) <- Some(1) {value=2}; 1}'
  ]){
    fs.writeFileSync(input,program);
    assert.match(run('./panack-vm',['run',path.resolve(process.argv[2]),input],4),/typed/);
  }
  console.log('typed pattern loops: repetition, mismatch handlers, scoped exits and nominal payloads passed');
} finally {fs.rmSync(dir,{recursive:true,force:true});}
