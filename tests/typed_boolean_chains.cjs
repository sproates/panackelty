const legacyBaseline = require('./legacy_baseline.cjs');
const assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const writer=path.resolve(process.argv[2]),root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-booleans-'));
const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:root};
function run(args,status=0,vm='./panack-vm'){const r=spawnSync(vm,args,{env,encoding:'utf8',timeout:90000});assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;}
const chain=(operator,operand)=>Array.from({length:80},(_,i)=>operand(i)).join(' '+operator+' ');
const yes=chain('&&',()=> 'true'),no=chain('||',()=> 'false');
try{
 const input=path.join(root,'main.panack'),typed=path.join(root,'typed.bc'),legacy=path.join(root,'legacy.bc');
 const source=`import stdlib/host as host
 tick(index:Nat,value:Bool):Bool {print(index);value}
 pure take(number:Nat,value:Bool):Nat {if value {number} else {0}}
 pure terminal_and(flag:Bool):Nat {unused=take(8,${yes} && if flag {return 7} else {true});99}
 pure terminal_or(flag:Bool):Nat {unused=take(8,${no} || if flag {return 7} else {false});99}
 pure terminal_left(flag:Bool):Nat {unused=take(8,(if flag {return 7} else {true}) && ${yes});99}
 pure skipped_and():Nat {unused=take(8,false && ${yes} && if true {return 7} else {true});99}
 pure skipped_or():Nat {unused=take(8,true || ${no} || if true {return 7} else {false});99}
 main():Void {
  if !(${chain('&&',i=>`tick(${i},true)`)}) {host.exit(1)}
  if ${chain('&&',i=>`tick(${i},${i===0?'false':'true'})`)} {host.exit(2)}
  if ${chain('||',i=>`tick(${i},false)`)} {host.exit(3)}
  if !(${chain('||',i=>`tick(${i},${i===0?'true':'false'})`)}) {host.exit(4)}
  if terminal_and(true)!=7 || terminal_and(false)!=99 || terminal_or(true)!=7 || terminal_or(false)!=99 ||
     terminal_left(true)!=7 || terminal_left(false)!=99 || skipped_and()!=99 || skipped_or()!=99 {host.exit(5)}
  mut total=0
  for value in [1,2,3] {
    total += take(8,${yes} && if value==1 {continue} else if value==3 {break} else {true})
  }
  if total!=8 {host.exit(6)}
  print("Boolean chains passed")
 }`;
 fs.writeFileSync(input,source);
 const hex=run(['run',writer,'--project',input]).trim();assert.match(hex,/^(?:[0-9a-f]{2})+$/);fs.writeFileSync(typed,Buffer.from(hex,'hex'));
 legacyBaseline(input, legacy, env);fs.unlinkSync(input);
 assert.equal(fs.readFileSync(typed).readUInt16BE(9),10);assert.equal(fs.readFileSync(legacy).readUInt16BE(9),9);
 const numbers=Array.from({length:80},(_,i)=>i+'\n').join('');
 const expected=numbers+'0\n'+numbers+'0\nBoolean chains passed\n';
 for(const artifact of [legacy,typed])assert.equal(run(['run',artifact],0,process.env.PANACK_BOOLEAN_VM||'./panack-vm'),expected);
 for(const expression of [
  Array.from({length:80}).reduce(value=>'true && ('+value+')','true'),
  Array.from({length:80}).reduce((value,_,i)=>'('+value+') '+(i%2?'&&':'||')+' true','true'),
 ]){
  fs.writeFileSync(input,'pure main():Bool {'+expression+'}');
  assert.match(run(['run',writer,input],4),/^typed body depth limit in main /);
 }
 console.log('typed Boolean chains: deep lazy order, short-circuit, terminal stack cleanup and source-free v9/v10 parity passed');
}finally{fs.rmSync(root,{recursive:true,force:true});}
