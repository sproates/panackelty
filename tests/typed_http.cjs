const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer=path.resolve(process.argv[2]),harness=path.resolve(process.argv[3]);
function assertHostArguments(wire) {
 let cursor=17;
 const count=()=>{const value=wire.readUInt32BE(cursor);cursor+=4;return value;};
 const records=count(),types=count(),argumentsCount=count();count();count();
 for(let i=0;i<records;i++){cursor++;for(let j=0;j<4;j++){const length=wire.readUInt16BE(cursor);cursor+=2+length;}cursor+=12;}
 const schemas=[];
 for(let i=0;i<types;i++,cursor+=17)schemas.push({kind:wire[cursor],target:wire.readUInt32BE(cursor+1),start:wire.readUInt32BE(cursor+9),count:wire.readUInt32BE(cursor+13)});
 const arguments_=Array.from({length:argumentsCount},()=>count());
 let closedOrdinary=false;
 for(const schema of schemas.filter(s=>s.kind===8)){
  assert.equal(schema.count,schema.target===2?0:2);assert.ok(schema.start+schema.count<=arguments_.length);
  if(schema.target===0){const context=schemas[arguments_[schema.start]],handler=schemas[arguments_[schema.start+1]];
   if(context.kind===0 && context.target===8){assert.equal(handler.kind,5);assert.equal(handler.target,2);assert.equal(handler.count,3);assert.ok(schema.start>0);closedOrdinary=true;}
  }
 }
 if(sequence===1)assert.ok(closedOrdinary,'closed Server[Unit,AsyncFn[Request,ResponseWriter,ResultUnit]] must retain its actual argument offset');
}
const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-http-'));let sequence=0;
function run(command,args,env=process.env,status=0){const r=spawnSync(command,args,{encoding:'utf8',timeout:120000,env});assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;}
function compile(source,diagnostic=null,mode="typed-http-source"){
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
  assert.match(output,/^(?:[0-9a-f]{2})+$/);const wire=Buffer.from(output,'hex');assert.equal(wire.readUInt16BE(9),10);assertHostArguments(wire);
  const artifact=path.join(root,'saved.bc');fs.writeFileSync(artifact,wire);fs.rmSync(dir,{recursive:true});
  run('./panack-vm',['check',artifact]);run('./panack-vm',['run',artifact]);run(harness,[artifact,mode]);
}
const prefix=`import http/server as http
import stdlib/tcp as tcp
import stdlib/state/async as state
record Box[T] {value:T}
 record Held[T] {state:HttpServerState[Unit,AsyncFn[http.Request,http.ResponseWriter,Result[Unit,Str]]],count:T}
 pure widen(value:Held[Nat]):Held[Int] {value}

pure main():Bool {true}
async request(port:Nat,wire:Str):Result[Bytes,Str] {await tcp.exchange("127.0.0.1",port,wire.encode_utf8(),4096,5000)}
`;
try {
 compile(prefix+`pure handler[T](expected:T,actual:T,text:Str):AsyncFn[http.Request,http.ResponseWriter,Result[Unit,Str]] {
  async (request:http.Request,response:http.ResponseWriter):Result[Unit,Str]=>{
   response.status(201)
   response.header("X-Checked","yes")
   response.add_header("X-Multiple","one")
   response.add_header("X-Multiple","two")
   response.send(if expected==actual && request.path=="/hello" && request.header("X-Test")==Some("value") {text} else {"wrong request"})
   Ok(())
  }
 }
 async entry(port:Nat):Box[Nat] {
  server=http.create_bound_server("127.0.0.1",port)
  server.get("/hello",handler([1,2],[1,2],"hello typed HTTP"))
  listening=await server.listen()
  result=await request(port,"GET /hello HTTP/1.1\\r\\nHost: localhost\\r\\nX-Test: value\\r\\n\\r\\n")
  closed=await server.close()
  destroyed=await server.destroy()
  Box(if listening==Ok(()) && closed==Ok(()) && destroyed==Ok(()) && match result {Ok(bytes)=>bytes.decode_utf8().ends_with("hello typed HTTP"),Error(problem)=>false} {7} else {9})
 }`);
 compile(prefix+`record Context[T] {value:T,count:State[Nat]}
 pure handler[T](expected:T):AsyncFn[Context[T],http.Request,http.ResponseWriter,Result[Unit,Str]] {
  async(context:Context[T],request:http.Request,response:http.ResponseWriter):Result[Unit,Str]=>{
   count=await state.update(context.count,pure(value:Nat):Nat=>value+1)
   response.send_bytes(if context.value==expected && request.body=="body".encode_utf8() && count==1 {"context response".encode_utf8()} else {"wrong".encode_utf8()})
   Ok(())
  }
 }
 async fallback(context:Context[[Nat]],request:http.Request,response:http.ResponseWriter):Result[Unit,Str] {response.status(202);response.send("fallback");Ok(())}
 async entry(port:Nat):Box[Nat] {
  cell=await state.create(0)
  context=Context([1,2],cell)
  server=http.create_bound_contextual_server("127.0.0.1",port,context)
  server.post("/data",handler([1,2]))
  server.fallback(@fallback)
  listening=await server.listen()
  first=await request(port,"POST /data HTTP/1.1\\r\\nHost: localhost\\r\\nContent-Length: 4\\r\\n\\r\\nbody")
  second=await request(port,"GET /missing HTTP/1.1\\r\\nHost: localhost\\r\\n\\r\\n")
  continued=await request(port,"POST /data HTTP/1.1\\r\\nHost: localhost\\r\\nContent-Length: 4\\r\\nExpect: 100-continue\\r\\n\\r\\n")
  count=await state.read(cell)
  destroyed=await server.destroy()
  Box(if listening==Ok(()) && destroyed==Ok(()) && count==1 && match continued {Ok(bytes)=>bytes.decode_utf8().starts_with("HTTP/1.1 100 Continue") && bytes.decode_utf8().ends_with("Bad Request\\n"),Error(problem)=>false} && match first {Ok(bytes)=>bytes.decode_utf8().ends_with("context response"),Error(problem)=>false} && match second {Ok(bytes)=>bytes.decode_utf8().ends_with("fallback"),Error(problem)=>false} {7} else {9})
 }`);
 compile(prefix+`async failure(request:http.Request,response:http.ResponseWriter):Result[Unit,Str] {Error("handler failure")}
 async entry(port:Nat):Box[Nat] {
  server=http.create_bound_server("127.0.0.1",port)
  held=widen(Held(server.state,1))
  alias=http.Server(held.state)
  server.get("/fail",@failure)
  listening=await server.listen()
  result=await request(port,"GET /fail HTTP/1.1\\r\\nHost: localhost\\r\\n\\r\\n")
  destroyed=await server.destroy()
  repeated=await alias.destroy()
  closed=await alias.close()
  expired=await alias.listen()
  Box(if listening==Ok(()) && destroyed==Ok(()) && repeated==Ok(()) && closed==Ok(()) && match expired {Ok(done)=>false,Error(problem)=>problem.message!=""} && match result {Ok(bytes)=>bytes.decode_utf8().starts_with("HTTP/1.1 500"),Error(problem)=>false} {7} else {9})
 }`);
 compile(prefix+`async handler(request:http.Request,response:http.ResponseWriter):Result[Unit,Str] {response.send("unused");Ok(())}
 async entry(port:Nat):Box[Nat] {
  invalid=http.create_server(0)
  bad=await invalid.listen()
  released=await invalid.destroy()
  server=http.create_bound_server("127.0.0.1",port)
  server.get("/same",@handler)
  server.get("/same?query",@handler)
  duplicate=await server.listen()
  disposed=await server.destroy()
  Box(if released==Ok(()) && disposed==Ok(()) && match bad {Ok(done)=>false,Error(problem)=>problem.message!=""} && match duplicate {Ok(done)=>false,Error(problem)=>problem.message!=""} {7} else {9})
 }`,null,"typed-http-setup");
 compile("import stdlib/host/async as host\n"+prefix+`async handler(request:http.Request,response:http.ResponseWriter):Result[Unit,Str] {Ok(())}
 async entry(port:Nat):Unit {
  server=http.create_bound_server("127.0.0.1",port)
  server.get("/exit",@handler)
  listening=await server.listen()
  await host.exit(if listening==Ok(()) {23} else {24})
  await host.exit(42)
 }`,null,"typed-http-exit");
 for(const source of [
  'pure bad(value:HttpServerState[Nat,Nat]):HttpServerState[Int,Nat] {value}',
  'record Holder[T] {state:HttpConnectionState[T,Nat]} pure bad(value:Holder[Nat]):Holder[Int] {value}',
  'record Chain[T] {state:HttpServerState[T,Nat],next:Option[Chain[T]]} pure bad(value:Chain[Nat]):Chain[Int] {value}',
 ]) compile('pure main():Bool {true}\n'+source,/invariant|incompatible|expected/);
 compile('pure main():Bool {true}\npure bad(state:HttpResponseState):PureFn[HttpResponseState] {pure ():HttpResponseState=>state}',/captur|resource/);
 compile('import stdlib/host as host\npure main():Bool {true}\nasync bad(duration:Duration):Result[Unit,host.HostError] {host.sleep(duration)}',/typed effect checking failed: async function cannot call blocking function .*sleep/);
 compile('import http/server as http\npure main():Bool {true}\npure bad(response:http.ResponseWriter):Unit {response.status(200)}',/typed effect checking failed: pure function cannot call impure function .*status/);
} finally {fs.rmSync(root,{recursive:true,force:true});}
console.log('typed HTTP source passed');
