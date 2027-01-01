const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const root=process.cwd(),seed=path.resolve(process.argv[2]||'bootstrap/compiler-v10.bc');
const work=fs.mkdtempSync(path.join(os.tmpdir(),'panack-worker-seed-'));
const formatRoot=fs.mkdtempSync(path.join(root,'build','.worker-format-'));
const project=path.join(work,'project'),cache=path.join(work,'cache');
fs.mkdirSync(project);fs.mkdirSync(cache);
const source=path.join(project,'main.panack'),artifact=path.join(work,'main.bc');
const env={...process.env,PANACKELTY_STDLIB_PATH:path.join(root,'src/stdlib'),
 PANACKELTY_COMPILE_CACHE_DIR:cache,PANACKELTY_COMPILER_PATH:seed,
 PANACKELTY_VM_PATH:path.join(root,'panack-vm'),PANACKELTY_COMPILE_CACHE_TRACE:'1'};
function command(args,expected=0,overrides={}) {
 const result=spawnSync('./panack-vm',args,{encoding:'utf8',env:{...env,...overrides},timeout:90000});
 assert.ifError(result.error);assert.equal(result.status,expected,result.stdout+result.stderr);return result;
}
try {
 const original=fs.readFileSync('examples/concurrency/scoped_worker/main.panack','utf8');
 fs.writeFileSync(source,original);
 const compile=()=>command(['run',seed,'--local-compile-cache','compile',source,'-o',artifact]);
 assert.match(compile().stderr,/compile cache: miss/);
 const first=fs.readFileSync(artifact);assert.equal(first.readUInt16BE(9),11);
 assert.match(compile().stderr,/compile cache: hit/);
 assert.deepEqual(fs.readFileSync(artifact),first);
 assert.equal(command(['run',seed,'run',source]).stdout,'42\n');
 assert.equal(command(['check',artifact]).stdout,'ok\n');
 assert.match(command(['disasm',artifact]).stdout,/SCOPED_CALL/);
 fs.writeFileSync(source,original.replace('value * 2','value * 3'));
 assert.match(compile().stderr,/compile cache: miss/);
 assert.equal(command(['run',artifact]).stdout,'63\n');
 assert.match(compile().stderr,/compile cache: hit/);
 // Corruption must cause a fresh compile, never reuse an unchecked artifact.
 const stored=path.join(cache,'compilation-v1.cache'),corrupt=fs.readFileSync(stored);
 corrupt[corrupt.length-1]^=1;fs.writeFileSync(stored,corrupt);
 assert.match(compile().stderr,/compile cache: miss/);
 fs.unlinkSync(source);assert.equal(command(['run',artifact]).stdout,'63\n');
 const downgrade=Buffer.from(first);downgrade.writeUInt16BE(10,9);fs.writeFileSync(artifact,downgrade);
 assert.match(command(['check',artifact],1).stderr,/scoped capabilities require bytecode v11/);
 const format=path.join(formatRoot,'format.panack');
 fs.writeFileSync(format,`import project/src/compiler/artifact_format::{has_typed_header}
 main():Void {
  prefix="PANACKBC".encode_utf8().push(0).push(0)
  for version in [9,10,11,12] {print(has_typed_header(prefix.push(version)))}
  print(has_typed_header(prefix))
  print(has_typed_header("BADMAGIC".encode_utf8().push(0).push(0).push(11)))
 }`);
 assert.equal(command(['run',seed,'run',format],0,{PANACKELTY_BOOTSTRAP_ROOT:root,PANACKELTY_COMPILE_CACHE_DIR:''}).stdout,
  'false\ntrue\ntrue\nfalse\nfalse\nfalse\n');
 console.log('Public worker seed: source/saved parity, v11 cache reuse, invalidation and format refusal passed.');
} finally {fs.rmSync(work,{recursive:true,force:true});fs.rmSync(formatRoot,{recursive:true,force:true});}
