const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-native-results-'));
function run(cmd,args,status=0){const r=spawnSync(cmd,args,{encoding:'utf8',timeout:90000});assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;}
try {
  const input=path.join(dir,'input.panack'),core=path.join(dir,'core.panack'),artifact=path.join(dir,'saved.bc');
  fs.writeFileSync(core,fs.readFileSync('src/stdlib/core.panack'));
  fs.writeFileSync(input,`record Answer {value:Nat}
pure keep_filename(value:Path):Option[Path] {value.filename()}
pure exercise(value:Path,bad:Path,relative:Path,duration:Duration):Answer {
  text_ok=match value.to_text() {Ok(text)=>text=="/tmp/file",Error(problem)=>false}
  text_bad=match bad.to_text() {Ok(text)=>false,Error(problem)=>true}
  join_ok=match value.join(relative) {Ok(joined)=>joined.display()=="/tmp/file/child",Error(problem)=>false}
  join_bad=match value.join(value) {Ok(joined)=>false,Error(problem)=>true}
  filename_ok=match value.filename() {Some(name)=>name.display()=="file",None()=>false}
  filename_none=match value.parent().parent().filename() {Some(name)=>false,None()=>true}
  duration_ok=match duration.divide(1) {Ok(part)=>part==duration,Error(problem)=>false}
  duration_bad=match duration.divide(2) {Ok(part)=>false,Error(problem)=>true}
  duration_zero=match duration.divide(0) {Ok(part)=>false,Error(problem)=>true}
  Answer(if text_ok && text_bad && join_ok && join_bad && filename_ok && filename_none && duration_ok && duration_bad && duration_zero {1} else {9})
}
pure main():Answer {Answer(1)}`);
  const wire=Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),input,core]).trim(),'hex');
  fs.unlinkSync(input);fs.unlinkSync(core);fs.writeFileSync(artifact,wire);
  run('./panack-vm',['run',artifact]);
  run(path.resolve(process.argv[3]),[artifact,'native-results']);
  if(process.argv[4])assert.match(run(path.resolve(process.argv[4]),['typed-native-artifact',artifact]),/allocation failures: ok/);
  function rejected(bytes,diagnostic){fs.writeFileSync(artifact,bytes);const r=spawnSync('./panack-vm',['run',artifact],{encoding:'utf8',timeout:90000});assert.ifError(r.error);assert.equal(r.status,1);assert.match(r.stdout+r.stderr,diagnostic);}
  for(const name of ['PathError','DurationError','core.panack','FractionalNanosecond']){
    const bytes=Buffer.from(wire),at=bytes.indexOf(Buffer.from(name));assert.ok(at>=0);bytes[at]=name[0]==='X'?89:88;
    rejected(bytes,/unsupported typed execution profile/);
  }
  const label=Buffer.concat([Buffer.from([0,2]),Buffer.from('Ok')]);
  const altered=Buffer.from(wire),at=altered.indexOf(label);assert.ok(at>=0);altered[at+2]=89;
  rejected(altered,/unsupported typed execution profile/);
  // Independently walk schema sections; each edit keeps valid wire structure.
  let cursor=17;
  const u32=()=>{const v=wire.readUInt32BE(cursor);cursor+=4;return v;};
  const name=()=>{const n=wire.readUInt16BE(cursor);cursor+=2;const text=wire.subarray(cursor,cursor+n).toString();cursor+=n;return text;};
  const recordCount=u32(),typeCount=u32(),argumentCount=u32(),fieldCount=u32(),binderCount=u32();
  const records=[];
  for(let i=0;i<recordCount;i++){const at=cursor;cursor++;name();name();const module=name(),text=name();const binder=u32();u32();u32();records.push({at,module,text,binder});}
  const types=[];
  for(let i=0;i<typeCount;i++){const at=cursor,kind=wire[cursor++],target=u32(),binder=u32(),start=u32(),count=u32();types.push({at,kind,target,binder,start,count});}
  const argumentStart=cursor;cursor+=4*argumentCount;
  for(let i=0;i<fieldCount;i++){name();u32();}cursor+=4*binderCount;
  assert.equal(cursor,17+wire.readUInt32BE(13));
  const contracts=u32();cursor+=contracts;
  const variantLength=u32(),variantEnd=cursor+variantLength;
  const enumCount=u32(),variantCount=u32(),payloadCount=u32(),groups=[];
  for(let i=0;i<enumCount;i++)groups.push({declaration:u32(),start:u32(),count:u32()});
  const variants=[];for(let i=0;i<variantCount;i++)variants.push({name:name(),start:u32(),count:u32()});
  const payloadStart=cursor;cursor+=4*payloadCount;assert.equal(cursor,variantEnd);
  const resultIndex=records.findIndex(r=>r.text==='Result'),pathError=records.findIndex(r=>r.text==='PathError');
  assert.ok(resultIndex>=0&&pathError>=0);
  const foreign=Buffer.from(wire);foreign[records[pathError].at]=0;
  rejected(foreign,/unsupported typed execution profile/);
  const group=groups.find(g=>g.declaration===resultIndex);
  const ok=variants[group.start],error=variants[group.start+1];assert.equal(ok.name,'Ok');assert.equal(error.name,'Error');
  const swapped=Buffer.from(wire),okAt=payloadStart+ok.start*4,errorAt=payloadStart+error.start*4;
  swapped.writeUInt32BE(wire.readUInt32BE(errorAt),okAt);swapped.writeUInt32BE(wire.readUInt32BE(okAt),errorAt);
  rejected(swapped,/unsupported typed execution profile/);
  for(const member of [0,1]){
    const changed=Buffer.from(wire);let edits=0;
    for(const type of types){
      if(type.kind!==1||type.target!==resultIndex||type.count!==2)continue;
      const success=types[wire.readUInt32BE(argumentStart+type.start*4)];
      const failure=types[wire.readUInt32BE(argumentStart+(type.start+1)*4)];
      if(success.kind!==0||success.target!==5||failure.kind!==1||failure.target!==pathError)continue;
      const replacement=types.findIndex(t=>t.kind===0&&t.target===(member===0?6:4));assert.ok(replacement>=0);
      changed.writeUInt32BE(replacement,argumentStart+(type.start+member)*4);edits++;
    }
    assert.ok(edits);rejected(changed,/unsupported typed execution profile/);
  }
  // A discarded native result still needs a canonical schema in the artifact.
  const library=fs.readFileSync('src/stdlib/core.panack','utf8');
  const oldMethod='pub pure to_text(): Result[Str,PathError] { path_to_text(self) }';
  assert.ok(library.includes(oldMethod));
  fs.writeFileSync(core,library.replace(oldMethod,'pub pure to_text(): Bool { ignored=path_to_text(self); true }'));
  fs.writeFileSync(input,'record Answer {value:Nat} pure unused(value:Path):Bool {value.to_text()} pure main():Answer {Answer(1)}');
  const discarded=Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),input,core]).trim(),'hex');
  fs.unlinkSync(input);fs.unlinkSync(core);fs.writeFileSync(artifact,discarded);run('./panack-vm',['run',artifact]);
  for(const native of ['path_to_text','path_append','path_filename','duration_from_seconds']){
    fs.writeFileSync(input,'pure '+native+'():Nat {1} main():Void {print('+native+'())}');
    fs.writeFileSync(artifact,Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),input]).trim(),'hex'));
    fs.unlinkSync(input);
    assert.equal(run('./panack-vm',['run',artifact]),'1\n');
  }
  console.log('typed native results: canonical schema checks, saved branches, ownership and allocation rollback passed');
} finally {fs.rmSync(dir,{recursive:true,force:true});}
