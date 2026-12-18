const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-map-set-'));
function run(command,args,status=0) {
  const r=spawnSync(command,args,{encoding:'utf8',timeout:90000});
  assert.ifError(r.error); assert.equal(r.status,status,r.stderr+r.stdout); return r.stdout;
}
const source=`record Box[T] { value:T }
record Report {
  original:Map[Box[Nat],Box[Nat]], widened:Map[Box[Int],Box[Int]],
  replaced:Map[Box[Int],Box[Int]], original_set:Set[Box[Nat]], widened_set:Set[Box[Int]],
  child:Box[Int], found:Bool, missing:Bool
}
pure pass[T](value:T):T { value }
pure main():Report {
  empty:Map[Box[Nat],Box[Nat]] = map()
  original = empty.put(Box(1),Box(2))
  widened:Map[Box[Int],Box[Int]] = pass(original)
  replaced = widened.put(Box(1),Box(3))
  no_items:Set[Box[Nat]] = set()
  original_set = no_items.add(Box(1))
  widened_set:Set[Box[Int]] = pass(original_set)
  retained = widened_set.add(Box(1))
  Report(original,widened,replaced,original_set,retained,replaced.get(Box(1)),retained.has(Box(1)),replaced.has(Box(9)))
}`;
try {
  const input=path.join(dir,'input.panack'), artifact=path.join(dir,'saved.bc');
  fs.writeFileSync(input,source);
  const bytes=Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),input]).trim(),'hex');
  fs.writeFileSync(artifact,bytes); fs.unlinkSync(input);
  run('./panack-vm',['run',artifact]);
  assert.match(run(path.resolve(process.argv[3]),[artifact,'map-set']),/typed map\/set:/);
  if (process.argv[4]) assert.match(run(path.resolve(process.argv[4]),['typed-artifact',artifact]),/allocation failures: ok/);
  // Walk the public wire encoding independently of the compiler to verify that
  // source checking is not the only gate on native calls and returned values.
  let cursor=13;
  for (let i=0;i<3;i++) { const size=bytes.readUInt32BE(cursor); cursor+=4+size; }
  const calls=[];
  function name() {
    const length=bytes.readUInt16BE(cursor); cursor+=2;
    const at=cursor, text=bytes.toString('utf8',cursor,cursor+length); cursor+=length;
    return {at,text};
  }
  for (let f=0;f<bytes.readUInt16BE(11);f++) {
    name(); cursor++; const arity=bytes[cursor++];
    for (let i=0;i<arity;i++) name();
    const count=bytes.readUInt32BE(cursor); cursor+=4;
    for (let i=0;i<count;i++) {
      const opcode=bytes[cursor++];
      if (opcode===0) {
        const tag=bytes[cursor++];
        if (tag===0) cursor+=2+bytes.readUInt16BE(cursor);
        else if (tag===3) cursor+=4+bytes.readUInt32BE(cursor);
        else assert.fail(`unexpected literal ${tag}`);
      } else if ([1,2,13].includes(opcode)) name();
      else if (opcode===17 || opcode===25) {
        const entry=name(); calls.push({...entry,arity:cursor}); cursor++;
        if (opcode===25) { const hidden=bytes[cursor++]; cursor+=hidden*4; }
      } else if (opcode===24) cursor+=6;
      else if (opcode===26) cursor+=8;
      else assert.ok([3,20].includes(opcode));
    }
  }
  assert.equal(cursor,bytes.length);
  function rejected(edit,diagnostic) {
    const changed=Buffer.from(bytes); edit(changed); fs.writeFileSync(artifact,changed);
    const r=spawnSync('./panack-vm',['run',artifact],{encoding:'utf8',timeout:90000});
    assert.ifError(r.error); assert.equal(r.status,1); assert.match(r.stdout+r.stderr,diagnostic);
  }
  const get=calls.find(c=>c.text==='map_get'), put=calls.find(c=>c.text==='map_put'), empty=calls.find(c=>c.text==='map');
  assert.ok(get && put && empty);
  rejected(b=>b.write('reverse',get.at),/call arity mismatch/);
  rejected(b=>b[put.arity]=2,/call arity mismatch/);
  rejected(b=>b.write('map_has',get.at),/typed record/);
  rejected(b=>b.write('set',empty.at),/map_put requires Map/);
  const has=calls.find(c=>c.text==='map_has'); assert.ok(has);
  rejected(b=>b.write('map_get',has.at),/map key was not found/);
  for (const bad of [source.replace('Box(3)','"wrong"')]) {
    fs.writeFileSync(input,bad);
    assert.match(run('./panack-vm',['run',path.resolve(process.argv[2]),input],4),/typed/);
  }
  // Checked printing now accepts a map value; assert the saved artifact's output.
  fs.writeFileSync(input,'main():Nat { values:Map[Nat,Nat]=map(); print(values.put(1,2)); 1 }');
  fs.writeFileSync(artifact,Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),input]).trim(),'hex'));
  fs.unlinkSync(input);
  assert.equal(run('./panack-vm',['run',artifact]),'{1: 2}\n');
  // Local calls and references must stay distinct from native method dispatch.
  fs.writeFileSync(input, `pure map_get(a:Nat,b:Nat):Nat { a }
pure map_has(a:Map[Nat,Nat],b:Nat):Bool { false }
main():Void {
  empty:Map[Nat,Nat]=map()
  values=empty.put(1,2)
  get=@map_get
  print(get(7,8))
  print(map_has(values,1))
  print(values.has(1))
}`);
  fs.writeFileSync(artifact,Buffer.from(run('./panack-vm',['run',path.resolve(process.argv[2]),input]).trim(),'hex'));
  fs.unlinkSync(input);
  assert.equal(run('./panack-vm',['run',artifact]),'7\nfalse\ntrue\n');
  console.log('typed map/set: saved construction, widening, insertion, replacement and lookup passed');
} finally { fs.rmSync(dir,{recursive:true,force:true}); }
