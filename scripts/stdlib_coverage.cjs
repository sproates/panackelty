'use strict';
// Focused development collection. This is deliberately not a publishable SC5 report.
const fs = require('node:fs'), path = require('node:path');
const {execFileSync,spawnSync} = require('node:child_process');
const {regular,sha,readPlan,readSession,sessionRecords,observations,union,totals} = require('./source_coverage.cjs');
const checkout = path.resolve(__dirname, '..');
const preparedFixtures = Object.freeze({
  tcp_server: {argument: null, inputs: [], modes: ['bounded','stream','continuous']},
  filesystem_general: {argument: '', inputs: [], sources: ['ordinary.panack']},
  filesystem_legacy: {argument: '', inputs: []},
  filesystem_confined: {argument: 'root', inputs: ['root/file']},
  filesystem_staging: {argument: '', modeDirectory: true, inputs: []},
  console_input: {argument: null, inputs: []},
  console_output: {argument: null, inputs: []},
  http_stream: {argument: null, inputs: []},
  cpu_resources: {argument: null, inputs: ['hello.gz','members.gz']},
  domain_errors: {argument: null, inputs: []},
  testing_support: {argument: '', extraArguments: ['--filesystem-reporting-only'], inputs: []},
  filesystem_errors: {argument: 'root', inputs: ['root/file']},
  resource_errors: {argument: '', inputs: ['hello.gz','empty.gz','truncated.gz','corrupt.gz','oversized']}
});
const manifestFile = 'tests/source_coverage/stdlib.json';
function validateBatch(manifest, modules) {
  if (manifest?.schema !== 1 || !Array.isArray(manifest.cases) || !manifest.cases.length ||
      !Array.isArray(manifest.modules) || !manifest.modules.length || new Set(manifest.modules).size !== manifest.modules.length ||
      manifest.modules.some(p => !modules.includes(p))) throw Error('Invalid stdlib coverage module scope');
  const ids = new Set();
  for (const c of manifest.cases) {
    const entry = typeof c.entry === 'string' && /^(?:tests\/[a-zA-Z0-9_/.-]+|packages\/http\/src\/(?:routed_lifecycle_test|routed_test|parser_test|routed_socket_test))\.panack$/.test(c.entry) && !c.entry.includes('..');
    const prepared = Object.hasOwn(preparedFixtures,c.fixture) && (preparedFixtures[c.fixture].modes || ['ordinary','async']).includes(c.mode);
    const outputFile = typeof c.stdoutFile === 'string' && /^tests\/[a-zA-Z0-9_/.-]+\.stdout$/.test(c.stdoutFile) && !c.stdoutFile.includes('..');
    if (typeof c.id !== 'string' || !/^[a-z][a-z0-9-]*$/.test(c.id) || ids.has(c.id) ||
        entry === prepared || (c.entry !== undefined && !entry) || ((c.fixture !== undefined || c.mode !== undefined) && !prepared) || !['exact','unit'].includes(c.assertion) ||
        (c.stdoutFile !== undefined && !outputFile) ||
        (c.stdinHex !== undefined && (typeof c.stdinHex !== 'string' || !/^(?:[0-9a-f]{2})*$/.test(c.stdinHex))) ||
        ((c.fixture === 'tcp_server' || c.entry === 'packages/http/src/routed_socket_test.panack') && c.stdinHex !== undefined && c.stdinHex !== '') ||
        (c.entry === 'packages/http/src/routed_socket_test.panack' && c.arguments !== 'reserved-http-port') ||
        (c.stderr !== undefined && typeof c.stderr !== 'string') ||
        (c.arguments !== undefined && !(c.arguments === 'reserved-http-port' && ['packages/http/src/routed_lifecycle_test.panack','packages/http/src/routed_socket_test.panack'].includes(c.entry))) ||
        (c.assertion === 'exact' && ((typeof c.stdout === 'string') === outputFile)) ||
        (c.assertion === 'unit' && (c.stdout !== undefined || c.stdoutFile !== undefined))) throw Error('Invalid stdlib coverage case');
    ids.add(c.id);
  }
  if (!Array.isArray(manifest.omitted)) throw Error('Missing explicit batch omissions');
  for (const item of manifest.omitted) {
    if (typeof item.id!=='string' || ids.has(item.id) || typeof item.reason!=='string' || !item.reason.trim() ||
      !Object.hasOwn(preparedFixtures,item.fixture) || !['ordinary','async'].includes(item.mode)) throw Error('Invalid batch omission');
    ids.add(item.id);
  }
}
function assertOutput(c, output, expected = c.stdout) {
  if (c.assertion === 'exact' ? output !== expected :
      !/tests: [1-9][0-9]*, failures: 0\n$/.test(output) || /^FAIL /m.test(output)) {
    throw Error(`Stdlib assertions failed: ${c.id}`);
  }
}
function assertStderr(c,actual) {
  if(actual !== (c.stderr || '')) throw Error('Stdlib stderr assertions failed: '+c.id);
}
function assertComplete(manifest, sessions) {
  // TCP: root plus two bounded handlers, one stream handler, or readiness + handler.
  // Routed HTTP: root plus 35 table requests and three fragmented-body requests.
  const count=c=>c.entry==='packages/http/src/routed_socket_test.panack' ? 39 : c.fixture==='tcp_server' ? (c.mode==='stream'?2:3) : 1;
  if (sessions.length !== manifest.cases.length || new Set(sessions.map(s=>s.id)).size !== sessions.length ||
      manifest.cases.some(c=>!sessions.some(s=>s.id===c.id && s.executions===count(c)))) {
    throw Error('Incomplete stdlib batch or unexpected child execution');
  }
}
async function collectBatch(output, compilerPath = 'bootstrap/compiler-v10.bc', httpPort, receiveObservations) {
  const started = Date.now();
  const options = (env={}) => ({
    cwd:checkout, encoding:'utf8', timeout:180000, maxBuffer:16*1024*1024,
    env:{...process.env, PANACKELTY_STDLIB_PATH:path.join(checkout,'src/stdlib'),
      PANACKELTY_BOOTSTRAP_ROOT:checkout, PANACKELTY_VM_PATH:path.join(checkout,'panack-vm'),PANACKELTY_EXPERIMENTAL_TYPED:'1',PANACKELTY_COMPILER_PATH:path.resolve(checkout,compilerPath),
      PANACK_COVERAGE_TICKET:'', PANACK_TEST_RUNNER_REPORT:'', ...env}
  });
  const run = (args,env={}) => execFileSync(args[0],args.slice(1),options(env));
  const modulePaths = () => run(['git','ls-files','--cached','--others','--exclude-standard','src/stdlib']).trim().split('\n').filter(p=>p.endsWith('.panack')).sort();
  const modules = modulePaths();
  const inventoryFile = 'docs/STDLIB_COVERAGE_INVENTORY.json';
  const inventory = JSON.parse(regular(path.join(checkout,inventoryFile)));
  if (JSON.stringify(inventory.modules.map(m=>m.path).sort()) !== JSON.stringify(modules)) throw Error('Stdlib inventory differs from current source modules');
  const manifestBytes = regular(path.join(checkout,manifestFile)), manifest = JSON.parse(manifestBytes);
  validateBatch(manifest, modules);
  const compiler = regular(path.resolve(checkout,compilerPath)), vm = regular(path.join(checkout,'panack-vm'));
  const inputs = new Map();
  const remember = file => {
    const name=path.resolve(checkout,file), hash=sha(regular(name));
    if (inputs.has(name) && inputs.get(name)!==hash) throw Error('Source changed during collection: '+file);
    inputs.set(name,hash);
  };
  const commit = run(['git','rev-parse','HEAD']).trim();
  for (const file of [manifestFile,inventoryFile,'scripts/stdlib_coverage.cjs','scripts/source_coverage.cjs',
    'tests/source_coverage/export.panack','tests/fixtures/stdlib/prepare_modes.sh','scripts/coverage_fixture.cjs']) remember(file);
  if (httpPort) { remember('build/vm/http_fixture'); remember('tests/http_fixture.c'); }
  // Scope changes anywhere in the stdlib invalidate this result, including modules outside this batch.
  for (const file of modules) remember(file);
  fs.mkdirSync(path.join(checkout,'build'),{recursive:true});
  const work = fs.mkdtempSync(path.join(checkout,'build/stdlib-coverage-'));
  const tool = path.join(work,'export.bc');
  run(['./panack-vm','run',path.resolve(checkout,compilerPath),'compile','tests/source_coverage/export.panack','-o',tool]);
  let tcpPort;
  for (const family of new Set(manifest.cases.filter(c=>c.fixture).map(c=>c.fixture))) {
    const root=path.join(work,family), base='tests/fixtures/stdlib/'+family;
    remember(base+'/template.panack'); remember(base+'/prepare.sh');
    for(const source of preparedFixtures[family].sources || []) remember(base+'/'+source);
    if(family==='tcp_server') {
      remember('build/vm/tcp_client'); remember('tests/tcp_client.c');
      tcpPort=run([path.join(checkout,'build/vm/tcp_client'),'port']).trim();
      if(!/^[0-9]+$/.test(tcpPort) || Number(tcpPort)<1 || Number(tcpPort)>65535) throw Error('Invalid reserved TCP port');
    }
    run(['sh',base+'/prepare.sh',root,...(family==='http_stream'?[String(httpPort)]:family==='tcp_server'?[tcpPort]:[])]);
    for (const input of preparedFixtures[family].inputs) remember(path.join(root,input));
  }
  const groups = [], sessions = [], seen = new Set();
  for (const c of manifest.cases) {
    const entry = c.entry || path.relative(checkout,path.join(work,c.fixture,c.mode+'.panack'));
    const prefix = path.join(work,c.id), directory = prefix+'-session';
    remember(entry);
    if (c.stdoutFile) remember(c.stdoutFile);
    const expected=c.stdoutFile ? regular(path.join(checkout,c.stdoutFile)).toString('utf8') : c.stdout;
    console.log(`Collect: ${c.id}`);
    const before = Date.now();
    const exportEnv=c.entry?.startsWith('packages/http/src/') ? {PANACKELTY_BOOTSTRAP_ROOT:path.join(checkout,'packages/http/src')} : {};
    if (run(['./panack-vm','run',tool,entry,prefix],exportEnv) !== 'plan: wrote\n') throw Error(`Plan export failed: ${c.id}`);
    const plan = readPlan(prefix,entry,checkout,compiler);
    for (const source of plan.sources) remember(source.path);
    const env = {PANACK_ASYNC_VALUE:'ready',PANACK_ASYNC_EMPTY:'',PANACK_ASYNC_MISSING:undefined,
      PANACKELTY_STDLIB_VALUE:undefined};
    const argument=c.fixture ? (preparedFixtures[c.fixture].modeDirectory ? c.mode+'-root' : preparedFixtures[c.fixture].argument) : null;
    const args=argument===null ? [] : [path.join(work,c.fixture,argument),...(preparedFixtures[c.fixture].extraArguments || [])];
    if(c.arguments==='reserved-http-port') {
      remember('build/vm/http_fixture'); remember('tests/http_fixture.c');
      const portFile=prefix+'.port';
      run([path.join(checkout,'build/vm/http_fixture'),'--reserve-port',portFile]);
      const port=regular(portFile).toString('utf8').trim();
      if(!/^[0-9]+$/.test(port) || Number(port)<1 || Number(port)>65535) throw Error('Invalid reserved HTTP port');
      args.push(port);
    }
    const input=Buffer.from(c.stdinHex || '', 'hex');
    const command=['coverage-session',directory,prefix+'.bc',prefix+'.inv','--',...args];
    const routed=c.entry==='packages/http/src/routed_socket_test.panack';
    if(routed) { remember('build/vm/http_client'); remember('tests/http_client.c'); }
    const execution=routed ?
      await require('./coverage_fixture.cjs').serverExchange('./panack-vm',command,{...options(env),timeout:20000},
        path.join(checkout,'build/vm/http_client'),[args[0],'routed'],true) : c.fixture==='tcp_server' ?
      await require('./coverage_fixture.cjs').serverExchange('./panack-vm',command,{...options(env),timeout:20000},
        path.join(checkout,'build/vm/tcp_client'),[tcpPort,c.mode==='bounded'?'echo':'stream'],c.mode==='continuous') :
      spawnSync('./panack-vm',command,{...options(env),input});
    if(execution.error) throw execution.error;
    if(execution.status!==0 || execution.signal) throw Error('Stdlib execution failed: '+c.id+'\n'+execution.stderr);
    const stdout=execution.stdout, stderr=execution.stderr;
    fs.writeFileSync(prefix+'.stdout',stdout);
    fs.writeFileSync(prefix+'.stderr',stderr);
    assertStderr(c,stderr);
    assertOutput(c,stdout,expected);
    const session = readSession(directory,[plan],seen);
    groups.push(observations(plan,session.totals[0]));
    sessions.push({id:c.id,entry:c.entry || `<workspace>/${c.fixture}/${c.mode}.panack`,
      arguments:args.map(arg=>path.isAbsolute(arg)?'<workspace>/'+path.relative(work,arg):arg),
      executions:session.executions,nonce:session.nonce,artifact:sha(plan.artifact),inventory:sha(plan.inventory),
      stdinHash:sha(input),stderrHash:sha(Buffer.from(stderr)),stdoutHash:sha(Buffer.from(stdout)),records:sessionRecords(directory),elapsedMs:Date.now()-before});
  }
  assertComplete(manifest,sessions);
  const measured = [...new Set(groups.flatMap(group=>group.filter(s=>s.path.startsWith('src/stdlib/')).map(s=>s.path)))].sort();
  if (JSON.stringify(measured)!==JSON.stringify([...manifest.modules].sort())) throw Error('Collected module scope differs from reviewed stdlib batch');
  for (const [file,hash] of inputs) if (sha(regular(file))!==hash) throw Error(`Source changed during collection: ${file}`);
  if (!compiler.equals(regular(path.resolve(checkout,compilerPath))) || !vm.equals(regular(path.join(checkout,'panack-vm')))) throw Error('Toolchain changed during collection');
  if (JSON.stringify(modulePaths())!==JSON.stringify(modules)) throw Error('Stdlib module inventory changed during collection');
  if (run(['git','rev-parse','HEAD']).trim()!==commit) throw Error('Checkout changed during collection');
  const files=union(groups,manifest.modules);
  if (receiveObservations) receiveObservations(groups);
  const report={schema:'panack-stdlib-development-coverage-v1',publishable:false,
    commit,generatedAt:new Date().toISOString(),
    compiler:sha(compiler),vm:sha(vm),manifestHash:sha(manifestBytes),manifest,
    sessions,files,metrics:totals(files),unmeasured:modules.filter(p=>!manifest.modules.includes(p)),
    inputs:[...inputs].map(([file,hash])=>({path:path.relative(checkout,file),hash})),
    elapsedMs:Date.now()-started,evidence:path.relative(checkout,work)};
  fs.mkdirSync(output,{recursive:true});
  fs.writeFileSync(path.join(output,'summary.json'),JSON.stringify(report,null,2)+'\n');
  console.log(JSON.stringify({output,sessions:sessions.length,modules:files.length,unmeasured:report.unmeasured.length,elapsedMs:report.elapsedMs,metrics:report.metrics},null,2));
  return report;
}
async function collect(output,compilerPath,receiveObservations) {
  const manifest=JSON.parse(regular(path.join(checkout,manifestFile)));
  if(!manifest.cases.some(c=>c.fixture==='http_stream')) return collectBatch(output,compilerPath,undefined,receiveObservations);
  const {withPeer}=require('./coverage_fixture.cjs');
  fs.mkdirSync(path.join(checkout,'build'),{recursive:true});
  const peer=fs.mkdtempSync(path.join(checkout,'build/stdlib-http-peer-'));
  const portFile=path.join(peer,'port');
  return withPeer(path.join(checkout,'build/vm/http_fixture'),[portFile],portFile,path.join(peer,'peer.log'),
    port=>collectBatch(output,compilerPath,port,receiveObservations));
}
module.exports={validateBatch,assertOutput,assertStderr,assertComplete,collect};
if(require.main===module) {
  const args=process.argv.slice(2);
  if(args.length<1 || args.length>2) throw Error('Usage: node scripts/stdlib_coverage.cjs OUTPUT [COMPILER]');
  collect(path.resolve(args[0]),args[1]).catch(error=>{console.error(error);process.exitCode=1;});
}
