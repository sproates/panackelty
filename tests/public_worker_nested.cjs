// Public nested-scope acceptance. Compile each case, remove its source, then run
// the verified artifact. Selected cases also replay through the source compiler.
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-nested-'));
const compiler=path.resolve('bootstrap/compiler-v10.bc');
const vm=process.env.PANACK_NESTED_VM||'./panack-vm';
const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
function run(binary,args,timeout=60000) {
 const p=spawnSync(binary,args,{encoding:'utf8',env,timeout});
 assert.ifError(p.error);assert.equal(p.status,0,p.stdout+p.stderr);return p.stdout;
}
const imports=`import stdlib/workers as w
import stdlib/console/async as console
import stdlib/host/async as host
import stdlib/time as time
async echo(s:w.Scope):Result[Nat,Str] {Ok(42)}
async forever(n:Nat):Result[Nat,Str] {while true {}
 Ok(n)}
`;
const main=options=>`async main():Unit {
 match await w.scope(@body,failure:w.FailurePolicy.Isolate(),options:${options}) {
  Ok(n)=>{if n!=42 {await host.exit(1)}
 written=await console.write_line("42"); ()},
  Error(p)=>{written=await console.write_error_line(p.render()); await host.exit(1)}
 }
}`;
let count=0;
function test(name,body,options='w.scope_defaults()',source=true,fault=false) {
 if(process.env.PANACK_NESTED_CASE && !name.includes(process.env.PANACK_NESTED_CASE)) return;
 const file=path.join(dir,name+'.panack'),bc=path.join(dir,name+'.bc');
 fs.writeFileSync(file,imports+body+'\n'+main(options));
 if(source) assert.equal(run(vm,['run',compiler,'run',file]),'42\n',name);
 run(vm,['run',compiler,'compile',file,'-o',bc]);fs.unlinkSync(file);
 run(vm,['check',bc]);assert.equal(run(vm,['run',bc]),'42\n',name);
 if(fault && process.argv[2]) {
  fs.writeFileSync(file,imports+body+'\nasync main():Unit {match await w.scope(@body) {Ok(n)=>(),Error(p)=>()}}');
  run(vm,['run',compiler,'compile',file,'-o',bc]);fs.unlinkSync(file);
  assert.match(run(path.resolve(process.argv[2]),['typed-scoped-artifact',bc],180000),/allocation failures: ok/);
 }
 count++;console.log('nested: '+name);
}
try {
 test('three-level',`async middle(s:w.Scope):Result[Nat,Str] {
  n <- await w.scope(@echo) or p {return Error(p.render())}
 Ok(n)
 }
 async body(s:w.Scope):Result[Nat,Str] {
  n <- await w.scope(@middle) or p {return Error(p.render())}
 Ok(n)
 }`);
 for(const [name,options,kind] of [
  ['active','active_tasks:1,task_records:2,pending_operations:2','ActiveTasks'],
  ['scopes','scopes:1','Scopes']
 ]) test('capacity-'+name,`async body(s:w.Scope):Result[Nat,Str] {
  answer=await w.scope(@echo)
  if answer==Error(w.ScopeError.AtCapacity(w.LimitKind.${kind}())) {Ok(42)} else {Error("wrong capacity")}
 }`,'{..w.scope_defaults(),'+options+'}');
 test('capacity-records',`async quick(n:Nat):Result[Nat,Str] {Ok(n)}
 async body(s:w.Scope):Result[Nat,Str] {
  task <- w.spawn(s,@quick,1) or p {return Error(p.render())}
  for i in 0..1000 {n=i+1}
  if await w.scope(@echo)!=Error(w.ScopeError.AtCapacity(w.LimitKind.TaskRecords())) {return Error("record capacity")}
  await w.join(task) or p {return Error(p.render())}
  n <- await w.scope(@echo) or p {return Error(p.render())}
 Ok(n)
 }`,'{..w.scope_defaults(),active_tasks:2,task_records:2,pending_operations:2}');
 test('retirement',`async body(s:w.Scope):Result[Nat,Str] {
  for i in 0..100 {
   n <- await w.scope(@echo) or p {return Error(p.render())}
   if n!=42 {return Error("result")}
  }
 Ok(42)
 }`,'{..w.scope_defaults(),active_tasks:2,task_records:2,scopes:2}');
 test('borrowed-capture',`async body(s:w.Scope):Result[Nat,Str] {
  c <- w.channel[Nat](s,1) or p {return Error(p.render())}
  sender=c.sender
  n <- await w.scope[Nat,Str](async (child:w.Scope):Result[Nat,Str] => {
   await w.send(sender,42) or p {return Error(p.render())}
   w.close(sender) or p {return Error(p.render())}
 Ok(42)
  }) or p {return Error(p.render())}
  value <- await w.receive(c.receiver) or p {return Error(p.render())}
  last <- await w.receive(c.receiver) or p {return Error(p.render())}
  if value!=Some(n) || last!=None() {return Error("drain")}
  w.release_channel(c) or p {return Error(p.render())}
 Ok(n)
 }`,'w.scope_defaults()',true,true);
 test('borrowed-context',`async consume(receiver:w.Receiver[Nat]):Result[Nat,Str] {
  n <- await w.receive(receiver) or p {return Error(p.render())}
  match n {Some(value)=>Ok(value),None()=>Error("empty")}
 }
 async body(s:w.Scope):Result[Nat,Str] {
  c <- w.channel[Nat](s,1) or p {return Error(p.render())}
  await w.send(c.sender,42) or p {return Error(p.render())}
  receiver=c.receiver
  n <- await w.scope[Nat,Str](async (child:w.Scope):Result[Nat,Str] => {
   task <- w.spawn(child,@consume,receiver) or p {return Error(p.render())}
   value <- await w.join(task) or p {return Error(p.render())}
 Ok(value)
  }) or p {return Error(p.render())}
 Ok(n)
 }`);
 test('upward-endpoint-refused',`async body(s:w.Scope):Result[Nat,Str] {
  c <- w.channel[w.Sender[Nat]](s,1) or p {return Error(p.render())}
  destination=c.sender
  n <- await w.scope[Nat,Str](async (child:w.Scope):Result[Nat,Str] => {
   local <- w.channel[Nat](child,1) or p {return Error(p.render())}
   if await w.send(destination,local.sender)!=Error(w.ChannelError.Transfer(w.TransferError.InvalidCapability())) {return Error("escaped endpoint")}
   Ok(42)
  }) or p {return Error(p.render())}
 Ok(n)
 }`);
 test('ancestor-message',`async body(s:w.Scope):Result[Nat,Str] {
  c <- w.channel[Nat](s,1) or p {return Error(p.render())}
  endpoint=c.sender
  n <- await w.scope[Nat,Str](async (child:w.Scope):Result[Nat,Str] => {
   local <- w.channel[w.Sender[Nat]](child,1) or p {return Error(p.render())}
   await w.send(local.sender,endpoint) or p {return Error(p.render())}
   reply <- await w.receive(local.receiver) or p {return Error(p.render())}
   match reply {None()=>{return Error("empty")},Some(sender)=>{
    await w.send(sender,42) or p {return Error(p.render())}
   }}
 Ok(42)
  }) or p {return Error(p.render())}
  value <- await w.receive(c.receiver) or p {return Error(p.render())}
  if value==Some(n) {Ok(n)} else {Error("lost data")}
 }`);
 test('body-error',`async bad(s:w.Scope):Result[Nat,Str] {Error("expected")}
 async body(s:w.Scope):Result[Nat,Str] {
  if await w.scope(@bad)!=Error(w.ScopeError.Body("expected")) {return Error("typed error")}
  n <- await w.scope(@echo) or p {return Error(p.render())}
 Ok(n)
 }`);
 test('ancestor-control-refused',`async body(s:w.Scope):Result[Nat,Str] {
  result=await w.scope[Nat,Str](async (child:w.Scope):Result[Nat,Str] => {
   w.cancel_scope(s) or p {return Error(p.render())}
 Ok(0)
  })
  match result {Ok(n)=>Error("scope escaped"),Error(p)=>{
   if p==w.ScopeError.Fault(w.WorkerFault(w.WorkerFaultKind.TransferFailure(),0,None())) {Ok(42)} else {Error("wrong error")}
  }}
 }`);
 test('cancel-borrowed-send',`async body(s:w.Scope):Result[Nat,Str] {
  data <- w.channel[Nat](s,1) or p {return Error(p.render())}
  ready <- w.channel[Nat](s,1) or p {return Error(p.render())}
  sender=data.sender
  signal=ready.sender
  handler=async (ignored:Nat):Result[Nat,Str] => {
   value <- await w.scope[Nat,Str](async (child:w.Scope):Result[Nat,Str] => {
    await w.send(sender,42) or p {return Error(p.render())}
    await w.send(signal,1) or p {return Error(p.render())}
    await w.send(sender,99) or p {return Error(p.render())}
    Ok(0)
   }) or p {return Error(p.render())}
   Ok(value)
  }
  task <- w.spawn(s,handler,0) or p {return Error(p.render())}
  await w.receive(ready.receiver) or p {return Error(p.render())}
  for i in 0..1000 {n=i+1}
  w.cancel(task) or p {return Error(p.render())}
  if await w.join(task)!=Error(w.JoinError.Cancelled()) {return Error("join cancellation")}
  n <- await w.receive(data.receiver) or p {return Error(p.render())}
  if n!=Some(42) {return Error("committed data lost")}
  await w.send(data.sender,7) or p {return Error(p.render())}
  n2 <- await w.receive(data.receiver) or p {return Error(p.render())}
  if n2!=Some(7) {return Error("cancelled send remained")}
  Ok(42)
 }`,'w.scope_defaults()',true,true);
 test('cancel-borrowed-receive',`async body(s:w.Scope):Result[Nat,Str] {
  data <- w.channel[Nat](s,1) or p {return Error(p.render())}
  ready <- w.channel[Nat](s,1) or p {return Error(p.render())}
  receiver=data.receiver
  signal=ready.sender
  handler=async (ignored:Nat):Result[Nat,Str] => {
   value <- await w.scope[Nat,Str](async (child:w.Scope):Result[Nat,Str] => {
    await w.send(signal,1) or p {return Error(p.render())}
    await w.receive(receiver) or p {return Error(p.render())}
    Ok(0)
   }) or p {return Error(p.render())}
   Ok(value)
  }
  task <- w.spawn(s,handler,0) or p {return Error(p.render())}
  await w.receive(ready.receiver) or p {return Error(p.render())}
  for i in 0..1000 {n=i+1}
  w.cancel(task) or p {return Error(p.render())}
  if await w.join(task)!=Error(w.JoinError.Cancelled()) {return Error("join cancellation")}
  await w.send(data.sender,42) or p {return Error(p.render())}
  n <- await w.receive(data.receiver) or p {return Error(p.render())}
  if n==Some(42) {Ok(42)} else {Error("cancelled receiver stole data")}
 }`);
 test('borrowed-stale-alias',`async body(s:w.Scope):Result[Nat,Str] {
  data <- w.channel[Nat](s,1) or p {return Error(p.render())}
  sender=data.sender
  w.close(sender) or p {return Error(p.render())}
  w.release_channel(data) or p {return Error(p.render())}
  n <- await w.scope[Nat,Str](async (child:w.Scope):Result[Nat,Str] => {
   if await w.send(sender,1)==Error(w.ChannelError.ChannelReleased()) {Ok(42)} else {Error("stale alias")}
  }) or p {return Error(p.render())}
  Ok(n)
 }`);
 test('local-deadline',`async wait(s:w.Scope):Result[Nat,Str] {while true {} Ok(0)}
 async body(s:w.Scope):Result[Nat,Str] {
  result=await w.scope(@wait,options:{..w.scope_defaults(),deadline:Some(time.milliseconds(5))})
  if result!=Error(w.ScopeError.Deadline()) && result!=Error(w.ScopeError.DeadlineBeforeStart()) {return Error("deadline")}
  n <- await w.scope(@echo) or p {return Error(p.render())}
  Ok(n)
 }`);
 test('child-trap-recovery',`async trap(s:w.Scope):Result[Nat,Str] {values:[Nat]=[]; Ok(values[0])}
 async body(s:w.Scope):Result[Nat,Str] {
  result=await w.scope(@trap)
  if result!=Error(w.ScopeError.Fault(w.WorkerFault(w.WorkerFaultKind.Trap(),1,None()))) {return Error("trap")}
  n <- await w.scope(@echo) or p {return Error(p.render())}
  Ok(n)
 }`);
 test('child-operation-allowance',`async body(s:w.Scope):Result[Nat,Str] {
  data <- w.channel[Nat](s,1) or p {return Error(p.render())}
  sender=data.sender
  n <- await w.scope[Nat,Str](async (child:w.Scope):Result[Nat,Str] => {
   await w.send(sender,42) or p {return Error(p.render())}
   Ok(42)
  },options:{..w.scope_defaults(),active_tasks:1,task_records:1,pending_operations:1}) or p {return Error(p.render())}
  value <- await w.receive(data.receiver) or p {return Error(p.render())}
  if value==Some(n) {Ok(n)} else {Error("missing value")}
 }`);
 test('inherited-transfer-limits',`async body(s:w.Scope):Result[Nat,Str] {
  n <- await w.scope(@echo) or p {return Error(p.render())}
  Ok(n)
 }`,'{..w.scope_defaults(),snapshot_bytes:1048576,value_bytes:65536,value_nodes:128,value_work:4096,value_depth:8}');
 const pipeline=fs.readFileSync('examples/concurrency/nested_workers/pipeline.panack','utf8');
 for(const items of [0,6,256]) {
  const project=path.join(dir,'pipeline-'+items);fs.mkdirSync(project);
  fs.writeFileSync(path.join(project,'pipeline.panack'),pipeline);
  const file=path.join(project,'main.panack'),bc=path.join(dir,'pipeline-'+items+'.bc');
  const total=items*(items+1)*(2*items+1)/6;
  fs.writeFileSync(file,imports+'import "pipeline.panack" as pipeline\n'+
   'async body(s:w.Scope):Result[Nat,Str] {\n'+
   ' summary <- await pipeline.run(s,'+items+') or p {return Error(p)}\n'+
   ' if summary.count=='+items+' && summary.total=='+total+' {Ok(42)} else {Error("wrong summary")}\n}\n'+
   'async entry():Nat {match await w.scope(@body) {Ok(n)=>n,Error(p)=>0}}\n'+main('w.scope_defaults()'));
  if(items===6) fs.copyFileSync('examples/concurrency/nested_workers/main.panack',file);
  const expected=items===6?'6 results; total 91\n':'42\n';
  assert.equal(run(vm,['run',compiler,'run',file]),expected);
  run(vm,['run',compiler,'compile',file,'-o',bc]);fs.rmSync(project,{recursive:true,force:true});
  run(vm,['check',bc]);assert.equal(run(vm,['run',bc]),expected);count++;
  if(items===256 && process.argv[3]) {
   const samples=[];
   for(let i=0;i<3;i++) {
    const output=run(path.resolve(process.argv[3]),['timing',bc,'1']);
    samples.push(...[...output.matchAll(/execute_destroy_ns=(\d+)/g)].slice(1).map(m=>Number(m[1])));
   }
   samples.sort((a,b)=>a-b);
   console.log(JSON.stringify({nested_items:items,warm_samples:samples.length,warm_median_ns:(samples[8]+samples[9])/2,warm_ns:[samples[0],samples.at(-1)]}));
  }
  if(items===256 && process.argv[4]) {
   const output=run(path.resolve(process.argv[4]),['saturated',bc,'1']);
   const rows=output.split('\n').filter(l=>l.startsWith('sample='));assert.equal(rows.length,7);
   for(const row of rows) {assert.match(row,/retained_allocations=0 /);assert.match(row,/retained_bytes=0/);}
   console.log('Nested pipeline lifetime observations: '+rows[0]);
  }
 }
 console.log(`Nested public acceptance: ${count} source/saved fixtures passed.`);
} finally {fs.rmSync(dir,{recursive:true,force:true});}
