const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer = path.resolve(process.argv[2]), harness = path.resolve(process.argv[3]);
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-tcp-'));
let sequence = 0;
function run(command, args, env = process.env, status = 0) {
  const result = spawnSync(command, args, {encoding: 'utf8', timeout: 90000, env});
  assert.ifError(result.error);
  assert.equal(result.status, status, result.stdout + result.stderr);
  return result.stdout;
}
function compile(source, mode = 'typed-tcp-errors', modules = {}) {
  const dir = path.join(root, String(sequence++)); fs.mkdirSync(dir);
  fs.writeFileSync(path.join(dir, 'main.panack'), source);
  for (const [name, text] of Object.entries(modules)) fs.writeFileSync(path.join(dir, name), text);
  const env = {...process.env, PANACKELTY_STDLIB_PATH: path.resolve('src/stdlib'), PANACKELTY_BOOTSTRAP_ROOT: dir};
  const hex = run('./panack-vm', ['run', writer, '--project', path.join(dir, 'main.panack')], env).trim();
  assert.match(hex, /^(?:[0-9a-f]{2})+$/);
  const artifact = path.join(root, 'saved.bc'), wire = Buffer.from(hex, 'hex');
  assert.equal(wire.readUInt16BE(9), 10);
  fs.writeFileSync(artifact, wire); fs.rmSync(dir, {recursive: true});
  run('./panack-vm', ['check', artifact]);
  run('./panack-vm', ['run', artifact]);
  run(harness, [artifact, mode]);
  if (process.argv[4] && mode === 'typed-tcp-errors') {
    assert.match(run(path.resolve(process.argv[4]), ['typed-tcp-artifact', artifact]), /allocation failures: ok/);
  }
  return wire;
}
try {
  compile(`import stdlib/network/tcp/async as tcp
import stdlib/network/tcp/errors::{TcpErrorKind.InvalidAddress,TcpErrorKind.InvalidDuration,TcpErrorKind.ServiceOrCallbackFailure}
import stdlib/time as time
record Box[T] {value:T}
record Context[T] {value:T,label:Str}
type Small = Nat where value=>value<=10
pure worker[T](expected:T,data:Bytes):AsyncFn[T,Result[Bytes,Str]] {
  async (context:T):Result[Bytes,Str]=>if context==expected {Ok(data)} else {Error("context mismatch")}
}
async echo(data:Bytes):Result[Bytes,Str] {Ok(data)}
async ready(value:tcp.TcpServiceReady):Result[Unit,Str] {Error("readiness must not run for invalid address")}
async entry():Box[Nat] {
  timeout=time.milliseconds(10)
  limits=tcp.TcpServerLimits(1,1,64,64,timeout,timeout,time.milliseconds(0))
  service_limits=tcp.TcpServiceLimits(1,64,64,timeout,time.milliseconds(0))
  number:Small=7
  context=Context(number,"retained")
  callback=worker(context,"response".encode_utf8())
  exchange=await tcp.exchange("invalid",1,"request".encode_utf8(),64,timeout)
  bounded=await tcp.serve_bounded("invalid",1,@echo,limits)
  stream=await tcp.serve_stream("invalid",1,callback,context,limits)
  service=await tcp.serve("invalid",1,callback,context,service_limits,@ready)
  duration=await tcp.exchange("127.0.0.1",1,"".encode_utf8(),64,time.nanoseconds(1))
  Box(if match exchange {Ok(v)=>false,Error(e)=>e.kind==InvalidAddress()} &&
    match bounded {Ok(v)=>false,Error(e)=>e.kind==InvalidAddress()} &&
    match stream {Ok(v)=>false,Error(e)=>e.kind==InvalidAddress()} &&
    match service {Ok(v)=>false,Error(e)=>e.kind==ServiceOrCallbackFailure()} &&
    match duration {Ok(v)=>false,Error(e)=>e.kind==InvalidDuration()} {7} else {9})
}
pure main():Bool {true}`);
  compile(`import stdlib/tcp as tcp
import stdlib/tcp_service as service
record Box[T] {value:T}
record Context[T] {value:T}
pure worker[T](value:T):AsyncFn[T,Result[Bytes,Str]] {
  async (context:T):Result[Bytes,Str]=>if context==value {Ok("ok".encode_utf8())} else {Error("wrong context")}
}
async ready(event:service.TcpServiceReady):Result[Unit,Str] {Error("unexpected readiness")}
async failed[T](context:T):Bool {
  limits=tcp.TcpServerLimits(1,1,64,64,10,10,0)
  result=await tcp.serve_stream("invalid",1,worker(context),context,limits)
  match result {Ok(outcomes)=>false,Error(problem)=>problem=="invalid IPv4 address"}
}
async entry():Box[Nat] {
  context=Context([1,2])
  limits=service.TcpServiceLimits(1,64,64,10,0)
  stopped=await service.serve("invalid",1,worker(context),context,limits,@ready)
  Box(if await failed(context) && match stopped {Ok(summary)=>false,Error(problem)=>problem=="invalid IPv4 address"} {7} else {9})
}
pure main():Bool {true}`);
  const client = `import stdlib/network/tcp/async as public_tcp
import stdlib/time as time
record Box[T] {value:T}
async entry(port:Nat):Box[Nat] {
  result=await public_tcp.exchange("127.0.0.1",port,"ping".encode_utf8(),64,time.milliseconds(5000))
  Box(if match result {Ok(data)=>data=="pong".encode_utf8(),Error(problem)=>false} {7} else {9})
}
pure main():Bool {true}`;
  compile(`import stdlib/tcp as tcp
pure handler[T](token:T,expected:T,response:Bytes):AsyncFn[Bytes,Result[Bytes,Str]] {
  async (request:Bytes):Result[Bytes,Str]=>if token==expected && request=="ping".encode_utf8() {Ok(response)} else {Error("bad request")}
}
async serve(port:Nat):Result[[Result[Unit,Str]],Str] {
  callback=handler([1,2],[1,2],"pong".encode_utf8())
  await tcp.serve("127.0.0.1",port,callback,tcp.TcpServerLimits(1,1,64,64,5000,5000,100))
}
`+client, 'typed-tcp-source');
  compile(`import stdlib/tcp as tcp
record Context[T] {value:T}
type Small=Nat where value=>value<=10
pure worker[T](expected:T,response:Bytes):AsyncFn[T,Result[Bytes,Str]] {
  async (context:T):Result[Bytes,Str]=>{
    request=await tcp.read_chunk(64)
    match request {Ok(data)=>if context==expected && data=="ping".encode_utf8() {Ok(response)} else {Error("bad context")},Error(problem)=>Error(problem)}
  }
}
async serve(port:Nat):Result[[Result[Unit,Str]],Str] {
  value:Small=7
  context=Context(value)
  callback=worker(context,"pong".encode_utf8())
  await tcp.serve_stream("127.0.0.1",port,callback,context,tcp.TcpServerLimits(1,1,64,64,5000,5000,100))
}
`+client, 'typed-tcp-source');
  compile(`import stdlib/tcp as tcp
import stdlib/tcp_service as service
import stdlib/state/async as state
record Context[T] {value:T}
pure ready[T](expected:T,actual:T,cell:State[Nat]):AsyncFn[service.TcpServiceReady,Result[Unit,Str]] {
  async (event:service.TcpServiceReady):Result[Unit,Str]=>{
    changed=await state.update(cell,pure (value:Nat):Nat=>value+1)
    if expected==actual && event.address=="127.0.0.1" && event.port>0 && changed==1 {Ok(())} else {Error("bad readiness")}
  }
}
pure worker[T](expected:T,cell:State[Nat]):AsyncFn[T,Result[Bytes,Str]] {
  async (context:T):Result[Bytes,Str]=>{
    started=await state.read(cell)
    request=await tcp.read_chunk(64)
    match request {Ok(data)=>if context==expected && started==1 && data=="ping".encode_utf8() {Ok("pong".encode_utf8())} else {Error("bad context")},Error(problem)=>Error(problem)}
  }
}
async serve(port:Nat):Result[service.TcpServiceSummary,Str] {
  cell=await state.create(0)
  context=Context([1,2])
  callback=worker(context,cell)
  readiness=ready(context,context,cell)
  await service.serve("127.0.0.1",port,callback,context,service.TcpServiceLimits(1,64,64,5000,100),readiness)
}
`+client, 'typed-tcp-source');
  compile(`import stdlib/network/tcp/async as tcp
import stdlib/network/tcp/errors::{TcpErrorKind.ClientFailure}
import stdlib/time as time
record Box[T] {value:T}
pure fail[T](token:T,expected:T,problem:Str):AsyncFn[Bytes,Result[Bytes,Str]] {
  async (request:Bytes):Result[Bytes,Str]=>Error(if token==expected {problem} else {"wrong context"})
}
async serve(port:Nat):Result[[Result[Unit,Str]],Str] {
  timeout=time.milliseconds(5000)
  result=await tcp.serve_bounded("127.0.0.1",port,fail([1],[1],"callback failure"),tcp.TcpServerLimits(1,1,64,64,timeout,timeout,time.milliseconds(100)))
  match result {
    Error(problem)=>Error("unexpected outer error"),
    Ok(outcomes)=>if outcomes.len()==1 {
      match outcomes[0] {Ok(value)=>Error("unexpected callback success"),Error(problem)=>
        if problem.kind==ClientFailure() && problem.native=="callback failure" {Ok([Error(problem.native)])} else {Error("wrong callback error")}}
    } else {Error("wrong outcome count")}
  }
}
async entry(port:Nat):Box[Nat] {
  result=await tcp.exchange("127.0.0.1",port,"ping".encode_utf8(),64,time.milliseconds(5000))
  Box(if match result {Ok(data)=>data.length()==0,Error(problem)=>true} {7} else {9})
}
pure main():Bool {true}`, 'typed-tcp-worker-error');
  compile(`import stdlib/network/tcp/async as tcp
import stdlib/network/tcp/errors::{TcpErrorKind.ServiceOrCallbackFailure}
import stdlib/time as time
record Box[T] {value:T}
pure fail[T](token:T,expected:T,problem:Str):AsyncFn[tcp.TcpServiceReady,Result[Unit,Str]] {
  async (event:tcp.TcpServiceReady):Result[Unit,Str]=>Error(if token==expected && event.port>0 {problem} else {"wrong readiness context"})
}
async worker(context:Nat):Result[Bytes,Str] {Error("worker must not run")}
async entry(port:Nat):Box[Nat] {
  result=await tcp.serve("127.0.0.1",port,@worker,7,tcp.TcpServiceLimits(1,64,64,time.milliseconds(5000),time.milliseconds(100)),fail([1],[1],"readiness\u0000failure"))
  Box(if match result {Ok(summary)=>false,Error(problem)=>problem.kind==ServiceOrCallbackFailure() && problem.native=="readiness\u0000failure"} {7} else {9})
}
pure main():Bool {true}`, 'typed-tcp-ready-error');
  for (const [source,diagnostic] of [
    ['import stdlib/tcp as tcp\npure wrong(data:Bytes):Result[Bytes,Str] {Ok(data)}\nasync bad(limits:tcp.TcpServerLimits):Result[[Result[Unit,Str]],Str] {await tcp.serve("127.0.0.1",1,@wrong,limits)}\npure main():Bool {true}', /argument.*(requires|expected)|incompatible/],
    ['import stdlib/tcp as tcp\nasync wrong(data:Bytes):Result[Nat,Str] {Ok(1)}\nasync bad(limits:tcp.TcpServerLimits):Result[[Result[Unit,Str]],Str] {await tcp.serve("127.0.0.1",1,@wrong,limits)}\npure main():Bool {true}', /argument.*(requires|expected)|incompatible/],
    ['import stdlib/tcp as tcp\nasync worker(context:Str):Result[Bytes,Str] {Ok(context.encode_utf8())}\nasync bad(limits:tcp.TcpServerLimits):Result[[Result[Unit,Str]],Str] {await tcp.serve_stream("127.0.0.1",1,@worker,3,limits)}\npure main():Bool {true}', /argument.*(requires|expected)|incompatible/],
    ['import stdlib/tcp_service as tcp\nasync worker(context:Nat):Result[Bytes,Str] {Ok("".encode_utf8())}\nasync ready(event:Str):Result[Unit,Str] {Ok(())}\nasync bad(limits:tcp.TcpServiceLimits):Result[tcp.TcpServiceSummary,Str] {await tcp.serve("127.0.0.1",1,@worker,3,limits,@ready)}\npure main():Bool {true}', /argument.*(requires|expected)|incompatible/],
    ['async bad():Result[Bytes,Str] {await tcp_exchange("invalid",1,bytes(),1,1)}\npure main():Bool {true}', /removed global primitive: tcp_exchange/],
  ]) {
    const dir=path.join(root,'negative-'+sequence++);fs.mkdirSync(dir);
    const input=path.join(dir,'main.panack');fs.writeFileSync(input,source);
    const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
    assert.match(run('./panack-vm',['run',writer,'--project',input],env,4),diagnostic);
  }
  console.log('typed TCP: public errors, generic contexts and callback contracts passed');
} finally {fs.rmSync(root,{recursive:true,force:true});}
