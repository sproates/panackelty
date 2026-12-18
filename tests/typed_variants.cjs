const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-variants-'));
function run(cmd,args,status=0) {
  const r=spawnSync(cmd,args,{encoding:'utf8',timeout:90000});
  assert.ifError(r.error); assert.equal(r.status,status,r.stdout+r.stderr); return r.stdout;
}
const source=`record Box[T] { value:T }
enum Choice[T] { Empty, Item(T), Pair(T,T) }
record Report { original:Choice[Box[Nat]], widened:Choice[Box[Int]], child:Box[Int], empty:Choice[Box[Int]] }
pure make[T](value:T):Choice[T] { Choice.Item(value) }
pure read(value:Choice[Box[Int]]):Box[Int] {
  match value {
    Choice.Empty() => Box(9),
    Choice.Item(item) => item,
    Choice.Pair(first,second) => second
  }
}
pure main():Report {
  original=make(Box(1))
  widened:Choice[Box[Int]]=original
  empty:Choice[Box[Nat]]=Choice.Empty()
  Report(original,widened,read(widened),empty)
}`;
try {
  const input=path.join(dir,'input.panack'),artifact=path.join(dir,'saved.bc');
  fs.writeFileSync(input,source);
  const bytes=Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),input]).trim(),'hex');
  fs.writeFileSync(artifact,bytes); fs.unlinkSync(input);
  run('./panack-vm',['run',artifact]);
  if(process.argv[3]) assert.match(run(path.resolve(process.argv[3]),[artifact,'variants']),/typed variants:/);
  if(process.argv[4]) assert.match(run(path.resolve(process.argv[4]),['typed-artifact',artifact]),/allocation failures: ok/);
  fs.writeFileSync(input,source.replace('Choice.Item(item) => item','Choice.Item(item) => { return item }'));
  fs.writeFileSync(artifact,Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),input]).trim(),'hex'));fs.unlinkSync(input);
  run('./panack-vm',['run',artifact]);
  if(process.argv[3])assert.match(run(path.resolve(process.argv[3]),[artifact,'variants']),/typed variants:/);
  if(process.argv[4])assert.match(run(path.resolve(process.argv[4]),['typed-artifact',artifact]),/allocation failures: ok/);
  let cursor=13;
  for(let i=0;i<3;i++){const size=bytes.readUInt32BE(cursor);cursor+=4+size;}
  const constructors=[],matches=[],conversions=[];
  function name(){const n=bytes.readUInt16BE(cursor);cursor+=2+n;}
  for(let f=0;f<bytes.readUInt16BE(11);f++){
    name();cursor++;const arity=bytes[cursor++];for(let i=0;i<arity;i++)name();
    const count=bytes.readUInt32BE(cursor);cursor+=4;
    for(let i=0;i<count;i++){
      const at=cursor,op=bytes[cursor++];
      if(op===0){const tag=bytes[cursor++];assert.equal(tag,0);cursor+=2+bytes.readUInt16BE(cursor);}
      else if([1,2,13].includes(op))name();
      else if(op===17||op===25){name();cursor++;if(op===25){const n=bytes[cursor++];cursor+=4*n;}}
      else if(op===24)cursor+=6;
      else if(op===26){conversions.push(at);cursor+=8;}
      else if(op===27){constructors.push(at);cursor+=7;}
      else if(op===28){matches.push(at);cursor+=9;}
      else if(op===19)cursor+=4;
      else assert.ok([3,16,20].includes(op),`opcode ${op}`);
    }
  }
  assert.equal(cursor,bytes.length);assert.ok(constructors.length&&matches.length);
  function reject(changed,diagnostic){
    fs.writeFileSync(artifact,changed);
    const r=spawnSync('./panack-vm',['run',artifact],{encoding:'utf8',timeout:90000});
    assert.ifError(r.error);assert.equal(r.status,1);assert.match(r.stdout+r.stderr,diagnostic);
  }
  for(const at of [constructors[0],matches[0]]){
    for(const target of [0,0xffffffff]){const b=Buffer.from(bytes);b.writeUInt32BE(target,at+1);reject(b,/unsupported typed execution profile/);}
    const b=Buffer.from(bytes);b[at+5]=255;reject(b,/unsupported typed execution profile/);
  }
  const badCount=Buffer.from(bytes);badCount.writeUInt16BE(65,constructors[0]+6);reject(badCount,/typed constructor arity exceeds limit/);
  const wrongCount=Buffer.from(bytes);wrongCount.writeUInt16BE(bytes.readUInt16BE(constructors[0]+6)+1,constructors[0]+6);reject(wrongCount,/unsupported typed execution profile/);
  assert.ok(conversions.length);
  const wrongSubject=Buffer.from(bytes);wrongSubject.writeUInt32BE(bytes.readUInt32BE(conversions[0]+1),matches[0]+1);reject(wrongSubject,/invalid typed variant match/);
  const badJump=Buffer.from(bytes);badJump.writeUInt32BE(0xffffffff,matches[0]+6);reject(badJump,/jump target/);
  for(const op of [27,28]){
    const legacy=Buffer.concat([Buffer.from('PANACKBC\0'),Buffer.from([0,9,0,1,0,4]),Buffer.from('main'),Buffer.from([1,0,0,0,0,1,op])]);
    reject(legacy,/unsupported bytecode version/);
  }
  const pick='enum Pick { Empty, Item(Nat), Pair(Nat,Nat) }\nrecord Answer { value:Nat }\npure pass(n:Nat):Nat { n }\n';
  const select='match Pick.Pair(8,1) { Pick.Empty()=>1, Pick.Item(x)=>x, Pick.Pair(a,b)=>b }';
  for(const expression of [select,`[${select}][0]`,`pass(${select})`,
    `match Pick.Item(9) { Pick.Empty()=>9, Pick.Item(outer)=>${select}, Pick.Pair(left,right)=>9 }`,
    'match (match Pick.Empty() { Pick.Empty()=>Pick.Item(1), Pick.Item(x)=>Pick.Empty(), Pick.Pair(a,b)=>Pick.Empty() }) { Pick.Empty()=>9, Pick.Item(x)=>x, Pick.Pair(a,b)=>9 }']){
    fs.writeFileSync(input,pick+`pure main():Answer { result=${expression}; Answer(result) }`);
    fs.writeFileSync(artifact,Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),input]).trim(),'hex'));fs.unlinkSync(input);
    run('./panack-vm',['run',artifact]);
    if(process.argv[3])assert.match(run(path.resolve(process.argv[3]),[artifact,'answer']),/answer: 1/);
    if(process.argv[4])assert.match(run(path.resolve(process.argv[4]),['typed-artifact',artifact]),/allocation failures: ok/);
  }
  for(const bad of [source.replace('Choice.Item(value)','Choice.Item("wrong")'),
    source.replace('widened:Choice[Box[Int]]=original','widened:Choice[Box[Str]]=original'),
    source.replace('Choice.Pair(first,second) => second','Choice.Pair(first) => first')]){
    fs.writeFileSync(input,bad);assert.match(run('./panack-vm',['run',path.resolve(process.argv[2]),input],4),/typed/);
  }
  console.log('typed variants: saved constructors, generic widening and match passed');
} finally { fs.rmSync(dir,{recursive:true,force:true}); }
