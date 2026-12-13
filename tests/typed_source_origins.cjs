const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const probe = path.resolve(process.argv[2]);
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-origins-'));
function run(args, env) {
  const result = spawnSync('./panack-vm', args, {encoding:'utf8', timeout:90000, env, maxBuffer:16*1024*1024});
  assert.ifError(result.error);
  assert.equal(result.status, 0, result.stdout + result.stderr);
  return result.stdout;
}
try {
  const source = `import "helper.panack" as helper
import stdlib/console/async as console
record Box[T] { value:T }
pure identity[T](value:T):T { value }
pure closure(saved:Nat):PureFn[Nat,Nat] { (value:Nat):Nat => saved + value }
pure choose(value:Option[Nat]):Nat {
  match value { Some(item) => item + 3, None() => 9 }
}
pure first(value:Option[Nat]):Nat { while Some(item) <- value { return item }; 8 }
async fetch(value:Nat):Nat { value + 1 }
async main():Unit {
  label = "été 🚀"
  mut total:Nat = 0
  for item in [1,2,3] { if item == 2 { continue }; total += item }
  while total < 6 { total += 1; if total == 5 { break } }
  wide:Box[Int] = identity(Box(7))
  callback = closure(2)
  mapped = [1,2].map((value:Nat):Nat => value + 1)
  fetched = await fetch(first(Some(mapped[0])))
  answer = if total == 5 { callback(choose(Some(helper.number()))) + wide.value + fetched } else { 99 }
  written = await console.write_line("\${answer}"); ()
}
`;
  const files = {'main.panack': source, 'helper.panack':'pub pure number():Nat { 11 }\n'};
  for (const [name,text] of Object.entries(files)) fs.writeFileSync(path.join(root,name), text);
  const env = {...process.env, PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'), PANACKELTY_BOOTSTRAP_ROOT:root,
    PANACKELTY_VM_PATH:path.resolve('panack-vm')};
  const rows = run(['run',probe,path.join(root,'main.panack')],env).trimEnd().split('\n');
  const hex = rows.shift(); assert.match(hex,/^(?:[0-9a-f]{2})+$/);
  const artifact = path.join(root,'program.bc'); fs.writeFileSync(artifact,Buffer.from(hex,'hex'));
  assert.equal(run(['run',artifact],env),'26\n');
  const listing = run(['disasm',artifact],env).trimEnd().split('\n');
  // Imported and generated names must sort with the entry module's names.
  const emitted = listing.filter(row => row.startsWith('FUNCTION|')).map(row => JSON.parse(row.split('|')[1]));
  assert.deepEqual(emitted, [...new Set(emitted)].sort(), 'unique functions in emitted name order');
  const stdinListing = spawnSync('./panack-vm',['disasm','-'],{input:fs.readFileSync(artifact),encoding:'utf8',timeout:30000});
  assert.ifError(stdinListing.error);
  assert.equal(stdinListing.status,0,stdinListing.stderr);
  assert.deepEqual(stdinListing.stdout.trimEnd().split('\n'),listing);
  for (const input of [Buffer.alloc(0),Buffer.from('invalid artifact'),Buffer.alloc(16*1024*1024+1)]) {
    const rejected = spawnSync('./panack-vm',['disasm','-'],{input,encoding:'utf8',timeout:30000});
    assert.ifError(rejected.error);
    assert.notEqual(rejected.status,0);
    assert.equal(rejected.stdout,'');
  }
  const instructions = new Map(); let name;
  for (const row of listing) {
    if (row.startsWith('FUNCTION|')) { name = JSON.parse(row.split('|')[1]); instructions.set(name,[]); }
    else if (/^\d+\|/.test(row)) instructions.get(name).push(row);
  }
  const origins = new Map(); let expected = 0;
  for (const row of rows) {
    const fields = row.split('|');
    if (fields[0] === 'FUNCTION') {
      name = fields[1]; expected = Number(fields[2]); origins.set(name,[]);
      assert.equal(expected,instructions.get(name).length,`PC coverage for ${name}`);
    } else {
      assert.equal(fields[0],'ORIGIN');
      const [,pc,file,start,end,reason] = fields;
      assert.equal(Number(pc),origins.get(name).length);
      const text = [...fs.readFileSync(file,'utf8')];
      assert.ok(Number(start) >= 0 && Number(end) >= Number(start) && Number(end) <= text.length);
      origins.get(name).push({pc:Number(pc),text:text.slice(Number(start),Number(end)).join(''),reason});
    }
  }
  assert.deepEqual([...origins.keys()],[...instructions.keys()]);
  for (const [functionName,entries] of origins) assert.equal(entries.length,instructions.get(functionName).length);
  for (const [fragment, pattern] of [
    ['11', /\|CONST\|Nat:11$/], ['"été 🚀"', /\|CONST\|Str:"été 🚀"$/],
    ['item + 3', /\|BINARY\|operator=[+]$/], ['saved + value', /\|BINARY\|operator=[+]$/],
    ['break', /\|JUMP\|target=/], ['continue', /\|JUMP\|target=/]
  ]) {
    const matching = [];
    for (const [functionName,entries] of origins) for (const entry of entries) {
      if (entry.text === fragment) matching.push(instructions.get(functionName)[entry.pc]);
    }
    // One construct can also own synthetic STORE/POP/epilogue instructions.
    assert.ok(matching.some(opcode => pattern.test(opcode)),`opcode attribution: ${fragment}`);
  }
  const all = [...origins.values()].flat();

  for (const fragment of ['11','item + 3','saved + value','continue','break','return item','value + 1','"été 🚀"']) {
    assert.ok(all.some(entry => entry.text === fragment),`nearest origin: ${fragment}`);
  }
  assert.ok(all.some(entry => entry.reason === 'typed function epilogue'));
  assert.ok([...instructions.values()].flat().some(row=>row.includes('|TYPED_CONVERT|')));
  for (const name of Object.keys(files)) fs.unlinkSync(path.join(root,name));
  assert.equal(run(['run',artifact],env),'26\n');
  console.log('typed origins: byte parity, every PC, nearest spans, modules, generics, closures, branches, loops, conversion and source-free execution passed');
} finally { fs.rmSync(root,{recursive:true,force:true}); }
