// Real subprocess handshakes prove overlap and task-specific cancellation.
// Each source/saved replay gets fresh markers; no elapsed-time speed assertion.
const assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-worker-host-'));
const markers=path.join(dir,'markers');
const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACK_WORKER_VALUE:'inherited'};
const compiler=path.resolve('bootstrap/compiler-v10.bc');
const example=fs.readFileSync('examples/concurrency/process_workers/main.panack','utf8');
const prefix=example.slice(0,example.indexOf('async body('))+'\nimport stdlib/workers as w\nimport stdlib/time/async as timer\nimport stdlib/filesystem/async as files\nimport stdlib/filesystem/staging/async as stage\n';
const main=`async main():Unit {
 match await w.scope(@body,failure:w.FailurePolicy.Isolate()) {
  Ok(n)=>{if n!=42 {await host.exit(1)}
   written=await console.write_line("42"); ()},
  Error(p)=>{written=await console.write_error_line(p.render()); await host.exit(1)}
 }
}`;
function run(args){const r=spawnSync('./panack-vm',args,{env,encoding:'utf8',input:'input',timeout:30000});assert.ifError(r.error);assert.equal(r.status,0,r.stdout+r.stderr);return r.stdout;}
function reset(){fs.rmSync(markers,{recursive:true,force:true});fs.mkdirSync(markers);}
function checkChildren(){for(const name of fs.readdirSync(markers).filter(n=>n.endsWith('.pid'))){const pid=Number(fs.readFileSync(path.join(markers,name),'utf8').trim());assert(pid>1,name+': '+fs.readFileSync(path.join(markers,name),'utf8'));assert.throws(()=>process.kill(pid,0),e=>e.code==='ESRCH',name+' child still alive');}}
let count=0,failed=true;
function test(name,body,expected="42\n"){
 if(process.env.PANACK_WORKER_HOST_CASE && name!==process.env.PANACK_WORKER_HOST_CASE) return;
 const source=path.join(dir,name+'.panack'),bc=path.join(dir,name+'.bc');
 fs.writeFileSync(source,prefix+body+'\n'+main);
 reset();assert.equal(run(['run',compiler,'run',source]),expected,name);checkChildren();
 run(['run',compiler,'compile',source,'-o',bc]);fs.unlinkSync(source);
 reset();run(['check',bc]);assert.equal(run(['run',bc]),expected,name);checkChildren();
 console.log('worker host: '+name);count++;
}
const shell=s=>JSON.stringify(s);
const file=n=>"'"+path.join(markers,n)+"'";
try {
 test('filesystem',`async copy(file:Path):Result[Nat,Str] {
  await files.write_atomic(file,"content".encode_utf8()) or p {return Error(p.render())}
  bytes <- await files.read(file,64) or p {return Error(p.render())}
  if bytes!="content".encode_utf8() {return Error("bytes")}
  await files.remove_file(file) or p {return Error(p.render())}
  Ok(21)
 }
 async body(s:w.Scope):Result[Nat,Str] {
  a <- w.spawn(s,@copy,path.from_text(${shell(path.join(markers,'first'))}).value_or(path.current())) or p {return Error(p.render())}
  b <- w.spawn(s,@copy,path.from_text(${shell(path.join(markers,'second'))}).value_or(path.current())) or p {return Error(p.render())}
  x <- await w.join(a) or p {return Error(p.render())}
  y <- await w.join(b) or p {return Error(p.render())}
  Ok(x+y)
 }`);
 test('stage-cleanup-and-cancel',`async body(s:w.Scope):Result[Nat,Str] {
  root=path.from_text(${shell(markers)}).value_or(path.current())
  ready <- w.channel[Nat](s,1) or p {return Error(p.render())}
  sender=ready.sender
  task <- w.spawn[Nat,Nat,Str](s,async (n:Nat):Result[Nat,Str] => {
   answer <- await w.scope[Nat,Str](async (child:w.Scope):Result[Nat,Str] => {
    staged <- await stage.create(root) or p {return Error(p.render())}
    relative=path.from_text("data").value_or(path.current())
    await stage.write_chunk(staged,relative,"data".encode_utf8(),0) or p {return Error(p.render())}
    await w.send(sender,42) or p {return Error(p.render())}
    await timer.sleep(time.seconds(30)) or p {return Error(p.render())}
    Ok(0)
   }) or p {return Error(p.render())}
   Ok(answer)
  },0) or p {return Error(p.render())}
  signal <- await w.receive(ready.receiver) or p {return Error(p.render())}
  if signal!=Some(42) {return Error("ready")}
  w.cancel(task) or p {return Error(p.render())}
  if await w.join(task)!=Error(w.JoinError.Cancelled()) {return Error("cancel")}
  remaining <- await files.list_directory(root) or p {return Error(p.render())}
  if remaining.len()!=0 {return Error("stage remained after join")}
  w.close(ready.sender) or p {return Error(p.render())}
  w.release_channel(ready) or p {return Error(p.render())}
  Ok(42)
 }`);
 test('console-input-output',`async reader(n:Nat):Result[Nat,Str] {
  input <- await console.read(5) or p {return Error(p.render())}
  if input!=Some("input".encode_utf8()) {return Error("input")}
  await console.write_line("worker output") or p {return Error(p.render())}
  Ok(42)
 }
 async body(s:w.Scope):Result[Nat,Str] {
  task <- w.spawn(s,@reader,0) or p {return Error(p.render())}
  answer <- await w.join(task) or p {return Error(p.render())}
  Ok(answer)
 }`,'worker output\n42\n');
 test('overlap',`async body(s:w.Scope):Result[Nat,Str] {
  a <- w.spawn(s,@command,${shell(`touch ${file('a')}; while test ! -f ${file('b')}; do sleep 0.01; done; printf first`)}) or p {return Error(p.render())}
  b <- w.spawn(s,@command,${shell(`touch ${file('b')}; while test ! -f ${file('a')}; do sleep 0.01; done; printf second`)}) or p {return Error(p.render())}
  x <- await w.join(a) or p {return Error(p.render())}
  y <- await w.join(b) or p {return Error(p.render())}
  if x!="first" || y!="second" {return Error("output")}
  Ok(42)
 }`);
 test('nested-cancel-peer',`async child(s:w.Scope):Result[Str,Str] {
  await command(${shell(`echo $$ > ${file('child.pid')}; while :; do sleep 0.01; done`)})
 }
 async nested(n:Nat):Result[Str,Str] {text <- await w.scope(@child) or p {return Error(p.render())}
 Ok(text)}
 async body(s:w.Scope):Result[Nat,Str] {
  a <- w.spawn(s,@nested,0) or p {return Error(p.render())}
  b <- w.spawn(s,@command,${shell(`echo $$ > ${file('peer.pid')}; while :; do sleep 0.01; done`)}) or p {return Error(p.render())}
  await command(${shell(`while test ! -s ${file('child.pid')} || test ! -s ${file('peer.pid')}; do sleep 0.01; done`)}) or p {return Error(p)}
  w.cancel(a) or p {return Error(p.render())}
  if await w.join(a)!=Error(w.JoinError.Cancelled()) {return Error("cancelled nested join")}
  await command(${shell(`! kill -0 $(cat ${file('child.pid')}) 2>/dev/null && kill -0 $(cat ${file('peer.pid')})`)}) or p {return Error("peer/cleanup")}
  w.cancel(b) or p {return Error(p.render())}
  if await w.join(b)!=Error(w.JoinError.Cancelled()) {return Error("cancelled peer join")}
  Ok(42)
 }`);
 test('failure-reuse',`async body(s:w.Scope):Result[Nat,Str] {
  for i in 0..8 {
   a <- w.spawn(s,@command,"exit 7") or p {return Error(p.render())}
   if await w.join(a)!=Error(w.JoinError.Failed("Command failed")) {return Error("failure")}
   b <- w.spawn(s,@command,"printf recovered") or p {return Error(p.render())}
   text <- await w.join(b) or p {return Error(p.render())}
   if text!="recovered" {return Error("recovery")}
  }
  Ok(42)
 }`);
 test('process-deadline',`async slow(s:w.Scope):Result[Str,Str] {
  await command(${shell(`echo $$ > ${file('deadline.pid')}; while :; do sleep 0.01; done`)})
 }
 async body(s:w.Scope):Result[Nat,Str] {
  result=await w.scope(@slow,options:{..w.scope_defaults(),deadline:Some(time.seconds(1))})
  if result!=Error(w.ScopeError.Deadline()) {return Error("process deadline")}
  await command(${shell(`test -s ${file('deadline.pid')} && ! kill -0 $(cat ${file('deadline.pid')}) 2>/dev/null`)}) or p {return Error("deadline cleanup")}
  Ok(42)
 }`);
 test('launch-and-environment',`async missing(n:Nat):Result[Str,Str] {
  executable=path.from_text("/panack-worker-no-such-program").value_or(path.current())
  outcome=await process.run({executable:executable,arguments:[],stdin:"".encode_utf8(),working_directory:path.current(),environment:process.ExactEnvironment([]),timeout:time.seconds(2),output_limit:100})
  match outcome {Error(p)=>if p.native.code=="launch_failed" {Ok("missing")} else {Error(p.render())},Ok(output)=>Error("launched")}
 }
 async body(s:w.Scope):Result[Nat,Str] {
  a <- w.spawn(s,@missing,0) or p {return Error(p.render())}
  text <- await w.join(a) or p {return Error(p.render())}
  if text!="missing" {return Error("launch error")}
  executable=path.from_text("/bin/sh").value_or(path.current())
  output <- await process.run({executable:executable,arguments:["-c",${shell('printf %s "$PANACK_WORKER_VALUE"')}],stdin:"".encode_utf8(),working_directory:path.current(),environment:process.InheritEnvironment([]),timeout:time.seconds(2),output_limit:100}) or p {return Error(p.render())}
  if output.stdout!="inherited".encode_utf8() {return Error("environment snapshot")}
  Ok(42)
 }`);
 test('timer-and-deadline',`async pause(n:Nat):Result[Nat,Str] {
  await timer.sleep(time.milliseconds(10)) or p {return Error(p.render())}
  Ok(n)
 }
 async slow(s:w.Scope):Result[Nat,Str] {
  await timer.sleep(time.seconds(30)) or p {return Error(p.render())}
  Ok(0)
 }
 async body(s:w.Scope):Result[Nat,Str] {
  a <- w.spawn(s,@pause,42) or p {return Error(p.render())}
  n <- await w.join(a) or p {return Error(p.render())}
  result=await w.scope(@slow,options:{..w.scope_defaults(),deadline:Some(time.milliseconds(20))})
  if result!=Error(w.ScopeError.Deadline()) {return Error("deadline")}
  Ok(n)
 }`);
 const source=path.join(dir,'example.panack'),bc=path.join(dir,'example.bc');
 fs.writeFileSync(source,example);assert.equal(run(['run',compiler,'run',source]),'first command; second command\n');
 run(['run',compiler,'compile',source,'-o',bc]);fs.unlinkSync(source);
 assert.equal(run(['run',bc]),'first command; second command\n');
 const refused=spawnSync('build/vm/test_modules',['public-worker-host-artifact',bc],{encoding:'utf8',timeout:30000});
 assert.ifError(refused.error);assert.equal(refused.status,0,refused.stdout+refused.stderr);
 console.log(refused.stdout.trim());
 console.log('public worker host source/saved cases: '+count+' + complete example');
 failed=false;
} finally {
 // Failure cleanup is limited to the actual child PIDs recorded by these fixtures.
 if(failed && fs.existsSync(markers)) for(const name of fs.readdirSync(markers).filter(n=>n.endsWith('.pid'))){
  const pid=Number(fs.readFileSync(path.join(markers,name),'utf8').trim());if(pid>1)try{process.kill(pid,'SIGKILL');}catch(e){if(e.code!=='ESRCH')throw e;}
 }
 fs.rmSync(dir,{recursive:true,force:true});
}
