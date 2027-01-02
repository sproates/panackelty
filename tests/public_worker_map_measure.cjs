// Bounded public saved-bytecode comparison; compilation is outside timed samples.
const assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-map-measure-'));
const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib')};
function run(args) {const start=process.hrtime.bigint();const p=spawnSync('./panack-vm',args,{env,encoding:'utf8',timeout:30000});const ms=Number(process.hrtime.bigint()-start)/1e6;assert.ifError(p.error);assert.equal(p.status,0,p.stdout+p.stderr);return {stdout:p.stdout,ms};}
const artifacts=new Map();let passed=false;
try {
 for(const workload of ['tiny','waiting']) for(const mode of ['serial','W1','W4']) {
  const count=workload==='tiny'?64:8;
  const handler=`async work(n:Nat):Result[Nat,Str] {${workload==='waiting'?'await clock.sleep(time.milliseconds(20)) or p {return Error(p.render())};':''}Ok(n*2)}`;
  const body=mode==='serial'?`for n in inputs {value <- await work(n) or p {await host.exit(1)};total+=value}`:
   `report <- await w.map(inputs,@work,options:{..w.map_defaults(),jobs:${mode==='W1'?1:4}}) or p {await host.exit(1)}
    for result in report.outcomes {match result {w.MapOutcome.Succeeded(value)=>{total+=value},w.MapOutcome.Failed(p)=>await host.exit(1),w.MapOutcome.Cancelled()=>await host.exit(1),w.MapOutcome.NotStarted()=>await host.exit(1)}}`;
  const source=`import stdlib/workers as w
import stdlib/time as time
import stdlib/time/async as clock
import stdlib/console/async as console
import stdlib/host/async as host
${handler}
async main():Unit {mut inputs:[Nat]=[];for n in 0..${count} {inputs=inputs.append(n)};mut total:Nat=0;${body}
if total!=${count*(count-1)} {await host.exit(2)};ignored=await console.write_line("ok");()}`;
  const name=workload+'-'+mode,file=path.join(dir,name+'.panack'),bc=path.join(dir,name+'.bc');fs.writeFileSync(file,source);
  run(['run','bootstrap/compiler-v10.bc','compile',file,'-o',bc]);fs.unlinkSync(file);run(['check',bc]);
  assert.equal(run(['run',bc]).stdout,'ok\n');artifacts.set(name,{bc,samples:[]});
 }
 for(let trial=0;trial<5;trial++) {
  const entries=[...artifacts.entries()];if(trial%2)entries.reverse();
  for(const [name,entry] of entries) {const result=run(['run',entry.bc]);assert.equal(result.stdout,'ok\n');entry.samples.push(result.ms);}
 }
 for(const [name,{samples}] of artifacts) {const ordered=[...samples].sort((a,b)=>a-b);console.log(JSON.stringify({name,samples_ms:samples.map(n=>+n.toFixed(2)),median_ms:+ordered[2].toFixed(2)}));}
 passed=true;
} finally {if(passed)fs.rmSync(dir,{recursive:true,force:true});else console.error('Retained measurement: '+dir);}
