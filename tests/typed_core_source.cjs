const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-core-source-'));
const canonical=fs.readFileSync('src/stdlib/core.panack','utf8');
function run(cmd,args,status=0){const r=spawnSync(cmd,args,{encoding:'utf8',timeout:90000});assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;}
try {
  const input=path.join(dir,'input.panack'),core=path.join(dir,'core.panack'),artifact=path.join(dir,'saved.bc');
  function compile(source,mode='answer',library=canonical,failure=null,usesSort=false){
    fs.writeFileSync(input,source);fs.writeFileSync(core,library);
    let wire;
    try {wire=Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),input,core]).trim(),'hex');}
    catch(error){throw new Error(source,{cause:error});}
    fs.writeFileSync(artifact,wire);fs.unlinkSync(input);fs.unlinkSync(core);
    if(failure){const r=spawnSync('./panack-vm',['run',artifact],{encoding:'utf8',timeout:90000});assert.ifError(r.error);assert.equal(r.status,1);assert.match(r.stdout+r.stderr,failure);return wire;}
    run('./panack-vm',['run',artifact]);
    run(path.resolve(process.argv[3]),[artifact,mode]);
    if(process.argv[4])assert.match(run(path.resolve(process.argv[4]),['typed-artifact',artifact]),/allocation failures: ok/);
    assert.equal(wire.includes(Buffer.from('sort_by')),usesSort,'callback method reachability');
    return wire;
  }
  const answer=body=>'record Answer {value:Nat} pure main():Answer {'+body+'}';
  const unused=compile(answer('Answer(1)'));
  assert.equal(unused.readUInt16BE(11),1,'unused core methods emitted');
  for(const body of [
    'Answer([1].first().value_or(9))',
    'empty:[Nat]=[]; Answer(empty.first().value_or(1))',
    'value:Result[Nat,Str]=Ok(1); Answer(value.value_or(9))',
    'value:Result[Nat,Str]=Error("absent"); Answer(value.value_or(1))',
    'Answer(if "é.txt".ends_with(".txt") && !"x".ends_with("long") && "".ends_with("") {1} else {9})',
    'Answer(if "x".is_non_blank() && !" \t".is_non_blank() && !"　".is_non_blank() && "😀".is_non_blank() {1} else {9})',
    'Answer(if "abc".has_no_control_characters() && !"a\t".has_no_control_characters() {1} else {9})',
    'found="é\t".first_control_character(); Answer(match found {Some(position)=>if position.index==1 && position.scalar==9 {1} else {9},None()=>9})',
    'Answer("x".encode_utf8().len())',
    'Answer(if "abc".encode_utf8().slice(1,3).decode_utf8()=="bc" {1} else {9})',
    'Answer(if "abc".encode_utf8().slice(3,3).length()==0 {1} else {9})',
    'mut n:Nat=0; bytes="abc".encode_utf8().slice(if true {n++; n} else {0},if true {n++; n} else {0}); Answer(if n==2 && bytes.decode_utf8()=="b" {1} else {9})',
    'bytes="abc".encode_utf8().slice(if true {return Answer(1)} else {0},2); Answer(9)',
    'mut seen:Nat=0; result=Some(1).value_or(if true {seen++; 9} else {9}); Answer(if seen==1 && result==1 {1} else {9})'
  ])compile(answer(body));
  compile('record Answer {value:Nat} pure time_check(start:Instant,delta:Duration):Bool {delta.as_nanoseconds()==delta.ticks() && delta.as_seconds()==4/1000000000 && !delta.is_less_than(delta) && !delta.is_before(delta)} pure main():Answer {Answer(1)}','core-time');
  compile(`record Box[T] {value:T}
record Aliases {original:[Box[Nat]],converted:[Box[Int]],child:Box[Int]}
pure first(values:[Box[Int]]):Box[Int] {values.first().value_or(Box(9))}
pure main():Aliases {original=[Box(1),Box(2)]; converted:[Box[Int]]=original; Aliases(original,converted,first(converted))}`,'arrays');
  compile(answer('Answer("x".core_error().value_or(1))'),'answer',canonical+'\nimpl Str {pub pure core_error():Result[Nat,PathError] {Error(EmptyPath())}}');
  for(const range of ['2,1','0,4','999999999999999999999999999999,999999999999999999999999999999']){
    compile(answer('bytes="abc".encode_utf8().slice('+range+'); Answer(1)'),'answer',canonical,/invalid HTTP byte slice/);
  }
  compile('record Answer {value:Nat} pure time_check(start:Instant,delta:Duration):Bool {zero=delta.subtract(delta); negative=delta.scale(-1); doubled=delta.add(delta); good=match doubled.ratio(delta) {Ok(r)=>r==2/1,Error(problem)=>false}; bad=match delta.ratio(zero) {Ok(r)=>false,Error(problem)=>true}; good && bad && negative.is_before(zero) && negative.add(delta)==zero && doubled.ticks()==delta.ticks()*2} pure main():Answer {Answer(1)}','core-time');
  compile('record Answer {value:Nat} pure path_check(value:Path):Bool {value.is_absolute() && value.display()=="/tmp/note.txt" && value.native_bytes().decode_utf8()==value.display() && value.directory().display()=="/tmp" && value.parent()==value.directory()} pure path_render(value:Path):Str {value.display()} pure main():Answer {Answer(1)}','core-path');
  const sliceBody='http_bytes_slice(self, start, end)';
  assert.ok(canonical.includes(sliceBody));
  compile(answer('Answer(if "abc".encode_utf8().slice(0,999).decode_utf8()=="abc" {1} else {9})'),'answer',
    canonical.replace(sliceBody,'http_bytes_slice(self, if start==0 {return self} else {start}, end)'));
  compile(answer('Answer(if "abc".encode_utf8().slice(1,2).decode_utf8()=="b" {1} else {9})'),'answer',
    canonical.replace(sliceBody,'http_bytes_slice(self, if true {for ignored in [1] {value=http_bytes_slice("zzz".encode_utf8(), if true {break} else {start}, end)}; start} else {start}, end)'));
  compile(answer('Answer(if "abc".encode_utf8().slice(0,999).decode_utf8()=="b" {1} else {9})'),'answer',
    canonical.replace(sliceBody,'mut position:Nat=start; http_bytes_slice(self, if true {position++; position} else {start}, if true {position++; position} else {end})'));
  // Explicit core source remains a separate namespace, even for free helpers.
  compile(answer('Answer(if helper()==9 && "x".test_helper()==1 {1} else {9})')+' pure helper():Nat {9}','answer',canonical+'\npure helper():Nat {1}\nimpl Str {pub pure test_helper():Nat {helper()}}');
  const unusedRoot=compile(answer('Answer(1)')+' pure unused():Nat {[1].first().value_or(9)}');
  assert.equal(unusedRoot.readUInt16BE(11),4,'all project functions must remain roots');
  const fields=count=>Array.from({length:count},(_,i)=>'f'+i+':Nat').join(',');
  compile(answer('Answer(1)'),'answer',canonical+'\nrecord Wide {'+fields(64)+'}');
  const parameters=count=>Array.from({length:count},(_,i)=>'a'+i+':Nat').join(',');
  const argumentsFor=count=>Array.from({length:count},()=> '1').join(',');
  const arityLibrary=count=>canonical+'\npure many('+parameters(count)+'):Nat {a0}\nimpl Str {pub pure many_args():Nat {many('+argumentsFor(count)+')}}';
  compile(answer('Answer("x".many_args())'),'answer',arityLibrary(64));
  for(const [library,diagnostic] of [
    [canonical+'\nrecord Wide {'+fields(65)+'}',/typed core record limit/],
    [canonical+'\nenum Wide {'+Array.from({length:65},(_,i)=>'V'+i).join(',')+'}',/typed core enum limit/],
    [arityLibrary(65),/unsupported typed checked function/]
  ]){fs.writeFileSync(input,answer(library.includes('many_args')?'Answer("x".many_args())':'Answer(1)'));fs.writeFileSync(core,library);assert.match(run('./panack-vm',['run',path.resolve(process.argv[2]),input,core],4),diagnostic);}
  // Recursive core dependencies are retained once and execute normally.
  compile(answer('Answer("x".count_down(2))'),'answer',canonical+'\nimpl Str {pub pure count_down(n:Nat):Nat {if n>0 {self.count_down(0)} else {1}}}');
  // Source-defined callbacks are now supported, including generic core methods.
  compile('pure ascending(n:Nat,m:Nat):Bool {n<m} '+answer('sorted=[3,1,2].sort_by(@ascending); Answer(if sorted==[1,2,3] {1} else {9})'),'answer',canonical,null,true);
  for(const [source,library,diagnostic] of [
    [answer('Answer(1)'),canonical+'\nimport stdlib/bytes as bytes',/typed core imports/],
    [answer('Answer(1)'),canonical+'\npure broken():Nat {"bad"}',/typed core body checking/]
  ]){fs.writeFileSync(input,source);fs.writeFileSync(core,library);assert.match(run('./panack-vm',['run',path.resolve(process.argv[2]),input,core],4),diagnostic);}
  console.log('typed core source: canonical methods, transitive reachability, generics, namespace and source-free execution passed');
} finally {fs.rmSync(dir,{recursive:true,force:true});}
