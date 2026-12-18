'use strict';
// Compare every emitted source item against the accepted self-hosted SC4 renderer.
const fs=require('node:fs'),os=require('node:os'),path=require('node:path'),assert=require('node:assert/strict');
const {execFileSync}=require('node:child_process');
const {regular,readPlan,readSession,observations}=require('../../scripts/source_coverage.cjs');
const checkout=path.resolve(__dirname,'../..'),work=fs.mkdtempSync(path.join(os.tmpdir(),'source-parity-'));
const testCompiler=process.env.PANACK_TEST_COMPILER;
const run=(args,env)=>{
  const childEnv=testCompiler?{...process.env,...env,PANACKELTY_VM_PATH:path.join(checkout,'panack-vm'),PANACKELTY_EXPERIMENTAL_TYPED:'1',PANACKELTY_COMPILER_PATH:testCompiler}:env;
  const executable=testCompiler?'./panack-vm':'./bin/panack';
  const command=testCompiler?(args[0]==='coverage-session'||args[0]==='run'?args:['run',testCompiler,...args]):args;
  return execFileSync(executable,command,{cwd:checkout,env:childEnv,encoding:'utf8',timeout:180000,maxBuffer:16*1024*1024});
};
const entry='tests/source_coverage/golden.panack',prefix=path.join(work,'golden'),tool=path.join(work,'export.bc');
run(['compile','tests/source_coverage/export.panack','-o',tool],{...process.env,PANACKELTY_BOOTSTRAP_ROOT:checkout});
run(['run',tool,entry,prefix],{...process.env,PANACKELTY_BOOTSTRAP_ROOT:checkout});
const compilerIdentity=testCompiler||path.join(checkout,'bootstrap/compiler-v10.bc');
const p=readPlan(prefix,entry,checkout,regular(compilerIdentity)),seen=new Set();
for(const value of ['true','false']) {
  const directory=path.join(work,value);
  assert.equal(run(['coverage-session',directory,prefix+'.bc',prefix+'.inv','--',value],
    {PANACKELTY_BOOTSTRAP_ROOT:checkout}),value==='true'?'2\n1\n5\n21\ntrue\n':'3\n1\n5\n27\nfalse\n');
  const observed=observations(p,readSession(directory,[p],seen).totals[0]);
  const golden = observed.find(source => source.path === entry);
  const qualifiers = golden.items.filter(item => item.detail === 'namespace-qualifier');
  assert.equal(qualifiers.length, 2, 'the std_host import qualifier is compile-time only');
  for (const qualifier of qualifiers) assert.equal(qualifier.state, 'excluded');
  const shadow = golden.items.find(item => item.kind === 'function' && item.detail === 'shadow');
  const receiver = golden.items.find(item => item.id === shadow.id + '/tail/receiver');
  assert.equal(receiver.kind, 'expression', 'a parameter shadowing an import is a runtime receiver');
  assert.equal(receiver.state, 'observed');
  assert.equal(receiver.attempted, 1n);
  const core = observed.find(source => source.path === 'src/stdlib/core.panack');
  const suffix = core.items.find(item => item.kind === 'function' && item.detail === '$owned$Str$ends_with');
  assert.equal(suffix.state, 'observed', 'core method must have a source association');
  assert.equal(suffix.attempted, 1n, 'core method must count its actual execution');
  const text=run(['coverage-aggregate','--source',entry,prefix+'.inv','--session',directory],{...process.env,PANACKELTY_BOOTSTRAP_ROOT:checkout});
  const rows=new Map(text.trimEnd().split('\n').filter(row=>row.includes('\t')).map(row=>{const columns=row.split('\t');return [columns[0]+'\t'+columns[1],columns];}));
  let compared=0;
  for(const source of observed) for(const i of source.items) {
    const name=source.path.startsWith('src/stdlib/')?'stdlib/'+source.path.slice(11):'project/'+path.relative(path.dirname(path.resolve(checkout,entry)),path.resolve(checkout,source.path));
    const row=rows.get(name+'\t'+i.id);assert(row,`Missing renderer item: ${name} ${i.id}`);
    assert.deepEqual(row.slice(2),[i.kind,i.detail,i.state,String(i.attempted),String(i.completed)],`${name} ${i.id}`);compared++;
  }
  console.log(`SC4 parity ${value}: ${compared} exact source items`);
}
require('./cache_integration.cjs').cacheIntegration({checkout,work,compiler:regular(compilerIdentity),tool,run});
console.log(`Parity evidence: ${work}`);
