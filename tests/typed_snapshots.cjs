const assert=require('node:assert/strict');
const fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {spawnSync}=require('node:child_process');
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'panack-snapshot-'));
function run(cmd,args){const r=spawnSync(cmd,args,{encoding:'utf8',timeout:90000,env:{...process.env,PANACKELTY_BOOTSTRAP_ROOT:dir,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib')}});assert.ifError(r.error);assert.equal(r.status,0,r.stdout+r.stderr);return r.stdout;}
try {
  const input=path.join(dir,'main.panack'),artifact=path.join(dir,'saved.bc');
  const cases=[
    'record Marker[T] {text:Str} record Envelope {marker:Marker[Fn[Nat,Nat]]} pure main():Envelope {marker:Marker[Fn[Nat,Nat]]={text:"phantom"}; Envelope(marker)}',
    'record Spiral[T] {children:[Spiral[[T]]]} record Envelope {chain:Spiral[Fn[Nat,Nat]]} pure main():Envelope {chain:Spiral[Fn[Nat,Nat]]={children:[]}; Envelope(chain)}',
    'record Box[T] {value:T} record Envelope {values:[Box[Str]], result:Result[Box[Unit],Str]} pure main():Envelope {box=Box("text"); Envelope([box,box],Ok(Box(())))}',
    'record Envelope {table:Map[Nat,Option[Str]], keys:Set[Nat]} pure main():Envelope {Envelope(map().put(1,Some("one")).put(2,None()),set().add(1).add(2))}',
    'record Envelope {path:Path, duration:Duration, raw:Bytes} pure main():Envelope {p=paths.from_native(buffers.empty().push(255)).value_or(paths.current()); Envelope(p,time.nanoseconds(42),buffers.empty().push(0).push(255))}'
  ];
  for(const source of cases){
    fs.writeFileSync(input,'import stdlib/path as paths\nimport stdlib/time as time\nimport stdlib/bytes as buffers\n'+source+' pure snapshot_forward[T](value:T):T {value} pure phantom_handler[T,U](value:T):T {snapshot_forward(value)} pure handler(value:Envelope):Envelope {snapshot_forward(value)} pure wrong_handler(value:Str):Str {value} pure array_nat(value:[Nat]):[Nat] {value} pure array_str(value:[Str]):[Str] {value}');
    const wire=Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),'--project',input]).trim(),'hex');
    fs.writeFileSync(artifact,wire);fs.unlinkSync(input);
    run(path.resolve(process.argv[3]),[artifact,'snapshot']);
    run(path.resolve(process.argv[3]),[artifact,'queued-snapshot']);
    run(path.resolve(process.argv[3]),[artifact,'worker-snapshot']);
    run(path.resolve(process.argv[3]),[artifact,'worker-generic-snapshot']);
    if(process.argv[4]) {
      const evidence=run(path.resolve(process.argv[4]),['typed-worker-artifact',artifact]);
      assert.match(evidence,/typed handler allocation failures: [1-9][0-9]* checked/);
      console.log(evidence.trim());
    }
  }
  console.log('typed snapshots, queues and handlers: saved values, schema admission and escaped lifetime passed');
} finally {fs.rmSync(dir,{recursive:true,force:true});}
