const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-core-'));
function run(cmd,args,status=0){
  const r=spawnSync(cmd,args,{encoding:'utf8',timeout:90000});
  assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;
}
// The pure standalone writer cannot read the installed library. Keep its two
// intrinsic schemas pinned to the actual canonical declarations, including order.
const library=fs.readFileSync('src/stdlib/core.panack','utf8');
const implementation=fs.readFileSync('src/bytecode/typed_body_codec.panack','utf8');
const literal=implementation.match(/pure core_enum_source\(\): Str \{\s*("(?:[^"\\]|\\.)*")\s*\}/);
assert.ok(literal);
const supplied=JSON.parse(literal[1]);
const canonical=['Option','Result'].map(n=>library.match(new RegExp(`enum ${n}\\[[^\\]]+\\]\\s*\\{[^}]*\\}`))[0]).join('\n');
assert.equal(supplied.replace(/\s/g,''),canonical.replace(/\s/g,''));
const source=`record Box[T] { value:T }
record Report { original:Option[Box[Nat]], widened:Option[Box[Int]], result:Result[Box[Int],Str], failure:Result[Box[Int],Str], empty:Option[Box[Int]], child:Box[Int] }
pure read(value:Option[Box[Int]]):Box[Int] {
  match value { Some(item)=>{ return item }, None()=>Box(9) }
}
pure success[T](value:T):Result[T,Str] { Ok(value) }
pure main():Report {
  original:Option[Box[Nat]]=Some(Box(1))
  widened:Option[Box[Int]]=original
  result:Result[Box[Int],Str]=success(Box(1))
  failure:Result[Box[Int],Str]=Error("failed")
  empty:Option[Box[Nat]]=None()
  Report(original,widened,result,failure,empty,read(widened))
}`;
try{
  const input=path.join(dir,'input.panack'),artifact=path.join(dir,'saved.bc');
  function compile(program,probe){
    fs.writeFileSync(input,program);
    const bytes=Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),input]).trim(),'hex');
    fs.writeFileSync(artifact,bytes);fs.unlinkSync(input);
    run('./panack-vm',['run',artifact]);
    if(process.argv[3])run(path.resolve(process.argv[3]),[artifact,probe]);
    if(process.argv[4])assert.match(run(path.resolve(process.argv[4]),['typed-artifact',artifact]),/allocation failures: ok/);
    return bytes;
  }
  const bytes=compile(source,'core-enums');
  assert.ok(bytes.includes(Buffer.from('core.panack')));
  compile(source.replace('failure:Result[Box[Int],Str],','failure:Result[Str,Box[Int]],')
    .replace('failure:Result[Box[Int],Str]=Error("failed")','failure:Result[Str,Box[Nat]]=Error(Box(1))'),'core-error');
  compile(source.replace('match value { Some(item)=>{ return item }, None()=>Box(9) }',
    'if true {Box(1)} else {Box(9)}'),'core-branch');
  compile(source.replace('match value { Some(item)=>{ return item }, None()=>Box(9) }',
    'if false {Box(9)} else {Box(1)}'),'core-branch');
  compile(source.replace('match value { Some(item)=>{ return item }, None()=>Box(9) }',
    'mut result:Box[Int]=Box(9); result=Box(1); result'),'core-branch');
  compile(source.replace('match value { Some(item)=>{ return item }, None()=>Box(9) }',
    'for box in [match value {Some(item)=>item,None()=>Box(9)}] {return box}; Box(9)'),'core-enums');
  compile(source.replace('match value { Some(item)=>{ return item }, None()=>Box(9) }',
    'while Some(item) <- value {return item}; Box(9)'),'core-enums');
  const prefix='record Answer { value:Nat }\n';
  for(const program of [
    'pure read(v:Option[Nat]):Nat { match v { Some(n)=>{return n}, None()=>{return 1} } } pure main():Answer { Answer(read(None())) }',
    'pure read(v:Option[Nat]):Nat { match v { Some(n)=>{return n}, None()=>{return 9} } } pure main():Answer { Answer(read(Some(1))) }',
    'pure read(v:Result[Nat,Str]):Nat { match v { Ok(n)=>{return n}, Error(e)=>1 } } pure main():Answer { Answer(read(Error("x"))) }',
    'pure read(v:Result[Nat,Str]):Nat { match v { Ok(n)=>n, Error(e)=>{return 1} } } pure main():Answer { Answer(read(Error("x"))) }',
    'pure read[T](v:Option[T],fallback:T):T { match v { Some(n)=>{return n}, None()=>fallback } } pure main():Answer { Answer(read(Some(1),9)) }',
    'pure read(v:Option[Result[Nat,Str]]):Nat { match v { Some(r)=>match r { Ok(n)=>{return n}, Error(e)=>{return 9} }, None()=>9 } } pure main():Answer { Answer(read(Some(Ok(1)))) }',
    'pure main():Answer { value:Result[Nat,Str]=Ok(1); Answer(match value { Ok(n)=>n, Error(e)=>9 }) }',
    'pure relay(v:Result[Nat,Str]):Result[Nat,Str] { n <- v; Ok(n) } pure main():Answer { Answer(match relay(Ok(1)) {Ok(n)=>n,Error(e)=>9}) }',
    'pure relay(v:Result[Nat,Str]):Result[Nat,Str] { n <- v; Ok(n) } pure main():Answer { Answer(match relay(Error("x")) {Ok(n)=>9,Error(e)=>1}) }',
    'pure relay(v:Result[Nat,Str]):Result[Nat,Str] { n <- v or problem { return Error(problem) }; Ok(n) } pure main():Answer { Answer(match relay(Error("x")) {Ok(n)=>9,Error(e)=>1}) }',
    'pure main():Answer { value:Option[Nat]=None(); n=match value {Some(x)=>x,None()=>{return Answer(1)}}; Answer(n) }'
  ])compile(prefix+program,'answer');
  for(const bad of [
    'record Option[T] { value:T } pure main():Nat {1}',
    'pure main():Option[Nat] { Some("wrong") }',
    'pure main():Result[Nat,Str] { Error(1) }',
    'pure read(v:Option[Nat]):Nat {match v {Some(n)=>{return "wrong"},None()=>1}} pure main():Nat {read(Some(1))}',
    'pure main():Nat { value:Option[Nat]=Some(1); value.value_or(2) }',
    'pure main():Nat {if 1 {1} else {2}}',
    'pure main():Nat {if true {1} else {"wrong"}}',
    'pure main():Nat {if true {return "wrong"}; 1}',
    'pure main():Nat {match (if true {return 1} else {return 2}) {Some(n)=>n,None()=>1}}'
  ]){
    fs.writeFileSync(input,bad);assert.match(run('./panack-vm',['run',path.resolve(process.argv[2]),input],4),/typed/);
  }
  for(const count of [254,255]){
    const declarations=Array.from({length:count},(_,i)=>`record R${i} {}`).join('\n');
    fs.writeFileSync(input,declarations+'\npure main():Nat {1}');
    const output=run('./panack-vm',['run',path.resolve(process.argv[2]),input],count===254?0:4).trim();
    if(count===254){fs.writeFileSync(artifact,Buffer.from(output,'hex'));run('./panack-vm',['run',artifact]);}
    else assert.equal(output,"typed nominal declaration limit: 257/256 (functions=1, nominals=257, binders=258)");
  }
  // Dependency discovery is iterative; emission retains its separate depth cap.
  const deep=Array.from({length:70}).reduce(value=>'1+('+value+')','identity(1)');
  fs.writeFileSync(input,'pure identity(n:Nat):Nat {n} pure main():Nat {'+deep+'}');
  assert.equal(run('./panack-vm',['run',path.resolve(process.argv[2]),input],4).trim(),'typed body depth limit in main (functions=2, nominals=2, binders=4)');
  // More than 1,024 functions now fit; total nominal/function binders remain bounded.
  for(const functions of [1025,2046,2047]){
    fs.writeFileSync(input,Array.from({length:functions-1},(_,i)=>`pure f${i}():Nat {1}`).join('\n')+'\npure main():Nat {1}');
    const output=run('./panack-vm',['run',path.resolve(process.argv[2]),input],functions===2047?4:0).trim();
    if(functions===2047)assert.equal(output,`typed binder limit: ${functions+2}/2048 (functions=${functions}, nominals=2, binders=${functions+2})`);
    else {fs.writeFileSync(artifact,Buffer.from(output,'hex'));run('./panack-vm',['run',artifact]);}
  }
  for(const program of [
    'pure take(n:Nat):Answer {Answer(n)} pure main():Answer { take(match Some(1) {Some(n)=>{return Answer(n)},None()=>{return Answer(9)}}) }',
    'pure main():Answer { n:Nat=match Some(1) {Some(n)=>{return Answer(n)},None()=>{return Answer(9)}}; Answer(n) }',
    'pure read(b:Bool):Nat { if b {1} else {9} } pure main():Answer {Answer(read(true))}',
    'pure read(b:Bool):Nat { if b {9} else {1} } pure main():Answer {Answer(read(false))}',
    'pure read(b:Bool):Nat { if b {return 1} else {9} } pure main():Answer {Answer(read(true))}',
    'pure read(b:Bool):Nat { if b {9} else {return 1} } pure main():Answer {Answer(read(false))}',
    'pure read(b:Bool):Nat { if b {return 1} else {return 9} } pure main():Answer {Answer(read(true))}',
    'pure read(b:Bool):Nat { if b {return 9} else {return 1} } pure main():Answer {Answer(read(false))}',
    'pure read(b:Bool):Nat { if b {return 1}; 9 } pure main():Answer {Answer(read(true))}',
    'pure read(b:Bool):Nat { if b {return 9}; 1 } pure main():Answer {Answer(read(false))}',
    'pure main():Answer {if true {9}; if false {}; Answer(1)}',
    'pure main():Answer {Answer(if true {if false {9} else {1}} else {9})}',
    'pure read[T](b:Bool,a:T,z:T):T {if b {a} else {z}} pure main():Answer {read(false,Answer(9),Answer(1))}',
    'record Box[T] {value:T} pure read(b:Bool):Box[Int] {if b {Box(1)} else {Box(9)}} pure main():Answer {box=read(true); Answer(match Some(box) {Some(v)=>1,None()=>9})}',
    'pure take(a:Answer,n:Nat):Answer {Answer(9)} pure main():Answer {take(Answer(9),if true {return Answer(1)} else {return Answer(9)})}',
    'pure main():Answer {values:[Nat]=[9,if false {return Answer(9)} else {return Answer(1)}]; Answer(values[0])}',
    'pure main():Answer {value:Option[Nat]=Some(if true {return Answer(1)} else {return Answer(9)}); Answer(9)}',
    'enum Item {Pair(Answer,Nat)} pure main():Answer {value=Item.Pair(Answer(9),if true {return Answer(1)} else {return Answer(9)}); Answer(9)}',
    'pure main():Answer {values:[Nat]=[9]; Answer(values[if true {return Answer(1)} else {return Answer(9)}])}',
    'pure main():Answer {values:Map[Str,Nat]=map(); updated=values.put("x",if true {return Answer(1)} else {return Answer(9)}); Answer(9)}',
    'pure main():Answer {return if true {return Answer(1)} else {return Answer(9)}}',
    'pure main():Answer {if (if true {return Answer(1)} else {return Answer(9)}) {Answer(9)} else {Answer(9)}}',
    'pure main():Answer {Answer(match (if true {return Answer(1)} else {Some(9)}) {Some(n)=>n,None()=>9})}',
    'pure main():Answer {Answer(match Some(1) {Some(n)=>if false {9} else {n},None()=>9})}',
    'pure main():Answer {Answer(if false {9} else {match Some(1) {Some(n)=>n,None()=>9}})}'
  ])compile(prefix+program,'answer');
  console.log('typed core enums: canonical schemas, conversion, conditional branches and terminal operands passed');
}finally{fs.rmSync(dir,{recursive:true,force:true});}
