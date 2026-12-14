const legacyBaseline = require('./legacy_baseline.cjs');
const assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const writer=path.resolve(process.argv[2]),harness=path.resolve(process.argv[3]);
const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-cpu-resources-'));let sequence=0;
function run(command,args,env=process.env,status=0){const r=spawnSync(command,args,{encoding:'utf8',timeout:90000,env});assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;}
function assertResourceOwner(wire){
 let cursor=17;const count=wire.readUInt32BE(cursor);cursor+=20;const records=[];
 for(let i=0;i<count;i++){
  cursor++;const names=[];for(let j=0;j<4;j++){const n=wire.readUInt16BE(cursor);cursor+=2;names.push(wire.subarray(cursor,cursor+n).toString());cursor+=n;}
  const fields=wire.readUInt32BE(cursor+8);cursor+=12;records.push({module:names[2],name:names[3],fields});
 }
 assert.ok(records.some(r=>r.module==='gzip.panack'&&r.name==='GzipChunk'&&r.fields===3));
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
 const artifact=path.join(root,'saved.bc');const wire=Buffer.from(hex,'hex');assert.equal(wire.readUInt16BE(9),10);assert.equal(fs.readFileSync(legacy).readUInt16BE(9),9);assertResourceOwner(wire);fs.writeFileSync(artifact,wire);fs.rmSync(dir,{recursive:true});
 run('./panack-vm',['check',artifact]);run('./panack-vm',['run',artifact]);run(harness,[legacy,mode.replace('typed-','legacy-')]);run(harness,[artifact,mode]);
}
const gzip=require('node:zlib').gzipSync(Buffer.alloc(70000,120));
const bytes=value=>'['+[...value].join(',')+'].reduce(buffers.empty(),pure (raw:Bytes,number:Nat):Bytes=>raw.push(number))';
const digest=bytes(require('node:crypto').createHash('sha256').update('abc').digest());
try {
 for(const async of [false,true]){
  const wait=async?'await ':'';
  compile(`import stdlib/digest/sha256${async?'/async':''} as sha
import stdlib/compression/gzip${async?'/async':''} as gzip
import stdlib/digest/sha256/errors::{Sha256ErrorKind.InvalidContext,Sha256ErrorKind.ChunkTooLarge}
import stdlib/compression/gzip/errors::{GzipErrorKind.InvalidDecoder,GzipErrorKind.OutputLimitExceeded,GzipErrorKind.DecodeFailed,GzipErrorKind.UnsupportedOutputLimit}
import stdlib/bytes as buffers
record Box[T] {value:T}
record Holder[T] {value:T}
pure keep[T](value:T):Holder[T] {Holder(value)}
pure main():Bool {retain=@entry;sha.hash("abc".encode_utf8())==${digest}}
${async?'async ':''}entry():Box[Nat] {
 context=match ${wait}sha.create() {Ok(value)=>value,Error(problem)=>{return Box(10)}}
 alias=keep(context)
 first=${wait}sha.update(context,"a".encode_utf8())
 second=${wait}sha.update(alias.value,"bc".encode_utf8())
 result=${wait}sha.finish(context)
 stale=${wait}sha.update(alias.value,"".encode_utf8())
 stale_finish=${wait}sha.finish(alias.value)
 stale_close=${wait}sha.close(alias.value)
 other=match ${wait}sha.create() {Ok(value)=>value,Error(problem)=>{return Box(11)}}
 boundary=${wait}sha.update(other,"${'x'.repeat(65536)}".encode_utf8())
 too_large=${wait}sha.update(other,"${'x'.repeat(65537)}".encode_utf8())
 closed=${wait}sha.close(other)
 after_close=${wait}sha.finish(other)
 decoder=match ${wait}gzip.create_decoder(70000) {Ok(value)=>value,Error(problem)=>{return Box(12)}}
 decoder_alias=keep(decoder)
 mut remaining=${bytes(gzip)}
 mut output=buffers.empty()
 mut finished=false
 for index in 0..4 {
  if finished {break}
  chunk=match ${wait}gzip.decode_chunk(decoder_alias.value,remaining,true) {Ok(value)=>value,Error(problem)=>{return Box(13)}}
  output=output.join(chunk.data)
  remaining=buffers.slice(remaining,chunk.consumed,remaining.length())
  finished=chunk.finished
 }
 decoder_closed=${wait}gzip.close(decoder)
 decoder_stale=${wait}gzip.decode_chunk(decoder_alias.value,buffers.empty(),true)
 decoder_close_again=${wait}gzip.close(decoder_alias.value)
 limited=match ${wait}gzip.create_decoder(1) {Ok(value)=>value,Error(problem)=>{return Box(14)}}
 limited_result=${wait}gzip.decode_chunk(limited,${bytes(gzip)},true)
 limited_close=${wait}gzip.close(limited)
 malformed=match ${wait}gzip.create_decoder(100) {Ok(value)=>value,Error(problem)=>{return Box(15)}}
 malformed_result=${wait}gzip.decode_chunk(malformed,"not gzip".encode_utf8(),true)
 malformed_close=${wait}gzip.close(malformed)
 invalid_limit=${wait}gzip.create_decoder(268435457)
 checks=[sha.hash("abc".encode_utf8())==${digest},
  first==Ok(()) && second==Ok(()) && result==Ok(${digest}),
  match stale {Error(problem)=>problem.kind==InvalidContext(),Ok(value)=>false},
  match stale_finish {Error(problem)=>problem.kind==InvalidContext(),Ok(value)=>false},
  match stale_close {Error(problem)=>problem.kind==InvalidContext(),Ok(value)=>false},
  boundary==Ok(()) && closed==Ok(()),
  match too_large {Error(problem)=>problem.kind==ChunkTooLarge(),Ok(value)=>false},
  match after_close {Error(problem)=>problem.kind==InvalidContext(),Ok(value)=>false},
  finished && remaining.length()==0 && output.length()==70000 && output=="${'x'.repeat(70000)}".encode_utf8(),
  decoder_closed==Ok(()) && limited_close==Ok(()) && malformed_close==Ok(()),
  match decoder_stale {Error(problem)=>problem.kind==InvalidDecoder(),Ok(value)=>false},
  match decoder_close_again {Error(problem)=>problem.kind==InvalidDecoder(),Ok(value)=>false},
  match limited_result {Error(problem)=>problem.kind==OutputLimitExceeded(),Ok(value)=>false},
  match malformed_result {Error(problem)=>problem.kind==DecodeFailed(),Ok(value)=>false},
  match invalid_limit {Error(problem)=>problem.kind==UnsupportedOutputLimit(),Ok(value)=>false}]
 mut answer=7
 for index in 0..checks.len() {if !checks[index] {answer=100+index;break}}
 Box(answer)
}`,{mode:async?'typed-cpu-resources-async':'typed-cpu-resources-sync'});
 }
 for(const[source,diagnostic]of[
  ['pure bad(handle:Sha256Context):PureFn[Sha256Context] {pure ():Sha256Context=>handle}',/cannot capture handle.*native resource/],
  ['pure bad(handle:GzipDecoder):PureFn[GzipDecoder] {pure ():GzipDecoder=>handle}',/cannot capture handle.*native resource/],
  ['import stdlib/digest/sha256 as sha\npure bad():Result[Sha256Context,sha.Sha256Error] {sha.create()}',/pure function cannot call impure function .*create/],
  ['import stdlib/host::{HostError}\nbad():Result[Sha256Context,HostError] {sha256_create()}',/removed global primitive: sha256_create/],
 ]){
  const dir=path.join(root,'negative-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source+'\npure main():Bool {true}');
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};assert.match(run('./panack-vm',['run',writer,'--project',input],env,4),diagnostic);
 }
 console.log('typed CPU resources: all14 operations, pure hash, resource aliases, bounded chunks and v9/v10 parity passed');
}finally{fs.rmSync(root,{recursive:true,force:true});}
