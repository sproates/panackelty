// Independent resource metadata vectors; verification does not create resources.
const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const cat = (...parts) => Buffer.concat(parts.flat());
const u8 = n => Buffer.from([n]);
const u16 = n => { const b=Buffer.alloc(2); b.writeUInt16BE(n); return b; };
const u32 = n => { const b=Buffer.alloc(4); b.writeUInt32BE(n); return b; };
const name = s => cat(u16(Buffer.byteLength(s)),Buffer.from(s));
const closed=0xffffffff;
const stems=['sha256_create','sha256_update','sha256_finish','sha256_close','gzip_decoder_create','gzip_decoder_decode','gzip_decoder_close'];
const fn=(label,params,code,effect)=>cat(name(label),u8(effect),u8(params.length),params.map(name),u32(code.length),code);
function artifact(o={}) {
 const types=[],args=[],fields=[],records=[];
 function type(kind,target,children=[],binder=closed) {
  const index=types.length,start=kind===0||kind===2?0:args.length;
  args.push(...children); types.push(cat(u8(kind),u32(target),u32(binder),u32(start),u32(children.length))); return index;
 }
 function record(label,module,members=[]) {
  const index=records.length,start=members.length?fields.length:0;
  for(let [field,expression] of members) {
   if(o.badField===label+'.'+field)field+='Other';
   if(o.badFieldType===label+'.'+field)expression=expression===str?bool:str;
   fields.push(cat(name(field),u32(expression)));
  }
  records.push(cat(u8(o.badPackage===label?0:2),name(o.packageName===label?'other':''),name(o.packageVersion===label?'1.0':''),
   name(o.badModule===label?'other.panack':module),name(o.badName===label?label+'Other':label),u32(index),u32(start),u32(members.length)));
  return index;
 }
 const nat=type(0,0),bool=type(0,4),str=type(0,5),bytes=type(0,6),unit=type(0,8);
 record('Result','core.panack');
 const success=type(2,0,[],0),failure=type(2,1,[],0);
 const error=type(1,record('HostError','host.panack',[['operation',str],['code',str],['native_code',nat]]));
 let members=[['consumed',nat],['data',bytes],['finished',bool]];
 if(o.shortChunk)members.pop(); if(o.extraChunk)members.push(['extra',nat]);
 if(o.swapChunk)[members[0],members[1]]=[members[1],members[0]];
 const chunk=type(1,record('GzipChunk','gzip.panack',members));
 const sha=type(8,o.shaTarget??4,o.shaArgument?[nat]:[],o.hostBinder??closed);
 const gzip=type(8,o.gzipTarget??5,o.gzipArgument?[nat]:[],o.hostBinder??closed);
 const signatures=[[[],sha],[[sha,bytes],unit],[[sha],bytes],[[sha],unit],[[nat],gzip],[[gzip,bytes,bool],chunk],[[gzip],unit]];
 const operation=o.operation??5,async=o.async??false,effect=o.effect??(async?2:0);
 const [inputs,payload]=signatures[operation];
 const result=type(1,0,[o.wrongPayload?nat:payload,o.errorString?str:error]);
 const operands=[...inputs];
 if(o.argumentIndex!==undefined)operands[o.argumentIndex]=o.unknownArgument?999:(inputs[o.argumentIndex]===bool?str:bool);
 if(o.extraArgument)operands.push(nat);
 const schema=cat([3,types.length,args.length,fields.length,5].map(u32),records,types,args.map(u32),fields,[2,0,0,0,0].map(u32));
 const contract=(index,binder,start,count,result,effect)=>cat([index,binder,start,count,result].map(u32),u8(effect));
 const contracts=cat(u32(2),u32(inputs.length),contract(0,3,0,inputs.length,bool,effect),contract(1,4,inputs.length,0,bool,1),inputs.map(u32));
 const variants=cat([1,2,2,0,0,2].map(u32),name(o.badOk?'Success':'Ok'),u32(0),u32(1),name('Error'),u32(1),u32(1),u32(o.swapResult?failure:success),u32(o.swapResult?success:failure));
 const operationName=o.name??stems[operation]+(async?'_async':'');
 const instruction=o.legacy?cat(u8(async?22:17),name(operationName),u8(inputs.length)):
  cat(u8(o.opcode??36),name(operationName),u8(o.arity??operands.length),operands.map(u32),u32(o.unknownResult?999:o.bareResult?payload:result));
 const params=inputs.map((_,i)=>'p'+i);
 return cat(Buffer.from('PANACKBC\0'),u16(10),u16(2),[schema,contracts,variants].map(s=>cat(u32(s.length),s)),
  fn('entry',params,[...params.map(p=>cat(u8(1),name(p))),instruction,u8(3),cat(u8(0),u8(4),u8(1)),u8(20)],effect),
  fn('main',[],[cat(u8(0),u8(4),u8(1)),u8(20)],1));
}
const directory=fs.mkdtempSync(path.join(os.tmpdir(),'panack-cpu-resources-wire-')),file=path.join(directory,'resource.bc');
function check(options,accepted,label) {
 fs.writeFileSync(file,artifact(options));
 const r=spawnSync('./panack-vm',['check',file],{encoding:'utf8',timeout:90000});assert.ifError(r.error);
 assert.equal(r.status,accepted?0:1,label+': '+r.stdout+r.stderr);
 if(!accepted)assert.match(r.stdout+r.stderr,/error:/);
}
try {
 for(let operation=0;operation<stems.length;operation++)for(const async of [false,true]) {
  const base={operation,async},label=stems[operation]+(async?'_async':'');check(base,true,label);
  for(const mutation of [{legacy:true},{effect:1},{effect:async?0:2},{unknownResult:true},{bareResult:true},{wrongPayload:true},{extraArgument:true},{errorString:true},{badOk:true},{swapResult:true},{arity:65}])check({...base,...mutation},false,label+JSON.stringify(mutation));
  for(let argumentIndex=0;argumentIndex<[0,2,1,1,1,3,1][operation];argumentIndex++)check({...base,argumentIndex},false,label+' operand '+argumentIndex);
 }
 for(const declaration of ['Result','HostError','GzipChunk'])for(const key of ['badPackage','badModule','badName','packageName','packageVersion'])check({[key]:declaration},false,declaration+' '+key);
 for(const field of ['HostError.operation','HostError.code','HostError.native_code','GzipChunk.consumed','GzipChunk.data','GzipChunk.finished']) {
  check({badField:field},false,'field '+field);
  check({badFieldType:field},false,'field type '+field);
 }
 for(const mutation of [{shortChunk:true},{extraChunk:true},{swapChunk:true},{shaArgument:true},{gzipArgument:true},{shaTarget:7},{gzipTarget:7},{hostBinder:0},
  {operation:0,shaTarget:5},{operation:1,shaTarget:5},{operation:4,gzipTarget:4},{operation:5,gzipTarget:4},
  {operation:0,shaTarget:3},{operation:4,gzipTarget:3},{operation:0,shaTarget:6},{operation:4,gzipTarget:6},{argumentIndex:0,unknownArgument:true},
  {name:'sha256_hash'},{name:'sha256_hash_async'},{name:'digest_sha256_open'},{opcode:35}])check(mutation,false,JSON.stringify(mutation));
 console.log('typed CPU resources: fourteen signatures, operands, effects, opaque families and canonical GzipChunk passed');
} finally {fs.rmSync(directory,{recursive:true,force:true});}
