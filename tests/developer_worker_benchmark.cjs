// Bounded saved-bytecode application timings, not compiler or release acceptance.
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const {spawnSync}=require('node:child_process');
const {createHash}=require('node:crypto');
const acceptance=process.argv[2]==='--acceptance';
const diagnostic=process.argv[2]==='--diagnostic';
const observer=process.env.PANACK_WORKER_DIAGNOSTIC_VM;
if(diagnostic)assert.ok(observer,'diagnostic VM required');
assert.ok(process.argv.length===2 || (process.argv.length===3 && (acceptance || diagnostic)),'usage: node tests/developer_worker_benchmark.cjs [--acceptance|--diagnostic]');
const repetitions=diagnostic?1:acceptance?7:3;
const modes=(acceptance || diagnostic)?['serial',1,4]:['serial',1,2,4];
const work=fs.mkdtempSync(path.join(os.tmpdir(),'panack-developer-measure-'));
const input=path.join(work,'input'),output=path.join(work,'output'),bc=path.join(work,'tools.bc');
fs.mkdirSync(input);fs.mkdirSync(output);
const count=16;
for(let i=0;i<count;i++) fs.writeFileSync(path.join(input,i+'.txt'),'x'.repeat(4096));
const child=path.join(work,'delay.sh');fs.writeFileSync(child,'/bin/sleep 0.05\nexec /bin/cat\n');
const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib')};
function execute(args){const start=process.hrtime.bigint();const observed=diagnostic && args[0]==='run' && args[1]===bc;const r=spawnSync(observed?observer:'./panack-vm',args,{env,encoding:'utf8',timeout:30000});const ms=Number(process.hrtime.bigint()-start)/1e6;assert.ifError(r.error);assert.equal(r.status,0,r.stdout+r.stderr);const diagnostics=[];if(observed){for(const line of r.stderr.trim().split('\n').filter(Boolean)){assert.ok(line.startsWith('WORKER_DIAG '),line);diagnostics.push(JSON.parse(line.slice(12)));}}else assert.equal(r.stderr,'');return {ms,stdout:r.stdout,diagnostics};}
let passed=false;
try {
 execute(['run',path.resolve('bootstrap/compiler-v10.bc'),'compile',path.resolve('examples/tools/developer_tools/src/main.panack'),'-o',bc]);
 execute(['check',bc]);
 const result={platform:process.platform,arch:process.arch,cpu:os.cpus()[0].model,files:count,bytes_per_file:4096,revision:spawnSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).stdout.trim(),compilation_timed:false,instrumented:diagnostic,repetitions,modes,vm_sha256:createHash('sha256').update(fs.readFileSync(diagnostic?observer:'./panack-vm')).digest('hex'),compiler_sha256:createHash('sha256').update(fs.readFileSync('bootstrap/compiler-v10.bc')).digest('hex'),application_sha256:Object.fromEntries(fs.readdirSync('examples/tools/developer_tools/src').sort().filter(n=>n.endsWith('.panack')).map(n=>[n,createHash('sha256').update(fs.readFileSync(path.join('examples/tools/developer_tools/src',n))).digest('hex')])),rows:[]};
 for(const workload of ['cat','delay-50ms']) {
  const rows=modes.map(jobs=>({workload,jobs,first_ms:null,warm_ms:[],...(diagnostic?{observations:[]}: {})}));
  // Rotate order between repetitions to reduce ordering/thermal bias.
  for(let repeat=0;repeat<=repetitions;repeat++) {
   for(let offset=0;offset<rows.length;offset++) {
    const row=rows[(offset+repeat)%rows.length];
    fs.rmSync(output,{recursive:true});fs.mkdirSync(output);
    const args=['run',bc,'build',...(row.jobs==='serial'?[]:['--jobs',String(row.jobs)]),input,output,'*.txt','none',...(workload==='cat'?['/bin/cat']:['/bin/sh',child])];
    const r=execute(args);
    assert.equal(r.stdout.trim().split('\n').length,count+1);
    assert.equal(r.stdout.trim().split('\n').at(-1),row.jobs==='serial'?`built ${count} file(s)`:`built ${count} file(s); failed 0 file(s)`);
    for(let i=0;i<count;i++) assert.equal(fs.readFileSync(path.join(output,i+'.txt.out'),'utf8'),'x'.repeat(4096));
    if(diagnostic)row.observations.push({warmup:repeat===0,diagnostics:r.diagnostics});
    if(repeat===0)row.first_ms=r.ms;else row.warm_ms.push(r.ms);
   }
  }
  for(const row of rows){const values=[...row.warm_ms].sort((a,b)=>a-b);row.median_ms=values[Math.floor(values.length/2)];row.min_ms=values[0];row.max_ms=values.at(-1);result.rows.push(row);}
 }
 console.log(JSON.stringify(result,null,2));passed=true;
} finally {if(passed)fs.rmSync(work,{recursive:true,force:true});else console.error('Retained fixture: '+work);}
