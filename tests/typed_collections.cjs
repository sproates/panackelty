const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer = path.resolve(process.argv[2]);
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-collections-'));
function run(command, args, status = 0) {
  const r = spawnSync(command,args,{encoding:'utf8',timeout:90000});
  assert.ifError(r.error); assert.equal(r.status,status,r.stderr+r.stdout); return r.stdout;
}
const source = `record Box[T] { value:T }
record Aliases { original:[Box[Nat]], converted:[Box[Int]], child:Box[Int] }
pure pass[T](values:[T]):[T] { values }
pure widen(values:[Box[Nat]]):[Box[Int]] { values }
pure first(values:[Box[Int]]):Box[Int] { values[0] }
pure main():Aliases {
  original = [Box(1),Box(2)]
  converted:[Box[Int]] = pass(original)
  Aliases(original,converted,first(converted))
}`;
try {
  const input=path.join(dir,'input.panack'), artifact=path.join(dir,'saved.bc');
  for (const expression of ['pass(original)','widen(original)','[original[0],original[1]]','widen([original[0]]).append(original[1])','widen([original[0]]).concat([original[1]])','[original[0]].concat(widen([original[1]]))']) {
    fs.writeFileSync(input,source.replace('= pass(original)',`= ${expression}`));
    const bytes=Buffer.from(run('./panack-vm',['run',writer,input]).trim(),'hex');
    assert.equal(bytes.readUInt16BE(9),10); fs.writeFileSync(artifact,bytes); fs.unlinkSync(input);
    run('./panack-vm',['run',artifact]);
    assert.match(run(path.resolve(process.argv[3]),[artifact,'arrays']),/typed arrays:/);
    if (process.argv[4]) assert.match(run(path.resolve(process.argv[4]),['typed-artifact',artifact]),/allocation failures: ok/);
  }
  for (const program of [
    'pure main():[[Nat]] { [[],[1,2]] }',
    'record Box[T] { value:T }\npure main():[Box[Int]] { [] }',
    'record Box[T] { value:T }\npure main():[[Box[Int]]] { values=[[Box(1)]]; values }',
    'pure main():Str { "abc"[1] }'
  ]) {
    fs.writeFileSync(input,program);
    fs.writeFileSync(artifact,Buffer.from(run('./panack-vm',['run',writer,input]).trim(),'hex'));
    fs.unlinkSync(input); run('./panack-vm',['run',artifact]);
  }
  for (const program of [
    'record Box[T] { value:T }\npure narrow(values:[Box[Int]]):[Box[Nat]] { values }\npure main():Nat { 1 }',
    'pure main():[Nat] { [1,"x"] }'
  ]) {
    fs.writeFileSync(input,program); assert.match(run('./panack-vm',['run',writer,input],4),/typed/);
  }
  console.log('typed collections: source arrays, generic passage, widening, indexing and rejection passed');
} finally { fs.rmSync(dir,{recursive:true,force:true}); }
