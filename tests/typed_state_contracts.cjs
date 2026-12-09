// Independent State descriptors and instructions, without source compilation.
const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const cat=(...parts)=>Buffer.concat(parts.flat());
const u8=n=>Buffer.from([n]);
const u16=n=>{const b=Buffer.alloc(2);b.writeUInt16BE(n);return b;};
const u32=n=>{const b=Buffer.alloc(4);b.writeUInt32BE(n);return b;};
const name=s=>cat(u16(Buffer.byteLength(s)),Buffer.from(s));
const closed=0xffffffff;
const type=(kind,target,binder=closed,start=0,count=0)=>cat(u8(kind),u32(target),u32(binder),u32(start),u32(count));
const contract=(index,binder,start,count,result,effect)=>cat(u32(index),u32(binder),u32(start),u32(count),u32(result),u8(effect));
const fn=(n,params,code,effect)=>cat(name(n),u8(effect),u8(params.length),params.map(name),u32(code.length),code);
const load=n=>cat(u8(1),name(n));
const store=n=>cat(u8(2),name(n));
const call=(n,arity,opcode=17)=>cat(u8(opcode),name(n),u8(arity));
const create=(n='state_create',schema=1)=>cat(u8(33),name(n),u32(schema));
const ret=u8(20),pop=u8(3);
const nat=cat(u8(0),u8(0),u16(1),u8(7));
const str=cat(u8(0),u8(3),u32(3),Buffer.from('bad'));
function artifact(options={}){
  const schema=cat([0,8,4,0,2].map(u32),
    type(0,0),type(6,options.stateTarget??0,options.stateBinder??closed,0,options.stateSlots??1),
    type(5,1,closed,1,2),type(0,5),type(6,0,closed,3,1),
    type(5,0,closed,1,2),type(5,2,closed,1,2),type(0,8),[0,0,0,3].map(u32),[0,0].map(u32));
  const contracts=cat(u32(2),u32(1),contract(0,0,0,1,0,options.callbackEffect??1),
    contract(1,1,1,0,options.mainResult??0,options.mainEffect??0),u32(0));
  const main=options.main??[options.initial??nat,create(options.createName??'state_create',options.createType??1),
    store('cell'),load('cell'),cat(u8(31),name('identity'),u32(options.callbackType??2)),
    call('state_update',2),pop,load('cell'),call(options.readName??'state_read',options.readArity??1,options.readOpcode??17),ret];
  return cat(Buffer.from('PANACKBC\0'),u16(10),u16(2),
    [schema,contracts,cat(u32(0),u32(0),u32(0))].map(s=>cat(u32(s.length),s)),
    fn('identity',['value'],options.callbackBody??[load('value'),ret],options.callbackEffect??1),
    fn('main',[],main,options.mainEffect??0));
}
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-state-wire-'));
const file=path.join(dir,'state.bc');
function run(bytes,accepted,label,command='run'){
  fs.writeFileSync(file,bytes);
  const result=spawnSync('./panack-vm',[command,file],{encoding:'utf8',timeout:90000});
  assert.ifError(result.error);
  assert.equal(result.status,accepted?0:1,label+': '+result.stdout+result.stderr);
  if(!accepted)assert.match(result.stdout+result.stderr,/error:/);
}
try{
  run(artifact(),true,'checked creation update and read');
  run(artifact({mainEffect:2,mainResult:7,main:[nat,create('state_create_async'),store('cell'),
    load('cell'),cat(u8(31),name('identity'),u32(2)),call('state_update_async',2,22),pop,
    load('cell'),call('state_read_async',1,22),pop,call('$unit',0),ret]}),true,'async creation update and read');
  for(const [options,label] of [
    [{stateTarget:1},'State target must be zero'],[{stateSlots:0},'State payload required'],
    [{stateSlots:2},'State has exactly one payload'],[{createType:0},'creation requires State descriptor'],
    [{stateBinder:0},'State descriptor cannot introduce a binder'],
    [{createType:999},'unknown State descriptor'],[{createName:'print'},'creation name restricted'],
    [{initial:str},'initial payload contract'],[{createType:4},'wrong State payload descriptor'],
    [{mainEffect:1},'pure caller cannot create State'],
    [{createName:'state_create_async'},'ordinary caller cannot await creation'],
    [{readName:'state_read_async'},'async read cannot use ordinary call'],
    [{readOpcode:22},'ordinary read cannot use await call'],[{readArity:2},'read arity'],
    [{callbackEffect:0,callbackType:5},'update callback must be pure'],
    [{callbackEffect:2,callbackType:6},'update callback cannot be async'],
    [{callbackBody:[str,ret]},'update result contract'],
    [{main:[nat,call('state_create',1),ret]},'legacy create cannot mint typed State'],
    [{main:[nat,call('state_read',1),ret]},'read requires stamped cell'],
    [{main:[create(),ret]},'creation stack underflow'],
    [{main:[nat,ret,create('print')]},'unreachable invalid creation name'],
    [{main:[nat,ret,create('state_create',999)]},'unreachable invalid State descriptor'],
  ])run(artifact(options),false,label);
  const legacy=cat(Buffer.from('PANACKBC\0'),u16(9),u16(1),fn('main',[],[nat,create(),ret],0));
  run(legacy,false,'v9 opcode rejection','check');
  const bytes=artifact(),offset=bytes.indexOf(create());assert.ok(offset>0);
  for(let n=1;n<create().length;n++)run(bytes.subarray(0,offset+n),false,'truncated creation '+n,'check');
  console.log('typed State: independent descriptors, effect, payload and wire contracts passed');
}finally{fs.rmSync(dir,{recursive:true,force:true});}
