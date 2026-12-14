const legacyBaseline = require('./legacy_baseline.cjs');
const assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const writer=path.resolve(process.argv[2]),harness=path.resolve(process.argv[3]);
const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-typed-staging-'));let sequence=0;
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
  compile(`import stdlib/filesystem/staging${async?'/async':''} as staging
import stdlib/filesystem${async?'/async':''} as files
import stdlib/filesystem/confined${async?'/async':''} as confined
import stdlib/filesystem/staging::{PublishMode.CreateOnly,PublishMode.ReplaceExisting}
import stdlib/filesystem/errors::{FilesystemErrorKind.InvalidStage,FilesystemErrorKind.InvalidParent,FilesystemErrorKind.NotFound,FilesystemErrorKind.DestinationConflict}
import stdlib/path as paths
record Box[T] {value:T}
record Holder[T] {value:T}
pure keep[T](value:T):Holder[T] {Holder(value)}
pure main():Bool {retain=@entry;true}
${async?'async ':''}entry(root:Path):Box[Nat] {
 nested <- paths.from_text("nested") or problem {return Box(10)}
 relative <- paths.from_text("nested/data") or problem {return Box(10)}
 link <- paths.from_text("link") or problem {return Box(10)}
 name <- paths.from_text("published") or problem {return Box(10)}
 published <- root.join(name) or problem {return Box(10)}
 published_file <- published.join(relative) or problem {return Box(10)}
 published_link <- published.join(link) or problem {return Box(10)}
 published_nested <- published.join(nested) or problem {return Box(10)}
 stage <- ${wait}staging.create(root) or problem {return Box(11)}
 alias=keep(stage)
 stage_path <- ${wait}staging.path(alias.value) or problem {return Box(12)}
 directory=${wait}staging.create_directory(stage,nested)
 first=${wait}staging.write_chunk(alias.value,relative,"hello".encode_utf8(),0)
 second=${wait}staging.write_chunk(stage,relative," world".encode_utf8(),5)
 symlink=${wait}staging.create_symlink(alias.value,link,relative)
 invalid=${wait}staging.create_directory(stage,root)
 published_result=${wait}staging.publish(stage,name,CreateOnly())
 stale_path=${wait}staging.path(alias.value)
 stale_write=${wait}staging.write_chunk(alias.value,relative,"no".encode_utf8(),0)
 stale_discard=${wait}staging.discard(alias.value)
 old_path=${wait}files.metadata(stage_path)
 contents=${wait}files.read(published_file,64)
 target=${wait}confined.read_link(published,link)
 removed_link=${wait}files.remove_file(published_link)
 removed_file=${wait}files.remove_file(published_file)
 removed_nested=${wait}files.remove_directory(published_nested)
 replacement <- ${wait}staging.create(root) or problem {return Box(13)}
 replacement_path <- ${wait}staging.path(replacement) or problem {return Box(13)}
 conflict=${wait}staging.publish(replacement,name,CreateOnly())
 replacement_still_live=${wait}staging.path(replacement)
 replaced=${wait}staging.publish(replacement,name,ReplaceExisting())
 removed_published=${wait}files.remove_directory(published)
 discarded <- ${wait}staging.create(root) or problem {return Box(14)}
 discarded_alias=keep(discarded)
 discarded_path <- ${wait}staging.path(discarded) or problem {return Box(14)}
 discarded_directory=${wait}staging.create_directory(discarded,nested)
 discarded_write=${wait}staging.write_chunk(discarded,relative,"discard me".encode_utf8(),0)
 discard_result=${wait}staging.discard(discarded)
 after_discard=${wait}staging.path(discarded_alias.value)
 discarded_metadata=${wait}files.metadata(discarded_path)
 names=${wait}files.list_directory(root)
 checks=[match conflict {Error(problem)=>problem.kind==DestinationConflict() && problem.native.code=="destination_conflict",Ok(value)=>false},
  replacement_still_live==Ok(replacement_path),
  directory==Ok(()) && first==Ok(()) && second==Ok(()) && symlink==Ok(()),
  match invalid {Error(problem)=>problem.kind==InvalidParent() && problem.native.code=="invalid_parent",Ok(value)=>false},
  published_result==Ok(()) && contents==Ok("hello world".encode_utf8()) && target==Ok("nested/data".encode_utf8()),
  match stale_path {Error(problem)=>problem.kind==InvalidStage(),Ok(value)=>false},
  match stale_write {Error(problem)=>problem.kind==InvalidStage(),Ok(value)=>false},
  match stale_discard {Error(problem)=>problem.kind==InvalidStage(),Ok(value)=>false},
  match old_path {Error(problem)=>problem.kind==NotFound(),Ok(value)=>false},
  removed_link==Ok(()) && removed_file==Ok(()) && removed_nested==Ok(()) && replaced==Ok(()) && removed_published==Ok(()),
  discarded_directory==Ok(()) && discarded_write==Ok(()) && discard_result==Ok(()),
  match after_discard {Error(problem)=>problem.kind==InvalidStage(),Ok(value)=>false},
  match discarded_metadata {Error(problem)=>problem.kind==NotFound(),Ok(value)=>false},
  match names {Ok(value)=>value.len()==0,Error(problem)=>false}]
 mut answer=7
 for index in 0..checks.len() {if !checks[index] {answer=100+index;break}}
 Box(answer)
}`,{mode:async?'typed-filesystem-staging-async':'typed-filesystem-staging-sync'});
 }
 for(const[source,diagnostic]of[
  ['pure bad(handle:DirectoryStage):PureFn[DirectoryStage] {pure ():DirectoryStage=>handle}',/cannot capture handle.*native resource/],
  ['import stdlib/filesystem/staging as staging\npure bad(root:Path):Result[DirectoryStage,staging.FilesystemError] {staging.create(root)}',/pure function cannot call impure function .*create/],
  ['import stdlib/host::{HostError}\nbad(root:Path):Result[DirectoryStage,HostError] {stage_create(root)}',/removed global primitive: stage_create/],
 ]){
  const dir=path.join(root,'negative-'+sequence++);fs.mkdirSync(dir);const input=path.join(dir,'main.panack');fs.writeFileSync(input,source+'\npure main():Bool {true}');
  const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:dir};assert.match(run('./panack-vm',['run',writer,'--project',input],env,4),diagnostic);
 }
 console.log('typed filesystem staging: all14 operations, publish/discard aliases, public errors and v9/v10 parity passed');
}finally{fs.rmSync(root,{recursive:true,force:true});}
