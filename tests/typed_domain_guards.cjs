const assert = require('node:assert/strict');
const fs = require('node:fs'), os = require('node:os'), path = require('node:path');
const {spawnSync} = require('node:child_process');
const writer = path.resolve(process.argv[2]), harness = path.resolve(process.argv[3]);
const root = fs.mkdtempSync(path.join(os.tmpdir(), 'panack-typed-domain-guards-'));
let sequence = 0;
function run(command, args, env = process.env, status = 0) {
  const result = spawnSync(command, args, {encoding: 'utf8', timeout: 90000, env});
  assert.ifError(result.error);
  assert.equal(result.status, status, result.stdout + result.stderr);
  return result.stdout;
}
function compile(source, mode = 'answer', modules = {}) {
  const dir = path.join(root, String(sequence++)); fs.mkdirSync(dir);
  fs.writeFileSync(path.join(dir, 'main.panack'), source);
  for (const [name, text] of Object.entries(modules)) fs.writeFileSync(path.join(dir, name), text);
  const env = {...process.env, PANACKELTY_STDLIB_PATH: path.resolve('src/stdlib'), PANACKELTY_BOOTSTRAP_ROOT: dir};
  const hex = run('./panack-vm', ['run', writer, '--project', path.join(dir, 'main.panack')], env).trim();
  assert.match(hex, /^(?:[0-9a-f]{2})+$/);
  const artifact = path.join(root, 'saved.bc'), wire = Buffer.from(hex, 'hex');
  assert.equal(wire.readUInt16BE(9), 10);
  fs.writeFileSync(artifact, wire); fs.rmSync(dir, {recursive: true});
  run('./panack-vm', ['check', artifact]);
  run('./panack-vm', ['run', artifact]);
  run(harness, [artifact, mode]);
  if (process.argv[4] && mode === 'answer') {
    assert.match(run(path.resolve(process.argv[4]), ['typed-artifact', artifact]), /allocation failures: ok/);
  }
  return wire;
}
try {
  compile(`import stdlib/validation::{ValidationConstraint.MinimumCount,ValidationConstraint.NonBlank,ValidationConstraint.NoControlCharacters,ValidationCountUnit.UnicodeScalars,ValidationFacts.ControlCharacter}
record Answer {value:Nat}
type Label = Str where text => text.len()>=2 && text.len()<=8 && text.is_non_blank() && text.has_no_control_characters()
type Word = Str where text => text != ""
pure identity[T](value:T):T {value}
pure choose(value:Str):Word {if value!="" {value} else {"ok"}}
main():Answer {
  label:Label="𐐷a"
  mut visits=0
  compared=(if true {visits+=1; Label("𐐷a")} else {Label("ok")})=="𐐷a"
  count=(if true {visits+=1; Label("𐐷a")} else {Label("ok")}).len()
  words:[Word]=["first","second"]
  errors=validate[Label]("\\t")
  control=validate[Label]("𐐷\\t")
  blank=validate[Label]("　 ")
  Answer(if count==2 && compared && visits==2 && label[0]=="𐐷" && identity(label)=="𐐷a" && Word("a")<"b" &&
    choose("")=="ok" && words[1].len()==6 &&
    match errors {Ok(v)=>false,Error(e)=>e.failures.len()==3 &&
      e.failures[0].constraint==MinimumCount(UnicodeScalars(),2) &&
      e.failures[1].constraint==NonBlank() && e.failures[2].constraint==NoControlCharacters()} &&
    match control {Ok(v)=>false,Error(e)=>e.failures.len()==1 && e.failures[0].facts==ControlCharacter(1,9)} &&
    match blank {Ok(v)=>false,Error(e)=>e.failures.len()==1 && e.failures[0].constraint==NonBlank()} {1} else {9})
}`);
  compile(`import stdlib/validation::{ValidationConstraint.MaximumCount,ValidationCountUnit.MapEntries,ValidationCountUnit.SetElements}
record Answer {value:Nat}
type Items = [Nat] where items => items.len()>=1 && items.len()<=1+2
type Integers = [Int] where values => values.len()>=1 && values.len()<=3
type Table = Map[Str,Nat] where entries => entries.len()>=1 && entries.len()<=2
type Members = Set[Nat] where entries => entries.len()>=1 && entries.len()<=2
pure identity[T](value:T):T {value}
pure increment(value:Nat):Nat {value+1}
pure total(value:Nat,item:Nat):Nat {value+item}
pure mapped[T](value:T,run:PureFn[T,Nat]):Nat {run.call(value)}
pure use(items:Items):Nat {items.map(@increment).reduce(0,@total)}
pure main():Answer {
  items:Items=[1,2]
  mut sum=0
  for item in items {sum+=item}
  integers:Integers=items
  table:Table=map().put("a",1).put("b",2)
  members:Members=set().add(1).add(1).add(2)
  large=validate[Table](table.put("c",3))
  more=validate[Members](members.add(3))
  Answer(if sum==3 && integers[0]==1 && items==[1,2] && items[0]==1 && items.append(3).len()==3 && mapped(identity(items),@use)==5 &&
    table.get("b")==2 && table.len()==2 && members.len()==2 && members.has(1) &&
    match large {Ok(v)=>false,Error(e)=>e.failures.len()==1 && e.failures[0].constraint==MaximumCount(MapEntries(),2)} &&
    match more {Ok(v)=>false,Error(e)=>e.failures.len()==1 && e.failures[0].constraint==MaximumCount(SetElements(),2)} {1} else {9})
}`);
  compile(`import stdlib/validation::{ValidationLocation.Field,ValidationConstraint.FieldRelation,ValidationRelation.LessThan,ValidationRelation.LessThanOrEqual,ValidationFacts.RelationNotSatisfied}
record Answer {value:Nat}
record Triple[T] {low:T,mid:T,high:T,label:Str}
type Ordered = Triple[Nat] where value => value.low<value.mid && value.mid<=value.high
type Signed = Triple[Int] where value => value.low<value.mid && value.mid<=value.high
type Decimal = Triple[Dec] where value => value.low<value.mid && value.mid<=value.high
type Rational = Triple[Rat] where value => value.low<value.mid && value.mid<=value.high
pure keep[T](value:T):T {value}
pure main():Answer {
  original:Ordered={low:1,mid:2,high:3,label:"kept"}
  widened:Signed=original
  replacement={..original,low:0,mid:2,high:4}
  base:Triple[Nat]=keep(replacement)
  broken={..base,low:4,mid:3,high:2}
  failed=validate[Ordered](broken)
  signed=validate[Signed](Triple(-3,-2,-1,"signed"))
  decimal=validate[Decimal](Triple(0.1,0.2,0.2,"decimal"))
  rational=validate[Rational](Triple(1/3,1/2,2/3,"rational"))
  Answer(if widened.low==1 && original.low==1 && original!=base && replacement.low==0 && base.high==4 && base.label=="kept" &&
    match failed {Ok(v)=>false,Error(e)=>e.failures.len()==2 &&
      e.failures[0].locations==[Field("low"),Field("mid")] && e.failures[1].locations==[Field("mid"),Field("high")] &&
      e.failures[0].constraint==FieldRelation(LessThan()) && e.failures[1].constraint==FieldRelation(LessThanOrEqual()) &&
      e.failures[0].facts==RelationNotSatisfied()} &&
    match signed {Ok(v)=>v.low == -3,Error(e)=>false} &&
    match decimal {Ok(v)=>v.high==0.2,Error(e)=>false} &&
    match rational {Ok(v)=>v.mid==1/2,Error(e)=>false} {1} else {9})
}`);
  compile(`import stdlib/state as state
record Answer {value:Nat}
type Label = Str where text => text.len()>=1 && text.has_no_control_characters()
record Span {low:Nat,high:Nat,label:Label}
type Ordered = Span where value => value.low<value.high
type Spans = [Ordered] where values => values.len()>=1 && values.len()<=2
record Box[T] {value:T}
pure saved[T](value:T):PureFn[T] {():T=>value}
pure advance(value:Box[Spans]):Box[Spans] {values:Spans=[Ordered(Span(2,4,"next"))]; Box(values)}
main():Answer {
  original:Ordered=Span(1,3,"first")
  spans:Spans=[original]
  callback=saved(Box(spans))
  cell=state.create(callback.call())
  alias=cell
  snapshot=state.read(cell)
  changed=state.update(alias,@advance)
  rejected=validate[Ordered](Span(9,2,"bad"))
  Answer(if snapshot.value[0].low==1 && changed.value[0].low==2 && state.read(cell).value[0].label=="next" &&
    match rejected {Ok(v)=>false,Error(e)=>original.low==1 && e.failures.len()==1} {1} else {9})
}`);
  compile(`import project/library as library
record Answer {value:Nat}
pure main():Answer {value:library.Label="ok"; Answer(if library.size(value)==2 {1} else {9})}`,
    'answer',{'library.panack':'pub type Label = Str where text => text.len()>=1\npub pure size(value:Label):Nat {value.len()}'});
  compile(`import stdlib/state as state
record Answer {value:Nat}
record Holder[T] {cell:State[Nat],low:Nat,high:Nat,count:T}
type Guarded = Holder[Nat] where value => value.low<value.high
pure widen(value:Holder[Nat]):Holder[Int] {value}
pure increment(value:Nat):Nat {value+1}
main():Answer {
  cell=state.create(2)
  guarded:Guarded=Holder(cell,1,3,4)
  base:Holder[Nat]=guarded
  wide=widen(base)
  joined=if true {base} else {wide}
  values=[base,wide]
  updated=state.update(joined.cell,@increment)
  Answer(if updated==3 && values[0].cell==cell && state.read(cell)==3 && wide.count==4 {1} else {9})
}`);
  compile(`import stdlib/state/async as state
record Box[T] {value:T}
type Items = [Nat] where values => values.len()>=1 && values.len()<=2
pure grow(value:Items):Items {[value[0],7]}
async entry():Box[Nat] {
  items:Items=[5]
  cell=await state.create(items)
  updated=await state.update(cell,@grow)
  Box(updated[1])
}
pure main():Bool {true}`, 'async-generic');
  compile(`import stdlib/internal/worker/typed as workers
type Label = Str where text => text.len()>=1 && text.has_no_control_characters()
record Span {low:Nat,high:Nat,label:Label}
type Ordered = Span where value => value.low<value.high
type Spans = [Ordered] where values => values.len()>=1 && values.len()<=2
record Batch {items:Spans,optional:Option[Ordered]}
record Endpoints[T] {one:WorkerEndpoint[T],many:[WorkerEndpoint[T]],optional:Option[WorkerEndpoint[T]]}
pure payload():Batch {first:Ordered=Span(1,3,"first"); values:Spans=[first]; Batch(values,Some(first))}
pure wrap(endpoint:WorkerEndpoint[Batch]):Endpoints[Batch] {Endpoints(endpoint,[endpoint],Some(endpoint))}
async produce(endpoint:WorkerEndpoint[Batch],data:Batch):Result[Unit,Str] {await workers.send(endpoint,data)}
async consume(endpoint:WorkerEndpoint[Batch]):Bool {
  match await workers.receive(endpoint) {
    Ok(data)=>data.items[0].low==1 && data.items[0].label=="first" &&
      match data.optional {Some(value)=>value.high==3,None()=>false},
    Error(problem)=>false
  }
}
pure main():Bool {true}`, 'worker-composite');
  compile(`record Answer {value:Nat}
record Node {low:Nat,high:Nat,next:Option[Ordered]}
type Ordered = Node where value=>value.low<value.high
pure main():Answer {
  leaf:Ordered=Node(1,2,None())
  head:Ordered=Node(2,3,Some(leaf))
  Answer(if head.low==2 && match head.next {Some(value)=>value.low==1,None()=>false} {1} else {9})
}`);
  compile(`record Answer {value:Nat}
type Name = Str where value=>value.len()>=1
type Names = Map[Name,Name] where values=>values.len()>=1
record Pair[A,B] {first:A,second:B}
pure main():Answer {
  name:Name="ok"
  names:Names=map().put(name,name)
  shared=Pair(names,names)
  nested=Pair([names],names)
  Answer(if shared.first.get(name)==name && shared.second.len()==1 && nested.first[0].len()==1 {1} else {9})
}`);
  for (const [source,diagnostic] of [
    ['type Cycle = [Cycle] where values=>values.len()>=0; pure main():Bool {true}', /typed type depth limit/],
    ['type Word = Str where text=>text!=""; pure bad(value:Str):Word {value} pure main():Bool {true}', /requires .*Word/],
    ['type Word = Str where text=>text!=""; pure bad(value:Str):Word {if value!="" {value} else {""}} pure main():Bool {true}', /requires .*Word/],
    ['type Word = Str where text=>text!=""; pure bad():[Word] {["ok",""]} pure main():Bool {true}', /requires .*Word/],
    ['type Items = [Nat] where values=>values.len()>=1; pure bad():Items {[]} pure main():Bool {true}', /requires .*Items/],
    ['record Pair {low:Nat,high:Nat} type Ordered = Pair where value=>value.low<value.high; pure bad(value:Ordered):Ordered {{..value,low:9,high:2}} pure main():Bool {true}', /record update/],
    ['record Triple {low:Nat,mid:Nat,high:Nat} type Ordered = Triple where value=>value.low<value.mid && value.mid<=value.high; pure bad(value:Ordered):Ordered {{..value,low:0,high:4}} pure main():Bool {true}', /record update/],
    ['record Pair {low:Nat,high:Int} type Ordered = Pair where value=>value.low<value.high; pure main():Bool {true}', /matching numeric types|same underlying ordered numeric type/],
    ['record Holder[T] {cell:State[T],low:Nat,high:Nat} type Guarded = Holder[Nat] where value=>value.low<value.high; pure bad(value:Guarded):Holder[Int] {value} pure main():Bool {true}', /requires .*Holder|unsupported typed checked function: bad|typed State payload types are invariant/],
    ['record Holder[T] {cell:State[T],low:Nat,high:Nat} type Guarded = Holder[Nat] where value=>value.low<value.high; pure bad(value:Guarded):Bool {base:Holder[Nat]=value; wider:Holder[Int]=base; true} pure main():Bool {true}', /typed State payload types are invariant/],
  ]) {
    const input=path.join(root,'invalid.panack');fs.writeFileSync(input,source);
    assert.match(run('./panack-vm',['run',writer,input],process.env,4),diagnostic);
  }
  for (const [definition,body] of [
    ['type Word = Str where text=>text!=""','Word("ok")'],
    ['type Items = [Nat] where values=>values.len()>=1','Items([1])'],
    ['record Pair {low:Nat,high:Nat} type Ordered = Pair where value=>value.low<value.high','Ordered(Pair(1,2))'],
  ]) {
    const input=path.join(root,'parity.panack');fs.writeFileSync(input,definition+'; pure main():Bool {value='+body+'; true}');
    const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:root};
    assert.equal(run('./panack-vm',['run',writer,'--ordinary-check',input],env),
      'ordinary:\nmain: checked\nexplained:\nmain: checked\n');
    assert.match(run('./panack-vm',['run',writer,'--project',input],env).trim(),/^(?:[0-9a-f]{2})+$/);
  }
  {
    const input=path.join(root,'parity.panack');
    fs.writeFileSync(input,'type Word = Str where text=>text!=""; pure main():Bool {value:Word="ok"; value=="ok"}');
    const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:root};
    assert.equal(run('./panack-vm',['run',writer,'--ordinary-check',input],env),
      'ordinary:\nmain: deferred\nexplained:\nmain: deferred\n');
    assert.match(run('./panack-vm',['run',writer,'--project',input],env).trim(),/^(?:[0-9a-f]{2})+$/);
  }
  {
    const input=path.join(root,'parity.panack');
    fs.writeFileSync(input,'type Items = [Nat] where values=>values.len()>=1; pure main():Nat {items:Items=[1]; mut sum=0; for item in items {sum+=item}; sum}');
    const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:root};
    assert.equal(run('./panack-vm',['run',writer,'--ordinary-check',input],env),
      'ordinary:\nmain: deferred\nexplained:\nmain: deferred\n');
    assert.match(run('./panack-vm',['run',writer,'--project',input],env).trim(),/^(?:[0-9a-f]{2})+$/);
  }
  for (const outer of [false,true]) {
    for (const depth of [32,33]) {
      const arrays=depth-2-(outer?1:0), base='['.repeat(arrays)+'Nat'+']'.repeat(arrays);
      const source='record Answer {value:Nat} type Deep = '+base+' where values=>values.len()>=0; '+
        (outer?'record Envelope {values:[Deep]} ':'')+'pure main():Answer {Answer(1)}';
      const parity=path.join(root,'depth-parity.panack');fs.writeFileSync(parity,source);
      const env={...process.env,PANACKELTY_STDLIB_PATH:path.resolve('src/stdlib'),PANACKELTY_BOOTSTRAP_ROOT:root};
      assert.equal(run('./panack-vm',['run',writer,'--ordinary-check',parity],env),
        'ordinary:\nmain: checked\nexplained:\nmain: checked\n');
      if (depth===32) compile(source);
      else {
        const input=path.join(root,'depth.panack');fs.writeFileSync(input,source);
        assert.equal(run('./panack-vm',['run',writer,input],process.env,4),'typed type depth limit\n');
      }
    }
  }
  console.log('typed domain guards: Unicode, collections, record relations, nested State and worker values passed');
} finally {fs.rmSync(root,{recursive:true,force:true});}
