const assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-worker-callbacks-'));
const compiler=path.resolve('bootstrap/compiler-v10.bc');
const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib')};
const base=`import stdlib/workers as w
import stdlib/console/async as console
import stdlib/host/async as host
import stdlib/state/async as state
async twice(n:Nat):Result[Nat,Str] {Ok(n*2)}
async apply[J,R,E](value:J,handler:AsyncFn[J,Result[R,E]],options:w.ScopeOptions=w.scope_defaults()):Result[Result[R,E],Str] {
 body=async (s:w.Scope):Result[Result[R,E],Str] => {
  worker=async (input:J):Result[R,E] => await handler(input)
  task <- w.spawn[J,R,E](s,worker,value) or p {return Error(p.render())}
  match await w.join(task) {
   Ok(answer)=>Ok(Ok(answer)),
   Error(problem)=>match problem {
    w.JoinError.Failed(detail)=>Ok(Error(detail)),
    w.JoinError.Cancelled()=>Error("cancelled"),
    w.JoinError.InvalidHandle(detail)=>Error(problem.render())
   }
  }
 }
 answer <- await w.scope[Result[R,E],Str](body,failure:w.FailurePolicy.Isolate(),options:options) or p {return Error(p.render())}
 Ok(answer)
}
`;
function run(args){const r=spawnSync('./panack-vm',args,{env,encoding:'utf8',timeout:30000});assert.ifError(r.error);assert.equal(r.status,0,r.stdout+r.stderr);return r;}
let count=0,passed=false;
function check(name,code){const file=path.join(dir,name+'.panack'),bc=path.join(dir,name+'.bc');fs.writeFileSync(file,base+code);const source=run(['run',compiler,'run',file]);assert.equal(source.stdout,'ok\n');assert.equal(source.stderr,'');run(['run',compiler,'compile',file,'-o',bc]);fs.unlinkSync(file);run(['check',bc]);const saved=run(['run',bc]);assert.equal(saved.stdout,'ok\n');assert.equal(saved.stderr,'');count++;}
const success=body=>`async main():Unit {${body}\n written=await console.write_line("ok"); ()}`;
try {
 check('named',success('if await apply(21,@twice)!=Ok(Ok(42)) {await host.exit(1)}'));
 check('immutable',success('factor=21; handler=async (n:Nat):Result[Nat,Str] => Ok(n*factor); if await apply[Nat,Nat,Str](2,handler)!=Ok(Ok(42)) {await host.exit(1)}'));
 check('nested',success('handler=async (n:Nat):Result[Nat,Str] => await twice(n); wrapper=async (n:Nat):Result[Nat,Str] => await handler(n); if await apply[Nat,Nat,Str](21,wrapper)!=Ok(Ok(42)) {await host.exit(1)}'));
 check('typed-error',`enum Problem { Rejected(Nat) }
 async fail(n:Nat):Result[Nat,Problem] {Error(Rejected(n))}
 `+success('if await apply(7,@fail)!=Ok(Error(Rejected(7))) {await host.exit(1)}'));
 check('state-refused',success(`cell=await state.create(3)
 handler=async (n:Nat):Result[Nat,Str] => {value=await state.read(cell); written=await console.write_line("MUST NOT RUN"); Ok(value)}
 result=await apply[Nat,Nat,Str](0,handler)
 match result {Ok(value)=>await host.exit(1),Error(problem)=>()}`));
 check('capture-budget',success(`text="${'x'.repeat(3000)}"
 handler=async (n:Nat):Result[Nat,Str] => {written=await console.write_line("MUST NOT RUN"); Ok(text.len()+n)}
 result=await apply[Nat,Nat,Str](0,handler,options:{..w.scope_defaults(),value_bytes:1024})
 match result {Ok(value)=>await host.exit(1),Error(problem)=>()}`));
 check('channel-refused',`async body(s:w.Scope):Result[Nat,Str] {
 result=w.channel[AsyncFn[Nat,Result[Nat,Str]]](s,1)
 match result {Ok(value)=>Error("callable channel accepted"),Error(problem)=>Ok(42)}
 }
 `+success('if await w.scope(@body)!=Ok(42) {await host.exit(1)}'));
check('ancestor-endpoint',`async body(s:w.Scope):Result[Nat,Str] {
 channel <- w.channel[Nat](s,1) or p {return Error(p.render())}
 output=channel.sender
 handler=async (n:Nat):Result[Nat,Str] => {await w.send(output,n) or p {return Error(p.render())}; Ok(n)}
 if await apply[Nat,Nat,Str](21,handler)!=Ok(Ok(21)) {return Error("forwarded endpoint")}
 value <- await w.receive(channel.receiver) or p {return Error(p.render())}
 if value!=Some(21) {return Error("message")}
 Ok(42)
}`+success('if await w.scope(@body)!=Ok(42) {await host.exit(1)}'));
check('ancestor-scope-refused',`async body(s:w.Scope):Result[Nat,Str] {
 handler=async (n:Nat):Result[Nat,Str] => {written=await console.write_line("MUST NOT RUN");w.cancel_scope(s) or p {return Error(p.render())};Ok(n)}
 result=await apply[Nat,Nat,Str](21,handler)
 match result {Ok(value)=>Error("foreign scope forwarded"),Error(problem)=>Ok(42)}
}`+success('if await w.scope(@body)!=Ok(42) {await host.exit(1)}'));
 passed=true;console.log('worker callback source/saved cases: '+count+' passed');
} finally {if(passed)fs.rmSync(dir,{recursive:true,force:true});else console.error('Retained fixture: '+dir);}
