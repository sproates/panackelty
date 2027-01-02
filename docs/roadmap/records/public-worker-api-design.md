# Public workers: scopes, tasks and bounded channels

Revised design proposal, 31 December 2026. [GI#1013](https://github.com/sproates/panackelty/issues/1013),
separate from GI#310 and its examples programme. Supersedes the finite-array-only
proposal in revision `503c8c45`. No API below is implemented or released by this
record. No new keyword, exceptions or `finally` block is proposed.

The [implementation assessment and batches](public-worker-implementation.md) now
map this reviewed contract to current runtime/compiler boundaries, initial budgets,
the planned bytecode v11 boundary and the first runnable source slice. This design
remains the semantic contract; staged implementation is not public completion.

## Goal and correction of the earlier scope

An ordinary Panackelty program must be able to create workers, supply work as it
arrives, communicate typed values, compose pipelines, observe results and control
lifetime without a crawler or native extension. A fixed array of jobs is one use
case, not the public concurrency model. The earlier proposal was a useful bounded
concurrent map but did not meet this broader goal. Reviewing its internal coherence
did not establish that its scope was appropriate.

Use structured ownership rather than detached global workers. A scope owns tasks
and channels; code inside it decides their topology and protocol. Bounds constrain
resource use, not whether input must be known in advance. Support unbounded-in-time
but bounded-in-memory services when explicitly chosen, alongside finite tasks.
Single-VM execution remains cooperative; external processes and I/O may run
concurrently, but CPU-bound Panackelty functions do not become multicore execution.

## Public model and proposed vocabulary

`stdlib/workers` supplies opaque `Scope`, `Task[R,E]`, `Sender[T]` and
`Receiver[T]` capabilities. These are new public scoped types, not a renaming of
the experimental internal WorkerEndpoint. There are three layers:

1. **Scopes, tasks and channels:** the general foundation, independently usable.
2. **Reusable patterns:** worker pools, producer/consumer pipelines and typed
   request/reply protocols composed from that foundation.
3. **Convenience functions:** `map` over an array, built on the same scope/pool
   implementation, with no separate crawler-specific execution engine.

Proposed signatures use current generic/callable notation. The implementation assessment
sets initial options and error families; PW1 fixes exact error-record payloads
before coding. These remain design APIs,
not runnable examples of today's toolchain.

```text
scope[T,E](body: AsyncFn[Scope,Result[T,E]],
           failure: FailurePolicy = CancelOnError(),
           options: ScopeOptions = scope_defaults()): Result[T,ScopeError[E]]
spawn[C,R,E](scope: Scope, handler: AsyncFn[C,Result[R,E]], context: C,
             options: SpawnOptions = spawn_defaults()): Result[Task[R,E],SpawnError]
join[R,E](task: Task[R,E]): Result[R,JoinError[E]]
cancel[R,E](task: Task[R,E]): Result[Unit,ControlError]
cancel_scope(scope: Scope): Result[Unit,ControlError]
channel[T](scope: Scope, capacity: Nat,
           options: ChannelOptions = channel_defaults()): Result[Channel[T],ChannelError]
send[T](sender: Sender[T], value: T): Result[Unit,ChannelError]
receive[T](receiver: Receiver[T]): Result[Option[T],ChannelError]
close[T](sender: Sender[T]): Result[Unit,ChannelError]
release_channel[T](channel: Channel[T]): Result[Unit,ChannelError]
```

`scope`, `join`, `send` and `receive` are async and must be awaited. `spawn`,
`cancel`, `cancel_scope`, `channel`, `close` and `release_channel` are ordinary effectful library
calls: they perform bounded admission/control work and never wait for capacity.
`Channel[T]` contains `sender: Sender[T]` and `receiver: Receiver[T]`.
`join` returns the task's R directly on success. `JoinError[E]` is `Failed(E)`,
`Cancelled` or `InvalidHandle(JoinFault)`; JoinFault distinguishes AlreadyJoined,
SelfJoin, ForeignScope and ScopeClosed. Terminal VM faults stop the affected scope
and are reported by its ScopeError, not disguised as E. Public library error types
provide ordinary render methods limited to 16,384 UTF-8 bytes for the complete
returned message, including wrappers/labels, with truncation on scalar boundaries
and an explicit truncation marker. This fits console.write_error_line's message
limit; a rendering limit does not guarantee that the console itself is writable.
The default retained failure preview is 4 KiB; a configured larger preview still
obeys the final render limit. FailurePolicy variants are re-exported
as workers.CancelOnError() and workers.Isolate() for named scope arguments.
Named handlers, eligible closures and explicit context records are supported.

Ordinary use should require only a scope, a few spawned handlers and `await join`.
Channel capacity is a required positive argument; ChannelOptions contains the
other byte/depth/value budgets with documented defaults, not a duplicate capacity.
Likewise failure is a named scope argument, not a duplicate ScopeOptions field. Advanced budget controls remain available but do not
appear in every introductory example. Explain commitment versus completion and
worker errors next to the first channel/task examples, not solely in internals.

## A complete topology, not a precomputed array

For the developer tool, the coordinator creates a bounded input channel and a
bounded result channel. It starts a result collector, N transform workers and a
producer. The producer discovers and reads files incrementally and sends jobs.
Workers receive until end-of-stream, run the subprocess and send typed results.
The collector consumes results while production and transformation continue.

The [complete usage designs](public-worker-api-examples.md) include a simple
worker, a two-worker streaming producer/transform/collector pipeline and typed
failure recovery. Every application helper is included. They replace the earlier
schematic with omitted orchestration; they remain proposed-API programs pending
implementation, not claimed executable evidence.

This topology supports continuous discovery. The existing discovery implementation
may remain bounded at 256 files initially; lifting that application limit is not
needed to prove the API supports an incrementally supplied stream of work.

## Scope lifetime, supervision and errors

The awaiting caller remains outside the new scope. Its body runs as an owned
coordinator task. A successful body result closes task/channel admission and waits
for every admitted child, including descendants, to terminate naturally. It does
not silently close channels still used by children. Protocols must explicitly
close senders so consumers can finish. No task or scope capability can escape. After all children terminate, normal
teardown disposes remaining channels/messages; disposal is not processing
acknowledgement. Explicit release_channel is for reclaiming records while a scope
continues, not mandatory end-of-scope boilerplate.

A body `Error(E)` stops admission, requests cancellation of children, aborts
pending channel operations and returns `ScopeError.Body(E)` only after quiescence.
Explicit scope cancellation, deadline and VM fault similarly cancel the body and
children and return typed scope failures to the still-live awaiting caller. If
that caller is itself cancelled, it is not resumed to receive a report; the parent
owner waits for the nested scope's cleanup. No source finally/cleanup callback is
invented. Arbitrary external effects are not rolled back.

The scope call's named `failure` argument selects `CancelOnError` (default) or `Isolate`. Under
CancelOnError, the owner observes a task's `Error(E)` through reserved completion
capacity, stops admission and cancels the coordinator and siblings immediately,
even when all data channels are full. It returns `ScopeError.TaskFailed` after
quiescence. This carries a bounded `FailureSummary` (task ID, optional spawn label,
standard-rendered error preview and a truncation flag), **not the original E**: a
scope can contain tasks with unrelated error types. Rendering respects opaque
values and has a separately reserved byte budget; it cannot invoke user methods.
`SpawnOptions.label` is optional bounded text for diagnosis, not task identity.

Select Isolate when typed recovery is needed. Then a task's domain failure does
not cancel siblings: `join` returns `Error(JoinError.Failed(E))` to the caller, which chooses
recovery or scope cancellation. In CancelOnError, failure triggers supervision
rather than promising that a waiting join receives E first. Document this choice
in the first error-handling example, so fail-fast behaviour never masquerades as
lossless typed error aggregation. A successfully returning
scope with any unobserved failed task returns `ScopeError.UnobservedFailure`
with bounded task IDs/diagnostics rather than silently claiming success. Joining
observes an outcome even if application code chooses not to act on it. Successful
unjoined task values may be discarded when the scope finishes. Body failure takes
precedence over unobserved failures; otherwise preserve the first scope-level
terminal reason. No complete historical outcome log grows with task count.

A trap, handler `host.exit` (including zero), invalid result schema or unsupported
native operation is a scope-level fault with a distinct bounded category and task
ID. It cancels the scope; it is not a normal typed task error. Fatal VM/allocation
failure retains the existing terminal policy and may prevent a report. A nested
scope fault returns an ordinary `Error(ScopeError)` to its live parent task,
allowing the parent to choose policy; corruption/fatal VM failure is not isolated.

`cancel(task)` is idempotent request acceptance, not proof of termination. Await
`join(task)` for its terminal outcome and owned-resource quiescence. A committed
completion wins over later cancellation. `cancel_scope` may cancel the calling
participant, so subsequent source code is not promised to run. There is no async
exception injected into user code. Tasks spawned into the same Scope are siblings
for lifetime purposes, even when one task called spawn for another: cancelling
that task does not cancel its shared-scope peers. A nested scope owned by that
task is cancelled and joined with it. Use a nested scope when a subtask tree must
share one cancellation boundary; scope cancellation always covers all descendants.

## Dynamic admission, joins and nesting

Any active participant holding a Scope capability may spawn a child in that scope,
including from inside another worker. This enables work that creates more work.
New jobs need not be known at scope entry. Admission after scope-body completion
or stop returns `ScopeClosed`; admission exceeding active-task/outcome budgets
returns `AtCapacity` immediately. **Spawn never waits while holding a worker slot.**
Applications can use a fixed worker pool and bounded job channel when work items
outnumber task slots, or join existing tasks before spawning more.

A worker completing releases its active slot. Its typed outcome occupies a
separately bounded record until joined or scope teardown. `join` consumes that
record once; alias handles do not duplicate it. Concurrent/second join attempts
return InvalidHandle(AlreadyJoined) (the first join claims it), and self-join
returns InvalidHandle(SelfJoin).
A waiting join cancelled before delivery releases its claim; it does not discard
the target outcome. Record recycling increments generations, rejecting stale
handles. Handles are identities, not access to VM pointers. Result snapshot failures
become scope faults with limit/schema categories; never an ill-typed R or E.

Nested scopes are supported, not detached: each inherits the earlier ancestor
deadline and no greater capabilities. Root budgets account for all descendant
workers, coordinator tasks, channels, pending operations and retained snapshots;
creating a nested scope cannot multiply the root resource allowance. Scope-local
limits may be stricter. Parent tasks waiting for nested scopes still occupy their
slots. Nested-scope creation/admission fails promptly on exhausted budgets, rather
than waiting for a child slot that the parent itself holds. Explain this case and
prefer channel-fed pools for recursive fan-out at tight limits.

The design does not promise arbitrary application protocols are deadlock-free.
Join cycles and channel cycles can be written. Reject self-join and diagnose known
waits at deadlines; bounded queues and eventual cancellation are not automatic
cycle detection. All runnable participants need fair bounded scheduling turns.

## Channels and typed communication

Channels are bounded MPMC queues. Receive removes one item and transfers it to
one receiver, not every receiver. FIFO is defined by successful send commitment;
concurrent senders have no source-order guarantee. Requests can include a scoped
reply sender to form request/reply protocols. Tagged unions allow heterogeneous
message variants without erasing types. Values and returned task results remain
typed; there is no generic untyped mailbox or string-based invocation.

`send` waits for capacity, then commits exactly once or returns an ordinary error
if the still-live sender cannot send. Success means queue commitment, not handling,
output publication or durability. A cancelled task is not resumed merely to return
an error. Cancellation after commitment does not retract the queued item. Applications
requiring processing acknowledgement send explicit reply messages with IDs; no
automatic retries or exactly-once external-effect guarantee is implied.

`receive` returns `Some(value)` for a transferred message. `close(sender)` closes
**the whole channel** idempotently, not just that handle: committed messages drain,
then receivers get `None`; pending/uncommitted sends fail with `Closed`. With
multiple producers, the coordinator closes only after they have all finished.
Closure is explicit, not based on garbage collection or reference counts.

`release_channel(channel)` reclaims a channel record only when it is closed,
drained and has no pending send/receive/completion or lease owned by that queue.
Otherwise it returns `Busy`, without waiting or dropping data. Channel is an opaque
owner control object with sender/receiver accessors; applications cannot fabricate
it from endpoint IDs. Release is available only in its owning scope. Recycling
increments a generation; alias endpoints then return `ChannelReleased`, not access
a replacement queue. Endpoint aliases already queued in other channels are
capability tokens, not pointers or keepalive claims on that channel record; after
retirement they can still be received but operations return ChannelReleased.
Their own transport snapshots remain charged until released. Existing received
immutable values remain valid. This allows
a long-lived request/reply service to create, use, close and release one reply
channel per request without exhausting its lifetime channel count. The channel
budget bounds simultaneously retained records, not all channels ever created.

Scope
cancellation aborts channels owned by that scope or its descendants. For borrowed
ancestor channels it removes only the cancelled participants' pending operations;
it neither closes the ancestor channel nor discards its queued messages or cancels
unrelated participants. The receive/send commit rules still apply to already
committed transfers. Owned-channel abort releases/discards its queued messages
and wakes or cancels waits according to each participant's terminal state.

Receive has a single owner-serialised handoff commit. Cancellation before that
commit leaves the message queued for another receiver. Cancellation after it
releases/discards the handed-off value with the receiver; it does not requeue it,
even if source code never resumes to process it. The source-visible `Some` is
therefore not a durable processing acknowledgement. Race tests must force both
orders and account for exactly one queue removal and lease release.

A message exceeding the per-message budget fails immediately, never waits for an
impossible capacity. Pending sends reserve from bounded owner accounting before
snapshot copying; oversubscription cannot allocate unlimited prepared messages.
Channel message count and snapshot bytes are distinct bounds. Control/completion
capacity is reserved separately so a full data queue cannot suppress cancellation
or terminal outcomes. Application-retained received data is outside queue capacity,
but still inside applicable retained-value accounting where the runtime supports it;
no whole-process heap bound is claimed.

Public endpoints can be delegated within their scope and borrowed by descendants.
The owning ancestor cannot finish until descendants quiesce, so its owner state
outlives those borrowers. Explicit release may retire a particular channel earlier;
borrowed alias operations then return ChannelReleased through generation checks. Tasks may receive/capture an endpoint whose owner is
their own scope or an ancestor. An endpoint may enter a channel message only if
its owner is the destination channel's owner or an ancestor of that owner: a
child-owned reply endpoint cannot enter an ancestor queue which may outlive it.
Unrelated/sibling ownership and upward escapes are rejected. This permits a parent
to pass its input/output endpoints into a nested processing scope for a genuine
streaming composition. A parent-owned reply channel can be lent down and returned
through parent-owned messaging; a child-owned reply channel cannot escape up.

Borrowing grants the endpoint's existing operations, including close for a Sender,
not access to channel-owner release or broader scope authority. Task and Scope
control capabilities remain restricted to their exact scope. The implementation
needs verified public capability delegation, lifetime and generation checks;
today's internal WorkerEndpoint capture/transfer restrictions stay unchanged.

## Values, capabilities and support boundary

Ordinary contexts, messages and R/E values use existing verified v10 schemas and
snapshot machinery: eligible immutable scalars, text/bytes, records, variants and
collections with nominal identity preserved. Snapshot charging includes copied
nodes, containers and record metadata, not just payload byte lengths. Specify
value/depth/byte limits and the accounting revision in the reference. Callable
handlers are explicit admission arguments; closure captures follow these rules.

Scope/Task/Sender/Receiver are controlled exceptions to ordinary snapshot transfer:
they may appear in task context/capture or scoped messages only under the owner
and ancestor-borrowing rules above. They cannot be returned from scope, stored in longer-lived State,
embedded in escaping closures or written to persistent data. State and active
native streams/resources remain ineligible ordinary payloads in V1. Static checks
reject known escapes; runtime ownership/generation checks backstop indirect cases.
This requires a compiler/runtime capability design, not a claim that existing
ordinary opaque records already enforce lifetimes. Exact nesting/escape examples
and saved-bytecode rejection are implementation prerequisites.

Capabilities derive from the actual calling invocation, never broader ambient
authority. Public process execution is required for the developer-tool consumer.
The first required support matrix includes pure computation, task/channel
operations, process execution, the filesystem discovery/metadata/read/atomic-write
operations used by the developer tool, its console reporting, and monotonic
time/deadlines. Each needs scope-aware progression and cancellation acceptance
before this consumer can ship; they are not optional follow-ups. HTTP and other
native operations remain separately assessed and documented. Unsupported
operations fault clearly rather than hang or secretly grant permission. Existing
crawler callbacks cannot create a root scope until their owner supplies the same
verified parent-scope integration; fail explicitly if that bridge is absent.

## Bounds and deadlines

A root scope has documented defaults for active workers, coordinator/scope count,
channels, pending operations, unobserved outcomes, snapshot bytes/value count/depth
and maximum message size. The implementation assessment must provide one internally
consistent capacity ledger and reject configurations it cannot honour before body
execution. Reserve an outcome record before every task/coordinator admission and
a completion/control slot before each pending operation. Every admitted task has
room for its terminal state independently of data-channel fullness; terminal
records are bounded by active plus retained-unjoined tasks. Each task has at most
one awaited operation pending. Fault previews have a separate bounded reservation
and cannot require free data-queue capacity. Admission rejects if any reservation
is unavailable. Implementations may coalesce equivalent records, but must prove
these invariants under one-event/saturated-control tests. Common controls are concurrency and optional work deadline; detailed
resource settings have discoverable defaults rather than mandatory boilerplate.

A root's default deadline is absent, supporting long-running bounded services.
Callers can set a positive duration; nested scopes inherit the minimum remaining
ancestor deadline. Deadlines include preflight and work, never reset per message.
Invalid options precede deadline checks. Expiry before the body starts returns
`ScopeError.DeadlineBeforeStart` with no body effects; after start it cancels the
scope and returns `ScopeError.Deadline` after cleanup. A root with no deadline can
wait indefinitely on a broken user protocol; explain this honestly.

The runtime must terminate/reap its own subprocesses and reconcile completions
before releasing owner state. `process_async_destroy` requests cancellation but
does not establish completion; `process_async_drain` uses a global active count.
Neither alone proves per-scope quiescence. Demonstrate per-owner cleanup without
draining unrelated invocations. Work timeout is not a hard cleanup-return deadline.
A backend unable to establish quiescence cannot be accepted for that scope; its
failure-to-quiesce terminal policy must be settled before implementation.

## Convenience: concurrent map

Retain an array operation, named `workers.map`, not the entire worker system:

```text
map[J,R,E](inputs: [J], handler: AsyncFn[J,Result[R,E]],
           options: MapOptions = map_defaults()): Result[MapReport[R,E],MapError]
```

It is async, creates a scope with a bounded pool and channels, streams
indexed inputs, collects outcomes while workers run, and returns results in input
order. Per-item Result[R,E] values are sent as typed message data, preserving E
rather than triggering the scope's fail-fast diagnostic-summary path. A bounded
per-input ledger records worker claim before handler execution and terminal result
commitment, so Cancelled and NotStarted are distinguishable under stop races. Defaults
may stop admission on the first observed domain failure; an explicit collect-errors
policy continues. The map collector owns that policy. On stop it cancels producer/worker tasks,
not its own coordinator, joins them and drains committed item records before
constructing the report. Joining a sender does not await processing of already
committed messages, which are owned by the channel. Scope-level traps/owner
faults return MapError rather than a fabricated complete per-item report. Distinguish Succeeded, Failed, Cancelled and NotStarted per input.
Report retention has an explicit budget; a caller with a large/infinite stream
uses the foundation and incremental collector instead of accumulating an array.
The convenience cannot mint broader authority or bypass scope budgets.

Implementation refinement: the enclosing scope uses CancelOnError for infrastructure
failures. Domain errors remain typed event data under both map policies. A failed
event transfer must terminate the pool rather than leave an Isolate collector waiting
for an event that can never arrive. Concrete defaults and retention accounting are
specified in the [map reference](../../reference/worker-map.md).

## Developer-tool acceptance consumer

`dev-tools build --jobs N` selects a channel-fed pool with N transform workers,
one producer and one collector. Capacity planning includes those extra participants,
not just N. Omitting `--jobs` preserves the existing serial implementation and
per-process five-second timeout. Explicit `--jobs 1` selects the new pool protocol,
not a promise of identical ordering of unrelated external effects.

Keep incremental per-file publication rather than coupling concurrency to a new
all-or-nothing build transaction. The collector validates each result, writes its
output atomically per file, and records progress; completed files remain if later
work fails. Never buffer every result to fake input-order printing: report progress
in completion order with stable file names, and produce a bounded summary. The
consumer defines a finite maximum accepted-file count (initially the existing 256)
and validates destination mapping/overlap before admitting each transform. Preserve
existing symlink/path limitations; no new sandbox claim.

The producer closes the input channel after discovery. After joining producer and
all transforms, the coordinator closes results; the collector drains and finishes.
The consumer selects CancelOnError: every producer, transform and collector
returns its failure as `Error(BuildProblem)`, which the owner observes on its
reserved completion path and uses to cancel the coordinator and peers. It does not
try to send failure notification through a full data queue. Thus joining producer
first cannot hide a failed collector indefinitely. Coordinator Error likewise
aborts the scope; there is no detached cleanup or implicit retry.

BuildProblem includes affected file, phase and bounded detail. The tool sets the
failure-preview allowance to 16 KiB and bounds its domain preview plus scope
wrapper to fit the final 16,384-byte render limit (including escaping, labels and
the existing path-length limit), with the affected file and phase first. Any detail
truncation is explicit; it must not remove the required file/phase information. A test
must demonstrate exact file/phase fidelity rather than accepting a truncated generic
message. This is readable failure reporting, not preservation of a heterogeneous
typed E outside the scope. Typed recovery examples instead select Isolate.
The collector reports each publication before receiving the next result; if
reporting fails after a write, the error names that file and phase. The progress stream is useful evidence, not a complete commit log: sibling
failure can cancel the collector after a write commits but before its report.
Final failure says partial outputs may remain and progress may be incomplete;
users must inspect/reconcile outputs before retrying. No protected commit/report
transaction or unbounded retained failure report is implied.

Pool mode documents per-message input/output limits, channel capacities and total
snapshot reservations with metadata headroom. Keep the current per-process timeout;
an optional overall `--timeout-seconds N` applies to the whole pool. Do not silently
inherit the old proposed map's 60-second or 16 MiB aggregate defaults. Subprocesses can
have effects beyond captured output; successful send is not successful publication.
A failed write reports the affected file and previously published files without
claiming rollback. Tests must verify bounded out-of-order progress and failure
notification while both data queues are full.

## Required demonstration before calling this general-purpose

The first release must demonstrate all of these using the same public primitives:

| Scenario | Required evidence |
| --- | --- |
| Streaming producer/consumer | Inputs discovered while workers run; producer can outlive any finite initial batch; queue saturation suspends without unbounded allocation |
| Multi-stage pipeline | At least two transformation stages and an incremental collector; typed channels, close/drain and failure shutdown |
| Dynamic tasks and request/reply | A running task admits another task; handles and closed/drained reply channels recycle for more sequential requests than the simultaneous channel budget; capacity rejection is handled |
| Nested streaming scope | Parent endpoints borrowed by descendants carry a live stream; child-to-parent escape and sibling misuse reject; parent cancellation joins borrowers |
| Long-lived worker | Several request/reply cycles with no deadline, then explicit termination/closure and complete cleanup |
| Array convenience | Finite ordered results and error policies over the same foundation; no separate native map-only owner |
| Developer tool | Real bounded subprocess overlap, incremental publication, failed child/output, cancellation and per-owner process cleanup |

These are acceptance fixtures/workflows, not six new standalone applications.
No crawler or C extension may be required by the source caller. A review must
explicitly judge these capabilities against the goal, as well as runtime safety.

## Implementation boundary and focused validation

Reuse worker_group/service, typed snapshots and wait machinery where valid. Current
worker-group registration freezes at start: dynamic spawn needs safe generation-
checked slot reuse or coordinated groups, not merely exposing its existing add
function. Public delegation differs from current invocation-bound internal endpoints.
Scoped escape restrictions, nested accounting and parent cancellation are material
compiler/runtime design work. Do not call this a source-only wrapper change.

Before implementation selection, close exact public records/errors/defaults,
capability lifetime checking, dynamic owner/slot reuse, scope-aware host support and
quiescence policy. Assess bytecode/verifier/seed compatibility instead of assuming
a new version is or is not needed. Generality is part of the first public acceptance;
internal staged deliveries must not be presented as completion of the public API.

Suggested stages: owner/scopes and task lifecycle; typed public channels and
capability delegation; nested/dynamic composition and process backend; developer
tool plus convenience and public acceptance. Determine PR sizing after assessment.
The examples programme continues independently; it can adopt the API after release.

Design changes use documentation/link checks only. Implementation uses focused
native, compiler, source/saved and installed checks for changed behaviour, with
schema/escape rejection, aliases/stale handles, close/send races, cancelled joins,
full-queue control progress, nested quotas, unobserved failures and real process
cleanup. Preserve successful evidence for unchanged components. No full verification
is authorised by this request.

Measure empty scope, single task, serial/one-worker/2/4-worker process workloads,
message throughput and peak memory under saturation. Separate scheduling overhead
from external-process parallelism. Agree targets from the baseline before acceptance;
do not restart the prior whole-compiler performance programme. No release allocation,
stable installation or website publication is authorised. Future public docs must
include task/channel recipes, clear lifetime/error explanations and the complete
streaming developer-tool example.

## Review of the general-purpose revision

Independent review explicitly assessed goal fit, not only coherence of a finite
map. It found the scope/task/channel foundation capable of expressing long-lived
communicating workers, and identified missing supervision, consumer host support,
channel reclamation and a nonfunctional proposed nested bridge. The revision
selects fail-fast versus isolated supervision with explicit typed-error limits,
makes the consumer's required host operations mandatory, adds generation-checked
channel release, and specifies ancestor endpoint borrowing instead of that bridge.
These are design contracts, not assertions of existing compiler/runtime support.

Correction review also required explicit cancellation boundaries for borrowed
ancestor channels, generation-safe lifetime wording, incomplete progress after
cancellation between publication/reporting, and preservation of typed item errors
inside map. The original Isolate mechanism is refined above to distinguish item
errors from infrastructure failure. The reviewer found no
further objection to the revised general-purpose scope.

Final targeted correction review confirmed all four follow-up corrections resolved,
with no remaining blocker in those contracts, and explicitly judged the revised
design to meet the general-purpose goal. Implementation and executable acceptance
remain outstanding; no tests were run as part of the independent review.

## Usage-driven refinement

The [three complete usage designs](public-worker-api-examples.md) refine join to
one Result layer, make message capacity a direct channel argument and supervision
a named scope argument, and clarify automatic teardown versus explicit close.
These change proposed API shapes, not implemented code. No implicit error
conversion, exception handling or new syntax is introduced.

Independent usability review found no blocking issues in the complete examples
or refined signatures. Its optional rendering-limit refinement is incorporated
above, and the examples' introduction is simplified. Executable acceptance still
requires implementation of the public worker API.

### Implemented nested-capacity mapping

The native public integration returns `ScopeError.AtCapacity(LimitKind)` for
nested admission exhaustion. `ActiveTasks`, `TaskRecords`, `Scopes` and
`PendingOperations` identify the exhausted enclosing allowance. The caller still
occupies a task slot while waiting; increasing nesting does not bypass the limit.
This extends exhaustive matches on ScopeError and LimitKind. The
[implementation evidence](public-worker-nested-public.md) records source/saved
acceptance and the remaining browser gate.
