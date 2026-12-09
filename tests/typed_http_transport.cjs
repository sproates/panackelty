const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer=path.resolve(process.argv[2]),harness=path.resolve(process.argv[3]);
const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-http-transport-'));let sequence=0;
function run(command,args,env=process.env,status=0){const r=spawnSync(command,args,{encoding:'utf8',timeout:120000,env});assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;}
function compile(source,diagnostic=null,mode="typed-http-transport-async"){
  const dir=path.join(root,String(sequence++)),app=path.join(dir,'app'),http=path.join(dir,'http');
  fs.mkdirSync(app,{recursive:true});fs.cpSync('packages/http',http,{recursive:true});
  const input=path.join(app,'main.panack');fs.writeFileSync(input,source);
  const pkg=(id,name,base,source,entry,exports,dependencies)=>{const st=fs.statSync(base);return {id:name+'@0.1.0',name,version:'0.1.0',package_root:base,source_root:source,entry,exports,root_device:st.dev,root_inode:st.ino,dependencies};};
  const manifest=JSON.parse(fs.readFileSync(path.join(http,'panack.json'),'utf8'));
  const descriptor=path.join(dir,'resolved.json');fs.writeFileSync(descriptor,JSON.stringify({schema:1,root:'typed.http.fixture@0.1.0',toolchain:'0.1.0-alpha.16',packages:[
    pkg('app','typed.http.fixture',app,app,input,[],[{alias:'http',target:'panackelty.http@0.1.0'}]),
    pkg('http',manifest.package,http,path.join(http,'src'),null,Object.entries(manifest.exports).map(([module,p])=>({module,path:p})),[])]}));
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib')};
  const output=run('./panack-vm',['run',writer,'--manifest-project',descriptor],env,diagnostic?4:0).trim();
  if(diagnostic){assert.match(output,diagnostic);return;}
  assert.match(output,/^(?:[0-9a-f]{2})+$/);const wire=Buffer.from(output,'hex');assert.equal(wire.readUInt16BE(9),10);
  const artifact=path.join(root,'saved.bc');fs.writeFileSync(artifact,wire);fs.rmSync(dir,{recursive:true});
  run('./panack-vm',['check',artifact]);run('./panack-vm',['run',artifact]);run(harness,[artifact,mode]);
}
const prefix=`record Box[T] {value:T}
pure main():Bool {true}
`;
try {
 for(const module of ['client','client/async'])compile('import http/'+module+' as client\n'+prefix+`async entry(port:Nat):Box[Nat] {
  result=await client.get("http://127.0.0.1:\${port}/hello")
  Box(if match result {Ok(response)=>response.status==200 && response.body=="hello".encode_utf8(),Error(problem)=>false} {7} else {9})
 }`);
 compile('import http/stream as stream\n'+prefix+`pure consumer[T](marker:T,expected:T):Fn[Box[Bytes],Bytes,Result[Box[Bytes],stream.HttpError]] {
  pure(acc:Box[Bytes],chunk:Bytes):Result[Box[Bytes],stream.HttpError]=>Ok(Box(if marker==expected {acc.value.join(chunk)} else {"wrong".encode_utf8()}))
 }
 entry(port:Nat):Box[Nat] {
  opened=stream.open_response("http://127.0.0.1:\${port}/hello",5000,1024)
  result=match opened {Error(problem)=>Error(problem),Ok(response)=>{folded=stream.fold_body(response,Box("".encode_utf8()),consumer([1,2],[1,2]),1024);closed=stream.close_response(response);match closed {Ok(done)=>folded,Error(problem)=>Error(problem)}}}
  Box(if match result {Ok(value)=>value.value=="hello".encode_utf8(),Error(problem)=>false} {7} else {9})
 }`,null,'typed-http-transport-sync');
 for(const async of [false,true]) {
  const wait=async?'await ':'';
  compile('import stdlib/network/http_stream'+(async?'/async':'')+' as stream\nimport stdlib/network/http_stream/errors::{HttpStreamErrorKind.InvalidStream}\nimport stdlib/time as time\n'+prefix+`
  ${async?'async ':''}entry(port:Nat):Box[Nat] {
   opened=${wait}stream.open("127.0.0.1",port,false,"GET /hello HTTP/1.1\\r\\nHost: localhost\\r\\nConnection: close\\r\\n\\r\\n".encode_utf8(),4096,time.milliseconds(5000))
   valid=match opened {Error(problem)=>false,Ok(handle)=>{
    alias=handle
    mut bytes="".encode_utf8()
    mut done=false
    mut valid=true
    while !done {
     match ${wait}stream.read(handle) {Error(problem)=>{valid=false;done=true},Ok(chunk)=>{bytes=bytes.join(chunk);done=chunk.length()==0}}
    }
    closed=${wait}stream.close(handle)
    stale=${wait}stream.read(alias)
    valid && closed==Ok(()) && bytes.decode_utf8().ends_with("hello") && match stale {Ok(data)=>false,Error(problem)=>problem.kind==InvalidStream()}
   }}
   Box(if valid {7} else {9})
  }`,null,async?'typed-http-transport-async':'typed-http-transport-sync');
 }
 for(const async of [false,true]) {
  const wait=async?'await ':'';
  compile('import stdlib/network/http_stream'+(async?'/async':'')+' as stream\nimport stdlib/network/http_stream/errors::{HttpStreamErrorKind.InvalidArguments}\nimport stdlib/time as time\n'+prefix+`
   ${async?'async ':''}entry(port:Nat):Box[Nat] {
    invalid=${wait}stream.open("127.0.0.1",0,false,"GET / HTTP/1.1\\r\\n\\r\\n".encode_utf8(),4096,time.milliseconds(5000))
    duration=${wait}stream.open("127.0.0.1",port,false,"GET / HTTP/1.1\\r\\n\\r\\n".encode_utf8(),4096,time.nanoseconds(0))
    Box(if match invalid {Ok(handle)=>false,Error(problem)=>problem.kind==InvalidArguments()} && match duration {Ok(handle)=>false,Error(problem)=>problem.kind==InvalidArguments()} {7} else {9})
   }`,null,'typed-http-transport-errors');
 }
 compile('import stdlib/network/http_stream/async as stream\nimport stdlib/network/http_stream/errors::{HttpStreamErrorKind.ResponseLimitExceeded}\nimport stdlib/time as time\n'+prefix+`async entry(port:Nat):Box[Nat] {
  opened=await stream.open("127.0.0.1",port,false,"GET / HTTP/1.1\\r\\nHost: localhost\\r\\nConnection: close\\r\\n\\r\\n".encode_utf8(),1,time.milliseconds(5000))
  valid=match opened {Error(problem)=>problem.kind==ResponseLimitExceeded(),Ok(handle)=>{
   mut done=false
   mut exceeded=false
   while !done {match await stream.read(handle) {Error(problem)=>{done=true;exceeded=problem.kind==ResponseLimitExceeded()},Ok(bytes)=>{done=bytes.length()==0}}}
   closed=await stream.close(handle)
   exceeded && closed==Ok(())
  }}
  Box(if valid {7} else {9})
 }`);
 for(const [source,diagnostic] of [
  ['import stdlib/network/http_stream as stream\nasync bad(handle:HttpStream):Result[Bytes,stream.HttpStreamError] {stream.read(handle)}',/typed effect checking failed: async function cannot call blocking function .*read/],
  ['import stdlib/network/http_stream as stream\npure bad(handle:HttpStream):Result[Bytes,stream.HttpStreamError] {stream.read(handle)}',/typed effect checking failed: pure function cannot call impure function .*read/],
  ['pure bad(handle:HttpStream):PureFn[HttpStream] {pure ():HttpStream=>handle}',/cannot capture handle.*native resource/],
  ['pure bad(handle:Nat):HttpStream {handle}',/typed body checking failed:.*expected HttpStream/],
 ])compile(source+'\npure main():Bool {true}',diagnostic);
} finally {fs.rmSync(root,{recursive:true,force:true});}
console.log('typed HTTP transport source passed');
