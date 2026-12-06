# Composite worker payloads

Design proposal, 6 December 2026, for
[GI#789](https://github.com/sproates/panackelty/issues/789). This follows the
[source worker endpoints](source-worker-endpoints.md) delivered by
[PR #798](https://github.com/sproates/panackelty/pull/798). It specifies the next
transport boundary for review. The existing source operations remain byte-only;
this document introduces no implemented generic queue API or release allocation.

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

Language-created immutable data graphs are acyclic once State is excluded. The
native snapshot boundary must reject cycles and malformed container layouts
rather than recurse indefinitely. Shared acyclic subgraphs are allowed. A trusted
C embedder remains responsible for passing valid pointers; this contract does not
make arbitrary native memory safe to inspect.

## Snapshot construction and limits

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

The owner cannot interleave VM execution between planning and copying. State and
other mutable payloads are already disallowed. The planner and copier must agree
on layout and validate their resulting charge before publication.

Charge the snapshot's Value nodes, integer limbs, copied byte/string/path buffers,
record/variant names and field names, child-pointer arrays and reservation metadata.
Include terminators and required allocation capacity, with checked arithmetic.
Each distinct node copied within one message is charged once. Sending the same
source value twice creates two snapshots and two charges initially.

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
Abort dispositions and cancellation must each release only their own reference.
Late result cleanup is safe after the service stops.

Derived application values are not automatically covered by the input reservation.
If the crawler retains a transformed response or output, it must admit a new
reservation before retaining that buffer. The later composed-progress design must
show how input and output reservations avoid a cycle where all workers hold input
while waiting for space that only those workers can release.

## Type identity and the source adapter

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

These descriptors are not present in the current endpoint implementation. Before
committing to generic source signatures, prototype how the compiler exports and
binds a concrete schema, and how a saved artifact obtains the same schema without
source files. Native owner registration selects from those schemas; a source
caller cannot choose a replacement schema or return type for an existing endpoint.
The runtime validates the actual value against the selected schema and whitelist
before accepting it. Descriptor mismatch must not become a later handler trap.

Keep the current Bytes operations unchanged while resolving this adapter. Do not
add an unrestricted `receive[T]` whose caller can select T independently of the
queue. Public generic channels, new trait syntax and source task creation are not
selected by this proposal. Exact internal endpoint spelling and schema-export
mechanics remain implementation gates, not approved language syntax.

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
- Hidden array backing storage, lookup-cache growth, large names and integers,
  arithmetic overflow, graph limits, cycles and malformed descriptors.
- Sender aliases, received subvalues, State retention and derived containers.
  Drop each reference in different orders and verify the charge disappears only
  after the final snapshot reference, including after queue/service destruction.
- A saturated one-event ring with mixed successful transfers and rejections;
  full message, byte and traversal budgets; cancellation on both sides of
  commitment; abort while received leases survive; exactly one disposition.
- Allocation failure at each planning, reservation, copying and completion step,
  with no leaked charge or partial message publication.
- Preservation of byte-queue behaviour and ordinary collection optimisations.
  Measure snapshot cost and retained allocation charges for representative nested
  contexts, repeated aliases, many small fields and large response bytes.

Sink acknowledgement/finalisation, crawler follow/admission policy, composed
request/response/output progress and real host cancellation remain later gates.
No website publication or release allocation follows from this internal proposal.

## Evidence for this proposal

Source review at `7f7e1476` found that the current queue charges copied byte length
and releases that charge with its message lease (`worker_queue.c`). `value.c`
shares append backing storage, may build collection lookup indexes, and already
uses an iterative graph check for capture/State admission. That check provides
eligibility precedents but is not a retained-size calculator or a snapshot copier.
`value.h` carries erased runtime kinds; it does not supply the complete concrete
schema described above. These are implementation observations, not proof that
the proposed snapshot or schema mechanism already works. This change contains
design records only; validation is documentation/link checking and source review.
