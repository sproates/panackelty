const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-loops-'));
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
  compile('pure sum_bytes(data:Bytes):Nat {mut total:Nat=0; for item in data {total+=item}; total} pure main():Answer {Answer(1)}','loop-bytes');
  for(const program of [
    'pure take(a:Answer,n:Nat):Answer {a} pure main():Answer {take(Answer(1),if true {for item in 0..3 {take(Answer(9),if item==1 {break} else {0})}; 1} else {9})}',
    'pure take(a:Answer,n:Nat):Answer {a} pure main():Answer {take(Answer(1),if true {for item in 0..3 {take(Answer(9),if item==1 {continue} else {0})}; 1} else {9})}',
    'pure take(a:Answer,n:Nat):Answer {a} pure main():Answer {take(Answer(1),if true {mut n:Nat=0; while n<3 {n++; take(Answer(9),if n==1 {continue} else {break})}; 1} else {9})}',
    'pure take(a:Answer,n:Nat):Answer {a} pure main():Answer {take(Answer(1),if true {for item in 0..3 {values=[Answer(9),if item==1 {break} else {Answer(9)}]}; 1} else {9})}',
    'pure main():Answer {mut n:Nat=0; while n<3 {n++}; Answer(if n==3 {1} else {9})}',
    'pure main():Answer {mut n:Nat=1; while false {n=9}; Answer(n)}',
    'pure main():Answer {while true {break}; Answer(1)}',
    'pure main():Answer {mut n:Nat=0; while n<3 {n++; continue; n=9}; Answer(if n==3 {1} else {9})}',
    'pure main():Answer {mut n:Nat=0; for item in 0..4 {n+=item}; Answer(if n==6 {1} else {9})}',
    'pure main():Answer {mut n:Nat=1; for item in 0..0 {n=9}; Answer(n)}',
    'pure main():Answer {mut n:Nat=1; for item in 3..1 {n=9}; Answer(n)}',
    'pure main():Answer {mut n:Nat=0; for item in [1,2,3] {n+=item}; Answer(if n==6 {1} else {9})}',
    'pure main():Answer {for item in [1,2] {return Answer(item)}; Answer(9)}',
    'pure main():Answer {while true {return Answer(1)}; Answer(9)}',
    'pure main():Answer {mut n:Nat=0; for item in 0..5 {if item==0 {continue}; n+=item; if item==1 {break}}; Answer(n)}',
    'pure main():Answer {mut n:Nat=0; for outer in 0..2 {for inner in 0..3 {if inner==0 {continue}; n++; break}}; Answer(if n==2 {1} else {9})}',
    'pure main():Answer {mut n:Nat=0; while n<3 {n++; match Some(n) {Some(v)=>if v==1 {continue} else {break},None()=>{break}}}; Answer(if n==2 {1} else {9})}',
    'pure take(a:Answer,n:Nat):Answer {a} pure main():Answer {mut n:Nat=0; while n<3 {n++; take(Answer(9),if n==1 {continue} else {break})}; Answer(if n==2 {1} else {9})}',
    'pure take(a:Answer,n:Nat):Answer {a} pure main():Answer {take(Answer(1),if true {for item in 0..3 {if item==1 {break}}; 1} else {9})}',
    'pure main():Answer {mut n:Nat=0; for item in 0..3 {n++; values=[Answer(9),if item==0 {continue} else {break}]}; Answer(if n==2 {1} else {9})}',
    'pure main():Answer {mut n:Nat=0; while n<3 {n++; value=9+(if n==1 {continue} else {if n==2 {break} else {0}})}; Answer(if n==2 {1} else {9})}',
    'pure main():Answer {mut n:Nat=0; while n<3 {n++; while (if n==1 {continue} else {break}) {n=9}}; Answer(if n==2 {1} else {9})}',
    'pure main():Answer {mut n:Nat=0; while n<3 {n++; for item in (if n==1 {continue} else {[0]}) {}; break}; Answer(if n==2 {1} else {9})}',
    'record Box[T] {value:T} pure first[T](items:[T],fallback:T):T {for item in items {return item}; fallback} pure main():Answer {Answer(first([Box(1)],Box(9)).value)}',
    'pure main():Answer {mut calls:Nat=0; mut total:Nat=0; for item in (if true {calls++; [1,2]} else {[9]}) {total+=item}; Answer(if calls==1 && total==3 {1} else {9})}',
    'pure main():Answer {mut calls:Nat=0; while (if calls<3 {calls++; true} else {false}) {}; Answer(if calls==3 {1} else {9})}'
  ])compile(program);
  for(const program of [
    'pure main():Nat {break; 1}',
    'pure main():Nat {continue; 1}',
    'pure main():Nat {while 1 {}; 1}',
    'pure main():Nat {for item in 1 {}; 1}',
    'pure main():Nat {for item in [1] {item=2}; 1}',
    'pure helper():Nat {break; 1} pure main():Nat {while true {helper()}; 1}'
  ]){
    fs.writeFileSync(input,program);
    assert.match(run('./panack-vm',['run',path.resolve(process.argv[2]),input],4),/typed/);
  }
  const wire=compile('pure main():Answer {mut total:Nat=0; for item in 0..3 {total+=item}; Answer(if total==3 {1} else {9})}');
  let cursor=13;
  for(let i=0;i<3;i++){const length=wire.readUInt32BE(cursor);cursor+=4+length;}
  function name(){const length=wire.readUInt16BE(cursor);cursor+=2+length;}
  const initializers=[],advances=[],jumps=[];
  for(let f=0;f<wire.readUInt16BE(11);f++){
    name();cursor++;const arity=wire[cursor++];for(let a=0;a<arity;a++)name();
    const count=wire.readUInt32BE(cursor);cursor+=4;
    for(let i=0;i<count;i++){
      const at=cursor,op=wire[cursor++];
      if(op===0){assert.equal(wire[cursor++],0);const length=wire.readUInt16BE(cursor);cursor+=2+length;}
      else if([1,2].includes(op))name();
      else if(op===5)cursor++;
      else if(op===10){initializers.push(at);name();}
      else if(op===11){name();name();advances.push(cursor);cursor+=4;}
      else if(op===18||op===19){jumps.push(cursor);cursor+=4;}
      else if(op===24)cursor+=6;
      else assert.ok([6,20].includes(op));
    }
  }
  assert.equal(cursor,wire.length);assert.equal(initializers.length,1);assert.equal(advances.length,1);
  function reject(bytes,diagnostic){
    fs.writeFileSync(artifact,bytes);
    const r=spawnSync('./panack-vm',['run',artifact],{encoding:'utf8',timeout:90000});
    assert.ifError(r.error);assert.equal(r.status,1);assert.match(r.stdout+r.stderr,diagnostic);
  }
  for(const at of advances.concat(jumps)){const bad=Buffer.from(wire);bad.writeUInt32BE(0xffffffff,at);reject(bad,/jump target/);}
  const missingIterator=Buffer.from(wire);missingIterator[initializers[0]]=2;
  reject(missingIterator,/invalid iterator/);
  console.log('typed loops: iteration, nested exits, operand cleanup and saved execution passed');
} finally {fs.rmSync(dir,{recursive:true,force:true});}
