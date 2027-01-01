// Source/saved replay and a fixed measurement matrix. Panackelty performs the
// actual work; this existing-style harness launches it and checks the evidence.
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const {spawnSync}=require('node:child_process');
const root=process.cwd(),compiler=path.resolve(process.argv[2]||'bootstrap/compiler-v10.bc');
const timing=path.resolve(process.argv[3]||'build/vm/pw2_measure');
const observer=path.resolve(process.argv[4]||'build/fault/pw2_measure');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-pool-'));
const original=fs.readFileSync('examples/concurrency/streaming_pool/pool.panack','utf8');
const env={...process.env,PANACKELTY_STDLIB_PATH:path.join(root,'src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
const imports=`import "pool.panack" as pool
import stdlib/workers as w
import stdlib/console/async as console
import stdlib/host/async as host
import stdlib/time as time
`;
const main=`async main():Unit {
 answer=await entry()
 if answer!=42 {await host.exit(1)}
 written=await console.write_line("42")
 ()
}`;
function command(binary,args,expected=0,timeout=60000) {
 const r=spawnSync(binary,args,{encoding:'utf8',env,timeout});
 assert.ifError(r.error);assert.equal(r.status,expected,r.stdout+r.stderr);return r.stdout;
}
let cases=0;
function compile(name,body,module=original,replay=true) {
 const project=path.join(dir,name);fs.mkdirSync(project);
 const file=path.join(project,'main.panack'),bc=path.join(dir,name+'.bc');
 fs.writeFileSync(path.join(project,'pool.panack'),module);fs.writeFileSync(file,imports+body+'\n'+main);
 if(replay) assert.equal(command('./panack-vm',['run',compiler,'run',file]),'42\n',name);
 command('./panack-vm',['run',compiler,'compile',file,'-o',bc]);
 fs.rmSync(project,{recursive:true,force:true});
 command('./panack-vm',['check',bc]);
 if(replay) assert.equal(command('./panack-vm',['run',bc]),'42\n',name);
 cases++;return bc;
}
function fixture(count,jobs,capacity,cycles=1) {
 const total=count*(count+1)*(2*count+1)/6;
 return `async body(scope:w.Scope):Result[Nat,Str] {
  for cycle in 0..${cycles} {
   report <- await pool.run(scope,pool.Config(${count},${jobs},${capacity})) or p {return Error(p)}
   if report.count!=${count} || report.total!=${total} {return Error("wrong report")}
  }
  Ok(42)
 }
 async entry():Nat {
  match await w.scope(@body,options:{..w.scope_defaults(),active_tasks:${jobs+3},task_records:${jobs+3},channels:2,queued_messages:${capacity*2}}) {
   Ok(answer)=>answer, Error(problem)=>0
  }
 }`;
}
function observed(name,bc,mode,capacity) {
 const output=command(observer,[mode,bc,String(capacity)],0,90000);
 const rows=output.trim().split('\n').filter(l=>l.startsWith('sample=')).map(line=>Object.fromEntries(line.split(' ').map(pair=>{const [k,v]=pair.split('=');return [k,Number(v)];})));
 assert.equal(rows.length,7);for(const row of rows){assert.equal(row.retained_allocations,0);assert.equal(row.retained_bytes,0);}
 const max=key=>Math.max(...rows.map(r=>r[key]));
 console.log(JSON.stringify({observation:name,repeats:rows.length,peak_extra_bytes:max('peak_extra_bytes'),channels:max('channels'),buffered:max('buffered'),pending_sends:max('pending_sends'),pending_receives:max('pending_receives'),snapshot_bytes:max('snapshot_bytes'),full_polls:max('full_polls'),polls:max('polls'),retained_allocations:0,retained_bytes:0}));
 return rows;
}
function timed(name,bc,capacity,items,messages) {
 let cold=[],warm=[],decode=[];
 for(let process=0;process<3;process++) {
  const output=command(timing,['timing',bc,String(capacity)]);
  decode.push(Number(output.match(/decode_verify_ns=(\d+)/)[1]));
  const samples=[...output.matchAll(/execute_destroy_ns=(\d+)/g)].map(m=>Number(m[1]));
  assert.equal(samples.length,7);cold.push(samples[0]);warm.push(...samples.slice(1));
 }
 warm.sort((a,b)=>a-b);const median=(warm[8]+warm[9])/2;
 const row={timing:name,items,messages,decode_ns:[Math.min(...decode),Math.max(...decode)],cold_ns:[Math.min(...cold),Math.max(...cold)],warm_samples:18,warm_median_ns:median,warm_ns:[warm[0],warm.at(-1)],items_per_second:items*1e9/median,messages_per_second:messages*1e9/median};
 console.log(JSON.stringify(row));return row;
}
try {
 const example=path.join(dir,'example');fs.mkdirSync(example);
 const entry=path.join(example,'main.panack'),savedExample=path.join(dir,'example.bc');
 fs.writeFileSync(path.join(example,'pool.panack'),original);
 fs.copyFileSync('examples/concurrency/streaming_pool/main.panack',entry);
 assert.equal(command('./panack-vm',['run',compiler,'run',entry]),'6 results; total 91\n');
 command('./panack-vm',['run',compiler,'compile',entry,'-o',savedExample]);
 fs.rmSync(example,{recursive:true,force:true});command('./panack-vm',['check',savedExample]);
 assert.equal(command('./panack-vm',['run',savedExample]),'6 results; total 91\n');cases++;
 // Empty input closes all waiting consumers. 16 workers exercises the supported
 // example bound; capacity-one matrices force useful work beyond queue capacity.
 const matrix=[[0,2,1],[6,2,2],[64,1,1],[64,2,1],[64,4,1],[32,16,2],[64,2,8]];
 const artifacts=new Map();
 for(const [count,jobs,capacity] of matrix) {
  const name=`pool-${count}-${jobs}-${capacity}`;
  artifacts.set(name,compile(name,fixture(count,jobs,capacity)));
 }
 observed('empty',artifacts.get('pool-0-2-1'),'drain',1);
 observed('pool-64-2-1',artifacts.get('pool-64-2-1'),'saturated',1);
 const repeated=compile('retire-40',fixture(8,2,1,40));
 observed('retire-40',repeated,'saturated',1);
 // Delayed consumption forces queue pressure before a later transform fails.
 const delayed=original.replace('  mut seen: Set[Nat] = set()', '  mut delay: Nat = 0\n  while delay < 1000 {delay += 1}\n  mut seen: Set[Nat] = set()');
 assert.notEqual(delayed,original);
 for(const [name,change,accept] of [
  ['failure','if value == 3 {return Error("injected transform failure")}\n        result = value * value','w.ScopeError.TaskFailed(summary)=>42'],
  ['trap','values:[Nat]=[]\n        result = if value == 3 {values[value]} else {value * value}','w.ScopeError.Fault(fault)=>if fault.kind==w.WorkerFaultKind.Trap() {42} else {0}']
 ]) {
  const module=delayed.replace('result = value * value',change);assert.notEqual(module,delayed);
  const bc=compile(name,`async body(scope:w.Scope):Result[pool.Summary,Str] {await pool.run(scope,pool.Config(32,2,1))}
   async entry():Nat {match await w.scope(@body) {Ok(report)=>0,Error(problem)=>match problem {
    ${accept}, ${name==='failure'?'w.ScopeError.Fault(fault)=>0,':'w.ScopeError.TaskFailed(summary)=>0,'}
    w.ScopeError.AtCapacity(limit)=>0,w.ScopeError.InvalidOptions(p)=>0,w.ScopeError.DeadlineBeforeStart()=>0,w.ScopeError.Deadline()=>0,
    w.ScopeError.Cancelled()=>0,w.ScopeError.Body(p)=>0,w.ScopeError.UnobservedFailure(p)=>0
   }}}`,module);
  observed(name,bc,'failure',1);
 }
 const admission=compile('admission',`async body(scope:w.Scope):Result[pool.Summary,Str] {await pool.run(scope,pool.Config(6,2,1))}
 async entry():Nat {match await w.scope(@body,options:{..w.scope_defaults(),active_tasks:4,task_records:4}) {
  Ok(report)=>0,Error(problem)=>match problem {
   w.ScopeError.Body(message)=>42,w.ScopeError.TaskFailed(p)=>0,w.ScopeError.Fault(p)=>0,
   w.ScopeError.AtCapacity(limit)=>0,w.ScopeError.InvalidOptions(p)=>0,w.ScopeError.DeadlineBeforeStart()=>0,w.ScopeError.Deadline()=>0,
   w.ScopeError.Cancelled()=>0,w.ScopeError.UnobservedFailure(p)=>0
  }
 }}`);
 observed('admission',admission,'observe',1);
 // Independent collector checks reject loss, duplication and corrupted values.
 for(const [name,change] of [['drop','if value != 3 {await workers.send(context.output, Item(value, result)) or problem {return Error(problem.render())}}'],
  ['duplicate','await workers.send(context.output, Item(1, 1)) or problem {return Error(problem.render())}'],
  ['corrupt','await workers.send(context.output, Item(value, result + 1)) or problem {return Error(problem.render())}']]) {
  const module=original.replace('await workers.send(context.output, Item(value, result)) or problem { return Error(problem.render()) }',change);
  assert.notEqual(module,original);
  compile(name,`async body(scope:w.Scope):Result[pool.Summary,Str] {await pool.run(scope,pool.Config(6,2,1))}
   async entry():Nat {match await w.scope(@body) {Ok(report)=>0,Error(problem)=>match problem {
    w.ScopeError.TaskFailed(summary)=>42,w.ScopeError.AtCapacity(limit)=>0,w.ScopeError.InvalidOptions(p)=>0,w.ScopeError.DeadlineBeforeStart()=>0,
    w.ScopeError.Deadline()=>0,w.ScopeError.Cancelled()=>0,w.ScopeError.Body(p)=>0,w.ScopeError.UnobservedFailure(p)=>0,w.ScopeError.Fault(p)=>0
   }}}`,module);
 }
 // Freeze time until the owner observer has seen full queues and a blocked send.
 const blocked=original.replace('  mut seen: Set[Nat] = set()','  while true {}\n  mut seen: Set[Nat] = set()');
 for(const mode of ['deadline','cancel']) {
  const bc=compile(mode,`async body(scope:w.Scope):Result[pool.Summary,Str] {await pool.run(scope,pool.Config(16,2,1))}
   async entry():Nat {match await w.scope(@body,failure:${mode==='cancel'?'w.FailurePolicy.Isolate()':'w.FailurePolicy.CancelOnError()'},options:{..w.scope_defaults(),deadline:Some(time.milliseconds(1))}) {
    Ok(report)=>0,Error(problem)=>match problem {
     w.ScopeError.Deadline()=>${mode==='deadline'?42:0},w.ScopeError.Cancelled()=>${mode==='cancel'?42:0},
     w.ScopeError.TaskFailed(p)=>0,w.ScopeError.AtCapacity(limit)=>0,w.ScopeError.InvalidOptions(p)=>0,w.ScopeError.DeadlineBeforeStart()=>0,
     w.ScopeError.Body(p)=>0,w.ScopeError.UnobservedFailure(p)=>0,w.ScopeError.Fault(p)=>0
    }
   }}`,blocked,false);
  observed(mode,bc,mode,1);
 }
 const count=256,total=count*(count+1)*(2*count+1)/6;
 const serial=compile('serial',`async entry():Nat {
  mut seen:Set[Nat]=set(); mut total:Nat=0
  for value in 1..${count+1} {
   result=value*value
   if value==0 || value>${count} || seen.has(value) || result!=value*value {return 0}
   seen=seen.add(value); total+=result
  }
  if seen.len()==${count} && total==${total} {42} else {0}
 }`);
 const baseline=timed('serial-256',serial,1,count,0);
 for(const [jobs,capacity] of [[1,1],[2,1],[4,1],[2,8]]) {
  const name=`pool-${count}-${jobs}-${capacity}`,bc=compile(name,fixture(count,jobs,capacity));
  const result=timed(name,bc,capacity,count,count*2);
  console.log(JSON.stringify({comparison:name,serial_ratio:result.warm_median_ns/baseline.warm_median_ns}));
  if(jobs===2 && capacity===1) observed(name,bc,'saturated',capacity);
 }
 // One bounded follow-up: fixed setup versus additional message traffic. Reuse
 // the accepted empty/64-item artifacts; do not start a tuning search.
 timed('pool-0-2-1',artifacts.get('pool-0-2-1'),1,0,0);
 timed('pool-64-2-1',artifacts.get('pool-64-2-1'),1,64,128);
 console.log(`Streaming pool acceptance: ${cases} source/saved or controlled-clock fixtures passed.`);
} finally {fs.rmSync(dir,{recursive:true,force:true});}
