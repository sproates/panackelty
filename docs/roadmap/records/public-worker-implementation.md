# Public workers: implementation assessment and batches

GI#1013, 1 January 2027. This turns the [reviewed design](public-worker-api-design.md)
and [complete usage designs](public-worker-api-examples.md) into an implementation
sequence. It does not implement or release the API. The assessment uses core
`next` at `2b417a5e` and reviewed design revision `82699fef`; later product changes
require checking the affected assumptions, not restarting the design.

The selected outcome remains general-purpose scoped tasks and typed bounded
channels. The developer tool is the first substantial consumer. A finite array
operation is a convenience built afterwards, not a substitute for that foundation.
Execution is cooperative within one VM; subprocess and I/O overlap can use the
host's parallelism. This programme does not promise multicore Panackelty execution.

PW1's public scope/spawn/join/cancel implementation and acceptance are integrated
through #1036, with the matched unpublished browser candidate in browser #24. The
[final acceptance ledger](public-worker-pw1-acceptance.md) maps the six gates below
to completed lifecycle, escape, bootstrap and measurement evidence.
PW2's [native channel foundation](public-worker-channels-foundation.md) adds
scope ownership, dynamic retirement and shared snapshot quotas. The
[public channel integration](public-worker-channel-operations.md) adds typed
endpoints, asynchronous send/receive, delegation and a runnable producer/consumer.
The [streaming-pool acceptance record](public-worker-pool-acceptance.md) covers the
multi-worker pipeline, bounded throughput and reclamation measurements. The [PW2 ledger](public-worker-pw2-acceptance.md) records the matching browser #25
candidate, now merged as `5d204aa7`. PW2 implementation gates are met; later batches are reconciled below.
The [execution foundation](public-worker-task-foundation.md),
[native owner](public-worker-scope-owner.md),
[capability/integration checkpoint](public-worker-capabilities.md) and
[seed/browser acceptance](public-worker-seed-browser.md) retain the delivery history.

PW3 starts with [ancestor snapshot quotas](public-worker-nested-budgets.md). This
accounting prerequisite is merged in #1041. [Nested native owners](public-worker-nested-owners.md)
are merged in #1042. [Public nested integration](public-worker-nested-public.md)
connects continuations, typed capacity errors and borrowed endpoint authority.
Native source/saved acceptance is merged through #1043. The
[PW3 completion review](public-worker-pw3-acceptance.md) maps the gates to native
and matching browser #26 evidence. Both are merged.
[PW4 host ownership](public-worker-host-ownership.md) connects per-task process
completion accounting to native subprocess/timer workers. The final filesystem/console
batch adds task-owned producer/deferred cleanup and matching backend acceptance;
its core #1047 and browser #27 are merged with passing focused checks.
The [PW5 developer-tool pool](public-worker-developer-pool.md) is integrated. PW5 lifecycle and bounded measurements are integrated through #1049.
[PW6 completion](public-worker-pw6-acceptance.md) is integrated through core #1052
and browser #28. Public map, the seven-scenario matrix, practical guide/reference
and relocated installed source/saved acceptance are complete. Overall performance
acceptance remains open; no release or publication is implied.

## What exists, and what needs implementation

