'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),fs=require('node:fs');
const {validateBatch,assertOutput,assertStderr,assertComplete}=require('../../scripts/stdlib_coverage.cjs');
const {checkPolicy}=require('../../scripts/source_coverage_policy.cjs');
const manifest=JSON.parse(fs.readFileSync('tests/source_coverage/stdlib.json'));
const modules=JSON.parse(fs.readFileSync('docs/STDLIB_COVERAGE_INVENTORY.json')).modules.map(m=>m.path);
const copy=()=>structuredClone(manifest);
test('focused batch covers ordinary, async, State and resources with existing asserting fixtures',()=>{
  validateBatch(manifest,modules);
  assert.equal(manifest.cases.length,48);
  for(const id of ['stdlib-unit','async-stdlib','state-ordinary','state-async','resources-ordinary','resources-async',
    'filesystem-errors-ordinary','filesystem-errors-async','resource-errors-ordinary','resource-errors-async',
    'functional-collections','functional-stdlib','tcp-server-bounded','tcp-server-stream','tcp-server-continuous','http-parser','http-routing-policy','http-routed-requests','filesystem-legacy-ordinary','filesystem-legacy-async'])
    assert(manifest.cases.some(c=>c.id===id));
  assert.deepEqual(manifest.omitted.map(c=>c.id),['domain-errors-ordinary','domain-errors-async','testing-process-ordinary','testing-process-async']);
  for(const c of manifest.cases) {
    if(c.entry) assert(fs.statSync(c.entry).isFile());
    if(c.stdoutFile) { const expected=fs.readFileSync(c.stdoutFile,'utf8'); assertOutput(c,expected,expected);
      assert.throws(()=>assertOutput(c,expected+'unexpected',expected)); }
  }
});
test('batch scope rejects duplicate, missing and foreign modules and malformed cases',()=>{
  for(const change of [c=>delete c.arguments,c=>c.stdinHex='61']) {
    const m=copy(); change(m.cases.find(c=>c.id==='http-routed-requests'));
    assert.throws(()=>validateBatch(m,modules));
  }
  for(const change of [c=>c.mode='ordinary',c=>c.stdinHex='61']) {
    const m=copy(); change(m.cases.find(c=>c.fixture==='tcp_server'));
    assert.throws(()=>validateBatch(m,modules));
  }
  for(const change of [m=>m.modules.push(m.modules[0]),m=>m.modules.push('src/stdlib/missing.panack'),
    m=>m.modules=[],m=>m.cases.push(m.cases[0]),m=>m.cases=[],m=>m.cases[0].stdinHex='0ff',m=>m.cases[0].stdinHex='zz',m=>m.cases[0].stderr=1,m=>m.cases[0].arguments='reserved-http-port',m=>m.cases[0].entry='packages/http/src/unknown.panack',m=>m.cases[0].entry='../elsewhere.panack',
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
  const good=manifest.cases.map(c=>({id:c.id,executions:c.id==='http-routed-requests'?39:c.fixture==='tcp_server'?(c.mode==='stream'?2:3):1}));assertComplete(manifest,good);
  for(const id of ['tcp-server-bounded','tcp-server-stream','tcp-server-continuous','http-routed-requests']) {
    for(const delta of [-1,1]) assert.throws(()=>assertComplete(manifest,good.map(s=>s.id===id?{...s,executions:s.executions+delta}:s)));
  }
  assert.throws(()=>assertComplete(manifest,good.slice(1)));
  assert.throws(()=>assertComplete(manifest,[...good,good[0]]));
  assert.throws(()=>assertComplete(manifest,good.map((s,i)=>i? s:{...s,executions:2})));
  assert.throws(()=>assertComplete(manifest,good.map((s,i)=>i? s:{...s,id:'unknown'})));
});
test('development evidence cannot pass the published source report gate',()=>{
  const policy=JSON.parse(fs.readFileSync('tests/source_coverage/policy.json'));
  assert.throws(()=>checkPolicy({schema:'panack-stdlib-development-coverage-v1',publishable:false},policy),/report identity/);
});

test('native coverage peer is reaped after success and collection failure',async()=>{
  const {withPeer}=require('../../scripts/coverage_fixture.cjs');
  const os=require('node:os'),path=require('node:path');
  const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-coverage-peer-'));
  try {
    for(const fail of [false,true]) {
      const port=path.join(root,'port'),pid=path.join(root,'pid');
      fs.rmSync(port,{force:true});
      const script='require("fs").writeFileSync(process.argv[2],String(process.pid));require("fs").writeFileSync(process.argv[1],"12345");setInterval(()=>{},1000);';
      const run=()=>withPeer(process.execPath,['-e',script,port,pid],port,path.join(root,'log'),n=>{
        assert.equal(n,12345);if(fail)throw Error('assertion failed');return 'collected';
      });
      if(fail)await assert.rejects(run,/assertion failed/);else assert.equal(await run(),'collected');
      assert.throws(()=>process.kill(Number(fs.readFileSync(pid,'utf8')),0),{code:'ESRCH'});
    }
  } finally {fs.rmSync(root,{recursive:true,force:true});}
});

test('native coverage peer rejects startup failures and invalid ports',async()=>{
  const {withPeer}=require('../../scripts/coverage_fixture.cjs');
  const os=require('node:os'),path=require('node:path');
  const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-coverage-startup-'));
  const port=path.join(root,'port'),log=path.join(root,'log'),pid=path.join(root,'pid');
  const never=()=>assert.fail('collection must not start');
  try {
    await assert.rejects(withPeer(path.join(root,'missing'),[],port,log,never),{code:'ENOENT'});
    await assert.rejects(withPeer(process.execPath,['-e','process.exit(2)'],port,log,never),/exited before/);
    const script='require("fs").writeFileSync(process.argv[1],String(process.pid));setInterval(()=>{},1000);';
    await assert.rejects(withPeer(process.execPath,['-e',script,pid],port,log,never,1000),/startup timed out/);
    assert.throws(()=>process.kill(Number(fs.readFileSync(pid,'utf8')),0),{code:'ESRCH'});
    const bad='require("fs").writeFileSync(process.argv[1],"70000");setInterval(()=>{},1000);';
    await assert.rejects(withPeer(process.execPath,['-e',bad,port],port,log,never),/Invalid coverage peer port/);
  } finally {fs.rmSync(root,{recursive:true,force:true});}
});

test('stderr is exact and unexpected diagnostics fail admission',()=>{
  assertStderr({id:'quiet'},'');
  assert.throws(()=>assertStderr({id:'quiet'},'unexpected\n'));
  assertStderr({id:'console',stderr:'error details\n\n'},'error details\n\n');
  assert.throws(()=>assertStderr({id:'console',stderr:'error details\n\n'},'error details\n'));
});

test('server/client collection checks failures, shutdown and reaps both processes',async()=>{
  const {serverExchange}=require('../../scripts/coverage_fixture.cjs');
  const os=require('node:os'),path=require('node:path');
  const root=fs.mkdtempSync(path.join(os.tmpdir(),'panack-coverage-server-'));
  try {
    for(const mode of ['finite','continuous','client-failure','server-timeout','noisy-client']) {
      const pid=path.join(root,mode+'.pid');
      const server='require("fs").writeFileSync(process.argv[1],String(process.pid));process.on("SIGTERM",()=>process.exit(0));'+
        (mode==='finite'?'setTimeout(()=>process.exit(0),250);':'setInterval(()=>{},1000);');
      const client='const fs=require("fs");fs.writeFileSync(process.argv[1]+".client",String(process.pid));const timer=setInterval(()=>{if(fs.existsSync(process.argv[1])){clearInterval(timer);'+
        (mode==='client-failure'?'process.exit(3);':mode==='noisy-client'?'console.log("unexpected");':'')+'}},10);';
      const run=()=>serverExchange(process.execPath,['-e',server,pid],{encoding:'utf8',timeout:1000},
        process.execPath,['-e',client,pid],mode==='continuous');
      if(['finite','continuous'].includes(mode)) assert.deepEqual(await run(),{stdout:'',stderr:'',status:0,signal:null});
      else await assert.rejects(run);
      assert.throws(()=>process.kill(Number(fs.readFileSync(pid,'utf8')),0),{code:'ESRCH'});
      assert.throws(()=>process.kill(Number(fs.readFileSync(pid+'.client','utf8')),0),{code:'ESRCH'});
    }
  } finally {fs.rmSync(root,{recursive:true,force:true});}
});
