'use strict';
// Generation stays in core. The publisher receives static reports, never executable plans.
const fs = require('node:fs'), path = require('node:path'), os = require('node:os');
const childProcess = require('node:child_process');
const {regular,sha,sessionRecords,readPlan,readSession,observations,union,totals,writeReport} = require('./source_coverage.cjs');
const {validateManifest} = require('./source_coverage_manifest.cjs');
const {checkManifestPolicy,checkPolicy} = require('./source_coverage_policy.cjs');
const {createPlanCache} = require('./source_coverage_cache.cjs');
const checkout = path.resolve(__dirname,'..');
function command(args, timeout = 180000, extraEnv = {}) {
  const started = Date.now();
  const result = childProcess.spawnSync(args[0],args.slice(1),{cwd:checkout,encoding:'utf8',timeout,maxBuffer:16*1024*1024,
    env:{...process.env,PANACKELTY_STDLIB_PATH:path.join(checkout,'src/stdlib'),...extraEnv,
      PANACK_TEST_RUNNER_REPORT:'',PANACK_COVERAGE_TICKET:''}});
  if (result.error || result.status !== 0 || result.signal) throw new Error(`${args.join(' ')} failed after ${Date.now()-started} ms (limit ${timeout} ms): ${result.error?.message || result.stderr || result.stdout}`);
  return result.stdout;
}
function exportPlan(tool,entry,prefix) {
  // Large plans completed in 141s on one hosted runner; another needed 179s
  // for the smaller compiler plan alone. Allow bounded runner variation.
  if (command(['./bin/panack','run',tool,entry,prefix],300000,{PANACKELTY_BOOTSTRAP_ROOT:checkout}) !== 'plan: wrote\n') throw Error(`Unexpected export response: ${entry}`);
}
async function baseline(output, allowDirty = false, options = {}) {
  const manifestBytes = regular(path.join(checkout,'tests/source_coverage/manifest.json'));
  const manifest = JSON.parse(manifestBytes);
  const tracked = command(['git','ls-files','src']).trim().split('\n').filter(p=>p.endsWith('.panack')).sort();
  validateManifest(manifest,tracked);
  const policyBytes = regular(path.join(checkout,'tests/source_coverage/policy.json'));
  const policy = JSON.parse(policyBytes);
  const manifestHash = checkManifestPolicy(manifest,policy);
  if (manifest.stdlibBatch && JSON.stringify(manifest.stdlibBatch)!==JSON.stringify(JSON.parse(regular(path.join(checkout,'tests/source_coverage/stdlib.json'))))) throw Error('Stdlib fixture manifest differs from reviewed publication scope');
  const commit = command(['git','rev-parse','HEAD']).trim();
  const clean = !allowDirty && !command(['git','status','--porcelain','--untracked-files=all']).trim();
  if (!clean && !allowDirty) throw Error('Dirty tracked source; commit first or use --allow-dirty for a non-publishable development report');
  const work = fs.mkdtempSync(path.join(os.tmpdir(),'panack-source-baseline-'));
  console.log(`Coverage workspace: ${work}`);
  const compiler = regular(path.join(checkout,'bootstrap/compiler-v10.bc'));
  const vm = regular(path.join(checkout,'panack-vm'));
  const plans = new Map(), groups = [], sessions = [], seen = new Set();
  const tool = path.join(work,'export.bc');
  let cache, toolReady = false;
  if (options.cache !== false) {
    try { cache = createPlanCache({checkout,directory:path.resolve(options.cacheDirectory || path.join(checkout,'build/source-plan-cache')),compiler,vm}); }
    catch (error) { console.log(`Plan cache unavailable; generating fresh preparation: ${error.message}`); }
  }
  function generate(entry,prefix) {
    if (!toolReady) {
      command(['./bin/panack','compile','tests/source_coverage/export.panack','-o',tool],180000,
        {PANACKELTY_BOOTSTRAP_ROOT:checkout});
      toolReady = true;
    }
    exportPlan(tool,entry,prefix);
  }
  function plan(entry) {
    if (!plans.has(entry)) {
      console.log(`Plan: ${entry}`);
      const prefix = path.join(work,`plan-${plans.size}`);
      if (cache) plans.set(entry,cache.get(entry,prefix,p=>generate(entry,p)));
      else { generate(entry,prefix);plans.set(entry,readPlan(prefix,entry,checkout,compiler)); }
    }
    return plans.get(entry);
  }
  function run(id,p,args,check,extraEnv={}) {
    console.log(`Collect: ${id}`);
    const directory = path.join(work,`session-${sessions.length}`);
    const stdout = command(['./bin/panack','coverage-session',directory,p.prefix+'.bc',p.prefix+'.inv','--',...args],180000,extraEnv);
    fs.writeFileSync(path.join(work,`stdout-${sessions.length}.txt`),stdout);
    check(stdout);
    const session = readSession(directory,[p],seen);
    groups.push(observations(p,session.totals[0]));
    const records = sessionRecords(directory);
    sessions.push({id,entry:p.entry,arguments:args.map(a=>a.startsWith(work)?'<workspace>/'+path.basename(a):a),
      artifact:sha(p.artifact),inventory:sha(p.inventory),stdoutHash:sha(Buffer.from(stdout)),nonce:session.nonce,executions:session.executions,records});
  }
  const empty = stdout=>{if(stdout !== '') throw Error('Unexpected fixture stdout');};
  run('scope',plan('tests/source_coverage/scope.panack'),[],empty);
  const cp = plan('src/compiler/main.panack');
  // The inventory still tracks v9 instructions. Check its program against
  // a fresh v9 build, then require that program to reproduce the v10 seed.
  const instrumented = path.join(work,'compiler-coverage.bc');
  command(['./bin/panack','compile','src/compiler/main.panack','-o',instrumented],180000,
    {PANACKELTY_BOOTSTRAP_ROOT:checkout,PANACKELTY_EXPERIMENTAL_TYPED:'0'});
  if (!cp.artifact.equals(regular(instrumented))) throw Error('Coverage compiler differs from fresh build');
  for (const name of manifest.units) {
    const p = plan(`tests/runner/${name}_unit.panack`);
    run(`unit:${name}`,p,[],stdout=>{
      if (!/tests: [1-9][0-9]*, failures: 0\n$/.test(stdout) || /^FAIL /m.test(stdout)) throw Error(`Unit assertions failed: ${name}`);
    });
  }
  for (const name of manifest.functional) {
    const p = plan(`tests/functional/cases/${name}/main.panack`);
    const expectedFile = path.join(checkout,`tests/functional/cases/${name}/expected.stdout`);
    const expected = fs.existsSync(expectedFile) ? regular(expectedFile).toString() : '';
    run(`functional:${name}`,p,[],stdout=>{if(stdout!==expected) throw Error(`Functional stdout mismatch: ${name}`);});
  }
  for (const id of manifest.compiler) {
    if (id === 'bootstrap-fixed-point') {
      const artifact = path.join(work,'stage.bc');
      run(id,cp,['compile','src/compiler/main.panack','-o',artifact],()=>{},{PANACKELTY_BOOTSTRAP_ROOT:checkout,PANACKELTY_EXPERIMENTAL_TYPED:'1'});
      if (!regular(artifact).equals(compiler)) throw Error('Bootstrap fixed point changed');
    } else if (id === 'check-hello-world') {
      run(id,cp,['check','tests/functional/cases/hello_world/main.panack'],stdout=>{if(stdout!=='ok\n') throw Error('Check result changed');},{PANACKELTY_BOOTSTRAP_ROOT:checkout});
    } else if (id === 'disasm-hello-world') {
      run(id,cp,['disasm','tests/functional/cases/hello_world/main.panack'],stdout=>{if(!stdout.includes('print')) throw Error('Disassembly missing print');},{PANACKELTY_BOOTSTRAP_ROOT:checkout});
    } else throw Error('Unknown compiler manifest entry');
  }
  if (sessions.length !== 1+manifest.units.length+manifest.functional.length+manifest.compiler.length) throw Error('Incomplete test manifest');
  if (manifest.stdlibBatch) {
    const {collect} = require('./stdlib_coverage.cjs');
    const batch = await collect(path.join(work,'stdlib'),'bootstrap/compiler-v10.bc',observed=>groups.push(...observed));
    if (JSON.stringify(batch.manifest)!==JSON.stringify(manifest.stdlibBatch) ||
        batch.commit!==commit || batch.compiler!==sha(compiler) || batch.vm!==sha(vm)) throw Error('Stdlib batch identity changed');
    for (const session of batch.sessions) {
      if (seen.has(session.nonce)) throw Error('Reused stdlib session nonce');
      seen.add(session.nonce);
      sessions.push({...session,id:'stdlib:'+session.id});
    }
  }
  if (cache) cache.assertCurrent();
  for (const p of plans.values()) for (const s of p.sources) if (sha(regular(path.join(checkout,s.path))) !== s.hash) throw Error('Source changed during collection');
  if (!compiler.equals(regular(path.join(checkout,'bootstrap/compiler-v10.bc'))) || !vm.equals(regular(path.join(checkout,'panack-vm')))) throw Error('Toolchain changed during collection');
  if (command(['git','rev-parse','HEAD']).trim() !== commit || !manifestBytes.equals(regular(path.join(checkout,'tests/source_coverage/manifest.json')))) throw Error('Checkout or manifest changed during collection');
  if (!policyBytes.equals(regular(path.join(checkout,'tests/source_coverage/policy.json')))) throw Error('Coverage policy changed during collection');
  if (clean && command(['git','status','--porcelain','--untracked-files=all']).trim()) throw Error('Checkout became dirty during collection');
  const files = union(groups,manifest.eligible);
  const report = {schema:1,repository:'sproates/panackelty',branch:'next',commit,clean,generatedAt:new Date().toISOString(),
    compiler:sha(compiler),vm:sha(vm),manifestHash,manifest,sessions,
    metrics:totals(files),components:Object.fromEntries(['compiler','bytecode','stdlib'].map(c=>[c,totals(files.filter(f=>f.path.startsWith(`src/${c}/`)))])),files};
  console.log(`Policy candidate counts: ${JSON.stringify({metrics:report.metrics,components:report.components})}`);
  // Retain the candidate exclusion inventory for explicit policy review, never
  // rewrite the checked-in policy or publish before the gate succeeds.
  fs.writeFileSync(path.join(work,'exclusions.json'),JSON.stringify(files.map(f=>({path:f.path,exclusions:f.exclusions})),null,2)+'\n');
  const result=checkPolicy(report,policy,{commit,manifestHash:report.manifestHash,allowDirty});
  console.log(`Coverage report integrity: ${result.status}`);
  writeReport(output,report);
  console.log(JSON.stringify({output,clean,sessions:sessions.length,executions:sessions.reduce((n,s)=>n+s.executions,0),metrics:report.metrics},null,2));
  // Keep raw evidence locally for diagnosis; CI publishes only the bounded static report.
  return report;
}
module.exports = {baseline,exportPlan};
if (require.main === module) {
  const args = process.argv.slice(2), positional = [], options = {};
  let allowDirty = false;
  for (let i=0;i<args.length;i++) {
    if (args[i] === '--allow-dirty') allowDirty = true;
    else if (args[i] === '--no-plan-cache') options.cache = false;
    else if (args[i] === '--plan-cache' && args[i+1] && !args[i+1].startsWith('--')) options.cacheDirectory = args[++i];
    else if (args[i].startsWith('--')) throw Error(`Unknown or incomplete option: ${args[i]}`);
    else positional.push(args[i]);
  }
  if (options.cache === false && options.cacheDirectory) throw Error('Choose either --no-plan-cache or --plan-cache, not both');
  if (positional.length > 1) throw Error('Usage: source_coverage_baseline.cjs [output] [--allow-dirty] [--no-plan-cache | --plan-cache PATH]');
  baseline(path.resolve(positional[0] || path.join(checkout,'build/source-coverage')),allowDirty,options)
    .catch(error=>{ console.error(error.message); process.exitCode=1; });
}
