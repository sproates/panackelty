# Composite worker payloads

Design proposal, 6 December 2026, for
[GI#789](https://github.com/sproates/panackelty/issues/789). This follows the
[source worker endpoints](source-worker-endpoints.md) delivered by
[PR #798](https://github.com/sproates/panackelty/pull/798). It specifies the next
transport boundary for review. The existing byte operations remain available;
the development checkpoint below adds an internal typed adapter, without a public
generic queue API or release allocation.

The [11 December application-completion fixture](worker-application-completion-acceptance.md)
adds composed saved-v10 Response/Output/Ack coverage under fixed data and control
capacities. It distinguishes sink commitment, acknowledgement observation,
finalisation and explicit fake-host quiescence, including an escaped negative-Ack
error snapshot. The selected synchronous file-backend extension is recorded in the application
completion contract. Broader backend guarantees and performance acceptance remain
open; the [current decision record](../../NEXT_RELEASE_STATUS.md#current-concurrency-decision-record)
owns the programme's remaining gates.

## Native development checkpoint, 9 December 2026

The opt-in v10 writer now compiles both the existing byte worker adapter and the
experimental `internal/worker/typed` adapter. `WorkerEndpoint[T]` carries the
queue's exact payload type through generic `send` and `receive` wrappers. The
native owner still creates the queue and its endpoints; there is no source
constructor. Nullary `WorkerEndpoint` retains its legacy Bytes meaning and v9
behaviour. Generic and non-generic async functions
and direct awaited calls retain checked parameter and result contracts. A caller may handle
an adapter Result and return another type. Direct native worker awaits now carry
their own checked Result schema in opcode 30, independently of the enclosing
function's return type. That schema resolves in the current generic environment
and remains retained across suspension. Typed named function references now also
support checked indirect calls and awaits. Captured anonymous functions retain
their values and checked generic environments through the same call boundary.
Generic named function references still require a non-generic source wrapper.
Routed HTTP callback support is described below. The composite native
operations and new typed opcodes reject in v9 bytecode.

Saved-artifact tests compile the real internal worker adapter, remove the source,
and exercise success, closed queues and denied send permission with a one-event
completion ring. Local records, variants and collections preserve exact endpoint
identity, including when unrelated generic fields widen. Endpoint payload types
remain invariant; raw and foreign endpoints reject, and endpoint-bearing snapshots
remain forbidden. Generic awaits carry bounded type arguments through nested calls
and real worker suspension; cancellation releases their hidden environments before
and after wake publication. Independent wire tests reject invalid type arity,
binder scope and async effects, including unreachable calls. Allocation sweeps and
destruction at every instruction yield cover generic async entry. Malformed endpoint
descriptors still reject. Composite source fixtures carry records containing arrays
and Option values through generic wrappers. Source checks reject endpoint widening,
including nested record widening, mismatched sends, independently chosen receive
types, incorrect endpoint arity and calls outside the designated native owner.
Isolated owner-adapter fixtures handle all four native operations inside Bool-returning
functions, including generic receives. Native tests cover invalid completions,
registration failure, cancellation, callback reentry and retained-schema cleanup.

Typed TCP awaits now carry explicit argument and result schemas for exchange,
bounded servers, streaming workers, continuous services and worker chunk reads.
Admission checks exact callback effects and payloads, invariant worker/context
agreement, and canonical limits, readiness and summary records. Pending operations
retain their resolved contracts; native completion stamps only the known freshly
constructed wrappers. Public Duration/TcpError adapters use the same path.

Routed HTTP state, connection and writer operations now use invariant retained
host contracts and checked native signatures. Registration and listening preserve
handler/context relationships; request handles retain execution ownership and
expire with the request. Native completions preserve canonical result identity,
and route handlers return through checked frames. Public package fixtures use
the resolved-project/package loader and saved execution after source removal. Effect
checking spans imported wrappers as in the ordinary loader.

Outbound HTTP exchange and stream operations also carry explicit argument and
result contracts. Legacy numeric stream handles preserve their existing API;
public HttpStream values retain a nullary host contract alongside invocation
ownership. Ordinary and async operations keep their existing effects and timeout
types. Fresh native Result wrappers preserve the canonical identity and Str error
payload; public adapters retain their existing domain errors. Pending exchange
and read operations retain their result contracts through completion and
cancellation. Stream-open failures release any newly registered resource before
returning. Public client and stream fixtures use local peers and saved execution
after source removal. Decimal guards now retain exact addition, subtraction,
multiplication, negation and comparisons with lazy Boolean evaluation.

Typed filesystem calls now carry explicit argument and result contracts for the
15 stateless ordinary/async operation pairs. Canonical HostError, FileMetadata,
FileKind and confined-read records are reconstructed from fresh native results;
public wrappers retain their FilesystemError conversion. Pending calls retain
result contracts through suspension and cancellation. Checked source emission
also accepts existing record parameter destructuring, including generic fields,
renamed bindings and closure captures. Neither change adds source syntax.

Console input/output and ordinary/isolated process execution now use the same
checked host bridge in ordinary and async forms. Console reads retain unaccepted
input until checked result publication; process results retain the canonical
legacy native record before public conversion to termination and error types.
Existing capability, cancellation and blocking-operation restrictions remain.

Modern SHA-256 contexts and gzip decoders now retain opaque type and invocation
identity through ordinary and async calls. Failed result publication closes a new
resource or invalidates a dispatched mutation whose acknowledgement was lost.
Closed aliases retain their type identity without regaining access to the resource.
The bounded one-shot SHA-256 hash uses the existing pure native path. Legacy
numeric digest/gzip handles remain unsupported by the typed writer.

Modern filesystem staging now carries DirectoryStage identity through all seven
ordinary and async operations. Filesystem workers keep raw results; the VM thread
constructs checked values and accepts a new stage only after stack publication.
Cancellation or failed publication cleans up an unaccepted stage. Publishing
retains its existing filesystem effects even if its acknowledgement is lost.
Type metadata is released on the VM thread before deferred filesystem cleanup;
escaped handles retain identity without reviving a consumed stage. Legacy numeric
staging handles remain outside the typed bridge.

The typed writer gives entry-module declarations that share a supported native
name the same module-qualified names as imported functions. Calls and callable
references use the declaration identity. Native calls retain their original name.
Decimal formatting uses the existing checked scalar operation.

Async exit takes a Nat status and has a Unit signature. A valid exit ends
execution before the next instruction. Status values above 255 trap.
UTF-8 decoding accepts Bytes and returns the canonical Result[Str,HostError].
The public decoder still reports the position and kind of malformed input.

The original eleven invocation, time and environment operations cover
ordinary and async sleep and clock reads, environment presence/value lookup,
command arguments and async host output. ClockError retains its canonical time
module identity; missing and empty environment values remain distinct. Delayed
sleep completion passes through checked publication, including cancellation and
metadata exhaustion, and existing invocation grants remain in force.

Checked Void completion now preserves the existing distinct runtime sentinel
and one-slot return convention. Empty and statement-only bodies return Void;
direct, indirect and inferred generic calls retain that result contract. Native
generic async completion is also checked. Actual Void data is rejected at member
and element boundaries, while callbacks, empty containers and empty variants
with inferred Void type arguments remain valid. Existing source restrictions
on explicit async Void declarations, explicit Void type arguments and bare
return remain unchanged.

The thirteen remaining native compiler helpers now have checked emission:
five pure lexical-path operations and eight ordinary file, path, output and
process-exit operations. File writes and printing complete with Void; process
exit preserves the existing terminal outcome without manufacturing a return value.
Nested bytecode invocation now carries checked Bytes and argument-array contracts.
Each child is decoded and verified independently as v9 or v10, owns its resources
and runtime until drained, and releases its result before its program is freed.
Ordinary invocation returns Void; child process exit remains terminal for the
whole CLI process. Resumable execution still rejects nested invocation.
Production compiler transition, final bootstrap, composed concurrency and
performance acceptance remain pending. The default writer remains v9.
The binder limit is now 2,048, with explicit count diagnostics. Dependency discovery
uses a bounded iterative worklist, and flat left-associated Boolean chains retain
the existing lazy branch layout without recursive lowering of each link. Schema
resolution now handles validated leaves without graph scratch and cleans up only
the successfully resolved prefix for compounds. Guard bases use the retained
index; visit-state clearing and structural schema limits remain unchanged. Live zero-argument nominal type handles now share a charged,
owner-local weak index. Every typed value header remains charged. Decoded v10
artifacts use a 256 MiB retained schema/value budget after full compiler
measurements exceeded the initial 8 MiB and provisional 128 MiB allowances. Caller-selected budgets and
worker snapshot limits are unchanged. This is not an aggregate service memory cap.
Constructor-proven uniform nominal array summaries avoid repeated element scans
without raising the 65,536-visit validation bound. Logical-prefix summaries survive
snapshot copying with the same nominal stamps. The normal runtime now runs the
saved v10 compiler through full selfcompilation, producing the ordinary candidate's
exact v9 artifact; the broader bootstrap transition remains pending.

Compiler-cache and package checksums now use checked SHA-256 contexts, retaining
64 KiB updates, consuming finish and existing package diagnostic text. The generated
OwnedIntrinsic cache decoder uses the existing balanced-dispatch generator, reducing
its 37-tag search to one range check and at most six dispatch comparisons without
changing tags or reader state.
Saved v9/v10 fixtures cover digest lifecycle and all intrinsic tags, including
invalid and truncated cache input. Production compiler acceptance remains pending.

Named non-generic function references carry a retained callable schema and artifact
identity. Calls check the target, effect, arguments and result through the typed
frame boundary; ordinary text and unstamped or foreign closures cannot grant call
authority. Callable values may be stored and passed through records, arrays and
generic helpers. Pure-to-ordinary conversion preserves identical parameter and
result slots. Callable-bearing schemas remain ineligible for queue snapshots, and
callables remain forbidden as collection keys. V9 callable behaviour is unchanged.

Captured anonymous functions use opcode 32. Their generated bodies receive captures
before explicit parameters, with at most 64 parameters in total. Creation checks
captured values against the generated body contracts and retains its resolved
generic environment. Nested and returned closures retain that environment after
the creating frame ends. Pure-to-ordinary conversion preserves captures and type
arguments without changing the original alias. Existing capture restrictions apply;
captured State cells retain their shared identity and fixed payload contract.

Typed Array.map and Array.reduce now lower to iterator loops and checked indirect
calls, matching the ordinary compiler architecture. Receiver, initial accumulator
for reduce, and callback expressions are evaluated once in source order, including
on empty arrays. Checked callback evidence drives element and accumulator
conversions; reduce retains its checked seed type. Generic and captured pure
callbacks use the existing frame and ownership rules. This adds no opcode or
native callback entry point; v9 remains the default output. Empty receivers need
a resolved element type; bare empty-literal receiver inference remains unsupported
in this checked-body profile.

Typed State uses schema tag 6 with one invariant payload type. Opcode 33 creates
a checked cell for the canonical synchronous or asynchronous State API. Its payload
schema must admit immutable snapshot data; empty containers cannot hide cell,
callable or endpoint payload types. Reads
and updates retain the existing reservation and callback-frame behaviour; updates
require an exact pure callback contract and validate the replacement before commit.
Failure or cancellation before commit preserves the prior payload and releases
reservations. Cancellation after commit leaves the replacement published.
The cell retains its schema owner independently of Program lifetime, and backend
operations enforce its payload contract even when reached through native code.
State-bearing schemas remain excluded from snapshots, including empty containers
and unused variants. Immutable read results may widen; cells and aliases may not.
The typed writer rejects hidden State widening through nominal fields and joins
without changing ordinary v9 compatibility. TCP callback support is described above;
Routed HTTP support is described above.

The typed profile now admits bounded Nat/Int literal-comparison guards, string
requirements, Array/Map/Set cardinality and direct record-field relationships.
Schema tag 7 and the GRD1 extension retain predicates and resolved base contracts
independently of Program lifetime. Guarded values keep their ordinary representation
and records retain their base nominal identity. Boundaries check the base before
the predicate, including State and snapshots. Conversions preserve underlying
State, endpoint and callable invariance. Record relationships support exact Nat,
Int, Dec and Rat comparisons without per-check allocation. Source conversions
still require proof; validate retains structured errors and written-conjunct order.
Guarded receivers, record construction and operations use explicit typed conversion
boundaries. Nat/Int arithmetic predicates now retain exact integer and rational intermediate
values, positive-literal division and remainder, and lazy Boolean evaluation.
Evaluation uses bounded scratch storage and shared work accounting without
allocating during admission. Decimal guards use exact coefficient/exponent
arithmetic in the same bounded workspace, preserving the original stored
representation, including scale and the negative-zero flag. Decimal constants
retain a 256-digit bound. Mixed decimal/integer operations, decimal division/remainder validation and standalone Rat guard bases
remain unsupported by the existing source contract; source proof and constructor
limitations are unchanged. Existing generic-constructor inference and conversions such as
Array[Small] to Array[Nat] remain limited by source identity checking. Default
emission and ordinary identity checking stay on their v9 path.

Native schema metadata now includes an endpoint descriptor (tag 4, target zero,
one payload argument). A trusted owner can bind it only to a live invocation and
a typed queue with the exact payload schema. The stamped endpoint retains budgeted
metadata independently of the service; that metadata proves type identity, not
live authority. Expired tokens cannot mint new endpoints. Endpoints remain forbidden
in snapshots. Legacy untyped execution rejects stamped endpoints before
registration. The native v10 profile now permits endpoint descriptors and direct
worker send/receive awaits. Opcode 30 carries its own
canonical Result type: Result[Unit,Str] for sends and Result[T,Str] for receives,
with T exactly matching the endpoint payload. Legacy v10 opcode 22 retains its
enclosing-function result rule; new worker awaits emit opcode 30.

Typed admission copies or rejects the payload synchronously before suspension.
The pending operation does not retain the original input. Live invocation and
grants are checked after reconciling cancellation across all groups. Completion
constructs a checked canonical Result, retaining the received snapshot without
copying it again. Cancellation releases the retained result contract, including
when a wake is already queued. Native tests cover malformed completion values,
closed and quota-limited queues, cancellation, and allocation failure at each
admission/completion allocation site.
The generic endpoint spelling is an internal v10 implementation contract, not a
public generic channel or a change to default artifact emission.

Native owners can now dispatch a live typed received lease into an unstarted
worker group. Admission requires a single-parameter synchronous handler from that
group’s verified v10 Program and exact equality with the declared queue schema.
Generic handler entry takes explicit closed type arguments in the same artifact
universe. The checked frame retains its own environment; arguments are neither
inferred from data nor supplied as ordinary source values. Missing, extra, mismatched
and foreign type arguments reject without consuming a worker slot. This
rejects mismatched empty collections as well as foreign nominal types. The existing
execution path checks actual arguments and returns; handlers can call generic
helpers. Successful admission retains the payload without copying it again. Lease
release and expected completion remain explicit owner actions, and neither implies
sink acknowledgement. Broader typed compiler coverage remains pending; generic
named function references retain the source requirement for a non-generic wrapper.

The native worker service now accepts mixed byte and fixed-schema queues. Typed
transfers use the same bounded wait records, cross-group cancellation barrier and
task-bound invocation grants. Native Void completions report readiness; the owner
reads values through received/discarded leases. Legacy byte read completions and untyped endpoint
minting refuse typed queues before transfer. A drained service can be
destroyed while escaped typed values retain their accounting owner. Typed language
completions and internal source endpoints use the checked v10 path described above.

Native fixed-schema queues now use copied snapshots through the existing FIFO,
cancellation, close, abort and received/discarded lease lifecycle. Rejected sends
consume neither ticket sequence nor payload quota. Slot reclamation and payload
charges are independent: an escaped received field can keep quota occupied after
all message slots are free, and remains valid after queue destruction. Byte queues
retain their existing behaviour alongside the opt-in typed adapter.

The native snapshot boundary now copies data graphs under a closed schema and a
retained-allocation budget. Planning rejects unsupported values and cycles, checks
logical layouts and exact nominal identities, and reserves the complete payload
charge before copying. Shared nodes are copied once; every copied node retains
the reservation, so an escaped field keeps the whole message charge alive. Array
backing suffixes and collection caches are not copied, and snapshot maps/sets
cannot allocate lookup caches during reads. Bool and Unit receive owned copies.

Root/member validation and copy construction share one schema-work allowance.
Physical graph traversal reserves copy lookup work in advance. Fixed workspace
is reported separately from payload charges and remains with its accounting owner
until the final snapshot reference is released. Schema metadata retains its own
existing budget; nominal header quotas and snapshot quotas overlap conservatively.
The snapshot primitive does not reserve queue slots itself. Native fixed-schema
queues now check a free message slot before copying and publish without further
allocation. Native endpoint binding and typed async completion are implemented.
Broader typed eligibility reconciliation, real sink/backend guarantees and final
acceptance remain outstanding. Controlled acknowledgement/finalisation coverage
is now provided by the application fixture linked above.

Native tests cover the full data-kind whitelist, exact charges, aliases, malformed
layouts, mixed-schema aliases, copy-phase work exhaustion and 56 allocation-failure
sites. Saved-program probes retain copied members after source values, Program and
external budget ownership are released. Internal composite source sends now use
that same snapshot admission boundary.

Preliminary local cost evidence: `build/vm/test_snapshot --bench` took 4.286 ms
for 1000 snapshots of a 64-Nat array, versus 0.151 ms for shallow array construction
retaining the original elements. These perform different work; the latter provides
no isolation or retained-payload bound. The snapshot charged 6508 bytes, with
540752 bytes of separately reported workspace for the test configuration. The
reservation pointer increases Value headers from 80 to 88 bytes on this Mac.
This affects ordinary values too and remains a batch-end memory/performance
review item. The delivery maintainer owns representative workload measurements
and the final disposition; retaining this simple ownership model during development
is proposed, not final performance acceptance. No new numeric gate is introduced.

## Purpose and recommendation

The crawler needs to carry request data, application context and extracted items
without requiring each application to write a byte encoder. Catalogue and product
contexts must keep their distinct types. Callbacks belong in the separate route
registry; endpoints and other live resources must never travel inside data.

Use an immutable, data-only snapshot with a reservation whose lifetime follows
the retained snapshot. Extend the existing queue lifecycle rather than create a
second scheduler or a different cancellation protocol. Queue acceptance still
means transfer commitment, not sink acknowledgement.

| Representation | Assessment |
| --- | --- |
| Retain the original value graph | Avoids copying, but retains shared backing storage and permits later cache growth. Requires accounting for all physical retention and every permitted mutation. |
| Copy a canonical data snapshot | Recommended first implementation. Copies once at admission, isolates backing storage, preserves value semantics and gives the reservation a defined allocation set. |
| Encode and decode bytes | Useful for persistence or network transport, but introduces a wire schema, decoding costs and another buffer lifetime. It does not remove eligibility, type or reservation checks. |

The copy cost is deliberate and must be measured. A later retained-reference
optimisation must preserve this contract; queue correctness alone is insufficient
evidence for it.

## Exact data eligibility

The proposed runtime whitelist is:

| Data | Treatment |
| --- | --- |
| Unit, Bool, Nat, Int, Rat, Dec | Preserve exact values, including decimal representation and negative zero. |
| Str, Bytes, Path | Copy owned contents, preserving native path bytes; do not render or normalise them. |
| Duration, Instant | Preserve the existing exact value representation. This grants no clock capability. |
| Range | Copy its compact endpoints; never expand the range into elements. |
| Arrays, maps, sets | Recursively admit their logical contents; preserve order and existing key eligibility. |
| Records and variants | Preserve nominal identity, field layout and variant choice; recursively admit stored fields. Option and Result follow these rules. |

Reject Void, iterators, callables, State, worker endpoints, HTTP resources,
filesystem staging handles, digest/compression contexts and every other native
resource. Unknown future value kinds are rejected until explicitly reviewed.
Reject unsupported values at any depth. Read-only status or an immutable outer
record does not make a contained resource transferable.

Source eligibility concerns stored values. A phantom type parameter does not
store its argument. Conversely, a stored callback is disallowed even when its
signature mentions only data. A generic declaration must not gain blanket approval
from one admissible instantiation. Recursive generic traversal must distinguish
argument eligibility while terminating, using the same lessons as the endpoint
capture correction. Runtime validation remains mandatory for values produced by
saved bytecode.

The [acceptance reconciliation](worker-composite-acceptance-reconciliation.md)
records the corrected resource-phantom boundary. Snapshot eligibility derives
which generic parameters reach stored fields or variant payloads, using a bounded
least fixed point over declarations. Marker[Fn[Nat,Nat]] with only a Str field is
eligible; a record storing that callable remains ineligible. Regular and expanding
recursive declarations terminate without constructing an unbounded sequence of
type handles. Work-limit exhaustion rejects eligibility; it never grants approval.
Nominal identities still include every argument, including phantom arguments.

Legacy v9 artifacts can represent callable names as strings. Verified v10
execution rejects function-name text as callable authority; this transport
contract does not remove the legacy v9 behaviour. Runtime kind alone
therefore cannot establish data eligibility. Preserve ordinary Str values even
when their contents name a function; reject callable-typed slots regardless of
whether their runtime representation is a string or closure. The typed adapter
must not convert received text into callback authority. Saved-artifact validation
and invocation checks must enforce this boundary; if an artifact cannot establish
it, reject its typed adapter binding explicitly rather than guessing from text.

Language-created immutable data graphs are acyclic once State is excluded. The
native snapshot boundary must reject cycles and malformed container layouts
rather than recurse indefinitely. Shared acyclic subgraphs are allowed. A trusted
C embedder remains responsible for passing valid pointers; this contract does not
make arbitrary native memory safe to inspect.

## Snapshot construction and limits

The source adapter owns any input reference it retains, including before the first
service poll. A bounded task count does not bound the storage those references
retain: a tiny array prefix can pin a large backing allocation. Do not classify
an adapter-held reference as caller-owned memory merely because copying has not
started.

The prototype must establish either admission before the source operation
suspends, borrowing its input only during that call, or a separately budgeted
pre-admission hold covering the full physical storage retained by the input.
Prefer admission before suspension, avoiding a second retained-graph accountant.
Do not carry an uncharged original reference into the pending-operation state.
Any alternative must bound hidden backing storage and possible cache growth as
well as visible contents. This is an adapter implementation gate, not permission
to reuse the current byte adapter's input lifetime unchanged.

Admission has three stages, all on the owning service thread:

1. Validate the logical graph and compute its checked allocation charge using a
   bounded iterative traversal. Check node, edge, field/name and data-byte limits;
   avoid recursive C calls and integer overflow.
2. Reserve a message slot, its outcome/disposition storage and the complete payload
   charge before publishing anything. Budget failure returns a resource-limit
   outcome, with no queue mutation or retained payload.
3. Copy the admitted graph and publish the waiting send. Preserve sharing within
   one snapshot through a bounded memo table. On allocation failure, release all
   partial state, return every reservation and preserve fatal VM semantics.

At the admission decision, release every adapter-owned reference to the original
input on success, ordinary rejection and fatal failure. A pending send retains
only its charged snapshot and bounded control state. Delayed completion delivery
must not retain the original input or require it for retry. Cancellation before
admission and service teardown must release any pre-admission hold and its charge
without waiting for an event-ring slot. References independently retained by the
application remain outside the adapter's accounting.

The owner cannot interleave VM execution between planning and copying. State and
other mutable payloads are already disallowed. The planner and copier must agree
on layout and validate their resulting charge before publication.

Charge the snapshot's Value nodes, integer limbs, copied byte/string/path buffers,
record/variant names and field names, child-pointer arrays and reservation metadata.
Include terminators and required allocation capacity, with checked arithmetic.
Each distinct node copied within one message is charged once. Sending the same
source value twice creates two snapshots and two charges initially.

Keep schema-validation memoisation separate from physical copy deduplication.
Validate every distinct pair of value node and expected instantiated schema,
including refinement obligations. A node already checked as Str still needs its
nonblank refinement checked when reached through another field. Bound schema
pairs and refinement work as well as physical nodes and edges; rejection must
not depend on traversal order. Only copying and allocation charging use physical
node identity alone. Do not reuse the capture check's pointer-only visited set
as proof of schema conformance.

Copy only logical array contents into exact-capacity storage. Do not retain the
source array's backing allocation or hidden elements. Omit collection lookup
caches and disable their creation on snapshot-owned containers; ordinary reads
can use the existing uncached path. Existing non-snapshot values keep their normal
optimisations. This restriction needs explicit regression and performance tests.

Traversal workspaces have separate configured bounds and are included in owner
setup/working-memory accounting. A small payload limit must not permit an
unbounded validation worklist. Every edge counts towards traversal work even when
its destination node was previously visited. Reject an over-limit graph before
an unchecked allocation or counter increment.

The charge describes specified owned allocations, not allocator metadata, process
RSS, caller-owned source values or every temporary created by application code.
Fixed worker frames, queues, outcome records and traversal capacity have separate
owner budgets. Do not describe this as a whole-process memory bound.

## Reservation lifetime and aliases

A message slot and a payload reservation have different lifetimes. Removing a
message from the queue or acknowledging a receive ticket must not release the
payload charge while a handler, sink, State value or returned subvalue retains
any part of its snapshot.

Attach a shared reservation owner to snapshot-owned values. The reservation stays
charged until the last snapshot node is released. Returning a record field,
copying a container that retains a child, or retaining an array prefix must keep
that owner alive. Conservatively charging the entire snapshot for a surviving
small field is acceptable initially. Releasing a root alone is insufficient.

Do not attach a reservation to an immortal singleton: such values need a defined
non-owning treatment or a separately owned snapshot representation. Destruction
and rollback must remain allocation-free and compatible with iterative value
release. Reservation metadata may outlive the queue and service, so it must not
dereference them after destruction. Use an independently retained accounting
owner; closing it prevents new reservations but does not invalidate live data.

Before receive commitment, the queue owns the snapshot. After commitment, the
receiver's completion and eventual value aliases retain it. The owner keeps the
existing received-message lease until its transfer outcome is reconciled. Releasing
that lease drops the queue's reference; it does not forcibly clear the reservation.
Once its outcome is reconciled, releasing the lease frees its message slot even
when a received field keeps the payload charge active. Slot availability and byte
availability must therefore be reported and enforced independently.
Abort dispositions and cancellation must each release only their own reference.
Late result cleanup is safe after the service stops.

Derived application values are not automatically covered by the input reservation.
If the crawler retains a transformed response or output, it must admit a new
reservation before retaining that buffer. The later composed-progress design must
show how input and output reservations avoid a cycle where all workers hold input
while waiting for space that only those workers can release.

## Type identity and the source adapter

The [production verification proposal](worker-schema-verification-boundary.md)
recommends explicit artifact schemas and runtime concrete nominal identities.
An executable erasure regression shows why v9 code alone cannot recover phantom
arguments. The representation and compatibility work remain gates; the proposal
does not change the existing byte-only API.

Data eligibility and queue type identity are separate checks. An admissible
ProductContext cannot enter a queue declared for CatalogueContext merely because
both are records. A runtime record name alone does not identify its generic
arguments, refinements or complete field schema.

Recommend a queue-bound, compiler-produced payload schema for the first typed
adapter. Schemas must describe concrete instantiations, nominal identities,
container element/key/value types and variant alternatives. Recursive schemas
need bounded node references, not infinite expansion. Source refinements must be
validated or represented through an explicit checked construction path; silently
erasing them is not acceptable. The bytecode verifier must validate any new
descriptor section before native code uses it.

Concrete back-references alone do not cover expanding recursion, such as a
Nest[T] field containing Nest[[T]]. The prototype must use a bounded parameterised
schema representation with bounded instantiation/validation work, or explicitly
reject unsupported expanding forms during schema export or adapter binding.
It must not expand until memory is exhausted, erase the changing argument, or
accept a partial descriptor. State the supported forms and limits in diagnostics
and saved-artifact checks. The existing resource-eligibility traversal answers a
narrower question and is not evidence that concrete schema expansion terminates.

The development checkpoint above now exports these descriptors and binds concrete
schemas in saved artifacts without source files. Native owner registration selects
from those schemas; a source
caller cannot choose a replacement schema or return type for an existing endpoint.
The runtime validates the actual value against the selected schema and whitelist
before accepting it. Descriptor mismatch must not become a later handler trap.
A structurally well-formed descriptor for another payload type is still a
mismatch: verify its identity against the endpoint's bound schema before queue
commitment, independently of bytecode descriptor well-formedness.

Keep the current Bytes operations unchanged while resolving this adapter. Do not
add an unrestricted `receive[T]` whose caller can select T independently of the
queue. Public generic channels, new trait syntax and source task creation are not
selected by this proposal. The checkpoint uses `WorkerEndpoint[T]` internally;
public API and release allocation remain separate decisions.

## Queue and failure behaviour

Preserve FIFO commitment, cancellation before commitment, retained outcomes after
commitment, close-and-drain, abort dispositions and generation checks. Reuse the
shared completion arbitration across successful transfers and ordinary rejection.
Configured bounds and type/eligibility rejection remain distinguishable outcomes;
actual allocation failure remains fatal. Retrying completion delivery must never
copy or submit the original message again.

Cancelled receivers do not silently requeue transferred values. An owner must
reconcile the committed transfer and release its remaining references. Neither
normal completion nor cancellation may depend on allocating a new control record
or posting into the full data queue. A snapshot does not carry callback authority;
routes and scoped endpoints continue through their separate control interfaces.

## Implementation sequence and acceptance

First resolve the concrete-schema prototype and reservation-owner representation
together. Then implement snapshot admission, accounting, queue integration and the
typed source adapter as one coherent batch, using focused checks during development
and one final seed/full-validation cycle. Do not split delivery by individual
primitive type or claim the typed adapter complete from native payload tests alone.

Acceptance must cover:

- Catalogue and product contexts, nested records/variants/collections, exact
  numbers, paths and shared DAGs. Reject the wrong context before queue commitment.
  Execute compiled handlers after removing their source files.
- Every excluded kind directly and inside repeated generic/recursive containers;
  phantom parameters remain legal. Check both source diagnostics and runtime data.
- Legacy string-callable artifacts and ordinary text naming an existing function.
  Preserve the text, reject callable-typed payload slots, and prove received text
  cannot acquire callback authority, including execution without source files.
- Shared values reached through both plain and refined schemas, with valid and
  invalid refinements in both traversal orders. Charge each copied physical node
  once while checking every schema obligation. Reject a well-formed but mismatched
  endpoint descriptor before commitment.
- Regular recursive schemas and expanding Nest[T]/Nest[[T]] forms. Demonstrate
  bounded handling or explicit unsupported-form rejection, including saved
  artifacts, descriptor limits and schema-pair/refinement work limits.
- Hidden array backing storage, lookup-cache growth, large names and integers,
  arithmetic overflow, graph limits, cycles and malformed descriptors.
- Original inputs whose small logical prefixes retain large backing allocations.
  Drop the caller's last reference and exercise rejection, a blocked send, delayed
  completion, cancellation before the first poll and service teardown. Verify
  that pre-admission ownership is bounded and the original reference is released
  at the admission decision, independently of completion delivery.
- Sender aliases, received subvalues, State retention and derived containers.
  Drop each reference in different orders and verify the charge disappears only
  after the final snapshot reference, including after queue/service destruction.
  Demonstrate that releasing a reconciled receive lease frees its message slot
  while a surviving field keeps the byte charge active across service teardown.
- A saturated one-event ring with mixed successful transfers and rejections;
  full message, byte and traversal budgets; cancellation on both sides of
  commitment; abort while received leases survive; exactly one disposition.
- Allocation failure at each planning, reservation, copying and completion step,
  with no leaked charge or partial message publication.
- Preservation of byte-queue behaviour and ordinary collection optimisations.
  Measure snapshot cost and retained allocation charges for representative nested
  contexts, repeated aliases, many small fields and large response bytes.

Real sink durability/publication, crawler follow/admission policy and real host
cancellation remain later gates. The bounded application fixture covers
controlled acknowledgement/finalisation and composed request/response/output
progress; it does not substitute for those backend contracts.
No website publication or release allocation follows from this internal proposal.

## Historical proposal evidence, 6 December 2026

The observations below describe the original design-only revision. The native
development checkpoint above supersedes its implementation-status statements.

The [executable prototype](../../../tests/experiments/worker_payload/README.md)
checks alias lifetime and connects exported record/Str schemas to saved handlers
under a trusted-owner artifact pin. Its false-metadata control shows why structural
verification and matching bytes alone are not type proof. Production schema
verification and source endpoint integration remain open. Its README records the
exact subset, checks and remaining gates.

Source review at `7f7e1476` found that the current queue charges copied byte length
and releases that charge with its message lease (`worker_queue.c`). `value.c`
shares append backing storage, may build collection lookup indexes, and already
uses an iterative graph check for capture/State admission. That check provides
eligibility precedents but is not a retained-size calculator or a snapshot copier.
`value.h` carries erased runtime kinds; it does not supply the complete concrete
schema described above. These are implementation observations, not proof that
the proposed snapshot or schema mechanism already works. This change contains
design records only; validation is documentation/link checking and source review.
