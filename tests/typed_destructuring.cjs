const legacyBaseline = require('./legacy_baseline.cjs');
const assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const writer=path.resolve(process.argv[2]),harness=path.resolve(process.argv[3]);
const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-destructuring-'));let sequence=0;
function run(command,args,env=process.env,status=0){const r=spawnSync(command,args,{encoding:'utf8',timeout:90000,env});assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;}
function compile(source,{modules={},mode='answer',standalone=false,parity=true}={}){
 const dir=path.join(root,String(sequence++));fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source);
 for(const[name,text]of Object.entries(modules))fs.writeFileSync(path.join(dir,name),text);
 const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
 if(parity){
  const ordinary=path.join(dir,'ordinary.panack'),bc=path.join(dir,'ordinary.bc');
  fs.writeFileSync(ordinary,source.replace('main():Answer','checked_main():Answer')+'\nmain():Void {print(if checked_main().value==1 {"destructuring parity passed"} else {"destructuring parity failed"})}');
  legacyBaseline(ordinary, bc, env);assert.equal(run('./panack-vm',['run',bc]),'destructuring parity passed\n');
  const report=run('./panack-vm',['run',writer,'--ordinary-check',input],env);assert.doesNotMatch(report,/invalid|deferred|diagnostic:/);assert.match(report,/ordinary:[\s\S]*main: checked[\s\S]*explained:[\s\S]*main: checked/);
 }
 const hex=run('./panack-vm',['run',writer,...(standalone?[]:['--project']),input],env).trim();assert.match(hex,/^(?:[0-9a-f]{2})+$/);
 const artifact=path.join(root,'saved.bc');fs.writeFileSync(artifact,Buffer.from(hex,'hex'));fs.rmSync(dir,{recursive:true});
 run('./panack-vm',['check',artifact]);run('./panack-vm',['run',artifact]);run(harness,[artifact,mode]);
 if(process.argv[4]&&mode==='answer')assert.match(run(path.resolve(process.argv[4]),['typed-artifact',artifact]),/allocation failures: ok/);
}
try {
 const basic=`record Answer {value:Nat}
record Pair[T] {left:T,right:Nat}
pure read[T]({left:renamed}:Pair[T]):T {renamed}
pure empty({}:Pair[Nat]):Nat {1}
pure add({right:b,left:a}:Pair[Nat]):Nat {a+b}
pure defaulted({left}:Pair[Nat],extra:Nat=left):Nat {left+extra}
record Nested {pair:Pair[Nat]}
pure nested({pair}:Nested):Nat {{left,right}=pair;left+right}
pure saved[T]({left}:Pair[T]):PureFn[T] {pure ():T=>left}
pure main():Answer {
 callback=saved(Pair([3,4],9))
 values=[Pair(1,2),Pair(3,4)].map(@add)
 Answer(if read(Pair(7,8))==7 && empty(Pair(1,2))==1 && callback.call()[1]==4 && values==[3,7] && defaulted(Pair(5,8))==10 && nested(Nested(Pair(2,3)))==5 {1} else {9})
}`;
 compile(basic);compile(basic,{standalone:true});
 compile(`import project/model as model
record Answer {value:Nat}
main():Answer {
 mut calls=0
 value=model.sum(if true {calls+=1;model.Pair(2,3)} else {model.Pair(9,9)})
 callback=model.saved(model.Pair([4,5],7))
 Answer(if calls==1 && value==5 && callback.call()[0]==4 {1} else {9})
}`,{modules:{'model.panack':`pub record Pair[T] {first:T,last:Nat}
pub pure sum({first,last}:Pair[Nat]):Nat {first+last}
pub pure saved[T]({first}:Pair[T]):PureFn[T] {pure ():T=>first}`}});
 compile(`import stdlib/state/async as state
record Box[T] {value:T}
record Context[T] {value:T,cell:State[Nat]}
async increment[T]({value,cell}:Context[T]):T {next=await state.update(cell,pure(value:Nat):Nat=>value+1);value}
async entry():Box[Nat] {
 cell=await state.create(0)
 result=await increment(Context(7,cell))
 count=await state.read(cell)
 Box(if result==7 && count==1 {7} else {9})
}
pure main():Bool {true}`,{mode:'async-generic',parity:false});
 for(const[source,diagnostic,status]of[
  ['record Pair {value:Nat} pure bad({missing}:Pair):Nat {missing}',/field.*missing|missing.*field/,4],
  ['pure bad({}:Nat):Nat {1}',/destructuring requires a named record value/,4],
  ['record Pair {value:Nat} pure bad({value:first,value:second}:Pair):Nat {first}',/typed parsing failed|duplicate destructured field or binding/,3],
 ]){
  const dir=path.join(root,'negative-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source+'\npure main():Bool {true}');
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};assert.match(run('./panack-vm',['run',writer,'--project',input],env,status),diagnostic);
 }
 console.log('typed parameter destructuring: checked record fields, generic captures, imports, effects and ordinary parity passed');
}finally{fs.rmSync(root,{recursive:true,force:true});}
