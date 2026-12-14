const assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const writer=path.resolve(process.argv[2]),harness=path.resolve(process.argv[3]);
const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-compiler-helpers-'));let sequence=0;
function run(command,args,env=process.env,status=0){const r=spawnSync(command,args,{encoding:'utf8',timeout:90000,env});assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;}
function compile(source,{mode}={}){
 const dir=path.join(root,String(sequence++));fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source);
 const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
 const report=run('./panack-vm',['run',writer,'--ordinary-check',input],env);
 assert.doesNotMatch(report,/invalid|deferred|diagnostic:/);
 assert.match(report,/ordinary:[\s\S]*entry: checked[\s\S]*explained:[\s\S]*entry: checked/);
 const hex=run('./panack-vm',['run',writer,'--project',input],env).trim();assert.match(hex,/^(?:[0-9a-f]{2})+$/);
 const legacy=path.join(root,'ordinary.bc');
 run('./panack-vm',['run','bootstrap/compiler-v10.bc','compile',input,'-o',legacy],env);
 const artifact=path.join(root,'saved.bc'),wire=Buffer.from(hex,'hex');assert.equal(wire.readUInt16BE(9),10);assert.equal(fs.readFileSync(legacy).readUInt16BE(9),9);fs.writeFileSync(artifact,wire);fs.rmSync(dir,{recursive:true});
 run('./panack-vm',['check',artifact]);run('./panack-vm',['run',artifact]);run(harness,[legacy,mode.replace('typed-','legacy-')]);run(harness,[artifact,mode]);
}
try {
 compile(`import stdlib/compiler_paths as paths
import stdlib/compiler_files as files
import stdlib/filesystem as filesystem
import stdlib/path as native_paths
import stdlib/host as host
import stdlib/bytes as buffers
record Box[T] {value:T}
pure main():Bool {retain=@entry;true}
emit[T](value:T):Void {print(value)}
entry(root:Str):Box[Nat] {
 seed=paths.join(root,"seed.txt")
 binary=paths.join(root,"binary.dat")
 written=paths.join(root,"written.dat")
 before=files.exists(written)
 files.write_file_bytes(written,"changed".encode_utf8())
 bytes=files.read_file_bytes(binary)
 text=files.read_text(seed)
 changed=files.read_text(written)
 resolved=paths.resolve(paths.join(root,"./written.dat"))
 file <- native_paths.from_text(written) or problem {return Box(10)}
 removed=filesystem.remove_file(file)
 emit("compiler helpers")
 emit([1,2])
 // The harness pins exact output per version: v9 retains its emitted module
 // prefix; typed nominal rendering uses the canonical declaration name.
 emit(Box(7))
 host.stderr("compiler error")
 checks=[paths.join("a/b","../c.txt")=="a/c.txt",
  paths.suffix("a/c.tar.gz")==".gz" && paths.suffix(".hidden")=="",
  paths.parent("a/c.txt")=="a" && paths.with_suffix("a/c.txt",".panack")=="a/c.panack",
  paths.is_absolute(root) && !paths.is_absolute("relative"),
  !before && files.exists(seed) && !files.exists(root) && !files.exists(written),
  text=="hello" && changed=="changed" && bytes==buffers.empty().push(0).push(1).push(255),
  resolved==written && removed==Ok(())]
 mut answer=7
 for index in 0..checks.len() {if !checks[index] {answer=100+index;break}}
 Box(answer)
}`,{mode:'typed-compiler-helpers'});
 // Terminal functions still carry an unreachable structural RETURN, as v9 does.
 // Neither the wrapper nor a Nat-returning exit branch may publish that sentinel.
 for(const source of [
  'import stdlib/host as host\nstop(status:Nat):Void {host.exit(status)}\nmain():Void {stop(7)}',
  'import stdlib/host as host\nstop(status:Nat):Void {host.exit(status)}\nchoice(flag:Bool):Nat {if flag {stop(7)} else {9}}\nmain():Void {if choice(false)!=9 {host.exit(8)};print(1+choice(true))}',
 ]){
  const dir=path.join(root,'exit-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source);
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
  const hex=run('./panack-vm',['run',writer,'--project',input],env).trim();
  const typed=path.join(root,'exit-typed.bc'),legacy=path.join(root,'exit-legacy.bc');fs.writeFileSync(typed,Buffer.from(hex,'hex'));
  run('./panack-vm',['run','bootstrap/compiler-v10.bc','compile',input,'-o',legacy],env);
  assert.equal(fs.readFileSync(typed).readUInt16BE(9),10);assert.equal(fs.readFileSync(legacy).readUInt16BE(9),9);fs.rmSync(dir,{recursive:true});
  run('./panack-vm',['check',typed]);assert.equal(run('./panack-vm',['run',legacy],env,7),'');assert.equal(run('./panack-vm',['run',typed],env,7),'');
 }
 const invalidUtf8=path.join(root,'invalid-utf8');fs.writeFileSync(invalidUtf8,Buffer.from([255]));
 for(const [source,diagnostic] of [
  ['import stdlib/compiler_paths as paths\nimport stdlib/bytes as buffers\npure main():Str {paths.join("a",buffers.empty().push(0).decode_utf8())}',/VM trap: path contains NUL byte/],
  ['import stdlib/compiler_files as files\nmain():Str {files.read_text('+JSON.stringify(path.join(root,'absent'))+')}',/I\/O error: could not read file/],
  ['import stdlib/compiler_files as files\nmain():Str {files.read_text('+JSON.stringify(invalidUtf8)+')}',/I\/O error: file is not valid UTF-8/],
 ]) {
  const dir=path.join(root,'trap-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source);
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
  const hex=run('./panack-vm',['run',writer,'--project',input],env).trim();
  const typed=path.join(root,'trap-typed.bc'),legacy=path.join(root,'trap-legacy.bc');fs.writeFileSync(typed,Buffer.from(hex,'hex'));
  run('./panack-vm',['run','bootstrap/compiler-v10.bc','compile',input,'-o',legacy],env);fs.rmSync(dir,{recursive:true});
  for(const artifact of [legacy,typed]){const result=spawnSync('./panack-vm',['run',artifact],{encoding:'utf8',env,timeout:90000});assert.ifError(result.error);assert.equal(result.status,1);assert.match(result.stdout+result.stderr,diagnostic);}
 }
 for(const[source,diagnostic]of[
  ['import stdlib/compiler_files as files\npure bad(path:Str):Str {files.read_text(path)}',/pure function cannot call impure function .*read_text/],
  ['import stdlib/compiler_files as files\nasync bad(path:Str):Str {files.read_text(path)}',/async function cannot call blocking function .*read_text/],
  ['pure nothing():Void {}\nbad():Void {print(nothing())}',/Void is not a value and cannot be passed as an argument/],
  ['bad(path:Str):Str {read_file(path)}',/removed global primitive: read_file/],
 ]){
  const dir=path.join(root,'negative-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source+'\npure main():Bool {true}');
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};assert.match(run('./panack-vm',['run',writer,'--project',input],env,4),diagnostic);
 }
 console.log('typed compiler helpers: path/file/render contracts, terminal exits and source-free v9/v10 parity passed');
}finally{fs.rmSync(root,{recursive:true,force:true});}
