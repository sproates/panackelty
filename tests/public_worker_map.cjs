const assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-worker-map-'));
const compiler=path.resolve(process.env.PANACK_TEST_COMPILER||'bootstrap/compiler-v10.bc');
const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib')};
const base=`import stdlib/workers as w
import stdlib/console/async as console
import stdlib/host/async as host
import stdlib/time as time
import stdlib/time/async as clock
async twice(n:Nat):Result[Nat,Str] {Ok(n*2)}
`;
function run(args){const r=spawnSync('./panack-vm',args,{env,encoding:'utf8',timeout:30000});assert.ifError(r.error);assert.equal(r.status,0,r.stdout+r.stderr);return r;}
let count=0,passed=false;
function check(name,code){const file=path.join(dir,name+'.panack'),bc=path.join(dir,name+'.bc');fs.writeFileSync(file,base+code);const source=run(['run',compiler,'run',file]);assert.equal(source.stdout,'ok\n');assert.equal(source.stderr,'');run(['run',compiler,'compile',file,'-o',bc]);fs.unlinkSync(file);run(['check',bc]);const saved=run(['run',bc]);assert.equal(saved.stdout,'ok\n');assert.equal(saved.stderr,'');count++;console.log('passed '+name);}
const success=body=>`async main():Unit {${body}\n written=await console.write_line("ok"); ()}`;
try {
 check('ordered',success(`report <- await w.map([3,1,2],@twice) or p {written=await console.write_error_line(p.render()); await host.exit(1)}
 if report.outcomes!=[w.MapOutcome.Succeeded(6),w.MapOutcome.Succeeded(2),w.MapOutcome.Succeeded(4)] || report.stopped {await host.exit(2)}`));
 check('empty',success(`inputs:[Nat]=[];report <- await w.map(inputs,@twice) or p {await host.exit(1)}
 if report.outcomes.len()!=0 || report.stopped {await host.exit(2)}`));
 check('typed-errors',`enum Problem { Odd(Nat) }
 async even(n:Nat):Result[Nat,Problem] {if n%2==1 {Error(Odd(n))} else {Ok(n)}}
 `+success(`report <- await w.map([1,2,3,4],@even,options:{..w.map_defaults(),policy:w.MapPolicy.CollectErrors(),capacity:1}) or p {written=await console.write_error_line(p.render());await host.exit(1)}
 if report.outcomes!=[w.MapOutcome.Failed(Odd(1)),w.MapOutcome.Succeeded(2),w.MapOutcome.Failed(Odd(3)),w.MapOutcome.Succeeded(4)] || report.stopped {await host.exit(2)}`));
 check('captured-handler',success(`factor=7; handler=async (n:Nat):Result[Nat,Str] => Ok(n*factor)
 report <- await w.map([2,3],handler) or p {await host.exit(1)}
 if report.outcomes!=[w.MapOutcome.Succeeded(14),w.MapOutcome.Succeeded(21)] {await host.exit(2)}`));
 check('bounded-many',success(`mut inputs:[Nat]=[];for n in 0..128 {inputs=inputs.append(n)}
 report <- await w.map(inputs,@twice,options:{..w.map_defaults(),max_items:128,capacity:1,scope:{..w.scope_defaults(),value_work:262144}}) or p {written=await console.write_error_line(p.render());await host.exit(1)}
 if report.outcomes.len()!=128 || report.stopped {await host.exit(2)}
 for n in 0..128 {if report.outcomes[n]!=w.MapOutcome.Succeeded(n*2) {await host.exit(3)}}`));
 check('invalid-options',`async forbidden(n:Nat):Result[Nat,Str] {written=await console.write_line("MUST NOT RUN");Ok(n)}
 `+success(`defaults=w.map_defaults()
 for options in [{..defaults,jobs:0},{..defaults,jobs:17},{..defaults,capacity:0},{..defaults,capacity:65},{..defaults,max_items:0},{..defaults,report_bytes:0},{..defaults,report_bytes:defaults.scope.snapshot_bytes+1},{..defaults,scope:{..defaults.scope,channels:2}}] {
 result=await w.map([1],@forbidden,options:options)
 match result {Ok(value)=>await host.exit(1),Error(problem)=>{if !problem.render().starts_with("Invalid map option") {await host.exit(2)}}}}
 if await w.map([1,2],@forbidden,options:{..defaults,max_items:1})!=Error(w.MapError.InputLimit(1)) {await host.exit(3)}`));
 check('report-limit',success(`result=await w.map([1,2,3],@twice,options:{..w.map_defaults(),report_bytes:1})
 match result {Ok(value)=>await host.exit(1),Error(problem)=>{if !problem.render().starts_with("Map report exceeds") {written=await console.write_error_line(problem.render());await host.exit(2)}}}`));
 check('stop',`async fail(n:Nat):Result[Nat,Str] {if n==0 {Error("bad")} else {while true {} Ok(n)}}
 `+success(`report <- await w.map([0,1,2,3,4],@fail,options:{..w.map_defaults(),jobs:1,capacity:1}) or p {written=await console.write_error_line(p.render());await host.exit(1)}
 if !report.stopped || report.outcomes.len()!=5 || report.outcomes[0]!=w.MapOutcome.Failed("bad") || report.outcomes[4]!=w.MapOutcome.NotStarted() {await host.exit(2)}
 for n in 1..5 {if report.outcomes[n]!=w.MapOutcome.Cancelled() && report.outcomes[n]!=w.MapOutcome.NotStarted() {await host.exit(3)}}`));
 check('deadline',`async wait(n:Nat):Result[Nat,Str] {while true {} Ok(n)}
 `+success(`result=await w.map([1,2],@wait,options:{..w.map_defaults(),scope:{..w.scope_defaults(),deadline:Some(time.milliseconds(5))}})
 if result!=Error(w.MapError.Deadline()) && result!=Error(w.MapError.DeadlineBeforeStart()) {await host.exit(1)}`));
 check('out-of-order',`async delayed(n:Nat):Result[Nat,Str] {await clock.sleep(time.milliseconds(if n==1 {30} else if n==2 {20} else {10})) or p {return Error(p.render())};Ok(n)}
 `+success(`report <- await w.map([1,2,3],@delayed) or p {await host.exit(1)}
 if report.outcomes!=[w.MapOutcome.Succeeded(1),w.MapOutcome.Succeeded(2),w.MapOutcome.Succeeded(3)] {await host.exit(2)}`));
 check('claimed-cancellation',`async body(owner:w.Scope):Result[Nat,Str] {
 gate <- w.channel[Unit](owner,1) or p {return Error(p.render())}
 input=gate.receiver; output=gate.sender
 handler=async (n:Nat):Result[Nat,Str] => {
  if n==0 {received <- await w.receive(input) or p {return Error(p.render())};return Error("stop")}
  if n==1 {await w.send(output,()) or p {return Error(p.render())}}
  await clock.sleep(time.seconds(30)) or p {return Error(p.render())};Ok(n)
 }
 report <- await w.map([0,1,2,3,4],handler,options:{..w.map_defaults(),jobs:2,capacity:1}) or p {return Error(p.render())}
 if report.outcomes[0]!=w.MapOutcome.Failed("stop") || report.outcomes[1]!=w.MapOutcome.Cancelled() || report.outcomes[4]!=w.MapOutcome.NotStarted() || !report.stopped {return Error("claim classification")}
 Ok(42)
 }`+success(`answer <- await w.scope(@body) or p {written=await console.write_error_line(p.render());await host.exit(1)}
 if answer!=42 {await host.exit(2)}`));
 check('infrastructure-transfer',`async large(n:Nat):Result[Str,Str] {Ok("${'x'.repeat(12000)}")}
 `+success(`result=await w.map([1,2,3],@large,options:{..w.map_defaults(),policy:w.MapPolicy.CollectErrors(),scope:{..w.map_defaults().scope,value_bytes:4096}})
 match result {Ok(value)=>await host.exit(1),Error(problem)=>{if !problem.render().starts_with("Map infrastructure failed") {written=await console.write_error_line(problem.render());await host.exit(2)}}}`));
 check('trap',`async broken(n:Nat):Result[Nat,Str] {values:[Nat]=[];Ok(values[n])}
 `+success(`result=await w.map([1,2],@broken,options:{..w.map_defaults(),policy:w.MapPolicy.CollectErrors()})
 mut found=false;for id in 1..8 {if result==Error(w.MapError.Fault(w.WorkerFault(w.WorkerFaultKind.Trap(),id,None()))) {found=true}}
 if !found {await host.exit(1)}`));
 check('aggregate-report-limit',`async text(n:Nat):Result[Str,Str] {Ok("${'x'.repeat(512)}")}
 `+success(`mut inputs:[Nat]=[];for n in 0..16 {inputs=inputs.append(n)}
 result=await w.map(inputs,@text,options:{..w.map_defaults(),report_bytes:4096})
 match result {Ok(value)=>await host.exit(1),Error(problem)=>{if !problem.render().starts_with("Map report exceeds") {written=await console.write_error_line(problem.render());await host.exit(2)}}}`));
 check('committed-before-stop',`async process(n:Nat):Result[Nat,Str] {if n==0 {Ok(42)} else if n==1 {Error("stop")} else {while true {} Ok(n)}}
 `+success(`for repeat in 0..8 {
 report <- await w.map([0,1,2,3],@process,options:{..w.map_defaults(),jobs:1,capacity:1}) or p {await host.exit(1)}
 if report.outcomes[0]!=w.MapOutcome.Succeeded(42) || report.outcomes[1]!=w.MapOutcome.Failed("stop") || !report.stopped {await host.exit(2)}}`));
 check('parent-cancellation',`async wait(n:Nat):Result[Nat,Str] {await clock.sleep(time.seconds(30)) or p {return Error(p.render())};Ok(n)}
 async run_map(n:Nat):Result[Unit,Str] {report <- await w.map([n],@wait) or p {return Error(p.render())};Ok(())}
 async body(owner:w.Scope):Result[Nat,Str] {
 task <- w.spawn(owner,@run_map,1) or p {return Error(p.render())}
 await clock.sleep(time.milliseconds(10)) or p {return Error(p.render())}
 w.cancel(task) or p {return Error(p.render())}
 if await w.join(task)!=Error(w.JoinError.Cancelled()) {return Error("child map did not cancel")}
 Ok(42)
 }`+success(`if await w.scope(@body)!=Ok(42) {await host.exit(1)}`));
 passed=true;console.log('worker map source/saved cases: '+count+' passed');
} finally {if(passed)fs.rmSync(dir,{recursive:true,force:true});else console.error('Retained fixture: '+dir);}