| Boundary | Current evidence | Required change |
| --- | --- | --- |
| Execution and scheduling | [tasks.h](../../../src/vm/tasks.h) and [tasks.c](../../../src/vm/tasks.c) provide budgeted dispatch, cancellation, deadlines, callable admission and typed completions | Reusable generation-checked task slots; separate execution/outcome lifetimes; owner-safe admission between dispatch steps |
| Group lifetime | [worker_group.h](../../../src/vm/worker_group.h) freezes registration at start; its outcomes borrow values until destruction | Add a public scope owner above the execution machinery. Preserve the existing fixed native-group contract |
| Channels | [worker_queue.h](../../../src/vm/worker_queue.h) has typed snapshots, commitment, leases, close/abort and bounded reservations | Dynamic channel records, generation checks, public typed errors, delegated endpoints and retirement; keep the existing queue mechanics |
| Authority | [worker_service.h](../../../src/vm/worker_service.h) mints invocation-bound endpoints with native grants | Public capabilities need exact-scope controls and ancestor endpoint borrowing. Do not loosen internal WorkerEndpoint rules |
| Values and schemas | [snapshot.c](../../../src/vm/snapshot.c) rejects general resources; [schema.c](../../../src/vm/schema.c) excludes endpoints/callables/State/host handles from ordinary snapshots | A separate scoped-transfer path, with an owner context and recursive capability checks, alongside unchanged ordinary snapshots |
| Compiler ownership | [body_types.panack](../../../src/compiler/body_types.panack) traverses resource containment through nominal/generic types; opaque declarations hide representation | Add scoped-family identity and escape checking. Opaque alone does not enforce lifetime |
| Typed invocation | [vm.h](../../../src/vm/vm.h) has separate callable-async and typed-pending entry paths; the [bytecode format](../../../src/bytecode/FORMAT.md) has typed worker awaits | Preserve the closed generic environment through async handler/capture/context admission and typed completion |
| Host services | [execute.c](../../../src/vm/execute.c) provides explicit filesystem/process/console enablement, but tasks currently enable only the worker bridge and optional network | Derive a supported-service set from the calling invocation; add owner-aware cancellation and completion tracking |
| Process cleanup | [process_async.c](../../../src/vm/process_async.c) abandons/cancels on destroy; drain uses a global active count | Per-owner termination/reap acknowledgement; a scope must not drain unrelated invocations |
| Application | [discovery](../../../examples/tools/developer_tools/src/discovery.panack) collects all names before [build](../../../examples/tools/developer_tools/src/commands.panack) transforms them serially | Incremental discovery, channel-fed workers and collector; preserve serial mode and existing limits |

The reusable machinery is substantial. The missing source-level owner, reusable
identity model and scoped transfers are also substantial. Merely exposing
`vm_worker_group_add` would fail both dynamic admission and lifetime requirements.

## Decisions for implementation

### Types and calls

Keep the reviewed spellings and effects: `workers.Scope`, `Task[R,E]`, `Channel[T]`,
`Sender[T]`, `Receiver[T]`; ordinary `spawn/cancel/cancel_scope/channel/close/release_channel`
and async `scope/join/send/receive`. Channel exposes read-only sender/receiver
accessors. Only the canonical toolchain module can mint these types. A same-spelled
user record, integer ID or copied descriptor cannot become a capability.

Internally, use distinct verified scoped-family descriptors, with R/E or payload
schemas attached, and values containing owner identity, slot, generation and
rights. Keep source type names qualified by their canonical module; do not hijack
an existing internal `Task` spelling or encode these values as forgeable records.
No new source syntax or visible lifetime parameters are needed.

`spawn` reserves resources and returns a handle before the child can run. Admission
requested during a VM dispatch is committed by the owner at a safe dispatch
boundary, without recursively pumping the scheduler. An ordinary control call may
require an internal continuation, but never waits for capacity or requires a source
`await`. Exhaustion returns AtCapacity. Async operations suspend through typed
continuations with one pending operation per task. Public tasks admitted to the same scope are scheduler siblings, not children of
the task that called spawn. The scope owner tracks membership and nested-owner
links; individual cancellation follows only that task's owned nested scopes.
Passing the caller as the legacy scheduler parent would incorrectly cancel peers.
No native callback executes
Panackelty inline. The typed native/control verifier must validate closed handler,
context, R/E and capture schemas before executing a handler.

### Lifetime enforcement

Static checking rejects known capability containment in scope return values,
State, persistent encoding and escaping closures, including through records,
variants and collections. It checks closed generic substitutions and capture
summaries; it does not claim a new general borrow checker. Unknown indirect cases
must still pass the runtime's recursive transfer/return check before commitment.
Traversal limits produce a handled transfer limit or scope fault as appropriate,
never permission to skip checking the remaining value.

Scope, Task and Channel control handles operate only in their exact owning scope.
Sender/Receiver may be lent to descendants. When an endpoint enters a channel,
its owner must be that channel's owner or an ancestor. Task contexts/captures obey
the same ownership relations. Task R/E and scope T/E results are ordinary
snapshot-eligible data, not capability-return paths. Channels/contexts provide
scoped delegation. State and active native resources remain ineligible payloads.
A closed owner invalidates all aliases; retirement also checks generations.

