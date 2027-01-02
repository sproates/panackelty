# Scoped workers

Import `stdlib/workers as workers`. These public operations are on `next` after
alpha.20 and require the matching compiler, runtime and standard library. For
complete programs and ownership explanations, see the [worker guide](../guides/WORKERS.md).
The [array map reference](worker-map.md) covers the finite-array convenience.

## Operations

| Operation | Result | Contract |
| --- | --- | --- |
| `await scope[T,E](body: AsyncFn[Scope,Result[T,E]], failure: FailurePolicy = CancelOnError(), options: ScopeOptions = scope_defaults())` | `Result[T,ScopeError[E]]` | Creates an owner, runs its body and joins owned cleanup before returning |
| `spawn[C,R,E](scope: Scope, handler: AsyncFn[C,Result[R,E]], context: C, options: SpawnOptions = spawn_defaults())` | `Result[Task[R,E],SpawnError]` | Synchronous admission; copies eligible context and captures under limits |
| `await join[R,E](task: Task[R,E])` | `Result[R,JoinError[E]]` | Claims and waits for one terminal outcome; observes typed failure |
| `cancel[R,E](task: Task[R,E])` | `Result[Unit,ControlError]` | Requests cancellation; join separately to observe completion |
| `cancel_scope(scope: Scope)` | `Result[Unit,ControlError]` | Requests cancellation of that scope |
| `channel[T](scope: Scope, capacity: Nat, options: ChannelOptions = channel_defaults())` | `Result[Channel[T],ChannelError]` | Creates a bounded typed queue; capacity must be positive and fit scope limits |
| `await send[T](sender: Sender[T], value: T)` | `Result[Unit,ChannelError]` | Copies/adopts a validated snapshot; suspends on queue pressure |
| `await receive[T](receiver: Receiver[T])` | `Result[Option[T],ChannelError]` | Receives a committed message; None after close and drain |
| `close[T](sender: Sender[T])` | `Result[Unit,ChannelError]` | Closes admission, preserving buffered values; repeated close is harmless |
| `release_channel[T](channel: Channel[T])` | `Result[Unit,ChannelError]` | Recycles closed, drained, idle channel storage; stale endpoints remain invalid |

`Scope`, `Task[R,E]`, `Sender[T]`, `Receiver[T]` and `Channel[T]` are opaque
capabilities. A channel exposes `.sender` and `.receiver`; its control state is
private. Task outcomes have one join claimant. Invalid, competing, repeated or
self joins are explicit errors; cancellation of a waiting join preserves the
runtime's claim rules. Keep task handles within their owning scope.

## Options

`ScopeOptions` is a record; use `{..workers.scope_defaults(), field: value}`.
All resource limits below are positive; runtime validation also checks consistency
and implementation ceilings. Defaults are:

| Field | Default |
| --- | --- |
| `active_tasks` | 32, including each scope body |
| `scopes` | 8 |
| `task_records` | 64 |
| `channels` | 32 |
| `queued_messages` | 256 |
| `pending_operations` | 32 |
| `snapshot_bytes` | 16777216 |
| `value_bytes` | 1048576 |
| `value_nodes` | 4096 |
| `value_work` | 65536 |
| `value_depth` | 32 |
| `failure_preview_bytes` | 4096 |
| `deadline` | None; optional Duration |

Descendants consume ancestor budgets and cannot increase them. Channel options
must fit the effective owner limits. `ChannelOptions` defaults are `bytes:4194304`,
`value_bytes:1048576`, `nodes:4096`, `work:65536`, `depth:32`. These are snapshot
accounting limits, not a process RSS promise. `SpawnOptions` has `label:Option[Str]`,
defaulting to None; labels identify bounded failure diagnostics.

`FailurePolicy.CancelOnError()` is the default. `Isolate()` allows typed recovery
through join without cancelling unrelated siblings on an ordinary task error.
Traps and unsupported operations are faults, not recoverable task E values.

## Errors and lifetime

`JoinError[E]` has `Failed(E)`, `Cancelled()` and `InvalidHandle(JoinFault)`.
`ScopeError[E]` preserves `Body(E)`, option/deadline/cancellation/capacity errors,
`TaskFailed(FailureSummary)`, `UnobservedFailure(FailureReport)` and
`Fault(WorkerFault)`. The summary is bounded human diagnostic data; use Isolate
and join when the original typed task error matters. A successful body cannot
silently discard unobserved task failures.

`SpawnError` distinguishes invalid options, capacity, closed/foreign scopes and
transfer errors. `ChannelError` additionally distinguishes released, closed and
busy channels. `ControlError` reports invalid handle control. Public error types
provide `render()` for explanations; match their typed variants for recovery.
`TransferError` identifies byte/node/work/depth limits, invalid schemas or invalid
capabilities. The full variant definitions are in the
[stdlib source](../../src/stdlib/workers/).

Borrowed ancestor sender/receiver capabilities may be used by descendants under
the owner rules. Scope and Task controls do not cross that boundary. State, live
host resources and callables as ordinary messages/results are not transferable.
Eligible handlers can capture other eligible handlers directly. Scope completion
joins owned cleanup; it does not undo committed messages or external side effects.
The native and browser host profiles differ as described in the guide.
