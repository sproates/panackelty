// Reuse the real application module under an enclosing owner. No replacement pool.
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const {spawnSync}=require('node:child_process');
const work=fs.mkdtempSync(path.join(os.tmpdir(),'panack-developer-lifecycle-'));
const source=path.join(work,'src'),input=path.join(work,'input'),output=path.join(work,'output'),markers=path.join(work,'markers');
fs.cpSync('examples/tools/developer_tools/src',source,{recursive:true});
for(const p of [input,output,markers,path.join(work,'empty')]) fs.mkdirSync(p);
for(let i=0;i<8;i++) fs.writeFileSync(path.join(input,i+'.txt'),String(i));
const script=path.join(work,'slow.sh');
fs.writeFileSync(script,'set -eu\nvalue=$(/bin/cat)\necho $$ > "$1/$value.pid"\nexec /bin/sleep 30\n');
const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib')};
const compiler=path.resolve('bootstrap/compiler-v10.bc');
function run(args){const r=spawnSync('./panack-vm',args,{env,encoding:'utf8',timeout:20000});assert.ifError(r.error);assert.equal(r.status,0,r.stdout+r.stderr);return r;}
const literal=x=>JSON.stringify(x);
const prefix=`import "pool.panack" as pool
import "patterns.panack" as patterns
import stdlib/workers as w
import stdlib/filesystem/async as files
import stdlib/path as paths
import stdlib/time/async as time
import stdlib/host/async as host
import stdlib/console/async as console
pure p(text:Str):Path {paths.from_text(text).value_or(paths.current())}
async build(n:Nat):Result[Nat,Str] {
 include <- patterns.parse("*.txt")
 await pool.build(p(${literal(input)}),p(${literal(output)}),include,[],p("/bin/sh"),[${literal(script)},${literal(markers)}],2)
}
async wait_started():Result[Unit,Str] {
 for attempt in 0..200 {
  a=await files.metadata(p(${literal(path.join(markers,'0.pid'))}))
  b=await files.metadata(p(${literal(path.join(markers,'1.pid'))}))
  ready_a=match a {Ok(info)=>true,Error(problem)=>false}
  ready_b=match b {Ok(info)=>true,Error(problem)=>false}
  if ready_a && ready_b {return Ok(())}
  await time.sleep(time.milliseconds(10)) or problem {return Error(problem.render())}
 }
 Error("Children did not start")
}
`;
const cancel=`async body(s:w.Scope):Result[Nat,Str] {
 task <- w.spawn(s,@build,0) or problem {return Error(problem.render())}
 await wait_started() or return
 w.cancel(task) or problem {return Error(problem.render())}
 if await w.join(task)!=Error(w.JoinError.Cancelled()) {return Error("cancelled join")}
 entries <- await files.list_directory(p(${literal(output)})) or problem {return Error(problem.render())}
 if entries.len()!=0 {return Error("Cancelled transform published output")}
 // The enclosing invocation remains usable after all cancelled children retire.
 include <- patterns.parse("*.txt")
 failed <- await pool.build(p(${literal(path.join(work,'empty'))}),p(${literal(output)}),include,[],p("/bin/cat"),[],2)
 Ok(failed)
}
async main():Unit {
 if await w.scope(@body)!=Ok(0) {await host.exit(1)}
 written=await console.write_line("cancelled and recovered"); ()
}`;
const deadline=`async body(s:w.Scope):Result[Nat,Str] {await build(0)}
async main():Unit {
 result=await w.scope(@body,options:{..w.scope_defaults(),deadline:Some(time.milliseconds(1500))})
 if result!=Error(w.ScopeError.Deadline()) {await host.exit(1)}
 written=await console.write_line("deadline"); ()
}`;
let passed=false;
try {
 for(const [name,body,expected] of [['cancel',cancel,'built 0 file(s); failed 0 file(s)\ncancelled and recovered\n'],['deadline',deadline,'deadline\n']]) {
  const entry=path.join(source,'main.panack'),bc=path.join(work,name+'.bc');
  fs.writeFileSync(entry,prefix+body);run(['run',compiler,'compile',entry,'-o',bc]);run(['check',bc]);
  for(const mode of ['source','saved']) {
   fs.rmSync(markers,{recursive:true});fs.mkdirSync(markers);
   const r=run(mode==='source'?['run',compiler,'run',entry]:['run',bc]);
   assert.equal(r.stdout,expected);assert.equal(r.stderr,'');
   const names=fs.readdirSync(markers);assert.equal(names.length,2,name+' must interrupt two running children');
   for(const name of names){const pid=Number(fs.readFileSync(path.join(markers,name),'utf8'));assert(pid>1);assert.throws(()=>process.kill(pid,0),e=>e.code==='ESRCH');}
   assert.deepEqual(fs.readdirSync(output),[]);console.log('developer lifecycle: '+name+' '+mode+' passed');
  }
 }
const cli=path.join(work,'cli.bc');
run(['run',compiler,'compile',path.resolve('examples/tools/developer_tools/src/main.panack'),'-o',cli]);
function buildArgs(executable,args,seconds='60'){return ['run',cli,'build','--jobs','2','--timeout-seconds',seconds,input,output,'*.txt','none',executable,...args];}
// Near-limit file payloads are written in workers; large diagnostic strings
// cross the actual result channel and are consumed by its collector.
for(let i=0;i<8;i++)fs.writeFileSync(path.join(input,i+'.txt'),'x'.repeat(65536));
run(buildArgs('/bin/cat',[]));
for(let i=0;i<8;i++)assert.equal(fs.readFileSync(path.join(output,i+'.txt.out'),'utf8'),'x'.repeat(65536));
const warn=path.join(work,'warning.sh'),warning=path.join(work,'warning.txt');
fs.writeFileSync(warning,'😀'.repeat(16000));
fs.writeFileSync(warn,'/bin/cat "$1" >&2\nprintf ok\nexit "$2"\n');
const warned=run(buildArgs('/bin/sh',[warn,warning,'0']));
assert.equal(warned.stderr.length,8*(32000+'0.txt: '.length));
assert.equal((warned.stderr.match(/😀/gu)||[]).length,128000);
for(let i=0;i<8;i++)assert.equal(fs.readFileSync(path.join(output,i+'.txt.out'),'utf8'),'ok');
const rejected=spawnSync('./panack-vm',buildArgs('/bin/sh',[warn,warning,'7']),{env,encoding:'utf8',timeout:20000});
assert.ifError(rejected.error);assert.equal(rejected.status,1,rejected.stderr);
assert.equal(rejected.stdout,'built 0 file(s); failed 8 file(s)\n');
assert.equal((rejected.stderr.match(/😀/gu)||[]).length,128000);
assert.equal((rejected.stderr.match(/process exited 7/g)||[]).length,8);
for(let i=0;i<8;i++)assert.equal(fs.readFileSync(path.join(output,i+'.txt.out'),'utf8'),'ok');
console.log('developer lifecycle: 64 KiB files and near-limit result messages passed');
// The application process timeout is a per-file failure, not scope cancellation.
for(let i=2;i<8;i++)fs.unlinkSync(path.join(input,i+'.txt'));
for(let i=0;i<2;i++)fs.writeFileSync(path.join(input,i+'.txt'),String(i));
fs.rmSync(markers,{recursive:true});fs.mkdirSync(markers);
const timed=spawnSync('./panack-vm',buildArgs('/bin/sh',[script,markers],'1'),{env,encoding:'utf8',timeout:15000});
assert.ifError(timed.error);assert.equal(timed.status,1,timed.stdout+timed.stderr);
assert.equal(timed.stdout,'built 0 file(s); failed 2 file(s)\n');
assert.equal((timed.stderr.match(/did not complete/g)||[]).length,2);
assert.equal(fs.readdirSync(markers).length,2);
for(const name of fs.readdirSync(markers)){const pid=Number(fs.readFileSync(path.join(markers,name),'utf8'));assert(pid>1);assert.throws(()=>process.kill(pid,0),e=>e.code==='ESRCH');}
for(let i=0;i<2;i++)assert.equal(fs.readFileSync(path.join(output,i+'.txt.out'),'utf8'),'ok');
console.log('developer lifecycle: per-file timeout preserves output and reaps children');
// Fail the collector's stdout after both child processes have started. Its
// failure must cancel the other transform even while the coordinator joins.
fs.rmSync(markers,{recursive:true});fs.mkdirSync(markers);
const reportFailure=path.join(work,'report-failure.sh');
fs.writeFileSync(reportFailure,'set -eu\nvalue=$(/bin/cat)\necho $$ > "$1/$value.pid"\nif [ "$value" = 0 ]; then\n i=0\n while [ ! -s "$1/1.pid" ]; do i=$((i+1)); test "$i" -lt 200; sleep 0.01; done\n printf published\nelse exec /bin/sleep 30; fi\n');
const readonly=fs.openSync('/dev/null','r');
let broken;
try {broken=spawnSync('./panack-vm',buildArgs('/bin/sh',[reportFailure,markers]),{env,encoding:'utf8',timeout:15000,stdio:['ignore',readonly,'pipe']});}
finally {fs.closeSync(readonly);}
assert.ifError(broken.error);assert.equal(broken.status,1,broken.stderr);
assert.match(broken.stderr,/standard output/);
assert.equal(fs.readdirSync(markers).length,2);
for(const name of fs.readdirSync(markers)){const pid=Number(fs.readFileSync(path.join(markers,name),'utf8'));assert(pid>1);assert.throws(()=>process.kill(pid,0),e=>e.code==='ESRCH');}
assert.equal(fs.readFileSync(path.join(output,'0.txt.out'),'utf8'),'published');
assert.equal(fs.readFileSync(path.join(output,'1.txt.out'),'utf8'),'ok');
console.log('developer lifecycle: collector failure cancels its live sibling; committed output remains');
passed=true;


} finally {if(passed)fs.rmSync(work,{recursive:true,force:true});else console.error('Retained fixture: '+work);}
