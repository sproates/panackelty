const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-worker-source-'));
function run(command, args, status = 0, stdlib = path.resolve('src/stdlib')) {
  const result = spawnSync(command, args, {encoding: 'utf8', timeout: 90000, env: {...process.env, PANACKELTY_STDLIB_PATH: stdlib, PANACKELTY_BOOTSTRAP_ROOT: dir}});
  assert.ifError(result.error); assert.equal(result.status, status, result.stdout + result.stderr);
  return result.stdout;
}
try {
  const source = path.join(dir, 'main.panack'), artifact = path.join(dir, 'saved.bc');
  const byteSource = `import stdlib/internal/worker/async as workers
record Envelope[T] {endpoint:WorkerEndpoint, count:T}
pure widen(value:Envelope[Nat]):Envelope[Int] {value}
record Endpoints {one:WorkerEndpoint, many:[WorkerEndpoint], optional:Option[WorkerEndpoint]}
pure wrap(endpoint:WorkerEndpoint):Endpoints {Endpoints(endpoint,[endpoint],Some(endpoint))}
pure unwrap(box:Endpoints):WorkerEndpoint {
  match box.optional {Some(endpoint)=>box.many[0],None()=>box.one}
}
pure identity[T](value:T):T {value}
async transmit[T](endpoint:WorkerEndpoint,data:Bytes,context:T):Result[Unit,Str] {
  result = await workers.send(endpoint,data)
  kept = identity(context)
  result
}
async relay[T](endpoint:WorkerEndpoint,data:Bytes,context:T):Result[Unit,Str] {
  await transmit(endpoint,data,[context])
}
async produce(endpoint:WorkerEndpoint, data:Bytes):Result[Unit,Str] {
  wider = widen(Envelope(endpoint,1))
  wrapped = wrap(wider.endpoint)
  await relay[Endpoints](unwrap(wrapped), data, wrapped)
}
async receive[T](endpoint:WorkerEndpoint,context:T):Result[Bytes,Str] {
  result = await workers.receive(endpoint)
  kept = identity(context)
  result
}
async consume(endpoint:WorkerEndpoint):Bool {
  match await receive(endpoint,Envelope(endpoint,1)) {
    Ok(data) => data.length() == 5,
    Error(problem) => false
  }
}
pure main():Bool {true}
`;
  fs.writeFileSync(source, byteSource);
  const wire = Buffer.from(run('./panack-vm', ['run', path.resolve(process.argv[2]), '--project', source]).trim(), 'hex');
  fs.unlinkSync(source); fs.writeFileSync(artifact, wire);
  run('./panack-vm', ['check', artifact]);
  assert.match(run(path.resolve(process.argv[3]), [artifact, 'worker-source']), /typed saved worker source/);
  // A structurally decoded endpoint still needs the reserved target and one payload.
  let cursor = 17;
  const count = () => { const n = wire.readUInt32BE(cursor); cursor += 4; return n; };
  const skipName = () => { const n = wire.readUInt16BE(cursor); cursor += 2 + n; };
  const records = count(), types = count(); count(); count(); count();
  for (let i = 0; i < records; i++) { cursor++; for (let n = 0; n < 4; n++) skipName(); cursor += 12; }
  const endpointOffsets = [];
  for (let i = 0; i < types; i++, cursor += 17) if (wire[cursor] === 4) endpointOffsets.push(cursor);
  assert.equal(endpointOffsets.length, 1);
  for (const field of [1, 13]) {
    const malformed = Buffer.from(wire);
    malformed.writeUInt32BE(field === 1 ? 1 : 0, endpointOffsets[0] + field);
    fs.writeFileSync(artifact, malformed);
    const rejected = spawnSync('./panack-vm', ['check', artifact], {encoding: 'utf8'});
    assert.equal(rejected.status, 1); assert.match(rejected.stderr + rejected.stdout, /invalid typed schemas/);
  }
  fs.writeFileSync(source, 'record Box[T] {value:T} async identity[T](value:T):T {value} async forward[T](value:T):T {await identity(value)} async entry():Box[Nat] {await forward(Box(7))} pure main():Box[Nat] {Box(1)}');
  const generic = Buffer.from(run('./panack-vm', ['run', path.resolve(process.argv[2]), source]).trim(), 'hex');
  fs.writeFileSync(artifact,generic); fs.unlinkSync(source); run('./panack-vm',['check',artifact]);
  assert.match(run(path.resolve(process.argv[3]), [artifact,'async-generic']), /typed generic async entry/);
  if (process.argv[4]) assert.match(run(path.resolve(process.argv[4]), ['typed-async-artifact',artifact]), /allocation failures: ok/);
  const composite = `import stdlib/internal/worker/typed as workers
record Batch[T] {items:[T], label:Str, optional:Option[T]}
record Chain[T] {value:T, next:Option[Chain[T]], endpoint:WorkerEndpoint}
pure widen_chain(value:Chain[Nat]):Chain[Int] {value}
pure payload():Batch[Nat] {Batch([3,5],"batch",Some(8))}
record Endpoints[T] {one:WorkerEndpoint[T], many:[WorkerEndpoint[T]], optional:Option[WorkerEndpoint[T]]}
pure wrap(endpoint:WorkerEndpoint[Batch[Nat]]):Endpoints[Batch[Nat]] {
  Endpoints(endpoint,[endpoint],Some(endpoint))
}
async relay[T](endpoint:WorkerEndpoint[T],data:T):Result[Unit,Str] {
  await workers.send(endpoint,data)
}
async produce(endpoint:WorkerEndpoint[Batch[Nat]],data:Batch[Nat]):Result[Unit,Str] {
  endpoints = wrap(endpoint)
  await relay(endpoints.many[0],data)
}
async consume(endpoint:WorkerEndpoint[Batch[Nat]]):Bool {
  match await workers.receive(endpoint) {
    Ok(data) => data.items[0] == 3 && data.items[1] == 5 && data.label == "batch" &&
      match data.optional {Some(value)=>value == 8,None()=>false},
    Error(problem) => false
  }
}
pure main():Bool {true}
`;
  fs.writeFileSync(source, composite);
  const compositeWire = Buffer.from(run('./panack-vm', ['run', path.resolve(process.argv[2]), '--project', source]).trim(), 'hex');
  fs.writeFileSync(artifact, compositeWire); fs.unlinkSync(source);
  run('./panack-vm',['check',artifact]);
  assert.match(run(path.resolve(process.argv[3]),[artifact,'worker-composite']), /typed saved worker source/);
  // Keep native access restricted to the designated owner paths and names.
  // These isolated adapters inspect native Results but return Bool, including
  // receive[T], whose awaited Result[T,Str] depends on its own generic frame.
  for (const [adapter, generic, original, mode] of [
    ['async', false, byteSource, 'worker-source'],
    ['typed', true, composite, 'worker-composite'],
  ]) {
    const stdlib = path.join(dir, 'stdlib');
    fs.cpSync(path.resolve('src/stdlib'), stdlib, {recursive: true});
    const parameters = generic ? '[T]' : '';
    const endpoint = generic ? 'WorkerEndpoint[T]' : 'WorkerEndpoint';
    const payload = generic ? 'T' : 'Bytes';
    const suffix = generic ? '_value' : '';
    fs.writeFileSync(path.join(stdlib, 'internal/worker', adapter + '.panack'), `
pub async send${parameters}(endpoint:${endpoint},data:${payload}):Bool {
  match await worker_send${suffix}_async(endpoint,data) {
    Ok(done) => true,
    Error(problem) => false
  }
}
pub async receive${parameters}(endpoint:${endpoint}):Bool {
  match await worker_receive${suffix}_async(endpoint) {
    Ok(data) => true,
    Error(problem) => false
  }
}
`);
    const prefix = original.slice(0, original.indexOf('\nasync '));
    fs.writeFileSync(source, prefix + `
async produce(endpoint:${generic ? 'WorkerEndpoint[Batch[Nat]]' : 'WorkerEndpoint'},data:${generic ? 'Batch[Nat]' : 'Bytes'}):Result[Unit,Str] {
  if await workers.send(endpoint,data) {Ok(())} else {Error("send failed")}
}
async consume(endpoint:${generic ? 'WorkerEndpoint[Batch[Nat]]' : 'WorkerEndpoint'}):Bool {
  await workers.receive(endpoint)
}
pure main():Bool {true}
`);
    const contractWire = Buffer.from(run('./panack-vm', ['run', path.resolve(process.argv[2]), '--project', source], 0, stdlib).trim(), 'hex');
    fs.writeFileSync(artifact, contractWire);
    fs.unlinkSync(source); fs.rmSync(stdlib, {recursive: true});
    run('./panack-vm', ['check', artifact]);
    // The harness checks Ok, closed queues, denied grants and cancellation.
    assert.match(run(path.resolve(process.argv[3]), [artifact, mode]), /typed saved worker source/);
  }
  // Candidate compiler assigns only canonical toolchain declarations the v11
  // capability kind. This fixture supplies declarations, not public operations.
  const scopedStdlib = path.join(dir, 'scoped-stdlib');
  fs.cpSync(path.resolve('src/stdlib'), scopedStdlib, {recursive: true});
  fs.writeFileSync(path.join(scopedStdlib, 'workers.panack'),
    'pub opaque record Scope {} pub opaque record Task[R,E] {}\n');
  const scopedPrefix = 'import stdlib/workers as workers\n';
  fs.writeFileSync(source, scopedPrefix + `
record Box[T] { value:T }
pure keep(scope:workers.Scope):workers.Scope {scope}
pure task(value:workers.Task[Nat,Str]):workers.Task[Nat,Str] {value}
pure nested(value:Box[workers.Task[Nat,Str]]):Box[workers.Task[Nat,Str]] {value}
main():Void {print(42)}
`);
  const scopedWire = Buffer.from(run('./panack-vm', ['run', path.resolve(process.argv[2]), '--project', source], 0, scopedStdlib).trim(), 'hex');
  assert.equal(scopedWire.readUInt16BE(9), 11);
  fs.writeFileSync(artifact, scopedWire); fs.unlinkSync(source);
  run('./panack-vm', ['check', artifact]);
  assert.equal(run('./panack-vm', ['run', artifact]).trim(), '42');
let scopedCursor=17;
const scopedRecords=scopedWire.readUInt32BE(scopedCursor);
const scopedTypes=scopedWire.readUInt32BE(scopedCursor+4);
scopedCursor+=20;
for(let i=0;i<scopedRecords;i++) {
  scopedCursor++;
  for(let n=0;n<4;n++) scopedCursor+=2+scopedWire.readUInt16BE(scopedCursor);
  scopedCursor+=12;
}
const scopedOffsets=[];
for(let i=0;i<scopedTypes;i++,scopedCursor+=17) if(scopedWire[scopedCursor]===9) scopedOffsets.push(scopedCursor);
assert.ok(scopedOffsets.length>=2);
for(const offset of scopedOffsets) for(const field of [1,13]) {
  const malformed=Buffer.from(scopedWire);
  malformed.writeUInt32BE(field===1?2:1,offset+field);
  fs.writeFileSync(artifact,malformed);
  const rejected=spawnSync('./panack-vm',['check',artifact],{encoding:'utf8'});
  assert.equal(rejected.status,1); assert.match(rejected.stderr,/invalid typed schemas/);
}
  const downgrade = Buffer.from(scopedWire); downgrade.writeUInt16BE(10,9);
  fs.writeFileSync(artifact,downgrade);
  const downgraded=spawnSync('./panack-vm',['check',artifact],{encoding:'utf8'});
  assert.equal(downgraded.status,1); assert.match(downgraded.stderr,/scoped capabilities require bytecode v11/);
  for (const [invalid,expected] of [
    ['pure widen(value:workers.Task[Nat,Str]):workers.Task[Int,Str] {value}', /return of widen/],
    ['record Box[T] {value:T} pure widen(value:Box[workers.Task[Nat,Str]]):Box[workers.Task[Int,Str]] {value}', /return of widen/],
    ['import stdlib/state as state\n main():Unit {values: [workers.Scope] = []; cell = state.create(values); ()}', /State|state|immutable/],
    ['pure forge():workers.Scope {workers.Scope()}', /opaque/]
  ]) {
    fs.writeFileSync(source,scopedPrefix+invalid+(invalid.includes('main()')?'':'\npure main():Bool {true}')+'\n');
    assert.match(run('./panack-vm',['run',path.resolve(process.argv[2]),'--project',source],4,scopedStdlib), expected);
  }
  fs.rmSync(scopedStdlib,{recursive:true});
  fs.writeFileSync(source,'record Scope {} record Task[R,E] {} pure identity(value:Task[Nat,Str]):Task[Nat,Str] {value} pure main():Nat {42}');
  const lookalike=Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),source]).trim(),'hex');
  assert.equal(lookalike.readUInt16BE(9),10);

  // Independent legacy wire must not gain an untyped route to composite operations.
  const u16 = n => {const b = Buffer.alloc(2); b.writeUInt16BE(n); return b;};
  const u32 = n => {const b = Buffer.alloc(4); b.writeUInt32BE(n); return b;};
  const name = s => Buffer.concat([u16(Buffer.byteLength(s)),Buffer.from(s)]);
  for (const [operation,arity] of [['worker_send_value_async',2],['worker_receive_value_async',1]]) {
    fs.writeFileSync(artifact,Buffer.concat([Buffer.from('PANACKBC\0'),u16(9),u16(1),
      name('main'),Buffer.from([2,0]),u32(arity + 2),
      ...Array.from({length:arity},()=>Buffer.concat([Buffer.from([0,3]),u32(0)])),
      Buffer.from([22]),name(operation),Buffer.from([arity,20])]));
    const rejected = spawnSync('./panack-vm',['check',artifact],{encoding:'utf8'});
    assert.equal(rejected.status,1);
    assert.equal(rejected.stdout, '');
    assert.equal(rejected.stderr, 'error: unsupported bytecode version\n');
  }
  for (const invalid of [
    'pure bad(e:WorkerEndpoint[Nat]):WorkerEndpoint[Int] {e}',
    'record Box[T] {endpoint:WorkerEndpoint[T]} pure bad(e:Box[Nat]):Box[Int] {e}',
    'record Switch[A,B] {next:Option[Switch[B,A]], endpoint:WorkerEndpoint[A]} pure bad(e:Switch[Nat,Nat]):Switch[Nat,Int] {e}',
    'enum Chain[T] {End(),Next(Chain[WorkerEndpoint[T]])} pure bad(e:Chain[Nat]):Chain[Int] {e}',
    'async bad(e:WorkerEndpoint[Nat]):Result[Str,Str] {await workers.receive[Str](e)}',
    'async bad(e:WorkerEndpoint[Nat]):Result[Unit,Str] {await workers.send(e,"wrong")}',
    'async bad(e:WorkerEndpoint[Nat]):Result[Nat,Str] {await worker_receive_value_async(e)}',
    'pure bad(e:WorkerEndpoint[Nat,Str]):Bool {true}',
  ]) {
    fs.writeFileSync(source, 'import stdlib/internal/worker/typed as workers\n' + invalid + '\npure main():Bool {true}');
    const rejected = run('./panack-vm',['run',path.resolve(process.argv[2]),'--project',source],4);
    assert.ok(rejected.trim() && !/^[0-9a-f]+$/.test(rejected.trim()), rejected);
  }
  for (const invalid of [
    'pure bad(a:WorkerEndpoint[Nat],b:WorkerEndpoint[Int]):Bool {joined = if true {a} else {b}; true}',
    'pure bad(a:WorkerEndpoint[Nat],b:WorkerEndpoint[Int]):Bool {joined = [a,b]; true}',
    'record Box[T] {endpoint:WorkerEndpoint[T]} pure bad(a:Box[Nat],b:Box[Int]):Bool {joined = if true {a} else {b}; true}',
    'record Box[T] {endpoint:WorkerEndpoint[T]} pure bad(a:Box[Nat],b:Box[Int]):Bool {joined = [a,b]; true}',
  ]) {
    fs.writeFileSync(source,invalid + '\npure main():Bool {true}');
    assert.match(run('./panack-vm',['run',path.resolve(process.argv[2]),'--project',source],4),
      /typed body checking failed: .*incompatible endpoint types/);
  }
  console.log('typed worker source: byte and composite adapters, independent native await contracts, source-free execution and rejection boundaries passed');
} finally { fs.rmSync(dir, {recursive: true, force: true}); }
