const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-operators-'));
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
  for(const expression of [
    '1+2==3','3*4==12','7%3==1','6/4==3/2','-2+3== -(-1)','1.5+2.5==4.0','-1.5 < 0.0',
    '1<2','2<=2','3>2','3>=3','1!=2','!(1==2)','"a"+"b"=="ab"',
    'Answer(1)==Answer(1)','[1,2]==[1,2]',
    'false || true','true && true','!(false && true)','!(true && false)',
    'true || false','!(false || false)','true && (false || true)',
    'false || (true && true)'
  ])compile(`pure main():Answer {Answer(if ${expression} {1} else {9})}`);
  compile('record Box[T] {value:T} pure keep[T](value:T):Box[T] {Box(value)} pure main():Answer {range=keep(1..3); Answer(if range.value==range.value {1} else {9})}');
  for(const program of [
    'pure sub(n:Nat):Nat {if n>0 {n-1} else {9}} pure main():Answer {Answer(sub(2))}',
    'pure main():Answer {mut n:Nat=0; n=1; Answer(n)}',
    'pure main():Answer {mut n:Nat=0; n+=1; n*=2; n%=2; n++; Answer(n)}',
    'pure main():Answer {mut text:Str="a"; text+="b"; Answer(if text=="ab" {1} else {9})}',
    'pure main():Answer {mut n:Nat=9; if true {n=1} else {n=2}; Answer(n)}',
    'pure main():Answer {mut n:Nat=9; n=if true {return Answer(1)} else {return Answer(9)}; Answer(n)}',
    'pure main():Answer {value=false && (if true {return Answer(9)} else {false}); Answer(if value {9} else {1})}',
    'pure main():Answer {value=true || (if true {return Answer(9)} else {false}); Answer(if value {1} else {9})}',
    'pure main():Answer {value=true && (if true {return Answer(1)} else {false}); Answer(9)}',
    'pure main():Answer {value=false || (if true {return Answer(1)} else {false}); Answer(9)}',
    'pure main():Answer {mut n:Nat=0; value=false && (if true {n=9; true} else {false}); Answer(if n==0 {1} else {9})}',
    'pure main():Answer {mut n:Nat=0; value=true || (if true {n=9; false} else {false}); Answer(if n==0 {1} else {9})}',
    'pure main():Answer {mut n:Nat=0; value=true && (if true {n=1; true} else {false}); Answer(n)}',
    'pure main():Answer {mut n:Nat=0; value=false || (if true {n=1; false} else {false}); Answer(n)}',
    'pure main():Answer {n=9+(if true {return Answer(1)} else {9}); Answer(n)}',
    'pure main():Answer {n=-(if true {return Answer(1)} else {9}); Answer(9)}',
    'pure replace[T](old:T,value:T):T {mut result:T=old; result=value; result} pure main():Answer {replace(Answer(9),Answer(1))}'
  ])compile(program);
  for(const program of [
    'pure main():Nat {n=1; n=2; n}',
    'pure main():Nat {mut n:Nat=1; if true {mut n:Nat=8; n=9}; n}',
    'pure main():Nat {mut n:Nat=1; n="wrong"; n}',
    'pure main():Nat {mut n:Nat=1; n=-1; n}',
    'pure main():Bool {1 && true}',
    'pure main():Nat {true+1}',
    'pure main():Bool {!1}',
    'pure main():Bool {true && (if true {return true} else {return false})}'
  ]){
    fs.writeFileSync(input,program);
    assert.match(run('./panack-vm',['run',path.resolve(process.argv[2]),input],4),/typed/);
  }
  const wire=compile('pure main():Answer {Answer(if !(1+1<2) {1} else {if !(2<1) {9} else {9}})}','operators');
  let cursor=13;
  for(let i=0;i<3;i++){const length=wire.readUInt32BE(cursor);cursor+=4+length;}
  function name(){const length=wire.readUInt16BE(cursor);cursor+=2+length;}
  const operators=[],jumps=[];
  for(let f=0;f<wire.readUInt16BE(11);f++){
    name();cursor++;const arity=wire[cursor++];for(let a=0;a<arity;a++)name();
    const count=wire.readUInt32BE(cursor);cursor+=4;
    for(let i=0;i<count;i++){
      const at=cursor,op=wire[cursor++];
      if(op===0){assert.equal(wire[cursor++],0);const length=wire.readUInt16BE(cursor);cursor+=2+length;}
      else if(op===4||op===5){operators.push({at,op});cursor++;}
      else if(op===18||op===19){jumps.push(at);cursor+=4;}
      else if(op===24)cursor+=6;
      else assert.equal(op,20);
    }
  }
  assert.equal(cursor,wire.length);assert.ok(operators.some(x=>x.op===4)&&operators.some(x=>x.op===5));assert.ok(jumps.length);
  function reject(bytes,diagnostic){
    fs.writeFileSync(artifact,bytes);
    const r=spawnSync('./panack-vm',['run',artifact],{encoding:'utf8',timeout:90000});
    assert.ifError(r.error);assert.equal(r.status,1);assert.match(r.stdout+r.stderr,diagnostic);
  }
  for(const {at,op} of operators){for(const code of [op===4?2:13,255]){const bad=Buffer.from(wire);bad[at+1]=code;reject(bad,/operator/);}}
  for(const at of jumps){const bad=Buffer.from(wire);bad.writeUInt32BE(0xffffffff,at+1);reject(bad,/jump target/);}
  const wrongOperands=Buffer.from(wire),addition=operators.find(x=>x.op===5&&wire[x.at+1]===0);
  assert.ok(addition);wrongOperands[addition.at+1]=11;reject(wrongOperands,/Boolean operator requires Bool/);
  console.log('typed operators: exact arithmetic, short circuit, assignment and terminal operands passed');
} finally {fs.rmSync(dir,{recursive:true,force:true});}