Keep ordinary snapshot eligibility unchanged. Add an owner-parameterised scoped
snapshot routine that copies plain data using existing verified schemas and
transfers capability tokens only after checking ancestry and rights. Never copy
raw owner pointers or globally mark endpoints snapshot-eligible. Pending admissions
reserve before copying, and failed copies release every reservation.

### Bytecode and bootstrap

**Plan for bytecode v11.** Public scoped descriptors and owner-control completions
carry new verification semantics. Do not smuggle them through an ordinary record
or reuse v10's invocation-bound endpoint tag. Version 11 makes the required runtime
boundary explicit. Reuse current typed call/await encodings where their contracts
suffice; add a typed scoped-control encoding only where synchronous owner admission
cannot be represented safely. Exact tags/fields are fixed and tested in PW1 before
product code depends on them.

This is a selected implementation direction, not a claim that every added native
requires a version bump. The assessment itself changes no bytecode or default.
PW1's compiler can be bootstrapped by the accepted v10 seed; the candidate reader
must temporarily read that seed. Promote a v11 seed only after source/candidate
fixed-point and focused source/saved parity. Do not add a permanent v9/v10
performance matrix. Version retirement is an explicit later compatibility decision. Audit exact-v10
checks in decode, verify, typed worker admission and cache/package fingerprints.
Existing crawler/native-worker source/saved compatibility is a PW1 gate; changing
only the decoder header would leave those consumers broken. Keep old v10 endpoint
semantics distinct from v11 scoped descriptors, even in the transitional reader.

Native Linux/macOS are the first supported backends. The browser must either
support v11 verification/execution or reject it clearly; it must not be upgraded
with a mismatched compiler/runtime. Before a toolchain release, validate its existing
supported programs with the candidate pair and explicitly document public-worker
support or refusal. No browser worker claim follows from native acceptance.

### Options and initial defaults

These are starting defaults for implementation and bounded measurement, not measured
performance claims. Preserve named `failure` and required positive channel capacity.
All numeric fields below are Nat; deadline is `Option[Duration]`, label is `Option[Str]`.
`scope_defaults`, `spawn_defaults` and `channel_defaults` return these records.

| Record / field | Default | Meaning |
| --- | --- | --- |
| ScopeOptions.active_tasks | 32 | Executing/suspended tasks, including every coordinator |
| ScopeOptions.scopes | 8 | Simultaneous root and nested scope records |
| ScopeOptions.task_records | 64 | Active tasks plus terminal, unjoined outcomes |
| ScopeOptions.channels | 32 | Simultaneously retained channel records |
| ScopeOptions.queued_messages | 256 | Sum of channel capacities reserved at creation |
| ScopeOptions.pending_operations | 32 | Includes waiting sends/receives/joins/nested-scope waits |
| ScopeOptions.snapshot_bytes | 16,777,216 | Shared retained context/message/result snapshot allocation budget |
| ScopeOptions.value_bytes | 1,048,576 | Maximum complete charged snapshot for one transferred value |
| ScopeOptions.value_nodes | 4,096 | Maximum copied nodes per transfer |
| ScopeOptions.value_work | 65,536 | Maximum checked/copied traversal work per transfer |
| ScopeOptions.value_depth | 32 | Maximum value traversal depth, separate from schema nesting |
| ScopeOptions.failure_preview_bytes | 4,096 | Reserved bounded diagnostic preview per task record |
| ScopeOptions.deadline | None() | Optional positive work duration, including preflight |
| SpawnOptions.label | None() | At most 256 UTF-8 bytes; diagnostic only |
| ChannelOptions.bytes | 4,194,304 | Per-channel retained snapshot allowance, also charged to root |
| ChannelOptions.value_bytes/nodes/work/depth | Same as scope | Per-transfer ceilings, no greater than owning scope |

Do not add a duplicate capacity, failure-policy or per-task deadline field. Initially
all tasks inherit the scope deadline; nested scopes take the earlier deadline.
A nested scope can lower its local ceilings but draws from the same root counters.
Reject zero resource limits, impossible single-transfer limits, overflow and limits
above the compiled supported maxima before running the body. Require
`task_records >= active_tasks`, `pending_operations >= active_tasks`, and
`value_bytes <= snapshot_bytes`; a channel's value limit must fit both its own byte
allowance and its scope. PW1 checks representability and allocation sizes before
reserving; allocation failure retains the existing terminal VM policy.

