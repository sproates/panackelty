# Typed artifact execution contract

Implementation proposal, 7 December 2026, for [GI#789](https://github.com/sproates/panackelty/issues/789).
This develops the [schema verification boundary](worker-schema-verification-boundary.md)
and the [composite payload contract](composite-worker-payload-contract.md), using
[the executable experiments](../../../tests/experiments/worker_payload/README.md).
It originated as a proposed semantic boundary. The current checkpoint below
records the subsequently implemented opt-in v10 path; later proposal and historical
slice sections preserve their original boundaries. They do not establish current
missing work or a release allocation. The
[current decision record](../../NEXT_RELEASE_STATUS.md#current-concurrency-decision-record)
consolidates retained performance evidence, unresolved costs and remaining gates.

## Current development execution checkpoint

The development compiler accepts PANACKELTY_EXPERIMENTAL_TYPED=1 for opt-in v10
standalone and resolved application check/compile/run commands. The default remains
v9. Whole-artifact and standalone input caches include the selected format in their
keys; typed compilation does not reuse v9 body, encoded-function or source-summary
caches. After a whole-artifact miss, a plain v10 build can reuse checked
modules and their emitted instructions from a separate private cache.
Mapped builds still reconstruct every body and source origin.
Package resolution and confinement remain owned by the existing launcher
and loader. Library-only checks retain their existing semantic-check route.
The launcher supports opt-in `disasm SOURCE.panack|ARTIFACT.bc` through the native
v10 verifier and diagnostic renderer, without executing the inspected program.
Opt-in source-map compilation and locate use a distinct local-replay-v10
profile, retaining exact artifact/source/map replay and declaration identities.
The compiler obtains verified instruction descriptions through bounded native
inspection over stdin; the inspected program is never executed. Direct
compiler-bytecode disassembly remains v9-only. This is development support,
not default-v10 promotion.

The typed writer now exposes compile_checked_typed_modules_with_sources as an
internal capture route, returning the same artifact bytes with FunctionSources
and emitted declaration names. Optional origin ranges travel with the sequential
writer state, using actual absolute PCs supplied during lowering. Child ranges
are recorded before parents, so the first origin for a PC wins. This preserves
nearest attribution through match assembly, loop jump patching, callbacks,
closures, generic widening and awaited calls. Generated function completion has
an explicit epilogue reason. Other entries conservatively identify typed lowering,
including conversions and control instructions attributed to their enclosing
construct. This does not claim a direct one-to-one source operation.

Each function permits at most one million origin ranges and four million visited
PCs during materialisation, alongside existing instruction/artifact limits.
Unmapped emission retains no ranges and does not materialise instruction origins.
The default writer remains v9. The public map integration now uses a shared
SourceMapView and distinct local-replay-v10 profile. It compares regenerated
artifact/source/map bytes exactly, resolves typed emitted names through declaration
identities and checks spans against loaded snapshots. Native inspection over stdin
verifies freshly emitted bytes and supplies instruction descriptions, with a
30-second deadline and 16 MiB input/output bounds. Listing coverage must match
every captured function and dense PC sequence. No foreign sidecar paths are opened.

The implemented public integration preserves these boundaries:

- Adapt v9 SourceMappedProgram and typed origins to a format-neutral map view;
  do not manufacture v9 instructions to stand in for typed instructions.
- Keep existing v9 sidecar bytes and command output stable. Give typed replay a
  distinct profile and compare regenerated artifact/source/map bytes exactly.
- Resolve selectors through loaded declaration identities and the typed emitted
  name map. Validate every retained span against its loaded source snapshot.
- Connect typed artifact validation and reverse instruction descriptions to the
  native verifier/inspection route without executing the inspected program.
- Test forward/reverse lookup, ambiguous names, unreachable functions, imported
  modules, Unicode positions, generated instructions, source edits, format
  mismatch, stale sidecars and output publication failures before exposing it.

The [application-completion fixture](worker-application-completion-acceptance.md)
now composes saved-v10 typed Response/Output/Ack transport with controlled sink
commitment, finalisation and shutdown. Eighteen schedules check pressure,
cancellation, identity, shared deadlines and ownership. This adds bounded
correctness evidence. The selected synchronous file-backend extension now adds
ten real-file schedules with normal/sanitizer checks and mutation sensitivity;
canonical make check passes in 1173 seconds. Broader durability and asynchronous host
cancellation remain separate backend contracts. Performance disposition and
default-v10 promotion remain open.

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
index; visit-state clearing and structural schema limits remain unchanged. The retention and full-selfcompile checkpoints below replace the
initial 8 MiB decoded-artifact allowance with a 256 MiB limit based on the measured workload.

The production compiler capacity assessment found 1,212 reached functions and
220 nominal declarations, requiring 1,432 binders. The former 1,024-binder bound
was insufficient; the nominal declarations fit the existing limit of 256. The
writer now distinguishes function, nominal and binder limits and reports counts.
Discovery permits up to 4,096 functions, matching the native function bound,
subject to the separate 2,048-binder bound. Its global 4,000,000-node work budget
is distinct from the emitted-instruction budget.

After that increase, production emission reached the long Boolean OR chain in
body_special_core_call. Iterative lowering now handles homogeneous left chains
without changing their lazy instruction layout. Mixed and right-nested bodies
still have the existing 64-level emission limit; schema depth remains 32. The
next production compiler attempt stopped at `digest_close` in the legacy digest
wrapper (1,212 functions, 220 nominals and 1,432 binders). The compilation cache and
package checksum callers now use checked Sha256Context values, preserving chunking,
finish consumption and error messages. Legacy-handle admission has not been widened.
The next attempt reached 1,213 functions, 223 nominals and 1,436 binders before the
37-way generated OwnedIntrinsic decoder exceeded body depth. Its generator now
uses the balanced dispatch already used for BodyNode, with one range check and
at most six dispatch comparisons. Wire values, invalid-input handling and reader
metadata are unchanged. The opt-in writer now emits the full production compiler
as a 1,683,621-byte v10 artifact accepted by
the VM verifier. That saved compiler checks and compiles the arithmetic example;
its output verifies and runs with the expected result. This is initial execution
evidence, not final bootstrap acceptance. Selected functional cases for records
and enums, ergonomic values, generic methods and CLI commands pass source,
compile and saved-bytecode execution with this compiler. The first selfcompile
attempt trapped with `invalid typed record construction`. A diagnostic build located
SCHEMA_LIMIT while resolving SourcePos in advance_position: the shared retained
schema/value budget holds 8,388,606 of its 8,388,608 bytes and rejects another
64-byte schema handle. This is budget exhaustion, not a record-type mismatch.
This identified retained metadata/value costs under compiler workloads as the next
transition obstacle. The compiler still emits v9 by default.
A standalone 51,803-byte source containing 2,000 trivial functions reproduces the
same budget exhaustion with the initial typed runtime; the ordinary v9 candidate
accepts it. The retention checkpoint below now accepts this workload as well.

Live zero-argument nominal handles now share a weak slot per declaration in the
same owner. The index has at most 256 slots, is charged in the owner allocation,
and owns no references. Resolution still validates binders and foreign arguments
before reuse; a closed budget rejects even a warm hit. Final iterative release
clears the slot before freeing the handle. Generic applications retain their
existing allocation and structural-comparison behaviour. Distinct values are not
interned, and every typed value header remains charged.

Diagnostic native runs on the same source and saved compiler measured retained
charges, not total process memory. All four measurement runs used a fixed 512 MiB
diagnostic ceiling, separately from the intermediate 128 MiB runtime allowance:

| Workload | Before sharing | After sharing |
| --- | ---: | ---: |
| Check 2,000 trivial functions | 19,235,502 bytes | 11,371,854 bytes |
| Selfcompile up to the next validation failure | 70,739,782 bytes | 41,307,398 bytes |

All four runs returned charged usage to zero at teardown. The first workload's
pre-sharing peak includes 8,958,752 bytes of typed value headers alone, so removing
duplicate schema handles cannot make the initial 8 MiB quota sufficient. The
retention checkpoint initially permitted 128 MiB of retained schema/value charges
per artifact, allocated on demand. That provisional allowance was 16 times the initial
profile and above the measured 70.7 MB pre-sharing partial compiler workload;
it was not completed compiler memory acceptance. Caller-selected native budgets,
schema wire/count limits, copied-payload accounting and worker snapshot quotas
are unchanged. Independently loaded artifacts have independent allowances; this
is not an aggregate process or service bound.

The rebuilt runtime accepts the smaller compiler reproducer and saved v9/v10
programs holding 262,143 distinct shallow-tree variants simultaneously. Native
exact-budget, owner-isolation, close, escaped-value and partial-failure tests pass;
normal and ASan/UBSan suites cover 6,828 allocation failures. The two source-test
iterations exercise release; native accounting and diagnostic teardown checks
establish that charges return to zero.

After the retention fix, selfcompile reached `normalize_line_breaks` with 43,175
tokens and stopped at the separate 65,536-visit value-validation limit. The runtime reported this as
`typed argument mismatch`, but diagnostic status was SCHEMA_LIMIT. A small source
passing 32,768 references to one `Cell(1)` value, produced by 15 array
self-concatenations, reproduced that work limit. Its 2,193-byte diagnostic baseline
peak counts retained schemas and typed headers, not the array backing storage.
Array constructors now maintain an allocation-free summary proving that all logical
elements carry the same checked nominal stamp and runtime kind. Append and concat
combine only proven logical prefixes. Runtime checking uses it only for a direct
non-generic nominal element contract, after schema preflight and the ordinary
first-element owner/type check. It borrows no extra reference and changes no type
identity. Generic applications, guards, structural-only checks, maps, sets, scalar
arrays and unproven arrays keep the existing traversal and work limit.

Snapshot copying preserves the summary with its exact copied element kinds and
retained stamps. A large aliased-array regression checks admission, copy and
post-copy runtime validation; a valid source must not become unusable after queue
publication. Snapshot planning/copy quotas remain independent.

Saved v9/v10 source cases cover 70,000 distinct records, 100 repeated boundary
checks, 140,001-element concatenations, alias arrays, enum variants and shared
append prefixes. The fixture fails at the old runtime boundary and passes after
the change. Native tests retain late-invalid, foreign-owner, untagged, mixed-kind,
generic, empty, closed-budget and exhausted-work controls. Native assertions pin
five validation visits for a large eligible array and distinguish a valid shorter
view from an invalid extension sharing the same backing storage.

Once the token-array boundary passed, full selfcompile reached the intermediate
128 MiB retention ceiling in effect_check_facts. A diagnostic-only 1 GiB run then
completed with 160,001,070 bytes of peak retained charges (152.59 MiB), returning
to zero at teardown. The normal runtime allowance is now 256 MiB, leaving about
103.4 MiB above that measured charged peak. This is not total process memory,
an aggregate service allowance or a change to the other bounds above.

The normal 256 MiB runtime repeated the complete selfcompile successfully. Its
1,601,911-byte v9 output verifies and is byte-identical to the ordinary candidate,
SHA-256 `dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8`.
The saved v10 compiler also produces the ordinary candidate's exact standard-library
conformance artifact; saved execution matches the existing expected output.
These are compiler execution-equivalence results. The default writer still emits
v9, the seed is unchanged, and the complete multi-stage bootstrap/default-writer
transition, composed concurrency and final acceptance remain pending.

Focused source-free v9/v10 fixtures check the real digest callers and every
intrinsic tag, including invalid and truncated input. The rebuilt ordinary
candidate passes the compiler-cache integration harness. All 4,033
module-binding/cache tests also pass through the ordinary probe seed.
The digest migration adds structured error conversion
around the same bounded native operations; it makes no throughput claim. The
decoder reduces worst-case tag comparisons from 37 to seven including the range
check, but end-to-end compiler
performance acceptance remains pending. These internal changes need no website
update before the existing release documentation work.

A local 200,000-call native API probe measured one-type schema resolution at
0.0808 seconds before and 0.00523 seconds after narrowing scratch resets; with
4,096 types it measured 0.0892 and 0.0692 seconds. These short microbenchmarks
support the scratch-reset change, not an end-to-end compiler performance claim.
The fixed scratch capacity is unchanged. The retained allowance at that earlier
measurement was 8 MiB; the retention checkpoint above records its later revision.

The compiler-helper source fixture produces 47 functions, 970 instructions and
17,460 bytes with v9, versus 18 functions, 456 instructions and 9,174 bytes with
the opt-in writer. This comparison includes existing reachability pruning and
format differences; it does not establish a runtime speed improvement. The new
exit epilogue is unreachable, and ordinary statement paths retain their existing
instruction cost. Wider performance acceptance remains pending.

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
The generic endpoint spelling is an internal v10 implementation contract; no public
generic channel or default artifact transition is introduced by this checkpoint.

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
Broader typed eligibility, sink acknowledgement and final acceptance remain
outstanding.

Review and recheck found no remaining implementation issues after shared-work
accounting and copy-phase limit regressions were added. Focused snapshot and typed
saved-program tests, native module regressions, ASan/UBSan, 56 snapshot and 25 queue allocation
failures and 2659 existing native fault cases pass. Bytecode validation passed in
82 seconds with its historical 15-second advisory; policy and browser source-bundle
checks pass. Full bootstrap/integration and representative performance acceptance
remain batch-end work. This internal development API has no published website impact.

Typed saved programs can now construct Unit, empty Bytes and Paths through the
existing pure standard-library operations. Path text/native constructors rebuild
canonical Result[Path,PathError] values and admit only EmptyPath or PathContainsNul
errors. Native non-UTF-8 paths remain valid Path values and retain their bytes.
The current-path constructor returns the lexical path `.` without accessing the
filesystem. Duration factories now have saved-program coverage through module
imports, using their already-supported numeric helpers.

Independent review found no correctness issues. Focused typed execution, native
module regressions, allocation sweeps, ASan/UBSan checks, repository policy and
browser source-bundle checks pass. Bytecode validation took 58 seconds, with its
historical 15-second advisory. Constructor calls reuse native value allocation;
the two additional result adapters use existing budgeted variant construction
and add at most two bounded schema searches per program verification. V9 behaviour
is unchanged. Final bootstrap/full integration and transport performance acceptance
remain batch-end work; no website publication is required for this opt-in change.

The opt-in typed writer now accepts loader-resolved module graphs through
`compile_checked_typed_modules`. It checks signatures, bodies and effects across
all supplied modules, then emits every entry function and its reachable direct
dependencies. Namespace imports, selective imports, re-exports and imported
generic methods retain declaration identity. Saved nominal metadata preserves
standalone, toolchain and manifest package/version identities. Source-only entry
points remain available; this does not change default v9 compilation.

Review and recheck found no remaining findings after adding package-version and
unused-dependency cases and correcting stale status text. Focused typed execution,
allocation sweeps, sanitizer module probes, bytecode validation, repository policy
and browser source-bundle checks pass. Bytecode validation took 55 seconds, with
its historical 15-second advisory. This adds compile-time module checking and
bounded dependency selection; saved execution uses existing instructions and
schema contracts. Full bootstrap/integration and transport performance acceptance
remain batch-end work. There is no published website impact.

Six native result adapters now enable core Path text conversion, joining and
filename extraction and construction, and Duration division in typed saved execution. Verification
requires complete canonical Result/Option/error schemas; execution reconstructs
only fresh results from these selected helpers. Tests cover exact error variants,
foreign or structurally changed schemas, wrong scalar payloads, cached-index
validation, escaped result lifetime and allocation rollback across all branches.
No new opcode or general untyped-value adoption is introduced. Other native
helpers, callbacks and composite transport remain outside this checkpoint.


Six scalar native helpers now connect core byte slicing, Duration
add/subtract/scale/ratio and Path inspection to typed execution. Retained checked
argument contracts drive conversion and preserve operand order and early exits.
Native Option/Result helpers beyond the six adapters remain excluded. These Path operations inspect values only;
they do not access the filesystem.


The opt-in writer now accepts explicit toolchain core source through
`compile_typed_source_with_core`. It checks core signatures, bodies and effects,
then follows direct declaration identities from project functions to retain only
reachable core functions. Core executable names use a separate prefix; recursive
and transitive calls retain their identities. Canonical `first()`, Option/Result
`value_or()`, string predicates, byte length and supported Duration projections
now execute from saved artifacts after both source inputs are removed. Core
nominal declarations retain toolchain identity, including PathError/DurationError
and ControlCharacterPosition. The original enum-only entry remains available for
standalone callers without a core-source input. Callbacks,
unsupported native helpers and broader transport acceptance remain pending.


Callback-free compiler-owned core methods now execute through saved typed
artifacts: array updates/length, text operations, byte operations, numeric
projections/division and Duration/Instant operations join the map/set methods.
Canonical registry signatures drive operand conversions, including generic
receiver arguments and the checked concatenation join. A fixed 40-operation
native allowlist preserves checked nominal boundaries and excludes callbacks. The default compiler still emits v9;
remaining core methods and broader transport acceptance remain pending.

An opt-in standalone writer now emits the bounded v10 record profile frozen in
[FORMAT.md](../../../src/bytecode/FORMAT.md#version-10-opt-in-checked-record-profile).
The native VM executes checked nested records, direct calls, checked returns and
field extraction from saved artifacts without source. Each typed record retains a
closed schema handle; its header is charged to that schema budget. The existing
record payload representation keeps rendering/equality unchanged, while nominal
argument checks distinguish untyped lookalikes and separately loaded universes.
Member checks now accept a stored nominal value only when its checked record
identity matches; ordinary untyped records remain ineligible.

The native profile now supports generic records and direct calls through opcode
25, with caller-scoped type expressions resolved into internal frame environments.
Ordinary calls and native entry cannot supply missing generic arguments. Independent
saved vectors exercise phantom types, nested nominal arguments, multiple hidden
arguments, synchronous/resumable passage and allocation cleanup. The source writer
now uses checked signatures and bodies for generic and non-generic programs,
preserving inferred/explicit arguments and lexical local identities. Source tests
cover contextual record literals, generic forwarding, nested stored records,
explicit returns, 64 generic parameters and the 32-level type boundary. Opcode 26
now connects compatible immutable nominal widening at locals, arguments, stored
fields and returns. Source identities remain intact; target records contain
recursively converted nominal children, and Nat-to-Int keeps the original numeric
representation. Work/depth/quota failures roll back partial conversions. Independent
vectors cover static verifier rejection and actual-value checks; native tests cover
aliases, lookup, lifetime and resource boundaries. Array/Map/Set runtime contracts
now validate checked nominal children and support recursive same-kind widening.
The source writer emits array literals and indexing, with conversions at element
boundaries. Map/set construction, persistent insertion/replacement and lookup now
compile through the canonical owned-intrinsic registry and a seven-operation native
allowlist. Typed boundaries still validate nominal contents; the native calls retain
children without creating identities or invoking callbacks.
Declared generic enums now support checked construction, exact-identity matching
and recursive payload conversion. Nested expression-valued source matches preserve
absolute branch positions and extracted identities. Canonical Option/Result use
pinned core declarations and typed constructors with per-artifact ownership.
Returning arms and supported propagation lowering check the enclosing function
result without an unreachable end jump. Conditional branches now preserve checked
value joins, statement results and early returns; terminal operands stop enclosing
operations and retain normal frame cleanup. Unary/binary operators and ranges
use existing native semantics; Boolean operators short-circuit. Local assignment
uses retained checker evidence and conversion before rebinding. Ordinary while/for
loops now preserve iterable evaluation, extracted nominal identities and nested
break/continue targets. Operand cleanup preserves values below the loop baseline.
Pattern-binding loops reuse checked matches, with repetition in the successful
arm and one-shot mismatch handlers in the enclosing scope. Statement-only match
arms are also supported. Scalar interpolation now uses the existing native
renderer, preserving expression order and scoped exits. Text/count limits and
NUL rejection for literal parts match the native representation. Core methods that need callbacks or unapproved native helpers, guarded and
mutable conversion rules remain unimplemented.
The profile excludes other async calls, indirect and other builtin calls,
guards and their conversions. It is one executable subset of the broader
contract below. Ordinary compiler output and the Panackelty artifact decoder remain
v9; the coordinated default-writer/bootstrap transition is still pending. Earlier
section-level checkpoints below retain their historical development limitations.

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
| Type expressions | Core types, collection and nominal applications, binder-scoped parameter references and bounded references for regular recursion. Every reference and arity must resolve; holes and unresolved source inference variables reject. |
| Function contracts | Ordinary parameter/result types, generic parameter count, effect and typed-entry capability. Every parameter reference belongs to its declared binder. |
| Conversion sites | Source and target type expressions, bound to the enclosing function's type environment. A site requests validation; its presence does not certify compatibility. |
| Worker bindings | Factory, handler and concrete payload type references, effect/arity requirements and the applicable data eligibility profile. Factory result, handler input and queue payload must agree exactly after declared conversions. |

Names identify declarations; indexes identify validated table entries. Reject
out-of-range indexes, unknown tags, trailing data, arithmetic overflow and budgets
before publication. A failed verification must invalidate all derived links and
publish no executable typed binding. Decoding, verification and host registration
remain separate failure stages.

### Development schema-section reader

The development branch implements `decode_schema` in the native decoder. It reads
one bounded declaration/type section into an owned schema. This internal section
layout is provisional until the complete artifact tables are frozen together in
FORMAT.md. It has no artifact version or independent file magic, is not accepted
by `decode`, and does not permit execution or worker registration. The compiler
and both executable artifact readers remain on v9.

All integers are unsigned big-endian. Five `u32` counts precede the tables, in
the order declarations, type expressions, argument indexes, fields and binders.
Entries follow in that same order:

| Entry | Encoding |
| --- | --- |
| Declaration | `u8` package kind; four names (package name/version, module, declaration); `u32` binder, field start and field count. |
| Type expression | `u8` kind; `u32` target, binder, argument start and argument count. |
| Argument | `u32` type-expression index. |
| Field | Name, then `u32` type-expression index. |
| Binder | `u32` generic arity. |

A name is a `u16` byte length followed by UTF-8 bytes, without an encoded terminator.
Embedded NUL and malformed UTF-8 reject. Package tags are standalone=0, manifest=1
and toolchain=2; type tags are core=0, nominal=1, parameter=2, collection=3,
endpoint=4, callable=5 and State=6. State descriptors require target zero and
exactly one invariant payload type argument. Callable target is the effect (ordinary=0, pure=1,
async=2); its arguments are up to 64 parameter types followed by exactly one
result type, so its slot count is 1 through 65. Other application limits remain
unchanged. Endpoint descriptors require target zero and exactly one payload type
argument; the opt-in writer emits this from WorkerEndpoint[T]. Core targets are
Nat=0, Int=1, Dec=2, Rat=3, Bool=4, Str=5, Bytes=6, Path=7, Unit=8, Duration=9 and
Instant=10, Range=11 and Void=12. Collection targets are Array=0, Map=1 and Set=2;
Array/Set have one element argument and Map has ordered key/value arguments.
The closed-binder sentinel is `0xffffffff`. Unknown tags reject.
The owner validator checks identities, references, arities, scopes and expression
depth after decoding; reading bytes alone does not establish a valid schema.

The section limit is 256 KiB. Table limits are 256 declarations, 4,096 expressions,
16,384 arguments, 4,096 fields and 2,048 binders. Names permit at most 1,024 bytes;
the aggregate copied text limit is 65,536 bytes including added NUL terminators.
Generic/field arities are bounded by 64 and expression depth by 32. Every byte must
be consumed. Counts and minimum encoded sizes are checked before allocation.

Transient decoding memory is separate from the retained schema quota: five arrays
bounded by those counts, plus a text arena bounded by the smaller of the section
length and 65,536 bytes. Their total allocation requests are at most 290 KiB on the
current 64-bit layout, excluding allocator overhead. They are freed before return,
on success and failure. The resulting owner copies the decoded metadata, is charged
to the caller's budget, and outlives both the input bytes and scratch storage. Failure
publishes no owner and preserves existing charges. A closed budget refuses new owners.
There are no new allocations or operations on the v9 decode/execution path.

Independent literal vectors cover decoding and resolution, every truncated prefix,
invalid tags/names/references, trailing bytes, count/text limits, exact owner quota,
retained owners, closed budgets and failure at every decoding allocation site. These
checks establish the section boundary only; typed instructions,
the artifact envelope and compiler emission remain outstanding.

### Development function-contract metadata

The native owner now accepts an optional function-contract table and a separate
parameter-type index table through `vm_schema_owner_create_with_functions`. This
extends the native representation. The basic constructor and `decode_schema` still
create owners without contracts; `decode_schema_with_functions` reads the separate
contract section below and validates both sections into one owner.

Each contract contains an executable function index, binder index, parameter slice,
result type-expression index and effect (impure, pure or async). Entries must be in
strictly increasing function-index order; gaps permit functions without contracts.
Every contract has its own binder, including zero-arity generic environments, and
cannot reuse a declaration binder. Parameter and result expressions must be closed
or scoped to that function, including generic parameters nested in nominal types.
The limits are 4,096 contracts/function indexes, 16,384 parameter indexes and 64
ordinary parameters per contract, subject also to the shared 2,048-binder limit.
These are development bounds for typed contracts; v9 function limits are unchanged.

Validation and copying are atomic with the schema tables. Both new arrays contribute
to the same retained allocation charge, with no additional allocation sites or
per-call work. They survive input teardown and remain charged until the last owner
reference is released. Function/type matching and guards do not run during copying.

`verify_schema_functions` checks that each indexed executable function exists and
matches the declared ordinary arity and effect. This structural check does not
verify typed entry paths, instruction operands, hidden environments or actual values.
The main verifier rejects schema-bearing programs even when signature matching
succeeds; the execution boundary cannot be enabled until those remaining checks are
implemented. The compiler writer, artifact envelope and typed execution are still
outstanding.

### Development function-contract section

`decode_schema_with_functions` accepts the declaration/type section and a separate
function-contract section, each with an explicit byte length. Both use unsigned
big-endian integers. The contract section begins with two `u32` counts: contracts,
then parameter-type indexes. Contracts follow, each containing five `u32` values
(executable function index, binder, parameter start, parameter count, result type)
and one `u8` effect (impure=0, pure=1, async=2). The parameter indexes then follow as
`u32` values. An empty section still has the eight-byte header. There is no implicit
absence marker or ignored trailing data.

The section is bounded by 160 KiB, 4,096 contracts and 16,384 parameter indexes.
Count bounds and exact encoded length are checked before contract allocation.
Unknown effects reject. Cross-section indexes, binder scopes and signatures are
validated by the existing owner constructor; neither section alone certifies a
contract. The sections must produce one owner atomically or no owner at all.
On failure all temporary storage is freed and existing budget charges are unchanged.

Temporary contract arrays request at most 160 KiB on the current 64-bit layout,
in addition to the schema reader's maximum 290 KiB. These separately bounded
temporary arrays are outside the retained-owner quota and are released before return.
The final copied contract and schema tables share one charged allocation. No new
decoding or allocation occurs on the v9 artifact path. This remains a provisional
internal section encoding, without an executable artifact version or compiler writer.

Independent byte vectors cover a sparse async generic signature, discarded source
buffers, resolution and structural verifier matching, every truncated prefix of
both sections, invalid indexes/scopes/effects, exact sizes, limits, empty contracts,
quota and closed-budget rejection. Allocation injection covers successful combined
decoding and rollback when the schema section is malformed after contract allocation.

### Development hidden call environments

`vm_schema_call_create` looks up a contract by executable function index, copies
and retains its exact hidden generic arguments, and resolves the ordinary parameter
and result schemas into one opaque `VMSchemaCall`. Arguments must be closed handles
from this schema owner, including unused generic arguments. Missing contracts,
wrong arity, foreign arguments or failed substitution reject before publication.
The environment is distinct from source parameters and operand-stack values.

The call owns its generic handles, resolved schemas and schema owner. Borrowed
getters permit explicit handle retention; either calls or extracted handles may
outlive Program, the host budget and each other. `vm_schema_call_resolve` resolves
another expression in that same environment, rejecting foreign binder references.
Budget closure prevents new calls/resolution while existing metadata remains readable.

One call allocation holds at most 129 pointers (64 generic arguments, 64 ordinary
parameter types and one result). Its header/storage and every resolved handle are
charged to the existing budget. Creation performs at most 65 bounded expression
resolutions using the existing reusable workspace. Call environments remain
independent; their live zero-argument nominal handles may share the owner's weak
index described above. Generic applications are not cached across calls.
Any partial allocation, substitution-depth or quota failure rolls back all new
charges. Exact quota, one-byte shortage, partial depth failure, repeated generic
handles, unused arguments and allocation-site injection have focused coverage.

These environments describe required types; they do not check actual ordinary
values, grant typed entry authority or make a schema-bearing program executable.
Execution-frame integration, compiler emission and value validation remain pending.

### Development collection schemas

The native expression model and section reader now represent Array, Map and Set
applications, alongside the non-generic Range core type. Collection applications
use the same backwards expression references, generic-scope propagation, bounded
depth, closed-handle resolution and retained ownership as nominal applications.
Array and Set require one type argument; Map requires two in key/value order.
Collection and nominal identities remain distinct even when target numbers and
argument handles coincide. Ranges remain compact values; metadata does not expand
their endpoints into elements.

These additions describe types only. They do not establish stored-value validity,
key eligibility, refinement obligations or queue admission. Unknown collection
targets and incorrect arities reject; mixed/foreign generic scopes and over-depth
applications retain the existing failure and rollback rules. There is no additional
v9 work or new workspace allocation; collection nodes use the existing charged
handle representation.

### Development nominal variant schemas

Enum groups now classify entries in the nominal declaration table. A declaration
without a group is a record; a group with zero variants is an empty enum. Enum
entries have no record fields. Groups are ordered by declaration index and partition
the variant table. Names are unique within each enum; payload expressions are
positional and must be closed or use that declaration's generic binder. Option and
Result use this same representation. Recursive nominal payloads may refer to their
own declaration without introducing a cycle in the type-expression DAG.

The full internal reader accepts schema, function and variant sections, validates
them together and publishes one copied, budgeted owner. The variant section contains
three big-endian u32 counts (groups, variants, payload references), then groups of
three u32 values (declaration, variant start, variant count), variants consisting of
a u16-length UTF-8 name and two u32 values (payload start/count), then u32 type
references. Trailing bytes, malformed text and invalid references reject atomically.
There are at most 256 groups, 4096 variants and 16384 payload references; each enum
and each variant payload is limited to 64 entries. Names share the existing 64 KiB
aggregate text limit across all sections, including terminators. The variant wire
section is capped at 192 KiB; combined reader scratch is bounded at 645 KiB on
64-bit hosts, separate from the final owner quota and fixed budget workspace.

Payload lookup takes a closed nominal handle and local variant/payload indexes.
It resolves the payload through that handle's own generic arguments, returning an
owned handle which can outlive its parent. Record-field lookup uses the same
owner-bound substitution and rejects enum handles.
Recursive field contracts resolve on demand, with existing depth and budget limits;
returned member handles retain their own ownership after the parent is released.
These operations describe expected types only. Record and variant construction,
stored-value checks, guards, compiler emission and typed artifact execution remain
pending. No artifact version or v9 behaviour changes.

A type expression may contain a function parameter until its call frame is entered.
A concrete typed value or worker binding may not. Resolution must produce a closed
schema or fail before construction/admission. Recursive references preserve the
complete identity rather than truncating generic arguments. Expanding instantiations
need bounded representation and work; forms outside the implemented model reject.

### Development scalar value checks

`vm_schema_scalar_accepts` checks an existing, valid VM scalar against a closed
core schema. Each core type requires its own runtime kind, except Int also accepts
Nat, matching `body_compatibility` in the compiler. The check leaves numeric kinds,
equality and key behaviour unchanged; it does not materialise a widened number.
It allocates and retains nothing and remains usable through retained handles after
budget closure. Native callers must uphold the existing Value constructor
invariants; this is not a validator for arbitrary C memory or corrupt payloads.

Void now matches only V_VOID for checked completion; argument and storage
boundaries reject actual Void data separately. NULL inputs, nominal and collection
schemas, resource kinds and V_CLOSURE reject. A Str representation alone cannot distinguish ordinary text from a legacy
callable name or confer call authority. This predicate does not create a nominal identity, validate composite
contents, perform explicit conversions or enable typed execution. The common
execution gate remains in place until construction and all entry checks exist.

### Development structural collection checks

`vm_schema_structural_check` extends scalar checking to nested Array, Map and Set
contents. A preliminary walk rejects unsupported nominal schemas even when a
container is empty. Map entries use ordered key/value contracts. A supported value
mismatch returns OK with a false result; an unsupported schema returns INVALID,
and exhausted work returns LIMIT. Every failure clears the result.

The check allocates nothing and uses bounded iterative stacks: at most 33 pending
schema pointers and 32 value frames. A single 65536-visit budget covers both schema
and value traversal, counting repeated aliases rather than trusting shared storage.
It reads logical collection contents only and does not copy or charge hidden backing
storage. Existing native Value invariants remain required. Retained schemas remain
usable after budget closure. Checking does not stamp values, infer nominal identity,
perform conversion, establish snapshot accounting or grant queue/execution authority.

### Development nominal construction-input checks

`vm_schema_record_fields_check` and `vm_schema_variant_payloads_check` validate
ordered candidate construction inputs against a closed nominal handle. They require
the correct record/enum category, an existing local variant and exact member count.
Each contract resolves in that handle's generic environment; temporary schemas use
the owner's quota and are released on every exit. Closed budgets reject these
operations, including zero-member variants. Values remain borrowed and unchanged.

All members share one structural traversal-work budget. Supported members are core
and collection schemas; a stored nominal member is rejected until checked runtime
identity exists. Wrong arity, category, null inputs or unsupported member schemas
return INVALID, supported value mismatches return OK/false, and quota/work exhaustion
returns LIMIT. Resolution allocation failures return NO_MEMORY. Every unsuccessful
check clears its result and preserves the pre-existing schema charge.

These are checks of proposed member values, not evidence that an ordinary record
or variant already has the requested identity. They do not construct or stamp a
value, validate refinement guards, implement conversion or enable typed execution.

## Instruction and runtime obligations

The following are semantic operations, not assigned opcode names or wire values.

| Operation | Verifier obligation | Execution obligation |
| --- | --- | --- |
| Typed record/variant construction | Valid declaration/type expression, legal constructor, exact field/variant arity and compatible instruction effect. | Resolve the closed schema; validate each stored value and enforce supported guards; publish an immutable typed value only after success. |
| Typed direct call | Valid function and type-expression references; exact ordinary and generic arities; legal effect edge. | Resolve hidden arguments into a fresh callee environment; validate actual parameter values against instantiated contracts before entering the body. |
| Any other entry to a typed function | Reject statically identifiable entry paths without a supported contract/environment bridge. | Before creating a typed frame, establish the verified callee, effect, instantiated parameter contracts and complete hidden environment, or reject without entering the body. |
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

Direct generic calls retain their hidden environments. Named non-generic function
references now carry checked callable contracts and support indirect invocation,
including through generic higher-order helpers. Captured anonymous functions retain
checked environments, including enclosing generic arguments. Generic named function
references still reject in this profile. Do not infer callable authority or generic metadata from an
ordinary string or silently fall back to an untyped call.

Legacy string-based callable invocation remains usable only within its existing
untyped contract. A typed entry point must not be reached through that path unless
an explicit bridge validates its ordinary arguments and supplies a complete legal
type environment. Received ordinary text never gains callback authority from its
contents. Closure/task frames and bridge failures need bounded rollback tests.

Apply one typed-frame admission rule to every invocation route, not only the new
typed-call instruction. The inventory includes ordinary CALL and AWAIT_CALL,
indirect calls, State transformation callbacks, retained HTTP callbacks, worker/task
dispatch and native host execution creation. No route may push a typed frame with
unchecked parameters, a missing environment or caller-selected schema handles.
Validate retained contracts and environments again as required at invocation;
registration alone does not prove that later actual arguments are valid.

Prevent callback authority from being recovered through an untyped helper as well.
For the initial typed eligibility profile, exclude legacy string-to-callable
resolution throughout the reachable call graph, including helpers whose eventual
callback target is untyped. Unresolved indirect edges cannot certify that exclusion.
Permit such mixed paths only after an explicit bridge carries callable authority
independently of received text and enforces the applicable contract. This is a
restriction on typed eligibility, not a change to ordinary v9 programs outside it.
Acceptance must cover received text passed through one or more ordinary helpers,
every entry route above, missing/foreign hidden environments and wrong actual
arguments. Include positive ordinary-program cases to detect accidental global
restrictions on existing callback behaviour.

## Compatibility, conversion and ordinary operations

Use the existing source compatibility relation for supported immutable conversions.
Do not infer safety for mutable aliases from its recursive generic compatibility
rule. Do not introduce arbitrary structural casts or new covariance rules for
worker messages; unsupported cases must reject at the typed boundary.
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

Preserve the representation-sensitive numeric baseline as well as equality between
aliases. At the reviewed v9 baseline, widening `Box(1)` from Box[Nat] to Box[Int]
leaves it equal to the original, but unequal to `Box(-(-1))`. A Map[Nat, Str]
containing key `1`, widened to Map[Int, Str], finds `1` but not `-(-1)`; inserting
the latter produces a second entry. Runtime equality distinguishes numeric kinds,
and hashing includes the kind. A target Int view must therefore not silently
materialise every retained Nat as a different runtime kind.

Capture these as differential source and saved-artifact cases before changing
representation. Compare original/widened values, independently constructed Nat/Int
values, lookup, replacement, insertion, cardinality and iteration. Exercise both
indexed and uncached map/set paths, with equal keys required to hash equally.
Numeric normalisation or correction of these existing behaviours requires a
separate explicit semantic decision and compatibility evidence; it is not an
incidental part of transport identity or stored-member conversion.

### Mutable State aliases

The reviewed compiler also permits State[Box[Nat]] to widen to State[Box[Int]].
An update through the Int alias can store Box(-1), after which a read through the
original Nat alias returns that negative value. This is existing source and saved-v9
behaviour, not evidence that immutable typed views can make writable covariance
safe. State's current data-eligibility check is not a cell payload-type contract.

The initial typed boundary must exclude this mutable payload widening. If typed
State retention is supported, each cell has one invariant closed payload contract
established at creation, retained independently of Program lifetime. All aliases
and every update path must respect that contract; a new alias cannot widen it.
An immutable snapshot read may undergo a supported conversion without changing the
cell or granting broader write access. State itself remains outside the transferable
payload whitelist.

Before committing an update, validate the proposed payload against the cell's
invariant contract, data eligibility and supported refinement obligations. A
rejection or allocation failure leaves the previous payload, identities and charges
intact and releases the rejected proposal. No untyped/native callback path may bypass
the check. Test both aliases and both release orders, reads before/after a rejected
negative update, successful compatible updates and teardown with retained cells.
Do not silently repair or redefine untyped v9 State compatibility in this delivery;
record that behaviour as a separate compatibility concern. Typed execution must
reject the unsound conversion rather than treating the old behaviour as its guarantee.

### General value and guard acceptance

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

Exercise the bootstrap transition explicitly. Run the retained v9 seed on the new
reader to build a compiler containing the new writer, execute that compiler to
produce a new-version compiler artifact, then require successive new-version
self-builds to reach the canonical byte-identical fixed point. Check the paired
VM/compiler tools at each stage, old-reader rejection of the new format and
unchanged v9 execution vectors. Keep the prior seed and toolchain available for
rollback until the transition and fixed point pass; do not infer bootstrap readiness
from decoder vectors or one successful new-format program.

Implement as one coordinated compiler/artifact/runtime delivery branch, using focused
checks while the mechanism develops. Do not split production type tags from their
constructor, extraction, call, equality and lifetime obligations. The acceptance
sequence is:

1. Freeze the versioned tables, canonical encodings, numeric resource limits and
   typed eligibility profile; add independent decoder/verifier vectors.
2. Carry checked generic arguments through production emission into internal frame
   environments; implement checked construction, calls, returns and conversion,
   including the common entry rule for all invocation routes.
3. Integrate transparent value/member behaviour and ownership, then bind snapshot
   admission to the same schemas. Exercise numeric representation compatibility,
   invariant typed State updates, unsupported forms and rollback explicitly.
4. Validate the full promised data whitelist, guards and callable boundaries before
   enabling general composite source transport. Keep broader queue/adapter/sink
   acceptance visible in GI#789; this contract alone does not complete it.
5. Refresh the seed after product edits settle; run artifact/oracle comparisons,
   the old-seed/new-writer transition and new-version fixed point, full local
   validation and applicable hosted acceptance once for the settled batch.

Required negative evidence includes fabricated wrapper records, missing/foreign
hidden arguments, wrong phantom instantiations with equal data, invalid fields under
a valid identity, unsupported guards, stale/foreign binding handles, untyped indirect
entry, metadata exhaustion and failures at every allocation boundary. Positive
coverage must include explicit/inferred generics, unused parameters, nested stored
arguments, regular recursion, all conversion sites, equal map/set keys, source-free
execution and aliases outliving Program/service/frame teardown.

### Performance analysis and optimisation before acceptance

Owner direction, 10 December 2026: GI#789 must include explicit analysis and
optimisation work to preserve earlier compiler and VM performance improvements.
The following tasks define acceptance work within this programme. The delivery
maintainer owns the measurements, fixes and evidence; the owner decides whether
remaining trade-offs are acceptable. Begin baseline capture before changing the
default writer, and repeat the comparisons on the final candidate.

The [initial audit, compiler measurements and profile](../../../tests/VALIDATION_PROFILE.md#gi789-compiler-and-vm-performance-investigation-10-december-2026)
are recorded. They identify open current-v9 time/memory and v10 execution costs;
schema-resolution optimisation and separate v9 memory attribution are next.
This completes neither the workload matrix nor performance acceptance.

The [first remediation checkpoint](../../../tests/VALIDATION_PROFILE.md#gi789-schema-resolution-remediation-10-december-2026)
removes leaf graph work, unnecessary scratch clearing and guard-base rebuilding.
Paired compiler measurements and the allocation-size control are recorded there,
with normal/sanitizer checks and independent review. The change is a development
improvement; remaining ordinary/typed costs and final acceptance stay open.

The [compact-header checkpoint](../../../tests/VALIDATION_PROFILE.md#gi789-compact-value-header-and-code-placement-investigation-10-december-2026)
reduces Value from 88 to 80 bytes on the measurement host, lowering full-compiler
median RSS by 62.22 MiB (10.7%) for v9 and 59.03 MiB (10.2%) for v10. Timing
ranges overlap; no speedup or parity is claimed. Separately linked v9 controls
show a 1.2% median difference rather than the earlier 5.8%, without proving its
cause. Remaining ordinary/typed execution costs and final acceptance stay open.
Matching v9/v10 profiles and broader workload comparisons are next; default-v10
promotion remains held.

The [cleanup and HTTP classification checkpoint](../../../tests/VALIDATION_PROFILE.md#gi789-empty-cleanup-calls-10-december-2026)
removes empty metadata cleanup calls, releases only resolved generic arguments
and rejects unrelated HTTP operation names before table lookup. Reviewed failure/
retry and exact-ID tests pass. Separate paired series show modest reductions:
cleanup v9/v10 wall medians improve 2.1%/1.5%; the HTTP follow-up v10 median
improves from 26.46 to 25.52s (3.6%). The latter also changes v9 timing despite
v9 skipping that runtime classifier, so code-placement/measurement uncertainty
remains explicit. All 27 compiler outputs are identical. Final v10 still takes
24.9% longer than v9 in the follow-up. Contract construction/allocation is the
next measured target; broader comparisons and final acceptance remain open.

The [live core-handle checkpoint](../../../tests/VALIDATION_PROFILE.md#gi789-live-core-handle-sharing-10-december-2026)
shares existing immutable core handles within each owner, with a charged
104-byte owner index on this host and no retained handle cache. Native, complete
typed-execution and focused sanitizer checks pass after independent review.
Paired v10 median time falls 25.58 to 24.61s (3.8%) and retired instructions
fall 3.9%; all 15 compiler outputs match. Ordinary-v9 median is 1.6% slower,
and RSS medians rise slightly within overlapping ranges. Those concerns remain
open. Final v10 is still 17.6% slower than v9 in this series.

The [cached-build and saved-workload follow-up](../../../tests/VALIDATION_PROFILE.md#gi789-cached-builds-and-saved-workloads-10-december-2026)
records 120 observations across three rotated series, including 750 hello
launches in 15 timed batches. All expected outputs and cache reference bytes
match. Against the preceding VM, typed retained-tree, cold-cache and edited-build
medians fall 8.1%, 5.4% and 8.5%; typed arrays show no improvement. Current typed
execution still takes 33.7% longer than v9 on repeated trees, 21.3% on arrays,
and 18.6%/18.0% on cold/edited builds. Warm builds take 0.04–0.07s, too close to
timer resolution for fine percentage comparisons. Ordinary-v9 time/RSS concerns
remain open. Performance acceptance, final full validation and default-v10
promotion remain held.

The [constructor scratch checkpoint](../../../tests/VALIDATION_PROFILE.md#gi789-constructor-operand-scratch-10-december-2026)
removes temporary heap operands for constructors of up to eight members and
shares their dispatch block. Reviewed boundary/ownership tests and 7,192 allocation
failures pass normally and under sanitizers. Final paired tree medians improve
1.1%/1.7% for v9/v10 and arrays improve 7.9%/3.3%. All 80 observations across the
initial, follow-up and final series retain correct outputs. Final compiler wall
medians are +0.1%/-1.2%, with instruction counts +0.5%/+0.1%; the earlier mixed
compiler results remain visible, so compiler speed is inconclusive. Ordinary-v9
concerns, performance acceptance and promotion remain held.

The [live call-contract checkpoint](../../../tests/VALIDATION_PROFILE.md#gi789-live-call-contract-sharing-10-december-2026)
shares immutable nongeneric environments only while callers retain them, with
charged owner-local weak slots. Reviewed quota, lifetime and failure/retry tests
pass; existing work limits and value checks remain intact. All 36 measured outputs
match. Typed tree median time improves 12.0%, with instructions down 12.1%; compiler
v10 time improves 1.2%, with instructions down 1.8%; arrays are unchanged. Ordinary
v9 medians worsen 1.4–2.4% with overlapping ranges, so that concern
remains open. A [separate balanced v9 follow-up](../../../tests/VALIDATION_PROFILE.md#gi789-controlled-v9-follow-up-10-december-2026)
checks all 48 measured outputs and six warm-ups: tree median improves 2.28%,
but arrays/compiler worsen 1.43%/1.10%. Pair directions are mixed and ranges
overlap; instruction medians change by less than 0.1%. This does not establish
no regression. A fresh typed compiler profile confirms residual call setup and
value/allocation work. The [lookup experiment and partial layout control](../../../tests/VALIDATION_PROFILE.md#gi789-typed-function-lookup-10-december-2026)
retain all 64 correct measured outputs. Name-based typed lookup is rejected:
compiler median time worsens 6.12%, with no demonstrated tree/array benefit.
The runtime returns to its preceding baseline; useful entry regression tests stay.
Partial-layout v9 array/compiler medians improve 1.43%/1.05%, so the preceding
slowdown does not repeat there, but causal attribution and final v9 acceptance
remain open. This led to the direct-call index work below.

The [verified direct-call index checkpoint](../../../tests/VALIDATION_PROFILE.md#gi789-verified-direct-call-indices-10-december-2026)
reuses the existing instruction field after verification, with bounds and exact
pointer checks before callee access. External entry and owner/value checks remain.
Reviewed cache/re-verification regressions and full native, sanitizer, fault and
typed execution checks pass. In 48 paired observations, typed compiler median
time improves 3.76% with instructions down 0.78%; typed trees improve 1.19%,
and typed arrays are unchanged. V9 compiler median time worsens 6.16% in that
matrix; a separate six-pair follow-up plus two warm-ups gives effectively
unchanged time (-0.26%), so the slowdown does not repeat there. Both series
remain visible and ordinary-v9 acceptance is still open. Retain the candidate
on the development branch and audit residual typed value-validation/metadata
work next. Performance acceptance, final full checks and promotion remain held.

The subsequent [schema fast-path experiment](../../../tests/VALIDATION_PROFILE.md#gi789-schema-fast-paths-10-december-2026)
was rejected. Three shortcuts reduced typed compiler instructions by 1.33%,
but a warmed 60-launch comparison (12 warm-ups, 48 measured observations)
showed ordinary-v9 compiler median wall time up 3.97%, slower in all four pairs.
Typed compiler wall time improved only 0.42%, with mixed paired results.
The runtime is restored to the preceding direct-call index checkpoint; exact
work-limit, resolution and allocation-order regression tests are retained.
The evidence does not establish a cause for the slowdown. Repeated generic
environment validation during call construction remains a candidate for audit,
not an implemented optimisation. Acceptance and promotion remain held.

The [call-environment validation experiment](../../../tests/VALIDATION_PROFILE.md#gi789-call-environment-validation-10-december-2026)
also failed to improve performance and was rejected. Its fixed warmed series
shows typed compiler median time up 0.90%, slower in all four pairs, with
instructions up 0.09%. The previous runtime is restored; maximum-arity, public
validation and allocation-rollback tests are retained. Normal/sanitizer and
complete typed-execution checks passed for the candidate. The next bounded
experiment is terminal equality: assembly confirms traversal-stack setup before
simple comparisons, but its cost and any benefit from separation are unmeasured.
Exact comparison and allocation behaviour must remain unchanged. Performance
acceptance and promotion remain held.

The [terminal equality investigation](../../../tests/VALIDATION_PROFILE.md#gi789-terminal-equality-10-december-2026)
tested two distinct implementations; both were rejected. The first slowed
compiler medians 7.81% (v9) and 5.90% (v10). The second variant inlined its
classifier but still worsened medians 5.74% and 4.54%, despite lower instruction
counts. Separate focused tests showed terminal gains but
continued deep-equality losses. The runtime is restored; endpoint, mixed-value
and exact traversal-growth regression tests are retained. Next, characterise
root kinds, terminal decisions, nested visits and depth/allocation frequencies
in the retained compiler workloads before another refactor. Diagnostic counts
will require byte parity and are not performance evidence. Acceptance remains open.

The [compiler equality census](../../../tests/VALIDATION_PROFILE.md#gi789-compiler-equality-census-10-december-2026)
now supplies that diagnostic evidence. Four runs per probe preserve exact compiler
bytes and base counts: 170,571,073 calls, 132,466,511 structural roots, at most nine
live traversal frames and no traversal-growth allocations. The record-name
refinement accounts for all eligible roots; declaration and module identity
labels contribute 99.79%. Repeats agree within each format; v9 and v10 use
different raw label spellings but have the same counts. Counts are main-thread
events, not timings or source-call attribution. The next bounded experiment is
a name-mismatch prefilter in the two signature-array lookups, retaining full
identity checks and last-match behaviour. No product change or speed-up is claimed
here; performance acceptance and promotion remain held.

The [signature lookup experiments](../../../tests/VALIDATION_PROFILE.md#gi789-signature-lookup-experiments-11-december-2026)
reject both rewrites. Name-prefilter compiler medians worsen 7.14% (v9) and
7.31% (v10); reverse indexing fails its separate v9 screen. Original compiler
source is restored, with 24 lookup regressions retained and all 4,057 focused
assertions passing. A subsequent entry/return observer identifies 61,101 body
lookups over 1,655-entry arrays, totalling 101,122,155 full-scan comparison
opportunities; emission lookup contributes 360,790. Both baseline formats agree
and preserve exact output bytes. Counts are not timings or proof of shared array
identity. Next, assess an immutable name-bucket index bound to the exact signature
set and shared through body contexts, preserving full identity and last-match
selection while measuring construction and retained memory. No optimisation is
retained from this checkpoint; acceptance and promotion remain held.

The [shared body-signature index](../../../tests/VALIDATION_PROFILE.md#gi789-shared-body-signature-index-11-december-2026)
is retained as a development improvement. One immutable index per complete checking
pass is shared through guards, bodies, effects and derived contexts; lookup keeps
full identity and last-match behaviour. All eight measured compiler pairs improve:
v9 medians fall 19.050 to 12.970s (31.92%), and v10 22.455 to 16.765s (25.34%).
All outputs are byte-identical. The v10/v9 median gap nevertheless grows from
3.405 to 3.795s (29.26% over indexed v9), and v10 peak RSS median rises 8.84 MiB
(1.71%, with overlapping ranges). These concerns remain open. Focused suites pass
4,071, 467 and 14 assertions; the saved v10 fixture passes 32. Candidate v9
self-compilation and the rebuilt typed writer preserve exact compiler bytes.
Next, attribute typed work in index construction and repeated lookup before
another rewrite. Final seed/full validation, broader performance acceptance and
default-v10 promotion remain held.

The subsequent [schema attribution census](../../../tests/VALIDATION_PROFILE.md#gi789-typed-schema-attribution-11-december-2026)
finds one index construction and 61,101 lookups, with no collection traversal
inside the lookup hook intervals. Two repeats per format agree exactly and all
four compiler outputs match the frozen baseline. The typed workload makes
126,017,375 schema-resolution calls and 31,106,671 successful handle allocations;
more than 99% of each occurs outside the selected construction/lookup intervals.
These are overlapping event counts, not elapsed-cost attribution. Four native
profiles retain exact outputs but fail their endpoint-coverage gate, so their
resolver/allocation call chains are exploratory evidence only. A second repeated
census identifies 3,324,410 allocations (10.69% of the total) within requests
that could reuse an already-retained call result. This selects a bounded reuse
trial; it does not predict speed-up. Performance acceptance remains open.

The [retained call-result trial](../../../tests/VALIDATION_PROFILE.md#gi789-retained-call-result-schemas-11-december-2026)
reuses an existing result handle without new persistent storage, preserving
ordinary resolution on misses and failed retains. Full normal native-unit and
native-fault suites pass, including 7,142 injected allocation failures; focused
sanitizer schema checks also pass. All 20 compiler outputs match exactly. In the
four paired rounds, v10 median wall time falls 16.635 to 16.520s (0.69%) and retired
instructions fall 1.00%; wall time improves in three pairs and rises in one.
V9 wall changes split evenly in direction, with medians 12.750 and 12.725s.
This is a small development improvement, not a general performance guarantee or
proof of no v9 regression. V10 median peak RSS falls 0.82% in this series, which
does not resolve the earlier memory concern. The typed median remains 29.82% above
v9. Next, quantify repeated resolution during record-member validation and call
construction before choosing another optimisation. Final seed/full validation,
wider performance acceptance and default-v10 promotion remain open.

The subsequent [resolver-origin census](../../../tests/VALIDATION_PROFILE.md#gi789-resolver-origin-attribution-11-december-2026)
finds 27,782,261 remaining handle allocations in the fixed typed compiler workload.
Record-field resolution accounts for 12,955,799; call-construction parameters and
results account for 7,435,062. Closed collection-root requests account for
16,838,227 allocations across all origins (60.61%), including their descendant
handles. Two diagnostic repeats agree exactly and preserve the frozen compiler
output. These counts motivate a bounded trial of weak sharing for closed compound
roots; they are neither live-hit counts nor predicted runtime savings. The trial
must preserve generic binding and weak-slot cleanup, keep per-handle storage
unchanged, and demonstrate useful reuse and whole-workload performance before
retention. Performance acceptance remains open.

The [closed-root sharing trial](../../../tests/VALIDATION_PROFILE.md#gi789-closed-compound-root-sharing-11-december-2026)
now demonstrates 13,917,409 live hits and 51.04% fewer schema-handle allocations
on the fixed typed compiler workload. Full normal and sanitizer native suites
pass. The first ordinary-link timing series improved v10 but slowed v9 and was
not retained as-is. A separate sharing-plus-schema-last comparison improves
v10 median wall time from 17.415 to 16.590s (4.74%), with all four pairs faster.
V9 medians are 13.420 and 13.280s, with mixed pair directions; its median peak
RSS rises 5.97 MiB (1.14%), which remains an unresolved memory observation.
This supports provisional development retention, not programme acceptance.
Typed execution remains 24.92% above v9 in this series. Next, attribute the
remaining typed execution cost and assess the memory observation; final
seed/full validation, broader performance acceptance and default-v10 promotion
remain open. No website or release-publication change is involved.

The [post-sharing investigation](../../../tests/VALIDATION_PROFILE.md#gi789-isolated-core-structural-check-11-december-2026)
retains four valid interior profiles and two identical work censuses. Scalar
roots account for 25,956,611 structural checks; only 5,749 eligible child visits
find a live weak slot. This favoured an isolated scalar trial over broader child
sharing. That trial is rejected: typed median wall time rises 4.32%, with three
of four pairs slower and effectively unchanged retired instructions. The
retained runtime is restored exactly; additional scalar regression tests remain.
Four separate v9 memory diagnostics observe no main-thread schema owners and
only small, mixed live-allocator differences at execution return and cleanup.
They neither explain nor erase the earlier RSS observation. No further runtime
trial is selected here. Representative workload, memory, worker and final
programme acceptance remain open; no default-v10 promotion is authorised.

The owner-directed [bounded representative assessment](../../../tests/VALIDATION_PROFILE.md#gi789-bounded-representative-assessment-11-december-2026)
now completes all 63 cells with exact outputs and expected cache traces. Both
ordinary runtime arms use the same current indexed v9 compiler; this isolates
runtime changes rather than comparing different compiler implementations.
Uncached medians are 13.29s historical, 13.83s current v9 and 17.04s current v10.
Across uncached, empty-cache and edited builds, current ordinary wall overhead is
3.5–4.1% and peak-RSS overhead 9.5–13.9%; v10 adds 23–27% wall time over current
v9 while using 3.9–6.0% less peak RSS. Tree/array typed costs remain visible too.
Unchanged cached builds measure 40/40/50ms, too coarse for a precise ratio claim.
Five existing worker correctness selections pass, but the current native task
owner is single-threaded/cooperative and source adapters expose send/receive,
not owner creation. Representative worker throughput, latency and scaling remain
unmeasured. Three repetitions per scenario provide descriptive evidence, not
statistical confidence or general acceptance. No runtime change or further
optimisation trial was made; performance acceptance and default promotion remain
explicit owner decisions.

1. **Audit earlier optimisations.** Identify the relevant compiler and VM changes
   from history and their regression cases. Check array prefix sharing and copy
   behaviour, compiler caches, verifier traversal, call dispatch and allocation
   behaviour, plus any other affected optimisation found in that audit. Record
   which benefits remain demonstrated and which need new evidence.
2. **Establish comparable baselines.** Compare the same workloads under the
   pre-concurrency VM and the current VM using compatible v9 artifacts, then
   compare v9 and v10 on the current VM. This separates common runtime overhead
   from typed execution overhead. Pin revisions, compiler artifacts, build flags,
   hardware, inputs and cache state. Where a historical revision cannot execute a
   workload, use a compatible common case and state the coverage gap. Historical
   timings from different machines or sources are context, not paired evidence.
3. **Measure compiler and VM workloads.** Include full compiler self-compilation,
   standard-library compilation, small incremental changes and unchanged cached
   builds. Separate cold application caches from warm caches without claiming an
   operating-system cold start unless controlled. Measure saved-program startup
   and representative execution, including construction, field access, generic
   calls, conversion, equality/key lookup and large collections. For concurrency,
   measure snapshot admission, queue throughput and latency, backpressure, worker
   scaling, cancellation and drain/finalisation once those paths are available.
   Compare equivalent work and report isolation/copy costs explicitly.
4. **Profile and optimise measured costs.** Record elapsed and CPU time, peak RSS,
   allocation counts/bytes where instrumentation permits, retained schema charges
   and post-teardown retention separately. Attribute material costs to validation,
   schema resolution, metadata lifetime, copying or scheduling before selecting
   fixes. Investigate repeated traversal, avoidable allocations and algorithmic
   scaling. Preserve verification, exact semantics, isolation, cancellation and
   resource bounds; raising a budget is not an optimisation result.
5. **Verify improvements and decide acceptance.** Use repeated, alternating runs
   with controlled background load; retain commands, raw samples, spread and
   output-equivalence checks in the evidence linked from
   [VALIDATION_PROFILE.md](../../../tests/VALIDATION_PROFILE.md). Review fixes
   independently, address findings, rerun affected comparisons and add meaningful
   regression coverage. Repeat the representative end-to-end comparisons after
   the final writer/seed transition and product changes settle. Keep each material
   regression visible in the [RM#123 scorecard](standing-performance-engineering--ongoing.md#rm-123)
   with its responsible role, next action and proposed disposition. Unresolved
   regressions require explicit owner acceptance; silence, passing correctness
   tests or an invented numerical threshold do not establish acceptance.

The current byte-identical self-compilation result establishes execution
equivalence, not performance parity. The observed 160,001,070-byte typed charge is
metadata/value-header accounting, not RSS or a measured increase over v9. The
256 MiB limit remains a runtime bound, not a performance acceptance target.
The development implementation still requires the batch-end seed transition,
full validation and this performance acceptance.
Website publication and release allocation remain outside this checkpoint.

### Performance remediation delivery plan

Owner decision, 10 December 2026: the measured overhead is rejected. Small
overhead for ordinary programs is the objective; the current results are not an
accepted trade-off. Performance remediation is the next priority within GI#789.
Hold default-v10 promotion until the owner accepts the evidence. This plan
refines the acceptance checklist above without creating a separate programme.

The first observations are 18.95s historical-v9, 21.49s current-v9 and 42.65s
current-v10 median compiler-source compilation, with 460.56, 574.44 and 571.75 MiB
median peak RSS respectively. These are exploratory measurements, not universal
language performance figures. The delivery maintainer owns the work below.

#### Bounded acceptance assessment, 11 December 2026

The owner agreed to move from open-ended micro-optimisation to a bounded
representative assessment. Hold the retained runtime implementation steady and
make no further optimisation trial part of this assessment. This changes the next
work, not the outstanding acceptance decision or default-v10 promotion gate.

Use a fresh three-variant comparison: the pre-GI#789 runtime with the current
indexed v9 compiler, the retained current runtime with exactly that same v9
compiler, and the current runtime with the corresponding v10 compiler. The first
retained historical run must establish compatibility; do not assume that an old
runtime can execute the newer compiler. Separate historical-to-current ordinary
runtime effects from current v9-to-v10 effects. Earlier faster end-to-end compiler
results include compiler improvements and are not proof of zero runtime overhead.

The fixed comparison covers uncached compilation, empty application cache,
unchanged warm cache, an isolated edited incremental build, saved-program startup,
retained-tree construction and collection-heavy execution. Use three predeclared
position-balanced rounds, unchanged artifacts and exact output checks. Preserve
all attempts, raw observations and spread; do not pool older runs, replace adverse
observations or invent a numeric pass threshold. Application-cache state is not
an operating-system cold-cache claim. Startup launch latency is separate from
steady execution, and three repetitions provide descriptive evidence rather than
statistical confidence.

Assess the existing worker scheduling, snapshot, queue, cancellation and drain
contracts separately. The current task owner executes cooperatively on one thread;
source adapters expose send/receive but not owner construction. Native-host
1/2/4-task comparisons can assess scheduling and transport overhead against fixed
serial work, if a matched fixture is available. They cannot demonstrate multicore
CPU scaling. Missing source/API or parallel-execution coverage must remain visible,
not be replaced by prototype measurements or implementation added to this task.

Complete fixture preparation and correctness checks before timed runs. Run all
benchmarks serially without other project builds/tests. Review the complete
results independently and present the remaining time, memory and worker gaps for
an explicit owner decision. A material regression may justify a separately scoped
fix; this assessment does not automatically start another optimisation loop.
Final bootstrap/full validation and release permissions remain unchanged.

The fixed assessment is complete; its [results and coverage limits](../../../tests/VALIDATION_PROFILE.md#gi789-bounded-representative-assessment-11-december-2026)
are recorded. It did not select another optimisation or satisfy the outstanding
worker-performance and explicit-owner-acceptance gates. Do not rerun this plan
automatically as a new tuning loop.

The numbered sections below preserve the earlier remediation plan. This bounded
assessment supersedes their next-work sequencing, including the old candidate
selection and instructions to begin further optimisation. Their correctness,
measurement and explicit-acceptance requirements still apply.

#### Cooperative worker pipeline assessment, 11 December 2026

The owner agreed to stop speculative micro-optimisation and continue with the
remaining worker assessment. The next deliverable is a bounded measurement of
useful processing through the existing native-owned service. Runtime semantics,
the default artifact version and the performance acceptance gate stay unchanged.
The [completed assessment](../../../tests/VALIDATION_PROFILE.md#gi789-cooperative-byte-pipeline-assessment-11-december-2026)
now records all 16 successful runs. Median native time is 0.533s serial and
1.105/1.584/1.801s with one/two/four cooperative handlers. These material costs
remain unresolved; passing correctness checks does not accept the performance.

The existing source endpoint fixture already runs a producer, two handlers and a
consumer through two byte queues. Extend that shape to persistent handler loops
with a fixed total number of input records. Do not create a group for every job:
task slots are fixed admissions, and repeated group setup would answer a different
question. Native code supplies the owner and opaque endpoint capabilities; actual
payload processing remains compiled Panackelty code.

Use a deterministic batch-processing workload: decode UTF-8 records, normalise
their text and encode a result containing the input ID.
The serial and queued paths must call the same processing function, consume the
same input bytes and check every expected output. This represents local record
processing inside a service pipeline, not HTML parsing, crawling, network I/O or
durable storage. A checksum alone cannot establish exact output equivalence.

Compare direct serial processing with one, two and four persistent cooperative
handlers. Choose a total record count divisible by four and give each handler an
exact N/W receive/process/send quota. The serial case processes the entire batch
in one compiled loop, with equivalent result collection and checking placement;
N separate native calls would add a different dispatch cost. Keep total work
fixed when handler count changes. Describe the direct
comparison as the cost of opting into transport and scheduling: serial execution
does not provide queue isolation. Add a serial copy control only if it can reproduce
the queue's actual copy boundaries; otherwise state that copying and scheduling
costs have not been separated. Do not equate a shallow retained alias with a copied
payload. These comparisons cannot establish multicore speed-up or regression
against an earlier runtime without a compatible historical worker baseline.

Before implementation, freeze the record corpus and expected outputs, bytecode
format, batch size, queue capacities, event limits, pump budget and host polling
order. Start with one byte-transport case on current v9. A v10 byte-transport
comparison or composite snapshot case needs its own equivalent workload and
review; neither is silently covered by the first case. A small untimed correctness
preflight may resolve feasibility, but do not use exploratory timings to choose
favourable input sizes or configurations.

The first case fixes N at 256, with approximately 4 KiB of UTF-8 manifest-like
text per record and an exact decimal ID. The shared transform validates UTF-8,
removes carriage returns, collapses ASCII space/tab runs, trims line edges,
discards blank lines and lowercases ASCII letters while preserving other UTF-8
bytes. The corpus includes CRLF, tabs, blank lines and non-ASCII text. An
independent host oracle checks the complete output for every ID. Input generation
and artifact loading precede the native timer; setup, execution and drain are
inside it; exact result checking and canonical output writing follow it in both
paths. Per-record latency is left unmeasured in this first case.

Initial fixed limits are one buffered item and 16 retained messages per queue,
four input receivers and one output receiver, and 131,072 payload bytes per
queue. Each group has eight completion events; the service allows four waits per
group. Each group receives 1,024 dispatched instructions per pump in fixed
producer/handler/consumer order. Preflight must establish that these limits
support all four configurations, including complete lease accounting. A failed
preflight is retained and any necessary revision is reviewed before timing.

The pump budget applies to the whole handler group, not to each handler. Keep
the producer/handler/consumer polling order and per-group budget fixed as handler
count changes. Reserve service outcome and message capacity for outstanding
operations and unreleased leases as well as buffered payloads.

The harness must account for lifecycle as well as outputs:

- Admit the producer, fixed handlers and consumer once, with least-required
  endpoint grants. Keep owner, artifact and payload lifetimes explicit.
- Count successful sends and receives on both queues, release every received
  lease exactly once and distinguish queue commitment from consumer processing.
  Successful completion requires exactly N sends and N receives per queue (4N
  transfer outcomes overall), W+2 completed tasks and the exact N expected outputs.
- Shut down normally only after all submitted records are processed, all workers
  terminate as expected, all outcomes are drained and queue usage is zero.
  Closing an input queue must not discard accepted work. Unexpected closure,
  malformed payloads, missing/duplicate IDs or exhausted limits fail the run.
- Exercise backpressure with bounded queues and verify that it really occurred.
  A send must remain pending after service polling because transport is full;
  an ordinary await before its first poll is not evidence of backpressure.
  Repeated observations of a full queue count as samples, not distinct blocked
  records or elapsed queue-wait time.
  Do not silently increase capacity or retry a committed transfer to finish a run.
- Keep cancellation, abort and escaped-lifetime checks separate from throughput
  runs. Existing correctness evidence remains relevant; the new harness must
  check its own error cleanup and progress bounds before timing.

Measure end-to-end processing wall time and throughput over exactly the declared
completed records. Declare whether artifact load, setup and teardown are inside
each interval, and report their cost separately where measured. Process CPU and
peak RSS describe the whole measured process. Per-record latency needs explicit
start and end events on one monotonic clock: producer submission attempt through
consumer completion includes backpressure, while send commitment through receive
does not measure processing completion. If current observation hooks cannot
measure that interval without changing the runtime, leave per-record latency
open rather than relabelling queue readiness as completion.

Review the fixture and observer before timing. Use four predeclared balanced
rounds across serial and the three handler counts, retain all attempts and exact
outputs, and run without overlapping project builds or tests. Publish absolute
times, ranges and matched comparisons, with no invented pass threshold or claim
of statistical confidence. Preserve artifact and source hashes, commands, limits,
raw results and validation evidence. Finish this bounded assessment before
selecting any further runtime optimisation.

The native interval includes the host's polling, accounting and observation
work. It measures this complete fixture, not an isolated queue primitive or a
minimum runtime overhead that applies to every application.

The delivery maintainer owns preparation, independent review, corrections and
the evidence record. If the existing API cannot support the chosen workload,
record the specific missing capability and revise the plan before extending the
runtime. Source owner creation, CPU parallelism, composite-transport performance,
durable sink acknowledgement and final programme acceptance remain separate gaps.
There is no website impact because this assessment changes no published feature.

#### Bounded attribution follow-up

The pipeline result warrants one focused harness-control study, owned by the
delivery maintainer. Keep the same saved artifact and corpus, with no runtime
edits, pump-parameter search or compiler remeasurement. Compare the complete
serial batch through direct execute, one resumable execution advanced one
instruction at a time, and one worker group running that serial batch without
endpoints. These controls can distinguish resume-boundary costs from task/group
bookkeeping without changing payload computation. The one-instruction budget
matches the current task owner's actual resume calls; the outer 1,024-instruction
pump quantum does not mean a single 1,024-instruction interpreter resume.

Add one W1 pipeline control that omits only read-only per-turn backpressure
observations. Preserve every side-effecting poll, transfer, lease release, task
outcome and final output check. Assertions contain required API calls, so disabling
assertions is not a valid observation control. Review these controls before
timing and retain all planned observations without searching for favourable
configurations. This follow-up uses a separate harness directory and leaves the
pipeline assessment's pinned files intact. Freeze five modes (direct, resume,
group, pipeline and pipeline without observation), with five position-balanced
rounds and a fresh direct reference in each round: 25 cells, without pooling the
earlier results. Preparation and untimed correctness checks precede measurement.
Disabled observation means backpressure is unmeasured, not absent. The resumable
control includes its setup and teardown, and differences between modes must not
be summed into independent cost shares. This follow-up is not part of the earlier
16-cell pipeline assessment.

The [25-cell attribution results](../../../tests/VALIDATION_PROFILE.md#gi789-worker-execution-attribution-11-december-2026)
now pass all exact-output and lifecycle checks after independent review. Native
medians are 0.538s direct, 0.640s resumable, 1.089s queue-free group, 1.103s full
pipeline and 1.096s without observation. The group already incurs substantial
cost without queues; removing observation has mixed pair directions. Audit the
repeated status/settlement scans around each single-instruction task/group pump
next. Identify work invariant within one fixed-time, single-thread outer pump
before selecting at most one guarded reduction. Preserve instruction-level
cancellation, failure and sibling-stop propagation, event-pressure handling and
authority checks. No runtime change is selected or measured by this checkpoint.

Audit existing copy boundaries and bytes separately. Do not call a residual
pipeline-minus-control difference copying cost: producer/consumer bytecode,
await admission and service polling remain in it. A matched copy-only control
would need separate review. Keep that attribution open rather than silently
expanding this diagnostic into another optimisation programme.

#### Ready-root count trial

The next bounded trial replaces only the worker group's preliminary runnable
scan with an exact count of ready root tasks. Every group registration admits a
root into its private task owner; no route exposes that owner for unrelated root
admission. Counting roots therefore preserves the registered-worker predicate,
including the exclusion of ready descendants. Count a root only after successful
admission; rejected or partially initialised admissions must leave the count
unchanged. A single status-transition helper maintains root membership on READY
entry and exit, including same-state calls without drift. Existing terminal
counting and dirty settlement remain unchanged.

Keep the round-robin cursor scan, zero-budget completion/deadline/network
preparation, and instruction-level failure/stop checks. Regressions must cover
roots and descendants, failed admission, repeated wait/wake, successful and error
completion, deadlines after delivery, cancellation in READY and WAITING, and
repeated terminal cancellation. Independent invariant review precedes edits;
exact-code review and normal/supported sanitizer checks precede timing.

Preserve the validated pre-trial runtime at 14c8265b and the unchanged byte
pipeline harness/artifact. Freeze six rotated rounds across serial and one/two/four
handlers, alternating adjacent before/after pairs, 48 observations total. Pair
order is balanced; six rounds do not fully balance four mode positions. Retain
all attempts and exact output/lifecycle checks, native intervals and process
CPU/RSS/instructions. Do not pool prior observations or tune pump parameters.
Review the measured gain and adverse controls before deciding whether to retain
the candidate; an unconvincing result should be recorded and the candidate
reverted, not followed by an automatic parameter search. A retained runtime
change requires canonical full validation before the development checkpoint.
The owner still decides broader performance acceptance and default-v10 promotion.

The candidate is implemented and the [48-cell result](../../../tests/VALIDATION_PROFILE.md#gi789-ready-root-trial-11-december-2026)
passes every output, lifecycle and input-pin check. One/two-handler median native
time falls 3.35%/5.37%; the two-handler gain holds in all six pairs with separated
ranges. Every worker instruction pair is lower. Four-handler wall and serial
controls remain mixed; serial rises 0.44% by median and four-handler RSS rises in
five of six pairs. Exact-code and evidence reviews support retention. Canonical make check passes
in 1227.4 seconds, including unit, bootstrap, functional, release-smoke and
quick-start checks. Normal and supported
sanitizer native suites pass. The real-network wake uses the reviewed transition
helper, but no dedicated task/network-count integration fixture is claimed.

#### Final bounded scheduler assessment

After the validated READY-root change at 1faecf6a, profile the remaining scheduler
preparation before selecting at most one further optimisation batch. This is a
bounded assessment, not an open-ended search or another broad compiler comparison.

Use unchanged runtime objects and the saved attribution artifact and corpus.
A diagnostic harness runs sixteen independently checked batches per process,
reusing the verified Program and input corpus but creating fresh task, group and
service owners. Check exact output bytes, input immutability and complete drain
after every batch, with a final sixteen-of-sixteen summary. Run exactly six
sampled processes: resume, group, W1 pipeline, then the reverse order. Keep task
and queue limits, instruction quantum and workload unchanged.

For each owned numeric child PID, wait two seconds, then sample for five seconds
at one-millisecond intervals. Verify executable identity and a live, non-zombie
child immediately before and after sampling. Reject a sampler request outside
two to three seconds after launch, or a reported attachment outside 1.5 to four
seconds; these bounds detect late attachment rather than establish equal progress.
Require exactly one identifiable main-thread root with at least 1,000 aggregated
sampling observations, successful
exit and every batch oracle. Do not sum descendant rows or other threads into
that count. Retain all attempts and sampling output, including failed gates;
do not substitute or repeat runs. Record
actual attach and window times as coverage metadata. Sampled timings are not
performance measurements, and these interior windows are not whole-workload
profiles. Run profiles serially without concurrent project builds or tests.

Review repeated stack and leaf locations across both runs. Inclusive
vm_tasks_pump samples alone cannot distinguish preparation from instruction
execution. Inspect sampled addresses and assembly where needed. If attribution
remains inseparable, permit one separately reviewed, fixed-counter diagnostic
with exact output parity, then stop if the result remains inconclusive.

A source audit identifies one possible guard: skip the deadline/network scan
only when no task can satisfy either scan predicate. Always deliver queued
completions first. Any count must cover descendants, successful admission, all
status transitions and pending-request changes, including release and rollback.
Finite deadlines remain active before expiry; pollable network waiters prevent
skipping even when time is unchanged. This candidate is unselected and unmeasured.
Its bookkeeping and a real same-time network-wake regression require particular
review if profiling supports a trial.

Select at most one candidate only when repeatable evidence identifies avoidable
work and source review establishes cancellation, deadline, readiness and fairness
invariants. Freeze one before/after series before that trial. Reject and close
the assessment if the benefit or adverse controls are unconvincing; do not tune
quantum, defer polling, enlarge limits or try a list of alternatives. A retained
product change still requires focused checks, independent review and canonical
full validation. Broader performance acceptance remains the owner's decision.

The [completed six-profile assessment](../../../tests/VALIDATION_PROFILE.md#gi789-final-scheduler-assessment-11-december-2026)
passes every coverage gate and all 96 batch oracles. It distinguishes task-pump
self work from instruction-execution ancestry, but the profiler merges scan
addresses with entry addresses in the dominant leaf rows. A material removable
scan cost remains unresolved. Independent review supports stopping without a
runtime change or another counter diagnostic: counting opportunities in this
fixture would not resolve their time contribution. Keep the guard as an
unselected hypothesis for future representative evidence. This closes the
bounded investigation, not performance acceptance or the concurrency programme.

#### Post-guard attribution and copy-boundary audit

The validated guards in 62b5d5a9 justify one fresh, bounded attribution check
before choosing another runtime change. Keep the original five-case harness,
saved v9 artifact and corpus unchanged. Compare the original pre-guard executable
with the retained current runtime through direct execution, single-instruction
resume, a queue-free group, the full W1 pipeline and the pipeline without read-only
backpressure observation. Freeze six rotated mode rounds with alternating adjacent
before/after pairs, 60 observations total. Pair order is balanced; mode positions
are rotated but not fully balanced across six rounds and five modes. Retain all
observations and report within-current execution-path contrasts separately from
before/after effects. No broad compiler rerun, parameter search or further runtime
trial is included. Passing this study does not close performance acceptance.

The [completed 60-cell comparison](../../../tests/VALIDATION_PROFILE.md#gi789-post-guard-worker-attribution-11-december-2026)
confirms 11.19%/11.24% lower group/pipeline medians against the original runtime,
with every matched pair faster. Current group/resume remains 1.492 times; the
pipeline/group contrast is 1.015 times with mixed rounds. Direct execution is
1.43% slower by median with mixed pairs, so ordinary-runtime parity remains open.
The delivery maintainer owns the remaining scheduling cost and adverse direct
control. Keep the retained guards, preserve the copy-attribution gap, and review
a bounded candidate separately before any additional runtime trial.

The source audit identifies a possible exact READY-task count to replace only the
worker group's preliminary runnable scan. It must account for successful admission
and every READY transition, including completion, network readiness, waiting,
cancellation and failure. It must preserve the existing registered-worker predicate,
not silently widen it to any future runnable descendants. Failed admission must
not alter it. Preserve the task scheduler's cursor scan and all pump preparation,
fairness and instruction-level
sibling-stop checks. This is an unmeasured candidate, not an implemented or selected
optimisation. Fresh evidence and invariant review must precede any trial.

The current byte pipeline copies payload bytes at two boundaries per queue
crossing: queue admission allocates and copies the sender's bytes in
src/vm/worker_queue.c; receive delivery creates an independent Bytes value through
value_data in src/vm/worker_wait.c. Releasing the receive lease frees the queue
copy while the receiving value remains valid. Prepared completion results are
retained across event-pressure retries, rather than recopied on each retry.
For the fixed 256 records, the input payload is 4,209 bytes and the transformed
output 3,201 bytes. Two copies at each of two crossings imply 3,793,920 payload
bytes copied in the successful fixture, excluding terminators, wrappers and
transform-internal allocations. This is source-derived byte accounting, not a
measured duration or a claim about typed composite transport.

Pipeline-minus-group time also changes producer/consumer bytecode, task count,
await admission, authority checking, polling, completion construction and lease
accounting. It cannot identify copying cost. A matched copy-only control would
need separate review; this audit does not remove the ownership copies or weaken
cancellation, publication or lease-release boundaries.

#### Unchanged settlement guard

The second candidate skips settlement only when no task body has finished since
its last complete reverse traversal. The sole entry to JOINING marks the owner
dirty. A dirty settlement pass keeps the existing algorithm and clears the flag
only after the pass completes. Parent slots precede children, so the pass resolves
all currently eligible joins and failure propagation, including a failure that
cancels an already-visited sibling. Later success, failure or cancellation marks
the owner dirty again. READY/WAITING changes and new admissions cannot enable a
pending join by themselves.

This guard does not cache pump preparation: completion delivery, deadline checks
and network polling still run at the same clock value and with zero instruction
budget. Instruction-level failure boundaries remain unchanged. Independent
review and the full normal/supported sanitizer native suites pass. A fresh
three-variant comparison measures the original runtime, collection-only guard
and both guards, with all six variant permutations over six rotated mode rounds.
The [72-cell comparison](../../../tests/VALIDATION_PROFILE.md#gi789-combined-scheduling-guards-11-december-2026)
passes. Combined worker wall medians improve 9.87%/13.84%/17.47%; every matched
worker pair improves against both original and collection-only versions. Serial
is 1.43% slower than original, with four of six pairs slower; that adverse control
remains unresolved. The final combined make check passes in 1,184.3s, covering
unit, bootstrap, functional, release-smoke and quick-start checks. Both guards
are retained on the development branch; broader performance acceptance remains
open.

#### Terminal-outcome collection candidate

The invariant audit selects one guarded reduction: record the number of terminal
tasks in the private task owner and cache the last fully collected count in its
worker group. Task admission is append-only and terminal states never become
runnable again. Each admitted task contributes at most once, so the count is
bounded by the allocated task capacity rather than a wrapping generation number.

Increment only when cancellation or join settlement first makes a task terminal;
JOINING itself does not count. When the count is unchanged, collection can return
without scanning every worker. When it changes, preserve the existing complete
scan and save the observed count afterwards. Both collections around group stop
remain: already-terminal outcomes keep their original reasons, while newly
cancelled siblings become STOPPED. Deadline checks, wait polling, settlement,
round-robin dispatch and the one-instruction failure boundary remain unchanged.

This adds one machine word to each private task owner and worker group; it changes
no Value layout, bytecode version, source API, payload quota or bootstrap seed.
Regression checks must cover waits/resumption, JOINING, normal/trap/exit outcomes,
explicit and deadline cancellation, repeated cancellation, zero-budget delivery,
sibling-stop ordering and exactly-once outcome reporting. Independent review and
normal/sanitizer checks precede measurement.

The fixed comparison retains the previous native harness source and saved v9
artifact, with serial and one/two/four cooperative handlers. Run four rotated
workload rounds with alternating before/after pair order: 32 fresh cells. Preserve
the old runtime inputs and binaries before rebuilding, and retain every attempt
and exact output. Do not pool earlier series or add a parameter search. A retained
runtime change requires canonical full validation; this plan is not evidence of
a measured speed-up or final performance acceptance.

The [32-cell comparison](../../../tests/VALIDATION_PROFILE.md#gi789-terminal-outcome-collection-11-december-2026)
now passes all exact-output and lifecycle checks after independent review. The
candidate is provisionally retained: two/four-handler wall medians improve
4.67%/10.40%, with all matched pairs faster, and worker instruction counts fall
5.40–16.79%. One-handler wall results remain mixed; the serial median rises 0.87%
with mixed pairs and effectively flat instructions. Peak RSS medians rise by
24 KiB serial and 72/72/56 KiB for one/two/four handlers; their cause is not
established. Normal and supported sanitizer native suites pass. The first full
check failed on a stale package inventory and four stale registry expectations.
The combined candidate
above supersedes this intermediate retention decision; broader worker performance
acceptance remains open.
No website change is needed because published source behaviour is unchanged.

#### 1. Extend and pin the comparison suite

Retain the measured `77ab7a82` candidate and the historical VM
`d5bbd969a344b42727a921492a9ed6766fd80709`. The latter includes the preceding
ergonomics work and predates GI#789 native workers, not all async support.
Use identical current v9 compiler bytes and source inputs to compare these VMs;
compare current v9/v10 separately. Do not attribute the observed RSS difference
to ergonomics or concurrency by label: locate the responsible changes between
the pinned revisions. Earlier ergonomics work may affect absolute resource use,
but it is not a differing compiler/source input in this paired VM experiment.

Extend the suite with fresh, unchanged cached and edited compiler builds; small
saved programs; allocation/collection-heavy programs; and representative worker
workloads when the composed paths are available. Measure startup separately from
steady execution where useful. For workers, include a serial equivalent and
matched work at several worker counts, with identical outputs and isolation
requirements. Record any case for which no equivalent historical baseline exists.

Exit evidence: versioned inputs and commands, repeated samples and spread,
output/diagnostic equivalence, elapsed/CPU time and peak RSS. Record allocation
counts/bytes where available separately from retained schema charges. Run timed
comparisons without concurrent project builds or benchmarks. Extend coverage
alongside the first optimisation; completing every future worker case must not
delay work on the already measured compiler hotspot.

#### 2. Reduce repeated schema-resolution work

Start with the observed hotspot: schema resolution and scratch clearing. Assess
resolving invariant contracts once, reusing immutable closed contracts and
initialising only the scratch entries needed by a resolution. Measure each
mechanism before combining changes so its benefit and memory cost remain clear.
Do not assume caching is automatically beneficial.

Any reuse must preserve owner and binder identity, generic substitutions, guards,
closed-owner rejection, work limits, retention accounting and allocation-failure
rollback. A matching type does not establish a guard on a different value or
permit skipping validation of mutable state. Specify cache lifetime, keys,
memory bounds and invalidation/release before implementation. Keep negative,
foreign-owner, generic, cancellation and fault-injection coverage applicable to
each changed path.

Exit evidence: independently reviewed changes and repeated comparisons against
the pinned candidate, plus historical comparisons for affected ordinary workloads.
Reject or revise a trial that shifts unacceptable cost into memory or another
representative workload. No speedup is promised before measurement.

#### 3. Attribute and reduce ordinary v9 overhead

Investigate the v9 time/RSS increase independently of typed execution. Use
controlled intermediate-revision comparisons or a bisect with identical artifacts
to locate the change or changes. Check live value counts, allocation classes,
retained lifetimes and executable/metadata costs. The measured Value-header
increase from 64 to 88 bytes is a lead, not proof of RSS causation.

After attribution, assess whether metadata needed only by typed execution or
workers can avoid burdening ordinary values, and whether ordinary hot paths do
unnecessary typed work. Consider indirection and extra-allocation costs before
selecting a layout change. Preserve the ownership and lifetime contract of typed
values, snapshots, closures and embedded hosts.

Exit evidence: a causal account supported by comparable measurements, bounded
fixes with ownership/fault tests, and historical/current v9 time and memory
comparisons. Record any increase that remains unexplained rather than claiming
it recovered. Attribution can proceed alongside stage 2; sequence shared runtime
edits and keep performance measurements isolated.

#### 4. Reprofile and address remaining costs

After the first fixes, reprofile before selecting the next batch. Candidates
include typed-call function-table scans, contract allocation churn and collection
validation. The initial profile does not establish function-table scanning as
the main cause. Measure worker snapshot copying, queue contention, throughput,
latency, backpressure and scaling separately from ordinary execution. Include
cancellation and drain/finalisation cost once those paths are complete.

Exit evidence: each retained optimisation has a measured benefit and correctness
evidence; residual overhead has an identified cause or a clearly recorded
investigation gap. Keep costs of actual worker/isolation use distinct from costs
paid by programs that do not use those features.

#### 5. Revalidate and seek performance acceptance

Repeat the representative suite after product edits settle. Exercise the required
writer/seed bootstrap transition in development and repeat affected measurements
on that final candidate before default promotion. Complete canonical correctness
and applicable hosted validation under the existing integration permissions.
Development experiments do not require repeated full validation; retain focused
checks during the batch and the required final full cycle.

Present comparisons against both the pre-GI#789 baseline and the pinned slow
candidate, with remaining regressions, uncertainty and trade-offs. Do not declare
success solely because the candidate improved. Agree any numerical acceptance
limits with the owner from representative evidence; the old validation timing
warnings and newly invented limits are not acceptance criteria. The owner must
explicitly accept the remaining performance before default-v10 promotion.

Every implementation batch follows implementation, independent review, correction
of all findings and recheck. Review covers correctness, measurement comparability,
memory trade-offs and retained earlier optimisations. Keep raw samples and
reproduction instructions in the validation profile and reconcile the roadmap,
release summary and RM#123 scorecard at each checkpoint. No rejected cost is
silently deferred beyond programme acceptance. Release publication and stable
installation changes remain outside this remediation plan.
