// Independent v10 callable metadata/instruction vectors; no source compiler.
const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const cat = (...parts) => Buffer.concat(parts.flat());
const u8 = n => Buffer.from([n]);
const u16 = n => { const b = Buffer.alloc(2); b.writeUInt16BE(n); return b; };
const u32 = n => { const b = Buffer.alloc(4); b.writeUInt32BE(n); return b; };
const name = s => cat(u16(Buffer.byteLength(s)), Buffer.from(s));
const closed = 0xffffffff;
const type = (kind, target, binder = closed, start = 0, count = 0) =>
  cat(u8(kind), u32(target), u32(binder), u32(start), u32(count));
const fn = (n, params, code, flags = 1) => cat(name(n),u8(flags),u8(params.length),params.map(name),u32(code.length),code);
const load = n => cat(u8(1),name(n));
const ret = u8(20);
const constant = cat(u8(0),u8(0),u16(1),u8(7));
const text = s => cat(u8(0),u8(3),u32(Buffer.byteLength(s)),Buffer.from(s));
const reference = (target='identity',schema=2) => cat(u8(31),name(target),u32(schema));
const contract = (index,binder,start,count,result,effect = 1) =>
  cat(u32(index),u32(binder),u32(start),u32(count),u32(result),u8(effect));
function artifact(options = {}) {
  const wide = options.wideSlots ?? 1;
  const schema = cat([0,11,6+wide,0,4].map(u32),
    type(0,0),type(0,4),type(5,options.callableEffect ?? 1,closed,0,options.slots ?? 2),
    type(5,0,closed,0,2),type(5,2,closed,0,2),type(0,5),type(5,1,closed,2,2),
    type(2,0,1),type(5,1,closed,4,2),type(2,0,3),type(5,1,closed,6,wide),
    [0,0,5,0,options.genericArgument ?? 7,7,...Array(wide).fill(0)].map(u32),
    [0,1,0,1].map(u32));
  const contracts = cat(u32(3),u32(3),
    contract(0,1,1,2,7,options.applyEffect ?? 1),contract(1,0,0,1,0,options.identityEffect ?? 1),
    contract(2,2,3,0,0),[0,8,7].map(u32));
  const value = reference(options.target ?? 'identity',options.referenceType ?? 2);
  const apply = [load('callback'),load('input'),cat(u8(options.invokeOpcode ?? 21),u8(options.invokeArity ?? 1)),ret];
  const main = options.mainCode ?? [value,constant,
    cat(u8(25),name('apply'),u8(2),u8(1),u32(0)),ret];
  return cat(Buffer.from('PANACKBC\0'),u16(10),u16(3),
    [schema,contracts,cat(u32(0),u32(0),u32(0))].map(s=>cat(u32(s.length),s)),
    fn('apply',['callback','input'],apply,options.applyEffect ?? 1),
    fn('identity',['input'],options.identityCode ?? [load('input'),ret],options.identityEffect ?? 1),fn('main',[],main));
}
const dir = fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-callables-wire-'));
const file = path.join(dir,'callable.bc');
function run(bytes, accepted, label, command = 'check') {
  fs.writeFileSync(file,bytes);
  const result=spawnSync('./panack-vm',[command,file],{encoding:'utf8',timeout:90000});
  assert.ifError(result.error);
  assert.equal(result.status,accepted?0:1,label+': '+result.stdout+result.stderr);
  if(!accepted)assert.match(result.stdout+result.stderr,/error:/);
}
try {
  run(artifact(),true,'checked reference through generic higher-order helper','run');
  run(artifact({wideSlots:65}),true,'64 callable parameters plus return slot');
  for(const [options,label] of [
    [{wideSlots:66},'callable parameter limit'],[{slots:0},'missing return slot'],
    [{callableEffect:3},'invalid callable effect'],[{referenceType:999},'unknown reference schema'],
    [{referenceType:0},'reference schema is not callable'],[{referenceType:6},'wrong parameter schema'],
    [{target:'missing'},'missing function'],[{target:'print'},'native reference'],
    [{target:'apply'},'generic function reference'],
    [{identityEffect:0},'ordinary target advertised as pure'],
    [{identityEffect:2},'async target advertised as pure'],
    [{genericArgument:9},'foreign function binder in callable signature'],
    [{invokeArity:65},'indirect argument bound'],
    [{invokeOpcode:23},'pure function cannot await'],
  ])run(artifact(options),false,label);
  run(artifact({invokeArity:2}),false,'indirect runtime argument mismatch','run');
  run(artifact({mainCode:[text('identity'),constant,cat(u8(21),u8(1)),ret]}),false,
    'ordinary text grants no typed callable authority','run');
  run(artifact({mainCode:[reference(),text('wrong'),cat(u8(21),u8(1)),ret]}),false,
    'indirect argument value must satisfy its schema','run');
  run(artifact({identityCode:[text('wrong'),ret]}),false,'indirect result must satisfy its schema','run');
  run(artifact({identityEffect:2,callableEffect:2,
    mainCode:[reference(),constant,cat(u8(21),u8(1)),ret]}),false,'async reference cannot be called synchronously','run');
  const legacy=cat(Buffer.from('PANACKBC\0'),u16(9),u16(1),fn('main',[],[
    cat(u8(31),name('main'),u32(0)),ret]));
  run(legacy,false,'v9 opcode rejection');
  const wire=artifact(),offset=wire.indexOf(cat(u8(31),name('identity')));
  assert.ok(offset>0);
  const typeOffset=offset+1+2+Buffer.byteLength('identity');
  for(let n=0;n<4;n++)run(wire.subarray(0,typeOffset+n),false,'truncated reference type '+n);
  console.log('typed callables: independent metadata, authority, scope, effect and wire boundaries passed');
}finally{fs.rmSync(dir,{recursive:true,force:true});}
