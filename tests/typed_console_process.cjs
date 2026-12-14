const legacyBaseline = require('./legacy_baseline.cjs');
const assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const writer=path.resolve(process.argv[2]),harness=path.resolve(process.argv[3]);
const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-console-process-'));let sequence=0;
function run(command,args,env=process.env,status=0){const r=spawnSync(command,args,{encoding:'utf8',timeout:90000,env});assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;}
function assertProcessOwners(wire){
 let cursor=17;const count=wire.readUInt32BE(cursor);cursor+=20;const records=[];
 for(let i=0;i<count;i++){
  cursor++;const names=[];for(let j=0;j<4;j++){const n=wire.readUInt16BE(cursor);cursor+=2;names.push(wire.subarray(cursor,cursor+n).toString());cursor+=n;}
  const fields=wire.readUInt32BE(cursor+8);cursor+=12;records.push({module:names[2],name:names[3],fields});
 }
 for(const [module,fields]of [['process/legacy.panack',4],['process/types.panack',3]])assert.ok(records.some(r=>r.module===module&&r.name==='ProcessOutput'&&r.fields===fields));
}
function compile(source,{mode}={}){
 const dir=path.join(root,String(sequence++));fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source);
 const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
 const report=run('./panack-vm',['run',writer,'--ordinary-check',input],env);
 assert.doesNotMatch(report,/invalid|deferred|diagnostic:/);
 assert.match(report,/ordinary:[\s\S]*entry: checked[\s\S]*explained:[\s\S]*entry: checked/);
 const hex=run('./panack-vm',['run',writer,'--project',input],env).trim();assert.match(hex,/^(?:[0-9a-f]{2})+$/);
 const legacy=path.join(root,'ordinary.bc');
 legacyBaseline(input, legacy, env);
 const artifact=path.join(root,'saved.bc');const wire=Buffer.from(hex,'hex');assert.equal(wire.readUInt16BE(9),10);assert.equal(fs.readFileSync(legacy).readUInt16BE(9),9);assertProcessOwners(wire);fs.writeFileSync(artifact,wire);fs.rmSync(dir,{recursive:true});
 run('./panack-vm',['check',artifact]);run('./panack-vm',['run',artifact]);run(harness,[legacy,mode.replace('typed-','legacy-')]);run(harness,[artifact,mode]);
}
try {
 for(const async of [false,true]){
  const wait=async?'await ':'';
  compile(`import stdlib/console${async?'/async':''} as console
import stdlib/process${async?'/async':''} as process
import stdlib/process/errors::{ProcessErrorKind.OutputLimitExceeded,ProcessErrorKind.InvalidTimeout,ProcessErrorKind.InvalidEnvironment}
import stdlib/console/errors::{ConsoleErrorKind.InvalidReadLimit,ConsoleErrorKind.OutputTooLarge}
import stdlib/time as time
record Box[T] {value:T}
pure main():Bool {keep=@entry;true}
pure command(executable:Path,root:Path,mode:Str,environment:process.ProcessEnvironment,limit:Nat):process.Command {
 process.Command(executable,["host-helper",mode],"input bytes".encode_utf8(),root,environment,time.milliseconds(5000),limit)
}
pure success(result:Result[process.ProcessOutput,process.ProcessError],stdout:Bytes,stderr:Bytes,status:Nat):Bool {
 match result {Error(problem)=>false,Ok(output)=>output.termination==process.Exited(status) && output.stdout==stdout && output.stderr==stderr}
}
${async?'async ':''}entry(executable:Path,root:Path):Box[Nat] {
 input=${wait}console.read(64)
 eof=${wait}console.read(64)
 invalid=${wait}console.read(0)
 output=${wait}console.write_line("typed out")
 error=${wait}console.write_error_line("typed err")
 empty_output=${wait}console.write("")
 empty_error=${wait}console.write_error("")
 too_large="${'x'.repeat(16385)}"
 limit=${wait}console.write(too_large)
 inherited=process.InheritEnvironment([])
 isolated=process.ExactEnvironment([])
 echo=${wait}process.run(command(executable,root,"echo",inherited,65536))
 streams=${wait}process.run(command(executable,root,"output",inherited,65536))
 status=${wait}process.run(command(executable,root,"exit7",inherited,65536))
 inherited_environment=${wait}process.run(command(executable,root,"environment",inherited,65536))
 empty_environment=${wait}process.run(command(executable,root,"environment",isolated,65536))
 exact_environment=${wait}process.run(command(executable,root,"environment",process.ExactEnvironment(["PANACK_TYPED_ENV=exact"]),65536))
 process_limit=${wait}process.run(command(executable,root,"limit",isolated,1))
 invalid_environment=${wait}process.run(command(executable,root,"echo",process.ExactEnvironment(["REPEATED=one","REPEATED=two"]),65536))
 invalid_timeout=${wait}process.run(process.Command(executable,["host-helper","echo"],"".encode_utf8(),root,isolated,time.nanoseconds(0),65536))
 checks=[match input {Ok(value)=>match value {Some(bytes)=>bytes=="hello".encode_utf8(),None()=>false},Error(problem)=>false} && eof==Ok(None()),
  match invalid {Ok(value)=>false,Error(problem)=>problem.kind==InvalidReadLimit() && problem.native.code=="out_of_range"},
  output==Ok(()) && error==Ok(()) && empty_output==Ok(()) && empty_error==Ok(()),
  match limit {Ok(value)=>false,Error(problem)=>problem.kind==OutputTooLarge()},
  success(echo,"input bytes".encode_utf8(),"".encode_utf8(),0),
  success(streams,"hello".encode_utf8(),"error".encode_utf8(),0),
  success(status,"".encode_utf8(),"".encode_utf8(),7),
  success(inherited_environment,"parent".encode_utf8(),"".encode_utf8(),0),
  success(empty_environment,"".encode_utf8(),"".encode_utf8(),0),
  success(exact_environment,"exact".encode_utf8(),"".encode_utf8(),0),
  match process_limit {Ok(value)=>false,Error(problem)=>problem.kind==OutputLimitExceeded() && problem.native.code=="output_limit"},
  match invalid_environment {Ok(value)=>false,Error(problem)=>problem.kind==InvalidEnvironment()},
  match invalid_timeout {Ok(value)=>false,Error(problem)=>problem.kind==InvalidTimeout()}]
 mut answer=7
 for index in 0..checks.len() {if !checks[index] {answer=100+index;break}}
 Box(answer)
}`,{mode:async?'typed-console-process-async':'typed-console-process-sync'});
 }
 for(const[source,diagnostic]of[
  ['import stdlib/process as process\nasync bad(command:process.Command):Result[process.ProcessOutput,process.ProcessError] {process.run(command)}',/typed effect checking failed: async function cannot call blocking function .*run/],
  ['import stdlib/console as console\npure bad():Result[Unit,console.ConsoleError] {console.write("no")}',/typed effect checking failed: pure function cannot call impure function .*write/],
  ['import stdlib/host::{HostError}\nbad():Result[Unit,HostError] {console_output("no",false,false)}',/removed global primitive: console_output/],
 ]){
  const dir=path.join(root,'negative-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source+'\npure main():Bool {true}');
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};assert.match(run('./panack-vm',['run',writer,'--project',input],env,4),diagnostic);
 }
 console.log('typed console/process: all8 operations, public errors, exact environments and v9/v10 parity passed');
}finally{fs.rmSync(root,{recursive:true,force:true});}
