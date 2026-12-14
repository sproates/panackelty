const legacyBaseline = require('./legacy_baseline.cjs');
const assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const writer=path.resolve(process.argv[2]),harness=path.resolve(process.argv[3]);
const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-void-'));let sequence=0;
function run(command,args,env=process.env,status=0){const r=spawnSync(command,args,{encoding:'utf8',timeout:90000,env});assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;}
function compile(source,{mode}={}){
 const dir=path.join(root,String(sequence++));fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source);
 const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
 const report=run('./panack-vm',['run',writer,'--ordinary-check',input],env);
 assert.doesNotMatch(report,/invalid|deferred|diagnostic:/);
 assert.match(report,/ordinary:[\s\S]*entry: checked[\s\S]*explained:[\s\S]*entry: checked/);
 const hex=run('./panack-vm',['run',writer,'--project',input],env).trim();assert.match(hex,/^(?:[0-9a-f]{2})+$/);
 const legacy=path.join(root,'ordinary.bc');
 legacyBaseline(input, legacy, env);
 const artifact=path.join(root,'saved.bc'),wire=Buffer.from(hex,'hex');assert.equal(wire.readUInt16BE(9),10);
 let code=13;for(let section=0;section<3;section++)code+=4+wire.readUInt32BE(code);
 const budgetName=Buffer.from('statement_budget');const header=Buffer.concat([Buffer.from([0,budgetName.length]),budgetName,Buffer.from([1,0])]);
 const budgetAt=wire.indexOf(header,code);assert.ok(budgetAt>=code);assert.equal(wire.readUInt32BE(budgetAt+header.length),4,'ordinary bindings must not add Void completion instructions');assert.equal(fs.readFileSync(legacy).readUInt16BE(9),9);fs.writeFileSync(artifact,wire);fs.rmSync(dir,{recursive:true});
 run('./panack-vm',['check',artifact]);run('./panack-vm',['run',artifact]);run(harness,[legacy,mode.replace('typed-','legacy-')]);run(harness,[artifact,mode]);
}
try {
 for(const async of [false,true]){
  compile(`import stdlib/state as state
record Box[T] {value:T}
record Callback[T] {function:PureFn[T]}
record Phantom[T] {number:Nat}
pure none_from[T](callback:PureFn[T]):Option[T] {None()}
pure empty_from[T](callback:PureFn[T]):[T] {[]}
pure phantom[T](callback:PureFn[T]):Phantom[T] {Phantom(1)}
pure unused_parameter[T](callback:PureFn[T]):PureFn[T,Unit] {pure (value:T):Unit=>()}
pure nothing():Void {}
pure statement_budget():Nat {value=7;value}
pure unit():Unit {()}
pure explicit():Void {return nothing()}
pure return_branch(flag:Bool):Void {return if flag {nothing()} else {nothing()}}
pure early(flag:Bool):Void {unused=1+if flag {return nothing()} else {2};}
pure forward[T](callback:PureFn[T]):T {callback.call()}
pure identity[T](value:T):T {value}
pure wrap[T](callback:PureFn[T]):Callback[T] {Callback(callback)}
pure escaped[T](callback:PureFn[T]):PureFn[T] {pure ():T=>callback.call()}
async invoke[T](callback:PureFn[T]):T {callback.call()}
pure async_callback[T](callback:PureFn[T]):AsyncFn[T] {async ():T=>callback.call()}
pure increment(value:Nat):Nat {value+1}
bump(cell:State[Nat]):Void {state.update(cell,@increment);}
branch(cell:State[Nat],flag:Bool):Void {if flag {bump(cell)} else {explicit()}}
selection(cell:State[Nat],value:Option[Nat]):Void {match value {Some(number)=>bump(cell),None()=>nothing()}}
loops(cell:State[Nat]):Void {
 mut index=0
 while index<3 {index+=1;if index==2 {continue};bump(cell)}
 for value in [1,2,3] {if value==3 {break};bump(cell)}
}
${async?'async ':''}entry():Box[Nat] {
 nothing();explicit();return_branch(true);return_branch(false);early(true);early(false);forward(@nothing)
 dormant=unused_parameter(@nothing)
 empty_shapes=statement_budget()==7 && none_from(@nothing)==None() && empty_from(@nothing).len()==0 && phantom(@nothing).number==1
 kept=identity(@nothing)
 kept.call()
 wrapped=wrap(kept)
 wrapped.function.call()
 returned=escaped(wrapped.function)
 returned.call()
 ${async?'':'ordinary:Fn[Void]=kept;ordinary.call()'}
 ${async?'await invoke(@unit);callback=async_callback(@unit);await callback.call();deferred_void=async_callback(@nothing);':''}
 ${async?'Box(if empty_shapes {7} else {98})':`cell=state.create(0)
 bump(cell)
 branch(cell,true)
 branch(cell,false)
 selection(cell,Some(1))
 selection(cell,None())
 loops(cell)
 closure:Fn[Void]=():Void=>bump(cell);closure.call()
 Box(if empty_shapes && state.read(cell)==8 {7} else {99})`}
}
main():Void {retain=@entry;explicit();}
`,{mode:'typed-void'});
 }
 for(const[source,diagnostic,status]of[
  ['pure nothing():Void {}\nasync invoke[T](callback:PureFn[T]):T {callback.call()}\nasync bad():Unit {await invoke(@nothing);()}',/bind, match or return a non-Unit await result/,4],
  ['pure nothing():Void {}\npure bad():Bool {value=nothing();true}',/Void.*(value|assign|bind)|cannot.*Void/,4],
  ['pure nothing():Void {}\npure bad():Unit {nothing()}',/Void.*Unit|expected Unit|return.*Unit/,4],
  ['pure nothing():Void {}\npure bad():[Void] {[nothing()]}',/Void is only valid as a function return type/,4],
  ['pure bad(value:Void):Bool {true}',/Void is only valid as a function return type/,4],
  ['async bad():Void {}',/Void is only valid as a function return type/,4],
  ['pure bad(callback:AsyncFn[Void]):Bool {true}',/Void is only valid as a function return type/,4],
  ['pure bad():Void {return}',/expected expression/,3],
  ['pure nothing():Void {}\npure forward[T](callback:PureFn[T]):T {callback.call()}\npure bad():Void {forward[Void](@nothing)}',/Void is only valid as a function return type/,4],
 ]){
  const dir=path.join(root,'negative-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source+'\npure main():Bool {true}');
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};assert.match(run('./panack-vm',['run',writer,'--project',input],env,status),diagnostic);
 }
 console.log('typed Void: checked completion, generic/direct/indirect/async calls, control flow and v9/v10 parity passed');
}finally{fs.rmSync(root,{recursive:true,force:true});}
