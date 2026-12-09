const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-worker-source-'));
function run(command, args, status = 0) {
  const result = spawnSync(command, args, {encoding: 'utf8', timeout: 90000, env: {...process.env, PANACKELTY_STDLIB_PATH: path.resolve('src/stdlib'), PANACKELTY_BOOTSTRAP_ROOT: dir}});
  assert.ifError(result.error); assert.equal(result.status, status, result.stdout + result.stderr);
  return result.stdout;
}
try {
  const source = path.join(dir, 'main.panack'), artifact = path.join(dir, 'saved.bc');
  fs.writeFileSync(source, `import stdlib/internal/worker/async as workers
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
`);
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
  console.log('typed worker source: source-free async adapters and rejection boundaries passed');
} finally { fs.rmSync(dir, {recursive: true, force: true}); }
