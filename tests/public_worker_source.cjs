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
import stdlib/network/tcp/async as tcp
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
  w.ScopeError.AtCapacity(limit)=>"capacity",w.ScopeError.InvalidOptions(problem)=>"options",w.ScopeError.DeadlineBeforeStart()=>"before",
  w.ScopeError.Deadline()=>"deadline",w.ScopeError.Cancelled()=>"cancelled",w.ScopeError.Body(problem)=>"body",
  w.ScopeError.TaskFailed(summary)=>"failed",w.ScopeError.UnobservedFailure(report)=>"unobserved",w.ScopeError.Fault(problem)=>"fault"
 }
}
pure expected_fault(problem:w.ScopeError[Str],exiting:Bool):Bool {
 match problem {
  w.ScopeError.Fault(f)=>if exiting {f.kind==w.WorkerFaultKind.Exit() && f.exit_status==Some(7)}
    else {f.kind==w.WorkerFaultKind.Trap() && f.exit_status==None()},
  w.ScopeError.AtCapacity(limit)=>false,w.ScopeError.InvalidOptions(p)=>false,w.ScopeError.DeadlineBeforeStart()=>false,
  w.ScopeError.Deadline()=>false,w.ScopeError.Cancelled()=>false,w.ScopeError.Body(p)=>false,
  w.ScopeError.TaskFailed(p)=>false,w.ScopeError.UnobservedFailure(p)=>false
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
 if((sourceReplay || ['capture','generic-capture','recover'].includes(name)) && compiler)
  assert.equal(run(['run',compiler,'run',file]),expected);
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
  ['unsupported','reply=await tcp.exchange("127.0.0.1",1,"unused".encode_utf8(),1,time.milliseconds(10)); Ok(0)','w.FailurePolicy.Isolate()','fault'],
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
   w.ScopeError.AtCapacity(limit)=>false,w.ScopeError.InvalidOptions(p)=>false,w.ScopeError.DeadlineBeforeStart()=>false,w.ScopeError.Deadline()=>false,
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
 saved('competing-joins',imports+`
 async claim(task:w.Task[Nat,Str]):Result[Nat,Str] {
  match await w.join(task) {
   Ok(value)=>Ok(value), Error(problem)=>if join_kind(problem)=="joined" {Ok(0)} else {Error(problem.render())}
  }
 }
 async body(s:w.Scope):Result[Nat,Str] {
  target <- w.spawn(s,@echo,42) or p {return Error(p.render())}
  a <- w.spawn(s,@claim,target) or p {return Error(p.render())}
  b <- w.spawn(s,@claim,target) or p {return Error(p.render())}
  first <- await w.join(a) or p {return Error(p.render())}
  second <- await w.join(b) or p {return Error(p.render())}
  if first+second==42 {Ok(42)} else {Error("join was delivered twice")}
 }`+printMain(),'42\n',true);
 saved('cancel-waiting-join',imports+`
 async waiter(task:w.Task[Nat,Str]):Result[Nat,Str] {
  value <- await w.join(task) or p {return Error(p.render())}
  Ok(value)
 }
 async body(s:w.Scope):Result[Nat,Str] {
  target <- w.spawn(s,@forever,1) or p {return Error(p.render())}
  waiting <- w.spawn(s,@waiter,target) or p {return Error(p.render())}
  mut turns:Nat=0
  while turns<1000 {turns+=1}
  claimed=match await w.join(target) {Ok(v)=>false,Error(p)=>join_kind(p)=="joined"}
  if !claimed {return Error("waiter had no claim")}
  cancelled <- w.cancel(waiting) or p {return Error(p.render())}
  stopped <- w.cancel(target) or p {return Error(p.render())}
  a=match await w.join(waiting) {Ok(v)=>false,Error(p)=>join_kind(p)=="cancelled"}
  b=match await w.join(target) {Ok(v)=>false,Error(p)=>join_kind(p)=="cancelled"}
  if a && b {Ok(42)} else {Error("abandoned claim was not released")}
 }`+printMain(),'42\n',true);
 saved('cancel-committed',imports+`async body(s:w.Scope):Result[Nat,Str] {
  task <- w.spawn(s,@echo,42) or p {return Error(p.render())}
  mut turns:Nat=0
  while turns<1000 {turns+=1}
  cancelled <- w.cancel(task) or p {return Error(p.render())}
  value <- await w.join(task) or p {return Error(p.render())}
  Ok(value)
 }`+printMain(),'42\n',true);
 saved('saturated-unobserved',imports+`async body(s:w.Scope):Result[Nat,Str] {
  a <- w.spawn(s,@fail,1) or p {return Error(p.render())}
  b <- w.spawn(s,@fail,2) or p {return Error(p.render())}
  match w.spawn(s,@echo,3) {Error(p)=>if p==w.SpawnError.AtCapacity(w.LimitKind.TaskRecords()) {Ok(42)} else {Error("wrong limit")},Ok(t)=>Error("record limit ignored")}
 }`+checkedMain(options(3,3),'scope_kind(p)=="unobserved"'),'true\n',true);
 for(const [name,handler] of [['trap','values:[Nat]=[]; Ok(values[value])'],
   ['exit','await host.exit(7); Ok(value)']]) {
  saved('public-'+name,imports+`async broken(value:Nat):Result[Nat,Str] {${handler}}
   async body(s:w.Scope):Result[Nat,Str] {
    t <- w.spawn(s,@broken,0) or p {return Error(p.render())}
    value <- await w.join(t) or p {return Error(p.render())}
    Ok(value)
   }`+checkedMain(options(),`expected_fault(p,${name==='exit'})`),'true\n',true);
 }
 // Concrete public calls must diagnose containment, not defer known escapes to
 // runtime. Generic wrappers below separately exercise the runtime defence.
 if(compiler) for(const [name,decl,type,value,setup=''] of [
  ['direct','','w.Scope','s'],
  ['record','record Box {scope:w.Scope}','Box','Box(s)'],
  ['array','','[w.Scope]','[s]'],
  ['generic','record Box[T] {value:T}','Box[w.Scope]','Box(s)'],
  ['variant','enum Box {Held(w.Scope)}','Box','Box.Held(s)'],
  ['task','','w.Task[Nat,Str]','task','task <- w.spawn(s,@echo,1) or p {return Error(p.render())};'],
  ['closure','','Fn[w.Scope]','() => s'],
 ]) {
  const file=path.join(dir,'escape-'+name+'.panack');
  fs.writeFileSync(file,imports+decl+`\nasync body(s:w.Scope):Result[${type},Str] {${setup} Ok(${value})}
   async main():Unit {value=await w.scope(@body); ()}`);
  const refused=spawnSync('./panack-vm',['run',compiler,'compile',file,'-o',path.join(dir,'refused.bc')],{encoding:'utf8',env});
  assert.equal(refused.status,1,refused.stdout+refused.stderr);
  assert.match(refused.stderr,/worker results cannot contain capabilities, callables or State/,name);
  assert.ok(!fs.existsSync(path.join(dir,'refused.bc'))); cases++;
 }
 if(compiler) for(const [name,source] of [
  ['error-payload',`async body(s:w.Scope):Result[Nat,w.Scope] {Error(s)}
   async main():Unit {result=await w.scope(@body); ()}`],
  ['spawn-result',`async bad(s:w.Scope):Result[w.Scope,Str] {Ok(s)}
   async body(s:w.Scope):Result[Nat,Str] {result=w.spawn(s,@bad,s); Ok(42)}
   async main():Unit {result=await w.scope(@body); ()}`],
 ]) {
  const file=path.join(dir,name+'.panack'),output=path.join(dir,'refused.bc');
  fs.writeFileSync(file,imports+source);
  const refused=spawnSync('./panack-vm',['run',compiler,'compile',file,'-o',output],{encoding:'utf8',env});
  assert.equal(refused.status,1,refused.stdout+refused.stderr);
  assert.match(refused.stderr,/worker results cannot contain capabilities, callables or State/);
  assert.ok(!fs.existsSync(output));cases++;
 }
 if(process.env.PANACK_PW1_ACCEPTANCE) {
  const entry=(body)=>`async main():Nat {match await w.scope(@body,failure:w.FailurePolicy.Isolate()) {
   Ok(value)=>value,Error(problem)=>0}}\n${body}`;
  const fixtures=[
   ['empty',entry('async body(s:w.Scope):Result[Nat,Str] {Ok(42)}')],
   ['one',entry(`async body(s:w.Scope):Result[Nat,Str] {
    task <- w.spawn(s,@echo,42) or p {return Error(p.render())}
    answer <- await w.join(task) or p {return Error(p.render())}
    Ok(answer)
   }`)],
   ['channel',entry(`async produce(output:w.Sender[Nat]):Result[Unit,Str] {
    await w.send(output,42) or p {return Error(p.render())}; Ok(())
   }
   async body(s:w.Scope):Result[Nat,Str] {
    c <- w.channel[Nat](s,1) or p {return Error(p.render())}
    task <- w.spawn(s,@produce,c.sender) or p {return Error(p.render())}
    value <- await w.receive(c.receiver) or p {return Error(p.render())}
    await w.join(task) or p {return Error(p.render())}
    w.close(c.sender) or p {return Error(p.render())}
    w.release_channel(c) or p {return Error(p.render())}
    Ok(value ?? 0)
   }`)],
   ['channel-cancel',entry(`async blocked(output:w.Sender[Nat]):Result[Unit,Str] {
    await w.send(output,9) or p {return Error(p.render())}; Ok(())
   }
   async body(s:w.Scope):Result[Nat,Str] {
    c <- w.channel[Nat](s,1) or p {return Error(p.render())}
    await w.send(c.sender,42) or p {return Error(p.render())}
    task <- w.spawn(s,@blocked,c.sender) or p {return Error(p.render())}
    marker <- w.spawn(s,@echo,0) or p {return Error(p.render())}
    await w.join(marker) or p {return Error(p.render())}
    w.cancel(task) or p {return Error(p.render())}
    match await w.join(task) {Ok(v)=>{return Error("cancel missing")},Error(p)=>{}}
    value <- await w.receive(c.receiver) or p {return Error(p.render())}
    w.close(c.sender) or p {return Error(p.render())}
    w.release_channel(c) or p {return Error(p.render())}
    Ok(value ?? 0)
   }`)],
   ['deadline',`async body(s:w.Scope):Result[Nat,Str] {while true {} Ok(0)}
    async main():Nat {
     match await w.scope(@body,options:${options(32,64,1048576,4096,65536,32,4096,'Some(time.milliseconds(1))')}) {
      Ok(value)=>0,Error(problem)=>if scope_kind(problem)=="before" {1} else if scope_kind(problem)=="deadline" {2} else {0}
     }
    }`],
   ['cancel',entry(`async body(s:w.Scope):Result[Nat,Str] {
    task <- w.spawn(s,@forever,42) or p {return Error(p.render())}
    cancelled <- w.cancel(task) or p {return Error(p.render())}
    match await w.join(task) {Ok(value)=>Error("cancel missing"),Error(p)=>if join_kind(p)=="cancelled" {Ok(42)} else {Error(p.render())}}
   }`)],
   ['saturated',`async body(s:w.Scope):Result[Nat,Str] {
    a <- w.spawn(s,@fail,1) or p {return Error(p.render())}
    b <- w.spawn(s,@fail,2) or p {return Error(p.render())}
    match w.spawn(s,@echo,3) {Ok(t)=>Error("limit missing"),Error(p)=>if p==w.SpawnError.AtCapacity(w.LimitKind.TaskRecords()) {Ok(42)} else {Error("wrong limit")}}
   }
   async main():Nat {match await w.scope(@body,failure:w.FailurePolicy.Isolate(),options:${options(3,3)}) {
    Ok(value)=>0,Error(p)=>if scope_kind(p)=="unobserved" {42} else {0}}}`],
  ];
  for(const [name,handler] of [['trap','values:[Nat]=[]; Ok(values[value])'],['exit','await host.exit(7); Ok(value)']]) {
   fixtures.push([name,`async broken(value:Nat):Result[Nat,Str] {${handler}}
    async body(s:w.Scope):Result[Nat,Str] {
     t <- w.spawn(s,@broken,0) or p {return Error(p.render())}
     value <- await w.join(t) or p {return Error(p.render())}
     Ok(value)
    }
    async main():Nat {match await w.scope(@body) {Ok(value)=>0,Error(p)=>if expected_fault(p,${name==='exit'}) {42} else {0}}}`]);
  }
  for(const [name,source] of fixtures) {
   const file=path.join(dir,name+'.panack'),bc=path.join(dir,name+'.bc');
   fs.writeFileSync(file,imports+source.replace('async main():Nat','async entry():Nat')+'\npure main():Unit {()}');
   fs.writeFileSync(bc,Buffer.from(run(['run',writer,'--project',file]).trim(),'hex'));
   fs.unlinkSync(file); run(['check',bc]);
   for(const mode of name==='deadline'?['before','during']:['measure']) {
    const result=spawnSync(process.env.PANACK_PW1_ACCEPTANCE,[mode,bc],{encoding:'utf8',timeout:30000});
    assert.equal(result.status,0,result.stdout+result.stderr); console.log(name+' '+mode+'\n'+result.stdout);
   }
   if(process.env.PANACK_PW1_MEASURE && ['empty','one'].includes(name)) {
    for(let repetition=0;repetition<3;repetition++) {
     const measured=spawnSync(process.env.PANACK_PW1_MEASURE,['timing',bc],{encoding:'utf8',timeout:30000});
     assert.equal(measured.status,0,measured.stdout+measured.stderr);
     console.log(name+' timing repetition='+repetition+'\n'+measured.stdout);
    }
   }
  }
 }
 for(const [name,decl,type,value,setup=''] of [
  ['direct','','w.Scope','s'],['array','','[w.Scope]','[s]'],
  ['record','record Box {scope:w.Scope}','Box','Box(s)'],
  ['variant','enum Box {Held(w.Scope)}','Box','Box.Held(s)'],
  ['task','','w.Task[Nat,Str]','task','task <- w.spawn(s,@echo,1) or p {return Error(p.render())};'],
  ['generic','record Box[T] {value:T}','Box[w.Scope]','Box(s)'],
  ['closure','','Fn[w.Scope]','() => s']
 ]) {
  // This generic forwarding boundary has no concrete T while its body is checked.
  // Saved-bytecode replay must refuse the closed result before it can escape.
  saved('indirect-'+name,imports+decl+`\n
   async invoke[T](handler:AsyncFn[w.Scope,Result[T,Str]]):Result[T,w.ScopeError[Str]] {await w.scope(handler)}
   async body(s:w.Scope):Result[${type},Str] {${setup} Ok(${value})}
   async main():Unit {
    outcome=await invoke(@body)
    valid=match outcome {Ok(value)=>false,Error(problem)=>scope_kind(problem)=="fault"}
    written=await console.write_line("\${valid}"); ()
   }`,'true\n',true);
 }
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
 // Public PW2 channels retain source and source-free saved coverage.
 const channelArtifact=saved('channels-pipeline',fs.readFileSync('examples/concurrency/typed_channels/main.panack','utf8'),'10\n',true);
 if(process.argv[5]) {
  const checked=spawnSync(path.resolve(process.argv[5]),['public-worker-artifact',channelArtifact],{encoding:'utf8',timeout:30000});
  assert.ifError(checked.error);assert.equal(checked.status,0,checked.stdout+checked.stderr);
 }
 saved('channels-drain',imports+`async body(s:w.Scope):Result[Nat,Str] {
  c <- w.channel[Nat](s,1) or p {return Error(p.render())}
  await w.send(c.sender,42) or p {return Error(p.render())}
  w.close(c.sender) or p {return Error(p.render())}
  w.close(c.sender) or p {return Error(p.render())}
  if await w.send(c.sender,9)!=Error(w.ChannelError.Closed()) {return Error("send after close")}
  if w.release_channel(c)!=Error(w.ChannelError.Busy()) {return Error("released buffered message")}
  first <- await w.receive(c.receiver) or p {return Error(p.render())}
  last <- await w.receive(c.receiver) or p {return Error(p.render())}
  if first!=Some(42) || last!=None() {return Error("drain")}
  w.release_channel(c) or p {return Error(p.render())}
  replacement <- w.channel[Nat](s,1) or p {return Error(p.render())}
  if await w.send(c.sender,9)!=Error(w.ChannelError.ChannelReleased()) {return Error("stale sender")}
  if await w.receive(c.receiver)!=Error(w.ChannelError.ChannelReleased()) {return Error("stale receiver")}
  if w.release_channel(c)!=Error(w.ChannelError.ChannelReleased()) {return Error("stale control")}
  Ok(42)
 }`+printMain(),'42\n',true);
 saved('channels-retire',imports+`async body(s:w.Scope):Result[Nat,Str] {
  for i in 0..100 {
   c <- w.channel[Nat](s,1) or p {return Error(p.render())}
   w.close(c.sender) or p {return Error(p.render())}
   w.release_channel(c) or p {return Error(p.render())}
  }
  Ok(42)
 }`+printMain('w.FailurePolicy.Isolate()','{..w.scope_defaults(),channels:1,queued_messages:1}'),'42\n',true);
 saved('channels-delegate',imports+`async body(s:w.Scope):Result[Nat,Str] {
  data <- w.channel[Nat](s,1) or p {return Error(p.render())}
  replies <- w.channel[w.Sender[Nat]](s,1) or p {return Error(p.render())}
  await w.send(replies.sender,data.sender) or p {return Error(p.render())}
  reply <- await w.receive(replies.receiver) or p {return Error(p.render())}
  match reply {None()=>{return Error("missing endpoint")},Some(endpoint)=>{
   await w.send(endpoint,42) or p {return Error(p.render())}
  }}
  answer <- await w.receive(data.receiver) or p {return Error(p.render())}
  Ok(answer ?? 0)
 }`+printMain(),'42\n',true);
 saved('channels-delegated-retirement',imports+`async body(s:w.Scope):Result[Nat,Str] {
  data <- w.channel[Nat](s,1) or p {return Error(p.render())}
  replies <- w.channel[w.Sender[Nat]](s,1) or p {return Error(p.render())}
  await w.send(replies.sender,data.sender) or p {return Error(p.render())}
  w.close(data.sender) or p {return Error(p.render())}
  w.release_channel(data) or p {return Error(p.render())}
  reply <- await w.receive(replies.receiver) or p {return Error(p.render())}
  match reply {None()=>Error("missing endpoint"),Some(endpoint)=>{
   if await w.send(endpoint,42)==Error(w.ChannelError.ChannelReleased()) {Ok(42)} else {Error("retired endpoint")}
  }}
 }`+printMain(),'42\n',true);
 for(const [name,worker,fill] of [
  ['send','async blocked(c:w.Sender[Nat]):Result[Unit,Str] {await w.send(c,9) or p {return Error(p.render())}; Ok(())}','await w.send(c.sender,42) or p {return Error(p.render())}'],
  ['receive','async blocked(c:w.Receiver[Nat]):Result[Unit,Str] {value <- await w.receive(c) or p {return Error(p.render())}; Ok(())}','']
 ]) saved('channels-cancel-'+name,imports+worker+`async body(s:w.Scope):Result[Nat,Str] {
  c <- w.channel[Nat](s,1) or p {return Error(p.render())}
  ${fill}
  blocked <- w.spawn(s,@blocked,c.${name==='send'?'sender':'receiver'}) or p {return Error(p.render())}
  marker <- w.spawn(s,@echo,0) or p {return Error(p.render())}
  await w.join(marker) or p {return Error(p.render())}
  w.cancel(blocked) or p {return Error(p.render())}
  if await w.join(blocked)!=Error(w.JoinError.Cancelled()) {return Error("not cancelled")}
  ${name==='receive'?'await w.send(c.sender,42) or p {return Error(p.render())}':''}
  w.close(c.sender) or p {return Error(p.render())}
  v <- await w.receive(c.receiver) or p {return Error(p.render())}
  end <- await w.receive(c.receiver) or p {return Error(p.render())}
  if v!=Some(42) || end!=None() {return Error("cancel changed data")}
  w.release_channel(c) or p {return Error(p.render())}
  Ok(42)
 }`+printMain(),'42\n',true);
 saved('channels-limit',imports+`async body(s:w.Scope):Result[Nat,Str] {
  if !(match w.channel[Nat](s,0) {Ok(c)=>false,Error(p)=>p==w.ChannelError.InvalidOptions(w.OptionProblem("channel","capacity and limits must be positive and fit the scope"))}) {return Error("zero capacity")}
  a <- w.channel[Nat](s,1) or p {return Error(p.render())}
  if !(match w.channel[Nat](s,1) {Ok(c)=>false,Error(p)=>p==w.ChannelError.AtCapacity(w.LimitKind.Channels())}) {return Error("record capacity")}
  Ok(42)
 }`+printMain('w.FailurePolicy.Isolate()','{..w.scope_defaults(),channels:1}'),'42\n',true);
 saved('channels-byte-limit',imports+`async body(s:w.Scope):Result[Nat,Str] {
  c <- w.channel[Str](s,1,options:{..w.channel_defaults(),value_bytes:1}) or p {return Error(p.render())}
  if await w.send(c.sender,"large")!=Error(w.ChannelError.Transfer(w.TransferError.ByteLimit())) {return Error("byte ceiling")}
  Ok(42)
 }`+printMain(),'42\n',true);
 saved('channels-reject-scope-message',imports+`async body(s:w.Scope):Result[Nat,Str] {
  if match w.channel[w.Scope](s,1) {Ok(c)=>false,Error(p)=>p==w.ChannelError.Transfer(w.TransferError.InvalidCapability())} {Ok(42)} else {Error("scope message")}
 }`+printMain(),'42\n',true);
 for(const [field,reason] of [['nodes','NodeLimit'],['work','WorkLimit'],['depth','DepthLimit']]) {
  saved('channels-'+field,imports+`async body(s:w.Scope):Result[Nat,Str] {
   c <- w.channel[[Nat]](s,1,options:{..w.channel_defaults(),${field}:1}) or p {return Error(p.render())}
   if await w.send(c.sender,[1,2])!=Error(w.ChannelError.Transfer(w.TransferError.${reason}())) {return Error("transfer ceiling")}
   Ok(42)
  }`+printMain(),'42\n',true);
 }
 saved('generic-independent-default',imports+`pure choose[T](value:Nat=42):Nat {value}
 async body(s:w.Scope):Result[Nat,Str] {Ok(choose[Str]())}`+printMain(),'42\n',true);
 if(compiler) for(const [name,code,diagnostic] of [
  ['wrong-send','await w.send(c.sender,"wrong")',/Nat|Str|inference/],
  ['wrong-right','await w.receive(c.sender)',/Receiver|Sender|inference/],
  ['private-control','v=c.control',/opaque record representation/],
  ['forge','v=w.Sender[Nat]()',/opaque record construction/],
  ['escape-sender','return Ok(c.sender)',/worker results cannot contain capabilities/],
  ['escape-receiver','return Ok(c.receiver)',/worker results cannot contain capabilities/],
  ['escape-channel','return Ok(c)',/worker results cannot contain capabilities/]
 ]) {
  const file=path.join(dir,name+'.panack');
  const resultType=name==='escape-sender'?'w.Sender[Nat]':name==='escape-receiver'?'w.Receiver[Nat]':name==='escape-channel'?'w.Channel[Nat]':'Nat';
  fs.writeFileSync(file,imports+`async body(s:w.Scope):Result[${resultType},Str] {
   c <- w.channel[Nat](s,1) or p {return Error(p.render())}
   ${code}
   ${name.startsWith('escape-')?'':'Ok(42)'}
  }`+printMain());
  const result=spawnSync('./panack-vm',['run',compiler,'check',file],{env,encoding:'utf8',timeout:30000});
  assert.ifError(result.error);assert.equal(result.status,1,result.stdout+result.stderr);assert.match(result.stderr,diagnostic);cases++;
 }

 if(process.argv[4]) {
  const file=saved('channel-allocation',imports+`async produce(output:w.Sender[Nat]):Result[Unit,Str] {
   await w.send(output,42) or p {return Error(p.render())}; Ok(())
  }
  async body(s:w.Scope):Result[Nat,Str] {
   c <- w.channel[Nat](s,1) or p {return Error(p.render())}
   producer <- w.spawn(s,@produce,c.sender) or p {return Error(p.render())}
   value <- await w.receive(c.receiver) or p {return Error(p.render())}
   await w.join(producer) or p {return Error(p.render())}
   w.close(c.sender) or p {return Error(p.render())}
   w.release_channel(c) or p {return Error(p.render())}
   Ok(value ?? 0)
  }
  async main():Unit {match await w.scope(@body) {Ok(value)=>(),Error(p)=>()}}`,'');
  const fault=spawnSync(path.resolve(process.argv[4]),['typed-scoped-artifact',file],{encoding:'utf8',env,timeout:90000});
  assert.ifError(fault.error);assert.equal(fault.status,0,fault.stdout+fault.stderr);assert.match(fault.stdout,/allocation failures: ok/);
 }
 // v10 cannot reinterpret a scoped operation. No source is needed for this check.
 const wire=fs.readFileSync(artifact);wire.writeUInt16BE(10,9);fs.writeFileSync(artifact,wire);
 const refused=spawnSync('./panack-vm',['check',artifact],{encoding:'utf8',env});
 assert.equal(refused.status,1);assert.match(refused.stderr,/scoped capabilities require bytecode v11/);
 console.log(`public worker source/saved cases: ${cases} passed`);
} finally {fs.rmSync(dir,{recursive:true,force:true});}