Count and byte budgets are independent ceilings. Reserving 256 queue places does
not promise that 256 maximum-size messages fit in 16 MiB. Exhausting retained byte
allowance refuses a transfer with a limit error; waiting for message capacity does
not permit unlimited prepared snapshots. Application-retained ordinary heap data
is not a whole-process memory guarantee.

### Capacity ledger and cleanup

Reserve one task record before admitting each task/coordinator; release its active
slot on quiescent termination and its outcome record on join/owner teardown.
Recycling changes generation. Public task identity names the outcome record, not
a potentially earlier-reused execution slot. Extend internal task/operation identity
checks to include execution generation; audit completion queues and parent links,
not just source handles. Exhausted identity counters refuse admission, never wrap. A valid old joined alias reports AlreadyJoined even
when its slot has been reused; a forged token fails runtime validation. No growing
tombstone list is needed: an owner-valid retired generation denotes a consumed
record. ScopeClosed takes precedence once the owner has ended.

Preallocate control capacity independently of data queues. A conservative ledger
is `pending_operations + task_records + scopes + 1` control entries: **105** with
the defaults. They cover one completion per pending operation, one terminal notice
per task record, one completion per scope and the outer caller. Repeated cancel
requests coalesce in owner state; they do not allocate repeated events. Reserve
preview storage separately (64 × 4,096 bytes by default); reserve scope-level fault
metadata as well. Fixed tables and traversal workspace are accounted separately
from snapshot bytes and allocated before body effects. Reuse one bounded traversal
workspace per root, since owner-side copying is serialised; do not allocate a
maximum workspace per queued message. Report these allocations in measurements.

Normal data results can still exceed snapshot limits and become a scope fault;
the reservation guarantees a terminal report, not unlimited R/E storage. Fatal
allocation/VM failure remains outside the recoverable-report guarantee. Cancellation
must progress when data queues are full. Tests pump one event at a time and saturate
all control categories; an undersized internal ledger is rejected, not papered over
by dropping completion events.

The owner lives until every task, operation, lease and native producer has relinquished
its references. Plain immutable result snapshots may outlive the scope through
separate reference-counted budget reservations; they must not keep the scheduler
alive or prevent scope return. Test retained returned data after owner teardown.
Add per-owner process accounting with completion acknowledgement;
requesting cancellation is not quiescence. Root entry initially belongs to the ordinary CLI async invocation. Existing
crawler/server callback owners must reject public scope entry before body effects
unless an explicitly verified parent-owner bridge is installed; no ambient root
is invented inside those callbacks. Continue pumping other owners while one
cleans up. Do not use global process drain to finish a public scope.

There is no promised cleanup-return deadline. A detected backend failure to honour
its completion contract is a terminal VM/host failure, not a recoverable ScopeError
followed by freeing live owner memory. Retain the owner/producer references until
safe reclamation or host teardown, refuse further work in that failed invocation,
and expose a bounded diagnostic. Native acceptance requires successful termination
and reap on supported backends, including injected cleanup failures; it cannot
accept a backend merely because a timer expired. No source finally callback runs.

### Error vocabulary

Keep JoinError[E] and JoinFault exactly as reviewed: Failed(E), Cancelled,
InvalidHandle(AlreadyJoined/SelfJoin/ForeignScope/ScopeClosed). Task cancellation
is idempotent while the live record exists; it cannot revive a consumed record.

Use ordinary public enums and diagnostic records, not string matching:

- ScopeError[E]: InvalidOptions(OptionProblem), DeadlineBeforeStart, Deadline,
  Cancelled, Body(E), TaskFailed(FailureSummary), UnobservedFailure(FailureReport),
  Fault(WorkerFault). FailureReport has bounded task IDs, total count and first summary.
- SpawnError: InvalidOptions(OptionProblem), ScopeClosed, ForeignScope,
  AtCapacity(LimitKind), InvalidHandler, InvalidContext(TransferError).
