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
  const opaque=`record Private {stamp:Nat}
pub opaque record Box[T] {value:T,private:Private}
pub opaque record Empty {}
pub pure empty():Empty {Empty()}
pub pure make[T](value:T):Box[T] {Box(value,Private(7))}
pub pure named(value:Nat):Box[Nat] {{value,private:Private(7)}}
pub pure updated[T](box:Box[T],value:T):Box[T] {{..box,value}}
pub pure destructured[T]({value}:Box[T]):T {value}
impl[T] Box[T] {pub pure read():T {self.value}}`;
  const facade='pub import project/models::{Box,Empty,empty,make,named,updated,destructured}';
  const opaqueWire=compile({'models.panack':opaque,'facade.panack':facade,
    'main.panack':'import project/facade as m\n'+main('box=m.make(1); other=m.updated(box,2); Answer(if box.read()==1 && other.read()==2 && m.named(3).read()==3 && m.destructured(box)==1 {1} else {9})')});
  assert.ok(opaqueWire.includes(Buffer.from('OPQ1')),'opaque metadata must survive re-exports and typed emission');
  for(const body of [
    'box=m.make(1); Answer(box.value)',
    'box=m.make(1); copy={..box}; Answer(1)',
    'box=m.make(1); copy={..box,value:2}; Answer(1)',
    'box=m.make(1); {value}=box; Answer(value)',
    'box=m.make(1); {}=box; Answer(1)',
    'box=m.empty(); {}=box; Answer(1)',
    'box:m.Empty={}; Answer(1)',
    'box=m.Empty(); Answer(1)',
  ]) compile({'models.panack':opaque,'facade.panack':facade,
    'main.panack':'import project/facade as m\n'+main(body)},/opaque record (representation|construction) is private/);
  const simple='pub opaque record Box[T] {value:T} pub pure make[T](value:T):Box[T] {Box(value)}';
  for(const body of ['box=m.Box(1); Answer(1)','box:m.Box[Nat]={value:1}; Answer(1)',
    'box=m.Box(value:1); Answer(1)']) compile({'models.panack':simple,
      'main.panack':'import project/models as m\n'+main(body)},/opaque record construction is private/);
  compile({'main.panack':'opaque record Box {}\n'+main('Answer(1)')},/opaque record requires pub/);
  compile({'main.panack':'pure opaque(value:Nat):Nat {value}\n'+main('Answer(opaque(1))')});
  compile({'models.panack':'record Hidden {value:Nat}\npub record Box {hidden:Hidden}',
    'main.panack':'import project/models as m\n'+main('Answer(1)')},/public signature exposes inaccessible type/);
  compile({'models.panack':opaque+'\npub pure leak(value:Private):Private {value}',
    'main.panack':'import project/models as m\n'+main('Answer(1)')},/public signature exposes inaccessible type/);
  const guarded=`pub opaque record Pair {low:Nat,high:Nat}
pub type Ordered = Pair where value => value.low<value.high
pub pure make(low:Nat,high:Nat):Pair {Pair(low,high)}
impl Pair {pub pure first():Nat {self.low}}`;
  compile({'models.panack':guarded,'main.panack':'import project/models as m\n'+
    main('good=validate[m.Ordered](m.make(1,2)); bad=validate[m.Ordered](m.make(2,1)); Answer(if match good {Ok(value)=>value.first()==1,Error(problem)=>false} && match bad {Ok(value)=>false,Error(problem)=>true} {1} else {9})')});
  for(const body of ['value.low','{}=value; 1','copy={..value}; 1'])
    compile({'models.panack':guarded,'main.panack':'import project/models as m\npure bad(value:m.Ordered):Nat {'+body+'}\n'+main('Answer(1)')},/opaque record (representation|construction) is private/);
  compile({'models.panack':guarded,'main.panack':'import project/models as m\ntype Bad = m.Pair where value => value.low<value.high\n'+main('Answer(1)')},/opaque record representation is private/);
  for(const body of [
    'checked=validate[m.Ordered](m.make(m.make(1,2).low,3)); Answer(1)',
    'raw=m.make(1,2); checked=validate[m.Ordered](raw); Answer(raw.low)',
  ]) compile({'models.panack':guarded,'main.panack':'import project/models as m\n'+main(body)},/opaque record representation is private/);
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
