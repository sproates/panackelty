const compileDirect = require('./compile_direct.cjs');
const assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const writer=path.resolve(process.argv[2]);
const executionVm=process.env.PANACK_NESTED_VM||'./panack-vm';
const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-nested-'));let sequence=0;
const environment={...process.env,PANACK_NESTED_TEST:'inherited',PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib')};
function run(command,args,env=environment,status=0){const r=spawnSync(command,args,{encoding:'utf8',timeout:90000,env});assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r;}
function compile(source){
 const dir=path.join(root,'source-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source);
 const env={...environment,PANACKELTY_BOOTSTRAP_ROOT:dir};
 const report=run('./panack-vm',['run',writer,'--ordinary-check',input],env).stdout;assert.doesNotMatch(report,/invalid|deferred|diagnostic:/);assert.match(report,/ordinary:[\s\S]*main: checked[\s\S]*explained:[\s\S]*main: checked/);
 const hex=run('./panack-vm',['run',writer,'--project',input],env).stdout.trim();assert.match(hex,/^(?:[0-9a-f]{2})+$/);
 const typed=path.join(root,'typed-'+sequence+'.bc'),direct=path.join(root,'direct-'+sequence+'.bc');fs.writeFileSync(typed,Buffer.from(hex,'hex'));
 compileDirect(input, direct, env, {probeHex: hex});
 assert.equal(fs.readFileSync(typed).readUInt16BE(9),10);
 fs.rmSync(dir,{recursive:true});return [direct,typed];
}
try {
 const parents=compile(`import stdlib/host as host
import stdlib/compiler_files as files
main():Void {
 arguments=host.arguments()
 print("parent before")
 host.run(files.read_file_bytes(arguments[0]),[arguments[1],"nested"])
 if host.arguments()!=arguments {host.exit(8)}
 print("parent after")
}`);
 const legacy = path.join(root, 'retired-v9.bc');
 fs.writeFileSync(legacy, Buffer.from(fs.readFileSync('tests/fixtures/bytecode/minimal-v9.hex','utf8').trim(),'hex'));
 for (const parent of parents) {
  const rejected = run(executionVm, ['run', parent, legacy, root], environment, 1);
  assert.equal(rejected.stdout, 'parent before\n');
  assert.equal(rejected.stderr, 'error: unsupported bytecode version\n');
 }
 const children=compile(`import stdlib/host as host
import stdlib/environment as environment
import stdlib/compiler_files as files
import stdlib/compiler_paths as paths
main():Nat {
 arguments=host.arguments()
 if arguments.len()!=2 || arguments[1]!="nested" || environment.get("PANACK_NESTED_TEST")!=Some("inherited") {host.exit(9)}
 files.write_file_bytes(paths.join(arguments[0],"child.txt"),"child data".encode_utf8())
 print("child nested")
 123
}`);
 for(const parent of parents)for(const child of children){
  const owned=path.join(root,'work-'+sequence++);fs.mkdirSync(owned);
  const result=run(executionVm,['run',parent,child,owned]);assert.equal(result.stdout,'parent before\nchild nested\nparent after\n');assert.equal(result.stderr,'');
  assert.equal(fs.readFileSync(path.join(owned,'child.txt'),'utf8'),'child data');assert.deepEqual(fs.readdirSync(owned),['child.txt']);fs.rmSync(owned,{recursive:true});
 }
 // Each child owns its asynchronous runtime; its completed value is discarded.
 for(const [source,output] of [
  ['record Answer {value:Nat}\npure main():Answer {Answer(7)}',''],
  ['pure main():PureFn[Nat] {value=7; pure ():Nat => value}',''],
  ['import stdlib/time/async as time\nimport stdlib/host/async as host\nasync main():Unit {message=match await time.sleep(time.milliseconds(1)) {Ok(_) => \"timer completed\", Error(_) => \"timer failed\"}; match await host.stdout(message) {Ok(_) => (), Error(_) => ()}}','timer completed\n'],
 ]) {
  for(const child of compile(source))for(const parent of parents){
   const result=run(executionVm,['run',parent,child,root]);assert.equal(result.stdout,'parent before\n'+output+'parent after\n');assert.equal(result.stderr,'');
  }
 }
 for(const child of compile(`import stdlib/encoding/utf8 as utf8
import stdlib/format as format
main():Void {
 print(match utf8.decode("hello λ".encode_utf8()) {Ok(text)=>text, Error(problem)=>"unexpected"})
 print(match utf8.decode(bytes().push(195)) {Ok(text)=>text, Error(problem)=>"malformed"})
 print(format.decimal(123, places: 3))
}`)){
  const result=run(executionVm,['run',child]);
  assert.equal(result.stdout,'hello λ\nmalformed\n123.000\n');
  assert.equal(result.stderr,'');
 }
 const failing=compile(`import stdlib/compiler_files as files
main():Str {files.read_text(${JSON.stringify(path.join(root,'missing-child-file'))})}`);
 for(const parent of parents)for(const child of failing){const result=run(executionVm,['run',parent,child,root],environment,1);assert.equal(result.stdout,'parent before\n');assert.match(result.stderr,/I\/O error: could not read file/);}
 const exiting=compile('import stdlib/host as host\nmain():Void {host.exit(7)}');
 for(const parent of parents)for(const child of exiting){const result=run(executionVm,['run',parent,child,root],environment,7);assert.equal(result.stdout,'parent before\n');assert.equal(result.stderr,'');}
 for(const status of [0, 255, 256]){
  const program=`import stdlib/host/async as host
async main():Unit {
 await host.exit(${status})
 await host.exit(42)
}`;
  for(const child of compile(program)){
   for(const args of [[child], ...parents.map(parent=>[parent,child,root])]){
    const result=run(executionVm,['run',...args],environment,status>255?1:status);
    assert.equal(result.stdout,args.length===1?'':'parent before\n');
    if(status>255)assert.match(result.stderr,/invalid process status/);
    else assert.equal(result.stderr,'');
   }
  }
 }
 const malformed=path.join(root,'malformed.bc');fs.writeFileSync(malformed,'not bytecode');
 for(const parent of parents){const result=run(executionVm,['run',parent,malformed,root],environment,1);assert.equal(result.stdout,'parent before\n');assert.match(result.stderr,/not a Panackelty bytecode file/);}
 for(const [source,diagnostic] of [
  ['import stdlib/host as host\npure bad(data:Bytes):Void {host.run(data,[])}',/pure function cannot call impure function .*run/],
  ['import stdlib/host as host\nasync bad(data:Bytes):Unit {host.run(data,[]);()}',/async function cannot call blocking function .*run/],
  ['bad(data:Bytes):Void {run_bytecode(data)}',/removed global primitive: run_bytecode/],
 ]){
  const dir=path.join(root,'negative-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source+'\npure main():Bool {true}');
  const env={...environment,PANACKELTY_BOOTSTRAP_ROOT:dir};assert.match(run('./panack-vm',['run',writer,'--project',input],env,4).stdout,diagnostic);
 }
 console.log('typed nested invocation: source-free driver and probe parent-child matrix, arguments, environment, files, traps and exits passed');
}finally{fs.rmSync(root,{recursive:true,force:true});}