- ControlError: InvalidHandle(ControlFault), with foreign/closed/consumed distinctions.
- ChannelError: InvalidOptions(OptionProblem), ScopeClosed, ForeignScope,
  ChannelReleased, Closed, Busy, AtCapacity(LimitKind), Transfer(TransferError).
- TransferError distinguishes byte/node/work/depth limits, invalid schema and invalid
  capability delegation. WorkerFault distinguishes trap, exit, invalid result,
  unsupported operation, transfer failure and backend failure.

Diagnostic records contain only immutable bounded data. IDs are diagnostic Nat
values, never constructors for capabilities. FailureSummary retains task ID, label,
preview and truncation flag. The existing 16,384-byte final render ceiling applies
to all composed messages. Render into a bounded buffer while traversing the value;
do not build an unlimited string and truncate it afterwards or invoke user render
methods on the reserved failure path. Isolate preserves typed E at join; fail-fast uses the
reviewed bounded summary. Cancellation does not resume a cancelled task just to
return an error. PW1 fixes enum payload fields in its API fixtures before coding;
that is a representation checkpoint, not permission to change these policies.

## Implementation batches

The estimates cover code, review, focused tests and records. PR counts are planning
ranges, not quotas: keep a coherent batch together when checks can be reused.

| Batch | Deliverable and dependency | Size / estimated PRs | Completion gate |
| --- | --- | --- | --- |
| PW1: runnable scoped task | Verified public Scope/Task identities, v11 boundary, root owner, reusable task/outcome records, typed contexts/results, scope/spawn/join/cancel, both supervision policies; no channel prerequisite | Large, 2–3 | Reviewed first example prints 42 from source and saved bytecode; lifecycle, negative and bootstrap gates below |
| PW2: typed channels | Dynamic channel records, send/receive, close/drain/release, bounded admission and same-scope delegation; builds on PW1 identities/accounting | Large, 1–2 | Reviewed streaming pool runs; full data queues cannot suppress failure/cancellation; more channel retire/recreate cycles than simultaneous limit |
| PW3: nested composition | Nested scope ownership, shared ancestor budgets/deadlines, endpoint borrowing, cross-scope rejection and request/reply recycling | Large, 1–2 | Parent endpoints carry live traffic through nested workers; child cancellation leaves ancestor messages and peers intact; dynamic descendant spawning |
| PW4: host-service ownership | Per-scope filesystem, process, console and monotonic time integration; per-owner process quiescence, capability narrowing and unsupported-service faults | Large, 1–2 | Cancellation during real I/O/process work cleans only the affected scope; unrelated invocation continues; no stale completion |
| PW5: developer-tool pool | Incremental discovery, N workers plus producer/collector/coordinator, per-file publication and bounded progress; depends on PW2–4 | Medium–large, 1–2 | --jobs 1/2/4 show actual bounded subprocess overlap, correct outputs and partial-failure reporting; no-flag serial behaviour retained |
| PW6: convenience and acceptance | workers.map over the same pool; complete generality matrix, practical reference/guides and installed source/saved acceptance | Medium–large, 1–2 | All seven design scenarios pass, with capability/error fidelity and measured overhead; readiness reported separately from release approval |

PW1 may split representation/native owner from public integration, but the first
half is an internal prerequisite, not a completed public feature. PW3 and PW4 can
be developed independently after the common owner contract settles, if parallel
work is explicitly authorised. Do not run separate full suites for each small
mechanical change. There is no release at the end of an incomplete foundation.

## First runnable slice: PW1

Use usage-design example 1 unchanged: an ordinary source program imports workers,
starts an async Nat handler with 21, joins it, leaves the scope and prints `42`.
There must be no C fixture supplying its owner and no crawler dependency. The
same file compiles to verified saved bytecode and produces identical output.

PW1 includes named handlers, eligible closures and ordinary generic context/result
schemas; nested scopes, channels and worker host I/O are not yet supported. It
runs only the simple worker inside the scope; console output in the reviewed
example occurs afterwards through the existing CLI. Unsupported operations inside
PW1 workers fault explicitly. The development reference labels that boundary,
and PW1 is not advertised as completion of the general-purpose API.

The first slice is accepted only when all of these pass:

