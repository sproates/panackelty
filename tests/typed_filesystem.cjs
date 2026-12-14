const legacyBaseline = require('./legacy_baseline.cjs');
const assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const writer=path.resolve(process.argv[2]),harness=path.resolve(process.argv[3]);
const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-filesystem-'));let sequence=0;
function run(command,args,env=process.env,status=0){const r=spawnSync(command,args,{encoding:'utf8',timeout:90000,env});assert.ifError(r.error);assert.equal(r.status,status,r.stdout+r.stderr);return r.stdout;}
function compile(source,{mode}={}){
 const dir=path.join(root,String(sequence++));fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source);
 const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};
 const report=run('./panack-vm',['run',writer,'--ordinary-check',input],env);
 assert.doesNotMatch(report,/invalid|deferred|diagnostic:/);
 assert.match(report,/ordinary:[\s\S]*entry: checked[\s\S]*explained:[\s\S]*entry: checked/);
 const hex=run('./panack-vm',['run',writer,'--project',input],env).trim();assert.match(hex,/^(?:[0-9a-f]{2})+$/);
 const legacy=path.join(root,'ordinary.bc');
 legacyBaseline(input, legacy, env);
 const artifact=path.join(root,'saved.bc');fs.writeFileSync(artifact,Buffer.from(hex,'hex'));fs.rmSync(dir,{recursive:true});
 run('./panack-vm',['check',artifact]);run('./panack-vm',['run',artifact]);run(harness,[legacy,mode.replace('typed-','legacy-')]);run(harness,[artifact,mode]);
}
try {
 for(const async of [false,true]){
  const wait=async?'await ':'';
  compile(`import stdlib/filesystem${async?'/async':''} as files
import stdlib/filesystem/confined${async?'/async':''} as confined
import stdlib/filesystem::{FileKind.RegularFile,FileKind.SymbolicLink}
import stdlib/filesystem/errors::{FilesystemErrorKind.NotFound,FilesystemErrorKind.OutputLimitExceeded}
import stdlib/path as paths
record Box[T] {value:T}
pure main():Bool {keep=@entry;true}
${async?'async ':''}entry(root:Path):Box[Nat] {
 relative <- paths.from_text("seed.txt") or problem {return Box(9)}
 link <- paths.from_text("link") or problem {return Box(9)}
 nested <- paths.from_text("nested") or problem {return Box(9)}
 missing <- paths.from_text("missing") or problem {return Box(9)}
 link_path <- root.join(link) or problem {return Box(9)}
 missing_path <- root.join(missing) or problem {return Box(9)}
 file <- ${wait}files.temp_file(root) or problem {return Box(9)}
 directory <- ${wait}files.temp_directory(root) or problem {return Box(9)}
 child <- directory.join(nested) or problem {return Box(9)}
 created=${wait}files.create_directory(child)
 written=${wait}files.write(file,"abcdef".encode_utf8())
 metadata=${wait}files.metadata(file)
 link_metadata=${wait}files.metadata(link_path)
 contents=${wait}files.read(file,64)
 limited=${wait}files.read(file,1)
 chunk=${wait}files.read_chunk(file,1,3)
 replaced=${wait}files.write_atomic(file,"changed".encode_utf8())
 changed=${wait}files.read(file,64)
 names=${wait}files.list_directory(root)
 overlap=${wait}files.directories_overlap(root,directory)
 target=${wait}confined.read_link(root,link)
 identity=${wait}confined.root_identity(root)
 bounded=${wait}confined.read(root,relative,64)
 absent=${wait}files.read(missing_path,64)
 removed=${wait}files.remove_file(file)
 child_removed=${wait}files.remove_directory(child)
 directory_removed=${wait}files.remove_directory(directory)
 Box(if created==Ok(()) && written==Ok(()) && replaced==Ok(()) && removed==Ok(()) && child_removed==Ok(()) && directory_removed==Ok(()) &&
  match metadata {Ok(value)=>value.kind==RegularFile() && value.size==6,Error(problem)=>false} &&
  match link_metadata {Ok(value)=>value.kind==SymbolicLink(),Error(problem)=>false} &&
  match contents {Ok(value)=>value=="abcdef".encode_utf8(),Error(problem)=>false} &&
  match limited {Ok(value)=>false,Error(problem)=>problem.kind==OutputLimitExceeded() && problem.native.code=="output_limit"} &&
  match chunk {Ok(value)=>value=="bcd".encode_utf8(),Error(problem)=>false} &&
  match changed {Ok(value)=>value=="changed".encode_utf8(),Error(problem)=>false} &&
  match names {Ok(value)=>value.len()==4,Error(problem)=>false} &&
  match overlap {Ok(value)=>value,Error(problem)=>false} &&
  match target {Ok(value)=>value=="seed.txt".encode_utf8(),Error(problem)=>false} &&
  match identity {Error(problem)=>false,Ok(id)=>match bounded {Error(problem)=>false,Ok(value)=>value.identity==id && value.contents=="hello".encode_utf8()}} &&
  match absent {Ok(value)=>false,Error(problem)=>problem.kind==NotFound() && problem.native.code=="not_found" && problem.native.native_code>0} {7} else {9})
}`,{mode:async?'typed-filesystem-async':'typed-filesystem-sync'});
 }
 for(const[source,diagnostic]of[
  ['import stdlib/filesystem as fs\nasync bad(path:Path):Result[Bytes,fs.FilesystemError] {fs.read(path,1)}',/typed effect checking failed: async function cannot call blocking function .*read/],
  ['import stdlib/filesystem as fs\npure bad(path:Path):Result[Bytes,fs.FilesystemError] {fs.read(path,1)}',/typed effect checking failed: pure function cannot call impure function .*read/],
  ['import stdlib/host::{HostError}\nbad(path:Path):Result[Bytes,HostError] {fs_read(path,1)}',/removed global primitive: fs_read/],
 ]){
  const dir=path.join(root,'negative-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source+'\npure main():Bool {true}');
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};assert.match(run('./panack-vm',['run',writer,'--project',input],env,4),diagnostic);
 }
 console.log('typed filesystem: all30 native operations, public errors, canonical nested results and effects passed');
}finally{fs.rmSync(root,{recursive:true,force:true});}
