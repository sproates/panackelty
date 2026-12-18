const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-core-methods-'));
function run(cmd,args,status=0){
  const r=spawnSync(cmd,args,{encoding:'utf8',timeout:90000});
  assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;
}
try {
  const input=path.join(dir,'input.panack'),artifact=path.join(dir,'saved.bc');
  function compile(program,mode='answer',failure=null){
    fs.writeFileSync(input,'record Answer {value:Nat}\n'+program);
    let bytes;
    try {bytes=Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),input]).trim(),'hex');}
    catch(error){throw new Error(program,{cause:error});}
    fs.writeFileSync(artifact,bytes);fs.unlinkSync(input);
    if(failure){const r=spawnSync('./panack-vm',['run',artifact],{encoding:'utf8',timeout:90000});assert.ifError(r.error);assert.equal(r.status,1);assert.match(r.stderr+r.stdout,failure);return bytes;}
    run('./panack-vm',['run',artifact]);
    if(process.argv[3])run(path.resolve(process.argv[3]),[artifact,mode]);
    if(process.argv[4])assert.match(run(path.resolve(process.argv[4]),['typed-artifact',artifact]),/allocation failures: ok/);
    return bytes;
  }
  for(const condition of [
    '"aβc".len()==3 && "aβc".slice(1,2)=="β" && "aβc".reverse()=="cβa"',
    '"abc".starts_with("ab") && "abc".starts_with_at("b",1) && !"abc".starts_with("bc")',
    '"7".is_digit() && "A".is_letter() && " ".is_whitespace() && !"a7".is_letter()',
    '"42".parse_nat()==42 && "é".encode_utf8().length()==2',
    '"".encode_utf8().push(65).at(0)==65 && "".encode_utf8().push(65).decode_utf8()=="A"',
    '"a".encode_utf8().join("b".encode_utf8()).decode_utf8()=="ab"',
    '[1].append(2).concat([3]).len()==3 && [1].append(2)[1]==2',
    '[1].concat([-1])[1]==-1 && [-1].concat([1])[0]==-1',
    '(7).divide(2)==3 && (4/2).nat()==2 && (1/2).dec()==0.5'
  ])compile('pure main():Answer { Answer(if '+condition+' {1} else {9}) }');
  compile('pure main():Answer {m:Map[Nat,Str]=map(); s:Set[Nat]=set(); Answer(if m.put(1,"a").len()==1 && s.add(1).len()==1 {1} else {9})}');
  compile('record Box[T] {value:T} pure grow[T](values:[T],item:T):[T] {values.append(item).concat(values)} pure main():Answer {items:[Box[Int]]=[Box(1)]; result=grow(items,Box(2)); Answer(if result.len()==3 && result[1].value>1 {1} else {9})}');
  compile('pure main():Answer {mut n:Nat=0; result=[if true {n++; n} else {0}].append(if true {n++; n} else {0}); Answer(if result[0]==1 && result[1]==2 {1} else {9})}');
  compile('pure main():Answer {text="abc".slice(if true {return Answer(1)} else {0},2); Answer(9)}');
  compile('pure time_check(start:Instant,delta:Duration):Bool {later=start.add(delta); later.difference(start).ticks()==delta.ticks() && start.is_before(later) && !later.is_before(start)} pure main():Answer {Answer(1)}','core-time');
  for(const expression of ['"bad".parse_nat()','"a".slice(2,3)','"".encode_utf8().push(256)','"".encode_utf8().at(0)','"".encode_utf8().push(255).decode_utf8()','(1).divide(0)','(1/2).nat()']) {
    compile('pure main():Answer {value='+expression+'; Answer(1)}','answer',/error:/);
  }
  for(const source of [
    'pure main():Nat {"a".slice(-1,2).len()}',
    'pure main():[Nat] {[1].append("bad")}'
  ]){fs.writeFileSync(input,source);assert.match(run('./panack-vm',['run',path.resolve(process.argv[2]),input],4),/typed/);}
  compile('pure reverse(n:Nat):Nat {n} pure main():Answer {Answer(if "ab".reverse()=="ba" {reverse(1)} else {9})}');
  const wire=compile('pure main():Answer {Answer("a".reverse().len())}');
  let cursor=13;
  for(let i=0;i<3;i++){const size=wire.readUInt32BE(cursor);cursor+=4+size;}
  function name(){const at=cursor;const size=wire.readUInt16BE(cursor);cursor+=2+size;return {at,end:cursor,text:wire.subarray(at+2,cursor).toString()};}
  const calls=[];
  for(let f=0;f<wire.readUInt16BE(11);f++){
    name();cursor++;const arity=wire[cursor++];for(let a=0;a<arity;a++)name();
    const count=wire.readUInt32BE(cursor);cursor+=4;
    for(let i=0;i<count;i++){
      const op=wire[cursor++];
      if(op===0){const tag=wire[cursor++];if(tag===3){const size=wire.readUInt32BE(cursor);cursor+=4+size;}else if(tag===0)name();else assert.fail('unexpected constant');}
      else if(op===17){const call=name();call.arity=cursor++;calls.push(call);}
      else if(op===24)cursor+=6;
      else if(op===5)cursor++;
      else if(op!==20)assert.fail('unexpected opcode '+op);
    }
  }
  assert.equal(cursor,wire.length);
  const reverse=calls.find(c=>c.text==='reverse');assert.ok(reverse);
  function reject(bytes,diagnostic){fs.writeFileSync(artifact,bytes);const r=spawnSync('./panack-vm',['run',artifact],{encoding:'utf8',timeout:90000});assert.ifError(r.error);assert.equal(r.status,1);assert.match(r.stderr+r.stdout,diagnostic);}
  function renamed(text){const length=Buffer.alloc(2);length.writeUInt16BE(Buffer.byteLength(text));return Buffer.concat([wire.subarray(0,reverse.at),length,Buffer.from(text),wire.subarray(reverse.end)]);}
  reject(renamed('print'),/unsupported typed execution profile/);
  reject(renamed('byte_len'),/Bytes/);
  reject(renamed('path_display'),/Path/);
  reject(renamed('duration_nanoseconds'),/Int/);
  reject(renamed('path_from_native'),/unsupported typed execution profile/);
  const wrongArity=Buffer.from(wire);wrongArity[reverse.arity]=2;reject(wrongArity,/call arity mismatch/);
  // Pin both allowlists to the canonical callback-free registry. New registry
  // operations require deliberate profile review rather than automatic admission.
  const writer=fs.readFileSync('src/bytecode/typed_body_codec.panack','utf8');
  const native=fs.readFileSync('src/vm/verify.c','utf8');
  const registry=fs.readFileSync('src/compiler/owned_intrinsics.panack','utf8');
  const names=text=>[...text.matchAll(/"([a-z0-9_$]+)"/g)].map(m=>m[1]).sort();
  const approved=names(writer.split('pure typed_native_names()')[1].split('\n}')[0]);
  assert.equal(approved.length,47);
  assert.deepEqual(names(native.split('static bool typed_native_builtin')[1].split('return false;')[0]),approved);
  const canonical=[...new Set(['map','set',...names(registry.split('pub pure owned_intrinsic_lowering')[1]).filter(n=>!n.startsWith('$intrinsic_'))])].sort();
  const helpers=['path_join','path_suffix','path_parent','path_is_absolute','path_with_suffix','sha256_hash','http_bytes_slice','duration_nanoseconds','path_native_bytes','path_display','path_absolute','path_directory'];
  assert.deepEqual(approved,[...canonical,...helpers,'format_decimal_numeric','bytes','$unit','path_current'].sort());
  const contracts=fs.readFileSync('src/compiler/native_contracts.panack','utf8');
  assert.match(contracts,/NativeSpecialisation\("format_decimal_numeric", "format_decimal_numeric", 3, true, false, false, true,\s*\[NativeOwner\("format\.panack", "decimal"\)\]/);
  for(const helper of helpers){
    const pattern=new RegExp('NativeContract\\("'+helper+'", \\[[^\\]]*\\], NativeValue\\("(Bytes|Duration|Str|Bool|Path)"\\), false, true,');
    assert.match(contracts,pattern,'helper must retain a pure scalar native contract');
  }
  console.log('typed core methods: saved scalar/collection operations, conversions, exits and failures passed');
} finally {fs.rmSync(dir,{recursive:true,force:true});}
