'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),fs=require('node:fs');
const {validateBatch,assertOutput,assertComplete}=require('../../scripts/stdlib_coverage.cjs');
const {checkPolicy}=require('../../scripts/source_coverage_policy.cjs');
const manifest=JSON.parse(fs.readFileSync('tests/source_coverage/stdlib.json'));
const modules=JSON.parse(fs.readFileSync('docs/STDLIB_COVERAGE_INVENTORY.json')).modules.map(m=>m.path);
const copy=()=>structuredClone(manifest);
test('focused batch covers ordinary, async, State and resources with existing asserting fixtures',()=>{
  validateBatch(manifest,modules);
  assert.equal(manifest.cases.length,19);
  for(const id of ['stdlib-unit','async-stdlib','state-ordinary','state-async','resources-ordinary','resources-async',
    'filesystem-errors-ordinary','filesystem-errors-async','resource-errors-ordinary','resource-errors-async'])
    assert(manifest.cases.some(c=>c.id===id));
  assert.deepEqual(manifest.omitted.map(c=>c.id),['domain-errors-ordinary','domain-errors-async','testing-process-ordinary','testing-process-async']);
  for(const c of manifest.cases) {
    if(c.entry) assert(fs.statSync(c.entry).isFile());
    if(c.stdoutFile) { const expected=fs.readFileSync(c.stdoutFile,'utf8'); assertOutput(c,expected,expected);
      assert.throws(()=>assertOutput(c,expected+'unexpected',expected)); }
  }
});
test('batch scope rejects duplicate, missing and foreign modules and malformed cases',()=>{
  for(const change of [m=>m.modules.push(m.modules[0]),m=>m.modules.push('src/stdlib/missing.panack'),
    m=>m.modules=[],m=>m.cases.push(m.cases[0]),m=>m.cases=[],m=>m.cases[0].entry='../elsewhere.panack',
    m=>{m.cases[0].fixture='cpu_resources';m.cases[0].mode='ordinary';},
    m=>{m.cases[0].entry=undefined;m.cases[0].fixture='unreviewed';m.cases[0].mode='ordinary';},
    m=>{m.cases[0].entry=undefined;m.cases[0].fixture='cpu_resources';m.cases[0].mode='missing';},m=>m.cases[1].stdout=undefined,m=>m.cases[0].assertion='ignore',m=>m.cases[1].stdoutFile='tests/other.stdout',
    m=>{delete m.cases[1].stdout;m.cases[1].stdoutFile='../outside.stdout';},m=>m.omitted=undefined,
    m=>m.omitted[0].reason='',m=>m.omitted[0].id=m.cases[0].id]) {
    const m=copy();change(m);assert.throws(()=>validateBatch(m,modules));
  }
});
test('assertions require exact output or a successful nonempty unit summary',()=>{
  const exact=manifest.cases.find(c=>c.id==='async-stdlib');
  assertOutput(exact,exact.stdout);
  for(const output of ['',exact.stdout+'extra\n','different\n']) assert.throws(()=>assertOutput(exact,output));
  const unit=manifest.cases[0];assertOutput(unit,'PASS example\ntests: 1, failures: 0\n');
  for(const output of ['', 'tests: 0, failures: 0\n','tests: 1, failures: 1\n',
    'FAIL hidden\ntests: 1, failures: 0\n','tests: 1, failures: 0\nextra\n']) assert.throws(()=>assertOutput(unit,output));
});
test('complete-batch admission rejects omitted, duplicate and unexpected child executions',()=>{
  const good=manifest.cases.map(c=>({id:c.id,executions:1}));assertComplete(manifest,good);
  assert.throws(()=>assertComplete(manifest,good.slice(1)));
  assert.throws(()=>assertComplete(manifest,[...good,good[0]]));
  assert.throws(()=>assertComplete(manifest,good.map((s,i)=>i? s:{...s,executions:2})));
  assert.throws(()=>assertComplete(manifest,good.map((s,i)=>i? s:{...s,id:'unknown'})));
});
test('development evidence cannot pass the published source report gate',()=>{
  const policy=JSON.parse(fs.readFileSync('tests/source_coverage/policy.json'));
  assert.throws(()=>checkPolicy({schema:'panack-stdlib-development-coverage-v1',publishable:false},policy),/report identity/);
});
