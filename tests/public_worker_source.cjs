const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-public-workers-'));
const writer=path.resolve(process.argv[2]);
const compiler=process.argv[3]?path.resolve(process.argv[3]):null;
const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
function run(args,status=0) {
 const r=spawnSync('./panack-vm',args,{encoding:'utf8',env,timeout:30000});
 assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;
}
const imports=`import stdlib/workers as w
import stdlib/console/async as console
import stdlib/host/async as host
import stdlib/time as time
async echo(value:Nat):Result[Nat,Str] {Ok(value)}
async fail(value:Nat):Result[Nat,Str] {Error("expected")}
async forever(value:Nat):Result[Nat,Str] {while true {} Ok(value)}
pure join_kind(p:w.JoinError[Str]):Str {
 match p {
  w.JoinError.Failed(problem)=>"failed:"+problem,
  w.JoinError.Cancelled()=>"cancelled",
  w.JoinError.InvalidHandle(fault)=>match fault {
   w.JoinFault.AlreadyJoined()=>"joined",w.JoinFault.SelfJoin()=>"self",
   w.JoinFault.ForeignScope()=>"foreign",w.JoinFault.ScopeClosed()=>"closed"
  }
 }
}
pure scope_kind(p:w.ScopeError[Str]):Str {
 match p {
  w.ScopeError.InvalidOptions(problem)=>"options",w.ScopeError.DeadlineBeforeStart()=>"before",
  w.ScopeError.Deadline()=>"deadline",w.ScopeError.Cancelled()=>"cancelled",w.ScopeError.Body(problem)=>"body",
  w.ScopeError.TaskFailed(summary)=>"failed",w.ScopeError.UnobservedFailure(report)=>"unobserved",w.ScopeError.Fault(problem)=>"fault"
 }
}

`;
const printMain=(failure='w.FailurePolicy.Isolate()',options='w.scope_defaults()')=>`
async main():Unit {
 match await w.scope(@body,failure:${failure},options:${options}) {
  Ok(value)=>{written=await console.write_line("\${value}"); ()},
  Error(problem)=>{written=await console.write_error_line(problem.render()); await host.exit(1)}
 }
}`;
let cases=0;
function saved(name,source,expected,sourceReplay=false) {
 const file=path.join(dir,name+'.panack'),artifact=path.join(dir,name+'.bc');
 fs.writeFileSync(file,source);
 if(sourceReplay && compiler) assert.equal(run(['run',compiler,'run',file]),expected);
 const hex=run(['run',writer,'--project',file]).trim(); assert.match(hex,/^[0-9a-f]+$/);
 fs.writeFileSync(artifact,Buffer.from(hex,'hex')); fs.unlinkSync(file);
 run(['check',artifact]); assert.equal(run(['run',artifact]),expected,name);cases++;
 return artifact;
}
try {
 const example=fs.readFileSync('examples/concurrency/scoped_worker/main.panack','utf8');
 const artifact=saved('simple',example,'42\n',true);
 if(process.argv[5]) {
  const checked=spawnSync(path.resolve(process.argv[5]),['public-worker-artifact',artifact],{encoding:'utf8',timeout:30000});
  assert.ifError(checked.error);assert.equal(checked.status,0,checked.stdout+checked.stderr);
 }
 saved('recover',imports+`async body(s:w.Scope):Result[Nat,Str] {
  t <- w.spawn(s,@fail,1) or p {return Error(p.render())}
  match await w.join(t) {Error(p)=>if join_kind(p)=="failed:expected" {Ok(42)} else {Error("wrong payload")}, Ok(v)=>Error("failure missing")}
 }`+printMain(),'42\n');
 saved('cancel',imports+`async body(s:w.Scope):Result[Nat,Str] {
  t <- w.spawn(s,@forever,1) or p {return Error(p.render())}
  cancelled <- w.cancel(t) or p {return Error(p.render())}
  again <- w.cancel(t) or p {return Error(p.render())}
  match await w.join(t) {Error(p)=>if join_kind(p)=="cancelled" {Ok(42)} else {Error("wrong failure")}, Ok(v)=>Error("cancellation missing")}
 }`+printMain(),'42\n');
 saved('reuse',imports+`async body(s:w.Scope):Result[Nat,Str] {
  mut total:Nat=0
  for i in 0..100 {
   t <- w.spawn(s,@echo,1) or p {return Error(p.render())}
   v <- await w.join(t) or p {return Error(p.render())}
   total += v
   duplicate=match await w.join(t) {Error(p)=>join_kind(p)=="joined", Ok(unexpected)=>false}
   if !duplicate {return Error("duplicate join accepted")}
  }
  Ok(total)
 }`+printMain(),'100\n');
 saved('delegation',imports+`record Context {scope:w.Scope,value:Nat}
 async parent(context:Context):Result[Nat,Str] {
  child <- w.spawn(context.scope,@echo,context.value) or p {return Error(p.render())}
  value <- await w.join(child) or p {return Error(p.render())}
  Ok(value)
 }
 async body(s:w.Scope):Result[Nat,Str] {
  t <- w.spawn(s,@parent,Context(s,42)) or p {return Error(p.render())}
  value <- await w.join(t) or p {return Error(p.render())}
  Ok(value)
 }`+printMain(),'42\n');
 saved('capture',imports+`async body(s:w.Scope):Result[Nat,Str] {
  offset=20
  handler=async (value:Nat):Result[Nat,Str] => {Ok(value+offset)}
  t <- w.spawn(s,handler,22) or p {return Error(p.render())}
  value <- await w.join(t) or p {return Error(p.render())}
  Ok(value)
 }`+printMain(),'42\n');
 saved('scope-capture',imports+`async body(s:w.Scope):Result[Nat,Str] {
  handler=async (value:Nat):Result[Nat,Str] => {
   child <- w.spawn(s,@echo,value) or p {return Error(p.render())}
   answer <- await w.join(child) or p {return Error(p.render())}
   Ok(answer)
  }
  t <- w.spawn(s,handler,42) or p {return Error(p.render())}
  answer <- await w.join(t) or p {return Error(p.render())}
  Ok(answer)
 }`+printMain(),'42\n');
 saved('generic-capture',imports+`async relay[T](s:w.Scope,context:T):Result[T,Str] {
  handler=async (ignored:Nat):Result[T,Str] => {Ok(context)}
  task <- w.spawn(s,handler,0) or p {return Error(p.render())}
  value <- await w.join(task) or p {return Error(p.render())}
  Ok(value)
 }
 async body(s:w.Scope):Result[Nat,Str] {await relay(s,42)}
 `+printMain(),'42\n');
 for(const [name,body,policy,pattern] of [
  ['fail-fast','t <- w.spawn(s,@fail,1) or p {return Error(p.render())}; while true {}; Ok(0)','w.FailurePolicy.CancelOnError()','failed'],
  ['unobserved','t <- w.spawn(s,@fail,1) or p {return Error(p.render())}; Ok(0)','w.FailurePolicy.Isolate()','unobserved'],
  ['body-failure','Error("body")','w.FailurePolicy.Isolate()','body'],
  ['scope-cancel','stopped <- w.cancel_scope(s) or p {return Error(p.render())}; Ok(0)','w.FailurePolicy.Isolate()','cancelled'],
  ['unsupported','written=await console.write_line("MUST NOT PRINT"); Ok(0)','w.FailurePolicy.Isolate()','fault'],
 ]) {
  saved(name,imports+`async body(s:w.Scope):Result[Nat,Str] {${body}}
   async main():Unit {
    result=await w.scope(@body,failure:${policy})
    valid=match result {Error(p)=>scope_kind(p)=="${pattern}",Ok(unexpected)=>false}
    written=await console.write_line("\${valid}"); ()
   }`,'true\n');
 }
 const options=(active=32,records=64,bytes=1048576,nodes=4096,work=65536,depth=32,preview=4096,deadline='None()')=>
  'w.ScopeOptions('+[active,8,records,32,256,32,16777216,bytes,nodes,work,depth,preview,deadline].join(',')+')';
 const checkedMain=(optionsText,condition)=>`
 async main():Unit {
  outcome=await w.scope(@body,failure:w.FailurePolicy.Isolate(),options:${optionsText})
  valid=match outcome {Error(p)=>${condition},Ok(answer)=>false}
  written=await console.write_line("\${valid}"); ()
 }`;
 saved('invalid-options',imports+'async body(s:w.Scope):Result[Nat,Str] {while true {} Ok(0)}'+
  checkedMain(options(0),'scope_kind(p)=="options"'),'true\n');
 saved('deadline',imports+'async body(s:w.Scope):Result[Nat,Str] {while true {} Ok(0)}'+
  checkedMain(options(32,64,1048576,4096,65536,32,4096,'Some(time.milliseconds(2))'),'scope_kind(p)=="deadline" || scope_kind(p)=="before"'),'true\n');
 saved('active-capacity',imports+`async body(s:w.Scope):Result[Nat,Str] {
  match w.spawn(s,@echo,1) {
   Error(p)=>if p.render()=="The active-task limit has been reached." {Ok(42)} else {Error(p.render())},
   Ok(unexpected)=>Error("capacity was ignored")
  }
 }`+printMain('w.FailurePolicy.Isolate()',options(1)),'42\n');
 saved('draining-admission',imports+`record Context {scope:w.Scope,value:Nat}
 async parent(context:Context):Result[Nat,Str] {
  mut count:Nat=0
  while count<1000 {count+=1}
  child <- w.spawn(context.scope,@echo,context.value) or p {return Error(p.render())}
  answer <- await w.join(child) or p {return Error(p.render())}
  if answer==42 {Ok(answer)} else {Error("wrong child value")}
 }
 async body(s:w.Scope):Result[Nat,Str] {
  task <- w.spawn(s,@parent,Context(s,42)) or p {return Error(p.render())}
  Ok(42)
 }`+printMain(),'42\n');
 for(const [name,opts,expected] of [
  ['bytes',options(32,64,1024),'bytes'],
  ['nodes',options(32,64,1048576,1),'nodes'],
  ['work',options(32,64,1048576,4096,20),'work'],
  ['depth',options(32,64,1048576,4096,65536,1),'depth']
 ]) {
  saved('transfer-'+name,imports+`async consume(values:[Str]):Result[Nat,Str] {Ok(42)}
   pure transfer_kind(problem:w.SpawnError):Str {
    match problem {
     w.SpawnError.InvalidContext(reason)=>match reason {
      w.TransferError.ByteLimit()=>"bytes",w.TransferError.NodeLimit()=>"nodes",
      w.TransferError.WorkLimit()=>"work",w.TransferError.DepthLimit()=>"depth",
      w.TransferError.InvalidSchema()=>"schema",w.TransferError.InvalidCapability()=>"capability"
     },
     w.SpawnError.InvalidOptions(p)=>"options",w.SpawnError.ScopeClosed()=>"closed",
     w.SpawnError.ForeignScope()=>"foreign",w.SpawnError.AtCapacity(limit)=>"capacity",w.SpawnError.InvalidHandler()=>"handler"
    }
   }
   async body(s:w.Scope):Result[Nat,Str] {
    match w.spawn(s,@consume,["${'x'.repeat(1200)}","two","three"]) {
     Error(p)=>if transfer_kind(p)=="${expected}" {Ok(42)} else {Error(transfer_kind(p))},
     Ok(task)=>Error("transfer limit was ignored")
    }
   }`+printMain('w.FailurePolicy.Isolate()',opts),'42\n');
 }
 saved('bounded-summary',imports+`async body(s:w.Scope):Result[Nat,Str] {
  task <- w.spawn(s,@fail,1,options:w.SpawnOptions(Some("label"))) or p {return Error(p.render())}
  Ok(0)
 }
 pure valid_summary(problem:w.ScopeError[Str]):Bool {
  match problem {
   w.ScopeError.UnobservedFailure(report)=>report.total==1 && report.first.preview=="exp" && report.first.truncated && report.first.label==Some("label"),
   w.ScopeError.InvalidOptions(p)=>false,w.ScopeError.DeadlineBeforeStart()=>false,w.ScopeError.Deadline()=>false,
   w.ScopeError.Cancelled()=>false,w.ScopeError.Body(p)=>false,w.ScopeError.TaskFailed(p)=>false,w.ScopeError.Fault(p)=>false
  }
 }`+checkedMain(options(32,64,1048576,4096,65536,32,3),'valid_summary(p)'),'true\n');
 saved('shared-depth',imports+`record Graph {first:[Nat],second:[[Nat]]}
 async consume(value:Graph):Result[Nat,Str] {Ok(42)}
 async body(s:w.Scope):Result[Nat,Str] {
  shared=[1]
  match w.spawn(s,@consume,Graph(shared,[shared])) {
   Error(problem)=>match problem {
    w.SpawnError.InvalidContext(reason)=>if reason==w.TransferError.DepthLimit() {Ok(42)} else {Error("wrong limit")},
    w.SpawnError.InvalidOptions(p)=>Error("options"),w.SpawnError.ScopeClosed()=>Error("closed"),
    w.SpawnError.ForeignScope()=>Error("foreign"),w.SpawnError.AtCapacity(limit)=>Error("capacity"),w.SpawnError.InvalidHandler()=>Error("handler")
   },
   Ok(task)=>Error("shared depth bypassed the limit")
  }
 }`+printMain('w.FailurePolicy.Isolate()',options(32,64,1048576,4096,65536,3)),'42\n');
 if(process.argv[4]) {
  const faultArtifact=saved('allocation',imports+`async body(s:w.Scope):Result[Nat,Str] {
   task <- w.spawn(s,@echo,42) or p {return Error(p.render())}
   value <- await w.join(task) or p {return Error(p.render())}
   Ok(value)
  }
  async main():Unit {match await w.scope(@body) {Ok(value)=>(),Error(p)=>()}}`,'');
  const fault=spawnSync(path.resolve(process.argv[4]),['typed-scoped-artifact',faultArtifact],{encoding:'utf8',env,timeout:90000});
  assert.ifError(fault.error);assert.equal(fault.status,0,fault.stdout+fault.stderr);
  assert.match(fault.stdout,/allocation failures: ok/);
 }
 // v10 cannot reinterpret a scoped operation. No source is needed for this check.
 const wire=fs.readFileSync(artifact);wire.writeUInt16BE(10,9);fs.writeFileSync(artifact,wire);
 const refused=spawnSync('./panack-vm',['check',artifact],{encoding:'utf8',env});
 assert.equal(refused.status,1);assert.match(refused.stderr,/scoped capabilities require bytecode v11/);
 console.log(`public worker source/saved cases: ${cases} passed`);
} finally {fs.rmSync(dir,{recursive:true,force:true});}
