const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer = path.resolve(process.argv[2]);
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-convert-'));
const source = `record Box[T] { value: T }
record Phantom[T] { name: Str }
record Aliases { original: Box[Box[Nat]], converted: Box[Box[Int]], phantom: Phantom[Nat], widened: Phantom[Int] }
pure tail(value: Box[Box[Nat]]): Box[Box[Int]] { value }
pure explicit(value: Box[Box[Nat]]): Box[Box[Int]] { return value }
pure take(value: Box[Box[Int]]): Box[Box[Int]] { value }
pure main(): Aliases {
  original = Box(Box(1))
  converted: Box[Box[Int]] = original
  phantom: Phantom[Nat] = {name:"x"}
  widened: Phantom[Int] = phantom
  Aliases(original, converted, phantom, widened)
}
`;
function run(command, args, status = 0) {
  const r = spawnSync(command, args, {encoding:'utf8', timeout:90000});
  assert.ifError(r.error); assert.equal(r.status, status, r.stderr + r.stdout); return r.stdout;
}
function conversion_vectors(bytes, artifact) {
  let cursor = 13;
  const sections = [];
  for (let i=0;i<3;i++) { const length=bytes.readUInt32BE(cursor); cursor+=4; sections.push(cursor); cursor+=length; }
  let table=sections[0]+20;
  for (let i=0;i<bytes.readUInt32BE(sections[0]);i++) {
    table++;
    for (let n=0;n<4;n++) table+=2+bytes.readUInt16BE(table);
    table+=12;
  }
  let parameter;
  for (let i=0;i<bytes.readUInt32BE(sections[0]+4);i++) if (bytes[table+i*17]===2) { parameter=i; break; }
  assert.notEqual(parameter,undefined);
  const conversions=[]; let lastCount;
  function name() { const n=bytes.readUInt16BE(cursor); cursor+=2; const s=bytes.toString('utf8',cursor,cursor+n); cursor+=n; return s; }
  for (let f=0;f<bytes.readUInt16BE(11);f++) {
    const functionName=name(); cursor++; const arity=bytes[cursor++];
    for (let p=0;p<arity;p++) name();
    lastCount=cursor; const count=bytes.readUInt32BE(cursor); cursor+=4;
    for (let i=0;i<count;i++) {
      const at=cursor, opcode=bytes[cursor++];
      if (opcode===0) {
        const tag=bytes[cursor++];
        if (tag===0) cursor+=2+bytes.readUInt16BE(cursor);
        else if (tag===3) cursor+=4+bytes.readUInt32BE(cursor);
        else assert.fail(`unexpected constant ${tag}`);
      } else if ([1,2,13].includes(opcode)) name();
      else if (opcode===17) {name();cursor++;}
      else if (opcode===24) cursor+=6;
      else if (opcode===26) { conversions.push({at,functionName}); cursor+=8; }
      else assert.ok([3,20].includes(opcode));
    }
  }
  assert.equal(cursor,bytes.length);
  const site=conversions.find(c=>c.functionName==='main').at;
  const from=bytes.readUInt32BE(site+1), to=bytes.readUInt32BE(site+5);
  function reject(changed, diagnostic) {
    fs.writeFileSync(artifact,changed);
    const r=spawnSync('./panack-vm',['run',artifact],{encoding:'utf8',timeout:90000});
    assert.ifError(r.error); assert.equal(r.status,1,r.stderr+r.stdout); assert.match(r.stderr+r.stdout,diagnostic);
  }
  for (const offset of [1,5]) for (const type of [0xffffffff,parameter]) {
    const changed=Buffer.from(bytes); changed.writeUInt32BE(type,site+offset);
    reject(changed,/unsupported typed execution profile/);
  }
  const reverse=Buffer.from(bytes); reverse.writeUInt32BE(to,site+1);reverse.writeUInt32BE(from,site+5);
  reject(reverse,/unsupported typed execution profile/);
  const wrongSource=Buffer.from(bytes);wrongSource.writeUInt32BE(to,site+1);
  reject(wrongSource,/invalid typed conversion/);
  const unreachable=Buffer.concat([bytes,Buffer.from([26,0,0,0,0,0,0,0,5])]);
  unreachable.writeUInt32BE(bytes.readUInt32BE(lastCount)+1,lastCount);
  reject(unreachable,/unsupported typed execution profile/);
  const legacy=Buffer.concat([Buffer.from('PANACKBC\0'),Buffer.from([0,9,0,1,0,4]),Buffer.from('main'),
    Buffer.from([0,0,0,0,0,1,26,0,0,0,0,0,0,0,1])]);
  reject(legacy,/unsupported bytecode version/);
}
try {
  const input = path.join(dir,'source.panack'), artifact = path.join(dir,'saved.bc');
  for (const replacement of ['converted', 'tail(original)', 'explicit(original)', 'take(original)', 'original']) {
    fs.writeFileSync(input, source.replace('Aliases(original, converted, phantom, widened)', `Aliases(original, ${replacement}, phantom, widened)`));
    const hex = run('./panack-vm',['run',writer,input]).trim(); assert.match(hex,/^(?:[0-9a-f]{2})+$/);
    const bytes = Buffer.from(hex,'hex'); fs.writeFileSync(artifact,bytes); fs.unlinkSync(input);
    run('./panack-vm',['run',artifact]);
    assert.match(run(path.resolve(process.argv[3]),[artifact,'conversions']),/typed conversions:/);
    if (process.argv[4]) assert.match(run(path.resolve(process.argv[4]),['typed-artifact',artifact]),/allocation failures: ok/);
    if (replacement==='converted') conversion_vectors(bytes,artifact);
  }
  for (const bad of [source.replace('widened: Phantom[Int]', 'widened: Phantom[Str]'),
    source.replace('original = Box(Box(1))','original: Box[Box[Int]] = {value:{value:1}}')]) {
    fs.writeFileSync(input,bad); assert.match(run('./panack-vm',['run',writer,input],4),/typed/);
  }
  fs.writeFileSync(input, 'record Pair[A,B] { first:A, second:B }\npure widen[T](x:Pair[Nat,T]):Pair[Int,T] { x }\npure main():Pair[Int,Str] { widen(Pair(1,"x")) }');
  fs.writeFileSync(artifact,Buffer.from(run('./panack-vm',['run',writer,input]).trim(),'hex'));
  fs.unlinkSync(input); run('./panack-vm',['run',artifact]);
  console.log('typed conversions: local, argument, field and return source boundaries passed');
} finally { fs.rmSync(dir,{recursive:true,force:true}); }
