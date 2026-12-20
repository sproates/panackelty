# Choosing the HTML document representation

<!-- reconciliation-note:start -->
> **Historical design/evidence, preserved 20 December 2026 from PR #790 at
> `7daba5eef0f976699e53cdc9c4b6c23929de0c11`.** The original checkpoint below is retained, including
> proposed APIs, old measurements and unfinished-work statements. It is not the
> current public contract, a new execution result or an active implementation plan.
> See the [reconciliation and decision map](alpha17-planning-reconciliation.md),
> [accepted first version](html-functional-completion.md#first-version-acceptance),
> [HTML reference](../../reference/html.md), [crawl reference](../../reference/crawl.md)
> and [current conformance evidence](html-supported-conformance.md).
<!-- reconciliation-note:end -->


14 December 2026, RM#191 / GI#789. This continues the
[representation probe](html-representation-probe.md) and addresses the request
to compare alternatives before selecting supporting language work.

**Recommendation:** retain an immutable indexed arena internally, and pursue
module-private construction and representation for its eventual public value
types. Do not select closure wrappers merely to hide fields. Start tokenizer and
diagnostic implementation with internal data types; resolving public record
visibility gates the exported `Document`/`Element` API, not tokenisation itself.
This is a design recommendation, not approval of new syntax or a compiler change.

## Requirements that drive the choice

The public API should return handles that retain their tree, support ordinary
value semantics and do not expose caller-editable node indices. It should preserve
the native data transport contract where the represented data is eligible, rather
than introducing callbacks into every document. Methods should remain ordinary
owned methods, such as `element.text()`, without requiring users to call stored
functions directly. Framework-issued authority remains a separate concern:
document encapsulation must not be treated as a substitute for crawl invocation
and endpoint checks.

| Option | What works now | Cost or unmet requirement | Disposition |
| --- | --- | --- | --- |
| Validated public data records | Existing source and saved-v10 records, defaults, updates and equality work. Bounds can be checked explicitly. | Callers can construct and update every field. Safe admission must validate the full arena's indices, relationships, cycles, budgets and invariants; validating once doesn't certify later public copies. Returning a separate opaque validated value returns us to the visibility question. | Viable if the product deliberately adopts a public tree-data API. Don't silently substitute it for the proposed library-owned handles. |
| Closure-backed interface | Pure closures retain captured data and can supply reads after the factory returns. | Exported wrapper records remain constructible. Equality depends on function target/captures, not only observable document data. Callable-containing values are outside the worker snapshot whitelist. A full navigation interface also needs more callbacks and a measured ownership/allocation design. | Useful for behaviour injection, not the recommended document representation. |
| Public value type with module-private representation | Existing owned methods and immutable record values provide most of the desired calling and storage model. | Construction/field visibility and public reachability need an explicit language contract and implementation. It must close indirect construction routes without changing existing public records. | Preferred direction for the public HTML API; scoped design remains required. |

The public-data option is not inherently unsafe. A well-designed checked API can
accept arbitrary data. It is a different usability and validation contract, and
this small comparison has not implemented a complete arena validator. Similarly,
the closure probe establishes concrete behaviour of one wrapper; it does not
prove that every possible closure-based API is infeasible.

## Closure comparison evidence

Executed against the same development revision and tool hashes as the
[first probe](html-representation-probe.md#evidence-and-remaining-work):
`789aeb4877d81228f2fea69139c5ea16169247b9`. Source execution and saved-v10
execution produce identical output. Verification of the saved artifact returns
`ok`. This is a semantic experiment, not an allocation benchmark.

`model.panack`:

```panack
pub record Data { text: Str }
pub record ClosureElement { read: PureFn[Str] }
pub pure first(text: Str): ClosureElement {
  ClosureElement(pure (): Str => text)
}
pub pure second(text: Str): ClosureElement {
  ClosureElement(pure (): Str => text)
}
```

`main.panack`:

```panack
import "model.panack" as model
main(): Unit {
  one = model.first("milk")
  two = model.first("milk")
  other = model.second("milk")
  print(one.read.call())
  print(one == two)
  print(one.read.call() == other.read.call())
  print(one == other)
  invented = model.ClosureElement(pure (): Str => "invented")
  print(invented.read.call())
  ()
}
```

Run the source, compile, verify and run the artifact using the commands in the
first probe. The result is:

```text
milk
true
true
false
invented
```

Two instances from the same factory compare equal in this case. Two factories
return the same text but their wrappers compare unequal. This is consistent with
the existing closure representation; it isn't a compiler equality defect. The
public wrapper also accepts a caller-created implementation. The
[snapshot eligibility implementation](https://github.com/sproates/panackelty/blob/789aeb4877d81228f2fea69139c5ea16169247b9/src/vm/schema.c#L2225)
rejects stored callable types, so choosing this representation would also change
the intended document transport properties. No transport redesign is proposed.

## Bound the supporting visibility design

Specify one exported immutable value type whose representation is private to
its declaring module. Keep existing public record behaviour unchanged. The
design must cover these paths together before implementation:

- Outside callers can name the type, pass and return it, retain it, and call its
  public methods. Only its declaring module may construct or inspect the private
  representation; a public factory can expose a checked construction operation.
- Positional constructors, contextual literals, record updates, destructuring,
  field access and methods all respect that boundary, including aliases,
  re-exports and generic functions. Hiding only the positional constructor is
  insufficient.
- Public callable signatures cannot leak inaccessible backing types. The type's
  private representation is distinct from its public signature; define this
  distinction explicitly rather than disabling the current reachability check.
- Validation, decoding, printing and any structural inspection need an explicit
  disposition. Generic reconstruction must not bypass the chosen factory
  contract; don't assume those operations can be inherited unchanged.
- Equality, snapshot eligibility, resource accounting and source/saved-bytecode
  behaviour must be specified. Visibility is not permission to transport
  callables, resources or authority, and it doesn't create process-global IDs.
- State what source-module encapsulation guarantees for arbitrary externally
  supplied bytecode. Native bounds/schema checks remain mandatory; source
  privacy alone must not be presented as an unforgeable runtime capability.

Exact spelling is deliberately not selected by this comparison. This is one
representation-visibility feature, not a request for classes, inheritance,
dynamic dispatch or a new object runtime. Bytecode and bootstrap implications
must be established by implementation design, not assumed absent.

## Continue with the parser independently

The next implementation batch can build an internal input cursor, deterministic
work accounting and structured tokenizer diagnostics, followed by tokenizer
states and the pinned fixture adapter. Use internal data records and avoid
publishing stable tree handles in that batch. Preserve original byte offsets,
Unicode positions, strict/permissive outcomes and explicit limits from the parser
profile. Start with fixture-derived focused cases and expand by supported state;
partial tokenisation is an internal milestone, never a general HTML claim.

The public visibility decision must be settled before the exported tree API is
accepted. Arena ownership/release, fragment context construction, scaling and
the remaining 110 corpus classifications retain their existing gates. This
comparison doesn't allocate a release or increase accepted programme completion.
Documentation checks and the executable closure probe passed; no parser or
compiler implementation changed in this checkpoint.
