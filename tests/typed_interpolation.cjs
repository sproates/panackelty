const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-interpolation-'));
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
    'pure main():Answer {n=42; text="hello ${n}!"; Answer(if text=="hello 42!" {1} else {9})}',
    'pure main():Answer {a=1; b=2; text="${a}${b}${a}"; Answer(if text=="121" {1} else {9})}',
    'pure main():Answer {n=-3; d=1.25; r=1/3; b=true; text="${n}|${d}|${r}|${b}"; Answer(if text=="-3|1.25|1/3|true" {1} else {9})}',
    'pure main():Answer {name="Jerez ☺️"; text="¡Hola ${name}!"; Answer(if text=="¡Hola Jerez ☺️!" {1} else {9})}',
    'pure main():Answer {text="sum=${1+2}"; Answer(if text=="sum=3" {1} else {9})}',
    'record Box[T] {value:T} pure label(value:Nat):Str {"item=${value}"} pure main():Answer {box=Box(7); text="${label(box.value)}"; Answer(if text=="item=7" {1} else {9})}',
    'pure main():Answer {text="${match Some(1) {Some(n)=>n,None()=>9}}"; Answer(if text=="1" {1} else {9})}',
    'pure main():Answer {mut n:Nat=0; text="${if true {n++; n} else {0}}/${if true {n++; n} else {0}}"; Answer(if text=="1/2" && n==2 {1} else {9})}',
    'pure main():Answer {text="before ${if true {return Answer(1)} else {9}} after"; Answer(9)}',
    'pure take(a:Answer,n:Nat):Answer {a} pure main():Answer {take(Answer(1),if true {for item in [1] {text="before ${if true {break} else {0}} after"}; 1} else {9})}',
    'pure take(a:Answer,n:Nat):Answer {a} pure main():Answer {take(Answer(1),if true {for item in [1,2] {text="before ${if true {continue} else {0}} after"}; 1} else {9})}',
    'pure main():Answer {mut text:Str=""; for n in 0..3 {text+="${n}"}; Answer(if text=="012" {1} else {9})}'
  ])compile(program);
  for(const program of [
    'pure main():Str {items=[1]; "${items}"}',
    'record Box {value:Nat} pure main():Str {box=Box(1); "${box}"}',
    'pure main():Str {"${missing}"}'
  ]){
    fs.writeFileSync(input,program);
    assert.match(run('./panack-vm',['run',path.resolve(process.argv[2]),input],4),/typed/);
  }
  fs.writeFileSync(input,'pure main():Str {n=1; "a'+String.fromCharCode(0)+'${n}"}');
  assert.match(run('./panack-vm',['run',path.resolve(process.argv[2]),input],4),/typed interpolation NUL part/);
  const nulValue='a'+String.fromCharCode(0)+'b';
  compile('pure main():Answer {value="'+nulValue+'"; text="${value}"; Answer(if text=="'+nulValue+'" {1} else {9})}');
  const wire=compile('pure show_unit(value:Unit):Str {"[${value}]"} pure main():Answer {n=1; text="hello ${n}!"; Answer(if text=="hello 1!" {1} else {9})}','interpolation');
  let cursor=13;
  for(let i=0;i<3;i++){const length=wire.readUInt32BE(cursor);cursor+=4+length;}
  function name(){const length=wire.readUInt16BE(cursor);cursor+=2+length;}
  const interpolations=[],parts=[];
  for(let f=0;f<wire.readUInt16BE(11);f++){
    name();cursor++;const arity=wire[cursor++];for(let a=0;a<arity;a++)name();
    const count=wire.readUInt32BE(cursor);cursor+=4;
    for(let i=0;i<count;i++){
      const at=cursor,op=wire[cursor++];
      if(op===0){
        const tag=wire[cursor++];
        if(tag===0){const length=wire.readUInt16BE(cursor);cursor+=2+length;}
        else if(tag===3){const length=wire.readUInt32BE(cursor);cursor+=4+length;}
        else assert.fail(`unexpected constant ${tag}`);
      } else if(op===1||op===2)name();
      else if(op===5)cursor++;
      else if(op===9){
        const count=wire.readUInt16BE(cursor);interpolations.push({at,count});cursor+=2;
        for(let part=0;part<count;part++){const length=wire.readUInt32BE(cursor);parts.push({at:cursor,length});cursor+=4+length;}
      } else if(op===18||op===19)cursor+=4;
      else if(op===24)cursor+=6;
      else assert.equal(op,20);
    }
  }
  assert.equal(cursor,wire.length);assert.equal(interpolations.length,2);
  function reject(bytes,diagnostic){
    fs.writeFileSync(artifact,bytes);
    const r=spawnSync('./panack-vm',['run',artifact],{encoding:'utf8',timeout:90000});
    assert.ifError(r.error);assert.equal(r.status,1);assert.match(r.stdout+r.stderr,diagnostic);
  }
  const first=parts.find(part=>part.length>0);assert.ok(first);
  const tooLong=Buffer.from(wire);tooLong.writeUInt32BE(1048577,first.at);reject(tooLong,/text exceeds limit/);
  const badUtf8=Buffer.from(wire);badUtf8[first.at+4]=255;reject(badUtf8,/invalid UTF-8/);
  const nul=Buffer.from(wire);nul[first.at+4]=0;reject(nul,/NUL in typed interpolation part/);
  reject(wire.subarray(0,first.at+4+first.length-1),/truncated/);
  // Removing all encoded parts produces a validly decoded zero-count instruction.
  const interpolation=interpolations[0];
  let end=interpolation.at+3;
  for(let i=0;i<interpolation.count;i++)end+=4+wire.readUInt32BE(end);
  const empty=Buffer.concat([wire.subarray(0,interpolation.at+1),Buffer.from([0,0]),wire.subarray(end)]);
  reject(empty,/unsupported typed execution profile/);
  console.log('typed interpolation: scalar rendering, expression order and scoped exits passed');
} finally {fs.rmSync(dir,{recursive:true,force:true});}
