# Typed artifact execution contract

Implementation proposal, 7 December 2026, for [GI#789](https://github.com/sproates/panackelty/issues/789).
This develops the [schema verification boundary](worker-schema-verification-boundary.md)
and the [composite payload contract](composite-worker-payload-contract.md), using
[the executable experiments](../../../tests/experiments/worker_payload/README.md).
It specifies the proposed semantic boundary. It is not the current bytecode format,
a completed implementation, or a release allocation.

## Recommended execution model

Use hidden runtime type arguments for generic typed construction and calls. The
checked-body experiment demonstrates that one saved generic factory can carry
phantom arguments through explicit and inferred generic calls. Retain immutable
values with independently identified typed views; lawful widening creates a target
view or validated value without retagging the original alias.

Production hidden arguments must be internal schema handles, separate from the
ordinary operand stack and source-visible parameters. They must not be strings,
records, integer indexes supplied by source code, or ordinary function arguments.
An instruction identifies a verified type expression; execution resolves it using
the current artifact and the frame's hidden type environment. The v9 `$Typed`
wrapper experiment is evidence for the execution path, not an encoding to ship.

The artifact declares a local type universe. It does not authenticate a package
publisher or prove that particular source text produced the artifact. An artifact
can declare a new type and construct valid values of it. It cannot acquire another
loaded universe's identity, host permission or endpoint merely by copying names.

## Artifact declarations

The new version should contain these logical tables before executable functions.
Their exact byte widths, opcode numbers, canonical ordering and numeric limits
must be frozen together in FORMAT.md during implementation, before seed refresh.
Do not allocate a version number or change the published v9 specification here.

| Table | Required content and validation |
| --- | --- |
| Nominal declarations | Package kind/name/version, module path, declaration name, generic arity, record fields or variants, and supported refinement obligations. Duplicate/conflicting identities and member names reject. |
| Type expressions | Core types, nominal applications, binder-scoped parameter references and bounded references for regular recursion. Every reference and arity must resolve; holes and unresolved source inference variables reject. |
| Function contracts | Ordinary parameter/result types, generic parameter count, effect and typed-entry capability. Every parameter reference belongs to its declared binder. |
| Conversion sites | Source and target type expressions, bound to the enclosing function's type environment. A site requests validation; its presence does not certify compatibility. |
| Worker bindings | Factory, handler and concrete payload type references, effect/arity requirements and the applicable data eligibility profile. Factory result, handler input and queue payload must agree exactly after declared conversions. |

Names identify declarations; indexes identify validated table entries. Reject
out-of-range indexes, unknown tags, trailing data, arithmetic overflow and budgets
before publication. A failed verification must invalidate all derived links and
publish no executable typed binding. Decoding, verification and host registration
remain separate failure stages.

A type expression may contain a function parameter until its call frame is entered.
A concrete typed value or worker binding may not. Resolution must produce a closed
schema or fail before construction/admission. Recursive references preserve the
complete identity rather than truncating generic arguments. Expanding instantiations
need bounded representation and work; forms outside the implemented model reject.

## Instruction and runtime obligations

The following are semantic operations, not assigned opcode names or wire values.

| Operation | Verifier obligation | Execution obligation |
| --- | --- | --- |
| Typed record/variant construction | Valid declaration/type expression, legal constructor, exact field/variant arity and compatible instruction effect. | Resolve the closed schema; validate each stored value and enforce supported guards; publish an immutable typed value only after success. |
| Typed direct call | Valid function and type-expression references; exact ordinary and generic arities; legal effect edge. | Resolve hidden arguments into a fresh callee environment; validate actual parameter values against instantiated contracts before entering the body. |
| Typed return | Return belongs to the enclosing function contract. | Validate the actual result against its instantiated declared type before giving it to the caller. |
| Explicit conversion | Both type expressions are valid in the current binder; statically decidable incompatible requests reject. | Check the actual source identity, resolve both schemas, establish compatibility and validate any data/refinement obligations; create the target view/value atomically. |
| Typed field/variant extraction | Valid member/variant reference where statically known. | Preserve the member's instantiated type and relevant schema owners, including when the root is released. |
| Typed snapshot/admission | Binding names a verified closed schema and eligible function contract. | Require exact type/universe identity, validate the data whitelist, copy/charge the graph and enforce independent endpoint authority/lifetime checks. No implicit conversion occurs here. |

The verifier need not reconstruct every source type for every operand in arbitrary
control flow. It must validate the available contracts and all operations that can
create or propagate typed authority. Execution must check actual operands, including
malformed stacks and mismatched values, rather than treating a successful load as
proof that every future call or constructor will succeed. No ordinary v9-style
record constructor, field name or constant may manufacture a typed stamp.

A malicious artifact may invoke a valid typed constructor with valid fields. That
creates a new value of the declared type; it does not prove source provenance.
Conversely, a conversion of an existing value must establish the source identity
and legal relation, even when the target has identical stored fields. This preserves
the distinction between explicit construction and relabelling a received value.

Native host construction is an explicit checked boundary with its own owner and
schema authority. It must validate new data and cannot be used implicitly by source
send to give an untyped value whatever identity the endpoint expects.

## Generic environments and indirect calls

For `make[T]`, construction resolves T from the current frame's hidden environment.
For `pass[Catalogue[T]]`, the caller resolves the complete application and supplies
that schema handle to the callee. A callee cannot select a caller-local parameter
by index: binder-scoped references are remapped when the call environment is made.
Nested and recursive calls own their environments; suspending execution retains
the handles until completion or cancellation.

Direct generic calls are the first implementation boundary. Generic closures and
indirect calls require callable values carrying the verified function contract and
any captured type environment. Until implemented, reject those paths when they
would create or consume typed values. Do not infer generic metadata from a function
name string or silently fall back to an untyped call.

Legacy string-based callable invocation remains usable only within its existing
untyped contract. A typed entry point must not be reached through that path unless
an explicit bridge validates its ordinary arguments and supplies a complete legal
type environment. Received ordinary text never gains callback authority from its
contents. Closure/task frames and bridge failures need bounded rollback tests.

## Compatibility, conversion and ordinary operations

Preserve the existing source compatibility relation. Do not introduce arbitrary
structural casts, new covariance rules or a second type system for worker messages.
For the demonstrated phantom Catalogue[Nat] to Catalogue[Int] case, the target view
may share the immutable Str field and payload; the original Nat view remains intact.
The reverse conversion and Catalogue[Product] substitution are not implied.

Stored generic fields require more than changing an outer identity. A converted
Box[Nat] to Box[Int] must expose its field with the correct target type and value
semantics. Recursively validate or materialise converted member views, with bounded
work and allocation accounting. If that operation is not yet implemented, reject
it explicitly at typed construction/conversion or binding rather than accepting an
outer tag and returning an incorrectly typed child. Unsupported transport must not
change the behaviour of ordinary source execution outside the typed boundary.

Type-transparent equality, ordering where defined, rendering, collection lookup
and hashing must preserve existing language behaviour. In particular, equal original
and widened payloads cannot become unequal solely because transport identities
differ. Equal keys must hash equally. Field access, matching, persistent updates,
State retention and closure capture must preserve appropriate member identities;
transparent access cannot discard a stamp that a later typed send needs.

The small experiment checks Catalogue equality only. Its explicit payload unwrap
is not a general implementation strategy for every Value consumer. Audit those
consumers together before adopting a production view representation. Unsupported
operations must be visible in the typed eligibility profile, not silent erasure.

Guards require bounded executable checks with verified inputs/effects or a checked
construction mechanism that bytecode cannot bypass. If a guard cannot be enforced,
reject that type from the supported typed boundary. A declaration's assertion that
its data is refined is insufficient. Failure must leave no target view or partial
reservation; ordinary runtime diagnostics and explicit API errors retain their
existing distinction. This adds no exceptions or finally mechanism.

## Schema, value and budget ownership

A loaded Program retains its immutable declaration owner. Every concrete typed
view, hidden frame environment and escaped typed member retains the schema owners
it needs independently of the Program. Program destruction must neither invalidate
those handles nor reset their charges.

Charge declaration owners, concrete instantiations, type arguments, names, member
and reference tables, view headers and allocated capacity to explicit host-owned
budgets. Keep copied payload charges independent. Count genuinely shared allocations
once; do not charge a repeated reference as a new schema graph. Separately bound
resolution/validation workspace and work. These limits cover all active and retired
owners so repeated loads cannot escape them.

Concrete instantiations are immutable once published. Any interning/index cache is
bounded, separately charged and synchronised when shared. Cache eviction must not
invalidate retained handles or change semantic identity; pointer equality alone
cannot establish equivalence between separately materialised applications. Identity
comparison uses the same universe, declaration and complete ordered arguments.
Regular recursion needs bounded comparison, without recursively expanding a cycle.

All partial construction, resolution, conversion and call setup failures release
acquired references and reservations. Destruction remains bounded and iterative;
cancellation, suspended frames, escaped fields and alternative release orders are
acceptance cases, not later housekeeping.

## Version transition and implementation batch

The current loader accepts v9 only. Supporting the proposed contract therefore
requires coordinated encoder, decoder, verifier, VM and bootstrap changes; existing
artifacts must never be interpreted as though they carried typed guarantees.

Propose an explicit transition in which the new reader still executes v9 under its
frozen untyped semantics, while the new writer emits the newly allocated version.
V9 programs cannot register typed bindings or supply hidden type environments.
An older reader rejects the new version. No implicit conversion of a v9 value into
a typed identity occurs at a cross-version call or worker boundary. Confirm and
freeze this dual-reader policy with format vectors before implementation acceptance;
it is proposed compatibility behaviour, not a claim about today's reader.

Implement as one coordinated compiler/artifact/runtime delivery branch, using focused
checks while the mechanism develops. Do not split production type tags from their
constructor, extraction, call, equality and lifetime obligations. The acceptance
sequence is:

1. Freeze the versioned tables, canonical encodings, numeric resource limits and
   typed eligibility profile; add independent decoder/verifier vectors.
2. Carry checked generic arguments through production emission into internal frame
   environments; implement checked construction, calls, returns and conversion.
3. Integrate transparent value/member behaviour and ownership, then bind snapshot
   admission to the same schemas. Exercise unsupported forms and rollback explicitly.
4. Validate the full promised data whitelist, guards and callable boundaries before
   enabling general composite source transport. Keep broader queue/adapter/sink
   acceptance visible in GI#789; this contract alone does not complete it.
5. Refresh the seed after product edits settle; run artifact/oracle comparisons,
   full local validation and applicable hosted acceptance once for the settled batch.

Required negative evidence includes fabricated wrapper records, missing/foreign
hidden arguments, wrong phantom instantiations with equal data, invalid fields under
a valid identity, unsupported guards, stale/foreign binding handles, untyped indirect
entry, metadata exhaustion and failures at every allocation boundary. Positive
coverage must include explicit/inferred generics, unused parameters, nested stored
arguments, regular recursion, all conversion sites, equal map/set keys, source-free
execution and aliases outliving Program/service/frame teardown.

Measure construction, field access, generic calls, conversion, equality/key lookup,
snapshot admission and retained schema memory against the untyped baseline. Record
regressions and their disposition before production acceptance. This proposal has
no runtime performance impact and needs no seed change. Website publication and
release allocation remain outside this work; current source workers remain byte-only.
