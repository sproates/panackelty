const legacyBaseline = require('./legacy_baseline.cjs');
const assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const writer=path.resolve(process.argv[2]),harness=path.resolve(process.argv[3]);
const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-invocation-'));let sequence=0;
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
 const artifact=path.join(root,'saved.bc'),wire=Buffer.from(hex,'hex');assert.equal(wire.readUInt16BE(9),10);assert.equal(fs.readFileSync(legacy).readUInt16BE(9),9);fs.writeFileSync(artifact,wire);fs.rmSync(dir,{recursive:true});
 run('./panack-vm',['check',artifact]);run('./panack-vm',['run',artifact]);run(harness,[legacy,mode.replace('typed-','legacy-')]);run(harness,[artifact,mode]);
}
try {
 for(const async of [false,true]){
  const wait=async?'await ':'';
  compile(`import stdlib/time${async?'/async':''} as time
import stdlib/environment${async?'/async':''} as environment
import stdlib/${async?'async_host':'host'} as host
import stdlib/time/errors::{SleepErrorKind.NegativeDuration,SleepErrorKind.DurationTooLarge}
record Box[T] {value:T}
pure main():Bool {retain=@entry;true}
${async?'async ':''}entry():Box[Nat] {
 present=${wait}environment.get("PANACK_TYPED_VALUE")
 empty=${wait}environment.get("PANACK_TYPED_EMPTY")
 missing=${wait}environment.get("PANACK_TYPED_MISSING")
 arguments=${wait}host.arguments()
 before <- ${wait}time.now() or problem {return Box(10)}
 waited=${wait}time.sleep(time.milliseconds(1))
 after <- ${wait}time.now() or problem {return Box(11)}
 zero=${wait}time.sleep(time.nanoseconds(0))
 negative=${wait}time.sleep(time.nanoseconds(-1))
 excessive=${wait}time.sleep(time.seconds(31536001))
 ${async?`output=await host.stdout("typed invocation out")
 error=await host.stderr("typed invocation err")
 too_large=await host.stdout("${'x'.repeat(16385)}")`:''}
 checks=[present==Some("present") && empty==Some("") && missing==None(),
  arguments==["first","second"],
  waited==Ok(()) && zero==Ok(()) && !after.is_before(before) && after.difference(before).as_nanoseconds()>=0,
  match negative {Error(problem)=>problem.kind==NegativeDuration() && problem.duration==time.nanoseconds(-1) && problem.native.code=="negative_duration",Ok(value)=>false},
  match excessive {Error(problem)=>problem.kind==DurationTooLarge() && problem.native.code=="out_of_range",Ok(value)=>false}
  ${async?',output==Ok(()) && error==Ok(()),match too_large {Error(problem)=>problem.code=="out_of_range",Ok(value)=>false}':''}]
 mut answer=7
 for index in 0..checks.len() {if !checks[index] {answer=100+index;break}}
 Box(answer)
}`,{mode:async?'typed-invocation-async':'typed-invocation-sync'});
 }
 for(const[source,diagnostic]of[
  ['import stdlib/environment as environment\nasync bad():Option[Str] {environment.get("VALUE")}',/async function cannot call ordinary function .*get; import stdlib\/environment\/async/],
  ['import stdlib/environment as environment\npure bad():Option[Str] {environment.get("VALUE")}',/pure function cannot call impure function .*get/],
  ['import stdlib/time as time\nasync bad():Result[Unit,time.SleepError] {time.sleep(time.nanoseconds(0))}',/async function cannot call blocking function .*sleep/],
  ['import stdlib/host::{HostError}\nbad(duration:Duration):Result[Unit,HostError] {host_sleep(duration)}',/removed global primitive: host_sleep/],
 ]){
  const dir=path.join(root,'negative-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source+'\npure main():Bool {true}');
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};assert.match(run('./panack-vm',['run',writer,'--project',input],env,4),diagnostic);
 }
 console.log('typed invocation services: all11 operations, environment/arguments, timer errors, output and v9/v10 parity passed');
}finally{fs.rmSync(root,{recursive:true,force:true});}