1. The exact example, a captured immutable context, and typed domain failure under
   Isolate work from source and saved bytecode. Wrong handler/result/context schemas
   and forged capability descriptors reject before handler effects.
2. Spawn is dynamic after owner start. Repeated spawn/join cycles exceed the record
   limit cumulatively without increasing retained records. Same-scope child spawning
   works; active/outcome exhaustion returns AtCapacity without waiting.
3. Self/double/competing joins, cancellation of a waiting join and stale aliases
   preserve the reviewed claim rules. Cancellation before/after terminal commitment
   has deterministic test-controlled outcomes.
4. Body success waits for admitted children. Body error, explicit cancellation,
   deadline, task domain failure, trap and exit exercise their separate terminal
   policies. Isolate cannot silently discard unobserved failures. Saturated outcome
   records still permit termination and bounded diagnostics.
5. No Scope/Task can escape through a result, record, collection, generic value,
   State or captured closure. Runtime checks defend saved artifacts and indirect
   paths, not only the source checker. No task continues after scope return.
6. Native memory/ownership fault injection, one-event progression and retained
   task/worker regressions pass. Compiler cache/format rejection and candidate seed
   checks cover the new identities without rerunning unrelated applications.

The following slices run the existing streaming-pool and typed-recovery programs,
then the additional generality scenarios; do not replace them with easier examples
when an implementation restriction appears.

## Consumer and acceptance limits

Keep the current developer-tool bounds: 256 matching files, 4,096 visited entries,
16 directory levels, 1,024-character relative paths, 65,536-byte file input and
process capture limit, five-second process timeout. Preserve overlap checks,
symlink handling and explicit executable/environment policy. Discovery in pool
mode must emit incrementally instead of returning the complete names array.

N transforms require N+3 active slots (producer, collector, coordinator), plus any
nested work; validate this before effects. The implemented developer tool accepts --jobs 1 through 4 (the existing native\nprocess admission limit), narrowing the initial 1–16 assessment,
with two channel capacities of N and explicit snapshot headroom. The 1 MiB default
per-value limit comfortably exceeds one 64 KiB payload plus bounded path metadata,
but assert the actual charged schemas and near-limit inputs rather than relying
on that estimate. Use completion-order progress, no buffering of all output merely
to reproduce serial order. Report that partial files and incomplete progress may
remain after cancellation between publication and reporting.

PW1 records empty-scope and one-task time, allocations and retained-state counts.
PW2 records message throughput, queue saturation and reclamation. PW4/PW5 compare
serial and --jobs 1/2/4 on matched real subprocess inputs and outputs. Collect warm
and cold observations separately and report repeated-run spread. Establish numerical
acceptance targets from these baselines before optimising; no speedup is claimed
from this document. Each measurement pass gets a fixed workload and one bounded
follow-up diagnosis, not a new whole-compiler performance programme. Unbounded
retained growth, lost completion or cancellation starvation is a correctness failure.

Use focused Linux/macOS profiles for each affected boundary. Reuse prior evidence
for unchanged components; refresh the seed when the compiler batch settles, not
for each helper edit. The assessment itself uses documentation, links, whitespace
and the existing hosted documentation route only. No full verification, stable
installation update, website publication or release allocation is authorised here.

## PW6 completion

The [completion ledger](public-worker-pw6-acceptance.md) records merged core #1052
and browser #28 with their exact-head checks. All planned implementation and functional
acceptance batches are integrated. The owner has explicitly kept overall performance
acceptance open. GI#1013 therefore remains open, independently of release allocation
and publication.

The [2 January bounded performance review](public-worker-performance-review.md)
reuses the existing PW1–PW6 measurements and proposes explicit practical-overhead
and overlap budgets. It recommends a bounded current-head reproduction of the
hosted macOS short-subprocess penalty before overall acceptance. There is no
owner acceptance, new performance implementation or release allocation.

The [completed bounded correction](public-worker-subprocess-diagnosis.md)
reproduces the hosted macOS penalty, identifies delayed completion delivery and
adds native completion notifications. Focused correctness and normal-build
comparisons meet the proposed budgets on Linux and macOS. The recommendation
is now acceptance with the documented limits, without further tuning. GI#1013
remains open for the owner's decision; no release or publication follows.
