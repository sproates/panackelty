# Worker schema verification boundary

Proposal, 7 December 2026, for [GI#789](https://github.com/sproates/panackelty/issues/789).
This develops the [composite payload contract](composite-worker-payload-contract.md)
using the [executable prototype](../../../tests/experiments/worker_payload/README.md).
It recommends a production boundary; it does not implement a bytecode change or
select a public concurrency API.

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
native owner. Its exporter checks complete factory/handler signatures; runtime
checks validate record/Str contents and use distinct tags to establish dispatch.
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
identity exactly. Keep generic-function parameters distinct from concrete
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

Transferable records and variants need a runtime identity including concrete
generic arguments. Snapshot copying, shared fields, State retention and ordinary
immutable aliases must preserve it. Equal stored fields do not make
Catalogue[Str] and Catalogue[Product] interchangeable.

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
native admission. It must reject a wrong phantom instantiation despite equal stored
data, retain identity across aliases and demonstrate schema lifetime after Program
release. Resolve guards and callables before accepting the full whitelist. Then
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
