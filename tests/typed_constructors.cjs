const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-constructors-'));
const writer=path.resolve(process.argv[2]);
function run(cmd,args,env){const r=spawnSync(cmd,args,{encoding:'utf8',timeout:90000,env});assert.ifError(r.error);return r;}
try {
  let next=0;
  function compile(body,extra='',error=null){
    const dir=path.join(root,String(next++));fs.mkdirSync(dir);
    const input=path.join(dir,'main.panack');
    fs.writeFileSync(input,'import stdlib/path as paths\nimport stdlib/bytes as buffers\nimport stdlib/time as time\n'+
      'record Answer {value:Nat}\n'+extra+'\npure main():Answer {'+body+'}');
    const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
    const result=run('./panack-vm',['run',writer,'--project',input],env);
    if(error){assert.notEqual(result.status,0);assert.match(result.stdout+result.stderr,error);return;}
    assert.equal(result.status,0,result.stdout+result.stderr);
    const wire=Buffer.from(result.stdout.trim(),'hex'),artifact=path.join(root,'saved.bc');
    fs.writeFileSync(artifact,wire);fs.rmSync(dir,{recursive:true});
    for(const [cmd,args] of [['./panack-vm',['run',artifact]],[path.resolve(process.argv[3]),[artifact,'answer']]]){
      const r=run(cmd,args);assert.equal(r.status,0,r.stdout+r.stderr);
    }
    if(process.argv[4]){const r=run(path.resolve(process.argv[4]),['typed-artifact',artifact]);assert.equal(r.status,0,r.stdout+r.stderr);}
  }
  compile('original=buffers.empty(); added=original.push(65); value=keep(Box(())); wrapped:Result[Unit,Str]=Ok(value.value); done=match wrapped {Ok(u)=>u==(),Error(e)=>false}; Answer(if original.length()==0 && added.decode_utf8()=="A" && done {1} else {9})',
    'record Box[T] {value:T} pure keep[T](value:Box[T]):Box[T] {value}');
  compile('here=paths.current(); from_text=paths.from_text("./note").value_or(here); from_bytes=paths.from_native("./note".encode_utf8()).value_or(here); Answer(if here.display()=="." && from_text==from_bytes && from_text.filename().value_or(here).display()=="note" {1} else {9})');
  for(const expression of ['paths.from_text("")','paths.from_native(buffers.empty())']){
    compile('Answer(match '+expression+' {Error(problem)=>match problem {paths.EmptyPath()=>1,paths.PathContainsNul()=>9,paths.PathNotUtf8()=>9,paths.AbsolutePathAppend()=>9},Ok(value)=>9})');
  }
  for(const expression of ['paths.from_text(buffers.empty().push(0).decode_utf8())','paths.from_native(buffers.empty().push(0))']){
    compile('Answer(match '+expression+' {Error(problem)=>match problem {paths.EmptyPath()=>9,paths.PathContainsNul()=>1,paths.PathNotUtf8()=>9,paths.AbsolutePathAppend()=>9},Ok(value)=>9})');
  }
  compile('raw=buffers.empty().push(255); value=paths.from_native(raw).value_or(paths.current()); bad=match value.to_text() {Error(problem)=>match problem {paths.EmptyPath()=>false,paths.PathContainsNul()=>false,paths.PathNotUtf8()=>true,paths.AbsolutePathAppend()=>false},Ok(text)=>false}; Answer(if value.native_bytes()==raw && bad {1} else {9})');
  compile('zero=time.nanoseconds(0); duration=time.seconds(2).add(time.milliseconds(3)); exact=time.from_fractional_seconds(1/1000000000).value_or(zero); fractional=match time.from_seconds(1/3000000000) {Error(problem)=>match problem {time.FractionalNanosecond()=>true,time.ZeroDurationDivisor()=>false},Ok(value)=>false}; Answer(if duration.ticks()==-(-2003000000) && exact.ticks()==-(-1) && fractional {1} else {9})');
  compile('Answer(if early()==() && loop()==() {1} else {9})','pure early():Unit {return (); ()} pure loop():Unit {mut n:Nat=0; while n<2 {n+=1; if n==1 {continue}; break}; ()}');
  compile('wrong:Unit=1; Answer(1)','',/typed body checking failed/);
  compile('value=paths.from_text(1); Answer(1)','',/typed body checking failed/);
  compile('value=paths.from_native("x"); Answer(1)','',/typed body checking failed/);
  compile('value=paths.current(1); Answer(1)','',/typed body checking failed/);
  console.log('typed constructors: Unit, persistent bytes, exact Path errors and Duration values passed');
} finally {fs.rmSync(root,{recursive:true,force:true});}
