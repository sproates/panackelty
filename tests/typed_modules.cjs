const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-modules-'));
const writer=path.resolve(process.argv[2]);
function run(cmd,args,env){const r=spawnSync(cmd,args,{encoding:'utf8',timeout:90000,env});assert.ifError(r.error);return r;}
try {
  let next=0;
  function compile(files,error=null,mode="--project"){
    const dir=path.join(root,String(next++));fs.mkdirSync(dir);
    for(const [name,text] of Object.entries(files))fs.writeFileSync(path.join(dir,name),text);
    const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
    const args=['run',writer,mode,path.join(dir,'main.panack')];
    const result=run('./panack-vm',args,env);
    if(error){assert.notEqual(result.status,0);assert.match(result.stdout+result.stderr,error);return;}
    assert.equal(result.status,0,result.stdout+result.stderr);
    const wire=Buffer.from(result.stdout.trim(),'hex');assert.equal(wire.readUInt16BE(9),10);
    const repeat=run('./panack-vm',args,env);assert.equal(repeat.status,0,repeat.stderr+repeat.stdout);assert.equal(repeat.stdout,result.stdout,'repeat compilation is deterministic');
    const artifact=path.join(root,'saved.bc');fs.writeFileSync(artifact,wire);fs.rmSync(dir,{recursive:true});
    for(const [cmd,args] of [['./panack-vm',['run',artifact]],[path.resolve(process.argv[3]),[artifact,'answer']]]){const r=run(cmd,args);assert.equal(r.status,0,r.stdout+r.stderr);}
    if(process.argv[4]){const r=run(path.resolve(process.argv[4]),['typed-artifact',artifact]);assert.equal(r.status,0,r.stdout+r.stderr);}
    return wire;
  }
  const main=body=>'record Answer {value:Nat} pure main():Answer {'+body+'}';
  const library=`pub record Box[T] {value:T}
pub pure make[T](value:T):Box[T] {Box(value)}
impl[T] Box[T] {pub pure read():T {self.value}}
pub pure reverse(value:Nat):Nat {value}
pub pure first_value(values:[Nat]):Nat {values.first().value_or(9)}
pure hidden():Nat {9}`;
  const wire=compile({'main.panack':'import project/models as m\n'+main('box=m.make(1); Answer(m.reverse(box.read()))'),'models.panack':library});
  assert.ok(wire.includes(Buffer.from('models.panack')));
  compile({'main.panack':'import project/facade::{make,Box}\n'+main('box:Box[Int]=make(1); Answer(if box.read()>0 {1} else {9})'),
    'facade.panack':'pub import project/models::{make,Box}\n','models.panack':library});
  compile({'main.panack':'import project/models as m\n'+main('Answer(m.first_value([1]))'),'models.panack':library});
  // A valid source function outside the typed profile remains harmless when pruned.
  const wideParameters=Array.from({length:65},(_,index)=>'arg'+index+':Nat').join(',');
  const wideArguments=Array.from({length:65},()=> '1').join(',');
  const pruning=library+'\npure compare(n:Nat,m:Nat):Bool {n<m} pub pure sorted():[Nat] {[3,1,2].sort_by(@compare)} '+
    'pure too_wide('+wideParameters+'):Nat {arg0} pub pure unsupported():[Nat] {[too_wide('+wideArguments+')]}';
  const pruned=compile({'main.panack':'import project/models as m\n'+main('Answer(m.reverse(1))'),'models.panack':pruning});
  assert.equal(pruned.readUInt16BE(11),2,'only entry and reached imported function are emitted');
  compile({'main.panack':'import project/models as m\n'+main('Answer(if m.sorted()==[1,2,3] {1} else {9})'),'models.panack':pruning});
  compile({'main.panack':'import project/models as m\n'+main('Answer(m.unsupported().len())'),'models.panack':pruning},/unsupported typed/);
  const twins={'left.panack':'pub record Box {value:Nat} pub pure make():Box {Box(1)}',
    'right.panack':'pub record Box {value:Nat} pub pure make():Box {Box(2)} pub pure read(value:Box):Nat {value.value}'};
  compile({...twins,'main.panack':'import project/left as l\nimport project/right as r\n'+main('a=l.make(); b=r.make(); Answer(if a.value==1 && r.read(b)==2 {1} else {9})')});
  compile({...twins,'main.panack':'import project/left as l\nimport project/right as r\n'+main('Answer(r.read(l.make()))')},/typed body checking failed/);
  const packages=compile({...twins,'main.panack':'import project/left as l\nimport project/right as r\n'+main('a=l.make(); b=r.make(); Answer(if a.value==1 && r.read(b)==2 {1} else {9})')},null,'--package-project');
  let cursor=17;const u32=()=>{const v=packages.readUInt32BE(cursor);cursor+=4;return v;};
  const name=()=>{const n=packages.readUInt16BE(cursor);cursor+=2;const v=packages.subarray(cursor,cursor+n).toString();cursor+=n;return v;};
  const count=u32();for(let i=0;i<4;i++)u32();const identities=[];
  for(let i=0;i<count;i++){const kind=packages[cursor++],pkg=name(),version=name(),module=name(),type=name();u32();u32();u32();if(type==='Box')identities.push({kind,pkg,version,module});}
  assert.deepEqual(identities,[{kind:1,pkg:'sample',version:'1.0',module:'model.panack'},{kind:1,pkg:'sample',version:'2.0',module:'model.panack'}]);
  compile({...twins,'main.panack':'import project/left as l\nimport project/right as r\n'+main('Answer(r.read(l.make()))')},/typed body checking failed/,'--package-project');
  compile({'main.panack':'import project/models as m\n'+main('Answer(m.hidden())'),'models.panack':library},/private|no binding|unknown/);
  compile({'main.panack':'import project/absent as m\n'+main('Answer(1)')},/missing|read|not found|cannot/);
  compile({'main.panack':'import project/a as a\n'+main('Answer(1)'), 'a.panack':'import project/b as b\npub pure value():Nat {1}', 'b.panack':'import project/a as a\npub pure value():Nat {1}'},/cycle/);
  compile({'main.panack':'import project/models as m\n'+main('Answer(1)'), 'models.panack':library+'\npub pure bad():Nat {"wrong"}'},/typed body checking failed/);
  compile({'main.panack':'import stdlib/bytes as byte_tools\n'+main('Answer(if byte_tools.slice("AB".encode_utf8(),0,1).decode_utf8()=="A" {1} else {9})')});
  compile({'main.panack':'import stdlib/bytes as byte_tools\n'+main('data=byte_tools.empty(); Answer(if data.length()==0 {1} else {9})')});
  console.log('typed modules: imports, aliases, reexports, methods, generic identity and saved execution passed');
} finally {fs.rmSync(root,{recursive:true,force:true});}
