# Concurrent work with scoped workers

Public workers are available on `next` after alpha.20. Use a matching development
compiler, VM and standard library; the published alpha.20 installation does not
include this API yet. These are cooperative tasks in one VM. They overlap supported
asynchronous waits; they do not execute CPU-heavy code on several cores.

## Choose the shape of the work

| Work | Start here |
| --- | --- |
| A finite array with one result per input | [workers.map](../reference/worker-map.md) |
| Independent operations with explicit typed recovery | scope, spawn and join |
| Discovery that continues while processing runs | [streaming pool](../../examples/concurrency/streaming_pool/main.panack) |
| Several processing stages | [two-stage pipeline](../../examples/concurrency/two_stage/main.panack) |
| A service handling repeated requests | [request/reply server](../../examples/concurrency/request_reply/main.panack) |
| A stage with its own cancellation boundary | [nested workers](../../examples/concurrency/nested_workers/README.md) |
| Build files through bounded subprocesses | [developer tool](../../examples/tools/developer_tools/README.md) |

For a few files, the [map example](../../examples/concurrency/mapped_workers/README.md)
is enough. Its async handler reads a file and returns a size or a readable error.
`CollectErrors` retains each file's result in argument order. There is no need to
create channels yourself. Use a streaming collector when retaining every result
would be too expensive or when results should be published as soon as they arrive.

## Start work and wait for it

```panack
import stdlib/workers as workers

async double(value: Nat): Result[Nat,Str] { Ok(value * 2) }

async calculate(owner: workers.Scope): Result[Nat,Str] {
  task <- workers.spawn(owner,@double,21) or problem {
    return Error(problem.render())
  }
  answer <- await workers.join(task) or problem {
    return Error(problem.render())
  }
  Ok(answer)
}
```

Call `await workers.scope(@calculate)` to start the owner. The scope calls its body
with a `Scope` capability. `spawn` admits the task synchronously and returns a
`Task[Nat,Str]`; `join` waits for its result. A running task may spawn further work
in the same scope. A scope does not return while its admitted children are still
running. Start independent tasks before joining them if their waits should overlap.

The [complete simple worker](../../examples/concurrency/scoped_worker/main.panack)
prints `42`. The [process example](../../examples/concurrency/process_workers/README.md)
starts two commands before waiting for either one. Invocation permissions and host
capabilities still apply. Workers do not grant access the calling program lacked.

## Recover from domain errors deliberately

The default `FailurePolicy.CancelOnError()` cancels siblings when a task fails.
Choose `FailurePolicy.Isolate()` when you intend to join failed tasks and recover
from their typed errors. `JoinError[E]` distinguishes `Failed(E)`, `Cancelled()`
and `InvalidHandle(...)`. Match `Failed(problem)` to use the original E; a
rendered diagnostic is a human explanation, not a substitute for typed recovery.

Observe every task outcome you intend to recover from. An Isolate scope does not
silently discard unobserved failures. A runtime trap, explicit process exit or
unsupported host operation is a worker fault, not an ordinary application error.
Scope errors distinguish these faults from body errors, deadlines and cancellation.
The [map reference](../reference/worker-map.md) explains its item-error policy:
map transports item failures as typed data while cancelling on infrastructure failure.

## Connect tasks with typed channels

`workers.channel[T](owner,capacity)` returns a channel with a public `sender` and
`receiver`. Send and receive are async:

```panack
await workers.send(channel.sender,value) or problem { return Error(problem.render()) }
next <- await workers.receive(channel.receiver) or problem { return Error(problem.render()) }
```

A full queue suspends the sender; an empty open queue suspends the receiver. Closing
the sender rejects new sends but preserves queued messages. Once those messages
are drained, receive returns `None()`. `Some(value)` is ordinary typed input.
Assign responsibility for closing each stream. Scope lifetime cannot guess when a
producer has finished.

The two-stage example has a producer, a squaring stage, an incrementing stage and
an incremental collector. Three capacity-one channels connect them. Each stage
closes its own output after its input ends. The collector keeps a count and total,
not an array of every intermediate value. All tasks are started before any joins.
If a stage fails, fail-fast scope cancellation wakes the blocked stages and joins
cleanup; the acceptance test injects that failure as well as checking success.

`release_channel` recycles a closed, drained channel with no pending operation.
It refuses a busy channel. Old endpoints stay invalid after its slot is reused.
The request/reply example creates, drains and releases 40 reply channels while
allowing only two live channels. It also handles the expected capacity rejection
from attempting a third channel. This is the pattern for a long-lived worker;
it does not require reserving a channel for every future request.

## Ownership, cancellation and bounds

Scope and Task handles belong to their owner. Child scopes may borrow ancestor
senders and receivers; child-owned capabilities cannot escape into an ancestor's
result or queue. An endpoint grants its documented operations, including closing
a sender, so callers must agree who owns that responsibility.

`workers.cancel(task)` requests cancellation; `await workers.join(task)` observes
its completion. Cancel the task awaiting a child scope to cancel that subtree.
Already committed channel messages survive sender cancellation. A scope waits for
owned cleanup before returning, but cancellation does not undo external effects
such as a file already published by a worker.

Use immutable snapshots for worker context. Eligible handlers may capture other
eligible handlers and borrowed endpoints. State and live host resources cannot
be copied into a worker. These are enforced transfer boundaries, including for
saved bytecode, rather than conventions for examples.

Start with `scope_defaults()` and use record updates for specific limits. Count
the coordinator, producers and collectors as well as transformation workers when
planning active tasks. Limits also cover retained task records, channels, queued
messages, pending operations and snapshots. Optional deadlines are part of the
scope options. Child scopes consume ancestor limits; nesting cannot create extra
capacity. Explicit cancellation works when no deadline is configured.

Native process/timer operations support asynchronous waiting. Native filesystem
and console cleanup is task-owned, but this does not mean every filesystem call
runs asynchronously at the operating-system level. Browser workers support their
bounded captured output; filesystem, process, console input and async sleep remain
unsupported in that adapter. Code should not infer a host capability merely from
the presence of the workers module.

## Running the examples

From a development checkout:

```sh
PANACKELTY_STDLIB_PATH="$PWD/src/stdlib" ./panack-vm run bootstrap/compiler-v10.bc run examples/concurrency/request_reply/main.panack
```

An isolated installation made from the matching candidate supports the ordinary
`panack run main.panack` and `panack compile main.panack -o main.bc` commands.
`panack run main.bc` then needs no source files. Candidate installation acceptance
replays the simple worker, request/reply, two-stage, process and map examples after
relocation, without a checkout standard-library override. This is acceptance
of an unpublished candidate, not an instruction to replace a released installation.
