// Final generality examples and an isolated relocated installation. No release.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const {spawnSync}=require('node:child_process');
const root=process.cwd(),dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-pw6-acceptance-'));
const compiler=path.join(root,'bootstrap/compiler-v10.bc');
const env={...process.env,PANACKELTY_STDLIB_PATH:path.join(root,'src/stdlib')};
function run(binary,args,expected=0,options={}) {const p=spawnSync(binary,args,{env,encoding:'utf8',timeout:60000,...options});assert.ifError(p.error);assert.equal(p.status,expected,p.stdout+p.stderr);return p;}
const cases=[['request_reply','40 replies; total 1560\n'],['two_stage','64 results; total 89504\n']];
let passed=false;
try {
 for(const [name,expected] of cases) {
  const file=path.join(dir,name+'.panack'),bc=path.join(dir,name+'.bc');
  fs.copyFileSync(`examples/concurrency/${name}/main.panack`,file);
  assert.equal(run('./panack-vm',['run',compiler,'run',file]).stdout,expected);
  run('./panack-vm',['run',compiler,'compile',file,'-o',bc]);fs.unlinkSync(file);
  run('./panack-vm',['check',bc]);assert.equal(run('./panack-vm',['run',bc]).stdout,expected);
 }
 const source=fs.readFileSync('examples/concurrency/two_stage/main.panack','utf8');
 const failed=source.replace('result=if context.square','if value==7 {return Error("injected stage failure")}\n        result=if context.square');
 assert.notEqual(source,failed);
 const failure=path.join(dir,'failure.panack'),failureBC=path.join(dir,'failure.bc');fs.writeFileSync(failure,failed);
 assert.match(run('./panack-vm',['run',compiler,'run',failure],1).stderr,/failed/i);
 run('./panack-vm',['run',compiler,'compile',failure,'-o',failureBC]);fs.unlinkSync(failure);run('./panack-vm',['check',failureBC]);assert.match(run('./panack-vm',['run',failureBC],1).stderr,/failed/i);
 if(process.env.PANACK_PW6_INSTALL) {
  // Move the complete candidate tree: no checkout stdlib override or compiler path.
  const relocated=path.join(dir,'relocated toolchain');fs.renameSync(process.env.PANACK_PW6_INSTALL,relocated);
  const command=path.join(relocated,'bin/panack');
  const isolated={...process.env,HOME:path.join(dir,'home'),PANACKELTY_HOME:path.join(dir,'managed')};
  delete isolated.PANACKELTY_STDLIB_PATH;delete isolated.PANACK_TEST_COMPILER;delete isolated.PANACK_PROBE_SEED;
  fs.mkdirSync(isolated.HOME);const options={env:isolated,cwd:dir};
  const installedCases=[...cases,['scoped_worker','42\n'],['process_workers','first command; second command\n']];
  for(const [name,expected] of installedCases) {
   const file=path.join(dir,'installed-'+name+'.panack'),bc=path.join(dir,'installed-'+name+'.bc');fs.copyFileSync(path.join(root,`examples/concurrency/${name}/main.panack`),file);
   assert.equal(run(command,['run',file],0,options).stdout,expected);
   run(command,['compile',file,'-o',bc],0,options);fs.unlinkSync(file);
   assert.equal(run(command,['run',bc],0,options).stdout,expected);
  }
  const file=path.join(dir,'mapped.panack'),bc=path.join(dir,'mapped.bc'),data=path.join(dir,'sample.txt');
  fs.copyFileSync(path.join(root,'examples/concurrency/mapped_workers/main.panack'),file);fs.writeFileSync(data,'hello');
  assert.equal(run(command,['run',file,data],0,options).stdout,data+': 5 bytes\n');
  run(command,['compile',file,'-o',bc],0,options);fs.unlinkSync(file);
  assert.equal(run(command,['run',bc,data],0,options).stdout,data+': 5 bytes\n');
  console.log('Relocated installed scope, process, map, pipeline and request/reply: source/saved passed');
 }
 passed=true;console.log('PW6 generality: request/reply, two stages and failure shutdown passed');
} finally {if(passed)fs.rmSync(dir,{recursive:true,force:true});else console.error('Retained acceptance directory: '+dir);}
