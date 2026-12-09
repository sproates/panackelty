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
async produce(endpoint:WorkerEndpoint, data:Bytes):Result[Unit,Str] {
  wider = widen(Envelope(endpoint,1))
  wrapped = wrap(wider.endpoint)
  await workers.send(unwrap(wrapped), data)
}
async receive(endpoint:WorkerEndpoint):Result[Bytes,Str] {
  await workers.receive(endpoint)
}
async consume(endpoint:WorkerEndpoint):Bool {
  match await receive(endpoint) {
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
  fs.writeFileSync(source, 'async identity[T](value:T):T {value} async caller():Nat {await identity(1)} pure main():Nat {1}');
  assert.match(run('./panack-vm', ['run', path.resolve(process.argv[2]), source], 4), /typed generic await is not supported yet/);
  console.log('typed worker source: source-free async adapters and rejection boundaries passed');
} finally { fs.rmSync(dir, {recursive: true, force: true}); }
