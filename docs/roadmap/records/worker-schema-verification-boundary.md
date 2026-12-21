# Worker schema verification boundary

Proposal, 7 December 2026, for [GI#789](https://github.com/sproates/panackelty/issues/789).
This develops the [composite payload contract](composite-worker-payload-contract.md)
using the [executable prototype](../../../tests/experiments/worker_payload/README.md).
It recommends a production boundary; it does not implement a bytecode change or
select a public concurrency API.
The [typed artifact execution contract](typed-artifact-execution-contract.md)
develops the resulting compiler, verifier and runtime obligations into a proposed
coordinated implementation batch.

## Recommendation and evidence

Make schemas explicit declarations in a versioned artifact, with checked binding
references and runtime identities on transferable nominal values. The artifact
defines its local type universe. Verification checks that universe and its uses;
it does not authenticate the author or reconstruct the original source program.

Keep source typing, descriptor consistency, endpoint authority, actual value
identity, stored data and refinement obligations as separate checks. No checksum,
function name or package label substitutes for them. Preserve the strict distinction
between concrete nominal instantiations, including phantom arguments. Do not
silently turn send admission into a structural cast of an untagged value.

The prototype currently binds exact bytecode/descriptor pairs selected by a trusted
native owner. Its exporter checks declaration kind, purity, generic-function
parameters, arity and exact equality of factory return and handler input types.
It does not validate the handler result type against an exported output schema.
Runtime checks validate record/Str contents; native fixture assertions check the
distinct result-wrapper tags and retained payload aliases used to establish dispatch.
The owner pin remains a trust assumption, not type proof.

The new erasure regression compiles two honestly checked programs whose factory
and handler consistently use Catalogue[Str] or Catalogue[Product]. Catalogue stores
only Str data. Both produce identical v9 bytes and observable output, but different
exported descriptors. Both descriptor pairs execute after source removal under
their corresponding pins. V9 code alone therefore cannot identify which source
contract produced it. That information was erased; a stronger parser cannot
recover it.

Current bytecode verification checks entry points, operands, function references,
arities and effects; runtime checks handle further execution errors. Neither
currently reconstructs every source type. Likewise, package name/version identifies
a declaration within an artifact's type model, not its publishing provenance.

## Alternatives

| Approach | Assessment |
| --- | --- |
| Treat the owner pin as type proof | Reject. It selects exact bytes without proving their semantic consistency. |
| Accept matching stored fields | Insufficient for the agreed strict nominal contract: phantom instantiations can have the same stored graph. This would weaken the contract. |
| Recheck embedded source and reproduce compilation at registration | Can establish consistency with that source/compiler, but requires the source closure and compiler at runtime. Do not select that deployment and source-disclosure cost as the default. |
| Explicit artifact schemas and runtime nominal identities | Recommended. Preserves the missing information without requiring source files, but needs coordinated compiler, artifact, verifier and runtime work. |

## Artifact and binding checks

Use bounded tables for nominal declarations, concrete schemas and worker binding
contracts. References are indexes into the loaded artifact, not caller-selected
names. Preserve package kind/name/version, module path, declaration name and
ordered generic arguments. Standalone declarations also belong to their loaded
artifact universe. Equal local spellings in another Program confer neither
compatibility nor authority.

Before publishing a binding, reject conflicting declarations, unresolved references,
wrong generic arities, duplicate fields/variants, unsupported stored kinds and
invalid function contracts. Check factory output, handler input and queue payload
identity exactly at the binding boundary, after any legal source conversion has
established the declared factory result type. Keep generic-function parameters distinct from concrete
generic-record arguments. A source caller cannot replace a queue schema or choose
an independent receive return type.

Regular recursive schemas need bounded back-references. Expanding instantiations
need a demonstrated bounded representation or explicit unsupported-form rejection.
Truncated expansion and field-only comparison are unacceptable. Compiler and
decoder limits need independent tests.

Declarations are authoritative within their artifact, subject to these checks.
Coherently changing a package label declares a different universe; it grants no
host permission and proves no provenance. Cross-artifact nominal compatibility,
if needed later, requires an explicit checked import/binding rule.

## Runtime identity and lifetime

Each transport-facing typed value or view needs an identity including concrete
generic arguments. Snapshot copying and retention must preserve that view's
identity. Compatible views may share immutable storage; a single permanent
constructor tag on that storage is not sufficient. Equal stored fields alone
do not make Catalogue[Str] and Catalogue[Product] interchangeable.

Existing source compatibility permits widening Catalogue[Nat] to Catalogue[Int],
including phantom arguments. Both aliases remain usable, and ordinary equality
between them currently returns true. A factory declared to return Catalogue[Int]
may return its Catalogue[Nat] local. Preserve these behaviours. The new v9 baseline
regression checks both aliases, their equality and fields, and source-free execution
of that factory through the existing binding. It does not claim that v9 carries
separate runtime identities for the aliases.

The compiler must represent a legal conversion at the source assignment, argument
or return boundary where compatibility is established, before transport admission.
The converted value/view has the target identity without mutating the original
alias's identity. The verifier/runtime must validate the conversion against the
existing compatibility rules, including any stored-data and refinement obligations;
a source/target label alone is insufficient. Conversion must not introduce new
casts or infer permission from equal fields.

An immutable typed view or a newly validated value is a representation choice for
the next prototype. Account for its allocation and retained storage. Do not retag
shared storage in place or redefine ordinary equality to compare transport tags.
After conversion, queue admission still requires the exact bound transport type.
An endpoint expecting Catalogue[Int] cannot itself relabel a Catalogue[Nat] input;
the lawful conversion must already have occurred. An unrelated Catalogue[Product]
remains incompatible despite sharing the same stored layout.

Typed construction must validate its concrete schema and stored fields. Untagged
legacy values cannot acquire identity merely because a send names a schema. An
explicit native construction boundary may choose a type and validate a new value,
but must not claim to recover its previous type or become an implicit source send
conversion.

Before choosing a representation, demonstrate construction through a generic
factory and passage through a generic identity function, including an unused type
argument. Metadata on factories/handlers alone would reproduce the erasure gap
inside the value path. Show how concrete constructor arguments reach execution and
survive copying. Compiler specialisation and hidden runtime type arguments are
implementation choices to evaluate, not proposed user syntax.
Check their effect on existing equality, collection keys and constructor behaviour;
adding transport identity must not silently change unrelated language semantics.

Schema ownership must outlive retained values. Prefer an independently retained
immutable schema owner to borrowed Program pointers in snapshots. Service or
Program destruction must not leave dangling type references. Preserve the separate
payload-accounting owner and allocation-free iterative destruction.
Give retained schema storage an explicit host-owned budget independent of payload
bytes: count schema owners, nodes, references, generic argument tables, identity and
field/variant names, allocated capacity and any caches. Deduplicate charges only
for genuinely shared allocations. Keep traversal workspace separately bounded.
Charge a schema graph while any typed value/view retains it, even after Program or
service destruction; releasing those owners must not reset the charge. Bound the
aggregate of active and retired schema owners so repeated loading cannot evade
the budget. Test exact-fit and exhausted-budget admission, release ordering, and
failure of a new schema load while old aliases retain the remaining allowance.

## Data, guards and callables

Identity does not replace recursive data checks. Validate the exact whitelist and
each distinct value/schema pair, while copying and charging each physical node
once. A valid outer identity cannot admit a stored State, endpoint or callback.

Refinements need executable bounded runtime obligations or a demonstrated checked
construction mechanism that saved bytecode cannot bypass. Validate guard inputs,
effects and work limits; guard failure must have an explicit result. Reject schemas
whose guards cannot be enforced rather than erasing the refinement or trusting its
declaration. The mechanism remains to be demonstrated before claiming the full
composite contract.

Preserve ordinary strings that name functions without granting callback authority
to received text. Address the legacy callable representation and indirect invocation
paths as part of typed payload execution. A Str whitelist entry alone is insufficient.

## Compatibility and next executable gate

Embedding schemas or adding typed construction semantics requires a bytecode version
change under the existing format policy. This proposal allocates neither a version
number nor an encoding. Keep v9 execution and byte-only workers working; do not
reinterpret v9 as carrying stronger contracts or promote the prototype sidecar
silently into a production API.

The next gate spans compiler export, saved typed construction, generic passage and
native admission. It must demonstrate simultaneous Catalogue[Nat] and legally
widened Catalogue[Int] aliases, preserve their ordinary equality, and establish
the target identity at conversion without changing the original. Send each through
its matching typed boundary and reject unrelated phantom instantiations despite
equal stored data. Cover assignment, argument and factory-return conversions,
snapshot identity and bounded schema lifetime after Program release. The existing
v9 widening regression is a compatibility baseline, not completion of this gate.
Resolve guards and callables before accepting the full whitelist. Then
deliver snapshot accounting, adapter ownership, queue integration and typed source
operations as the agreed coherent batch, with focused development checks and one
final seed/full-validation cycle.

Acceptance must distinguish compiler signature rejection; decoder/verifier rejection
of malformed or inconsistent schemas and construction/binding references; runtime
rejection of wrong concrete identity; rejection of invalid data/refinements under a
valid identity; and endpoint authority/lifetime rejection independent of types.

No website publication, release allocation or public task/channel API is selected.
This belongs in reusable runtime infrastructure; crawler routing and extraction
policy remain consumers above it.

## Native representation evidence

The opt-in experiment now includes immutable typed views over real VM values for
three handwritten Catalogue instantiations. It checks shared-storage phantom
Nat-to-Int widening without retagging the original view, unchanged Value equality,
exact type/universe admission and copied snapshot identities. A separately retained
fixed schema owner and view allocations remain budgeted after simulated Program
teardown; exhausted budgets prevent reloading until retained views are released.
Allocation and budget failures leave no published view or leaked payload charge.

This establishes a native representation option, not the complete executable gate
above. The fixture's hard-coded conversion policy has no stored numeric fields or
guards. This native fixture alone does not establish compiler-emitted construction,
generic passage, source conversion sites, saved typed execution or arbitrary schema loading. No
production layout, encoding or representation choice follows from this experiment.

## Checked-body execution evidence

A subsequent opt-in lowerer consumes the real frontend's checked bodies and resolved
generic arguments, then emits hidden runtime type parameters into ordinary v9 code.
The saved factory constructs Catalogue[Nat], Catalogue[Int] and Catalogue[Product]
through the same generic body. Explicit and inferred generic identity calls preserve
the wrapper. Local binding, argument and return widening use an explicit checked
helper; source Catalogue equality compares payloads. Native admission and retained
snapshot lifetime are exercised after source removal and Program release.

This resolves the narrow question of whether hidden arguments can carry the erased
phantom information through saved generic execution. It does not establish trusted
runtime identity: the experiment uses forgeable ordinary record/string wrappers
selected by its native owner. It accepts only a fixed pure-function/body/layout
subset and rejects other forms. General generic storage, guards, collections and
verifier-enforced construction/conversion remain gates. The next production design
must make these obligations explicit in a versioned artifact rather than adopting
the v9 wrapper encoding as an authenticated type system.
