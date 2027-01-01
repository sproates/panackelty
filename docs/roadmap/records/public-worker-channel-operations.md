# PW2 public typed endpoints and asynchronous messaging

GI#1013, following merged foundation #1037 (`c7b88c07`). That merge reuses
focused Linux/macOS [run 53185421000](https://github.com/sproates/panackelty/actions/runs/53185421000)
at exact head `2d81cb6f`. This batch connects the registry to ordinary Panackelty
programs, following the [reviewed API](public-worker-api-design.md).

## Public behaviour

`workers.channel[T](scope, capacity: 1)` returns an opaque `Channel[T]` with public
`sender` and `receiver` projections. Creation, close and release are ordinary
operations; send and receive are async. The [complete example](../../../examples/concurrency/typed_channels/README.md)
runs a producer and consumer through a capacity-one channel and prints `10`.

Native endpoint values carry scope identity, slot, generation and invariant payload
schema. Canonical Channel also contains private release authority. Users cannot
construct endpoints, access that authority or destructure Channel. The compiler's
projection exception applies only to the canonical toolchain Channel sender and
receiver fields; it does not expose other opaque record representations.

Each suspended task retains at most one queue ticket. The owner polls it between
VM steps, completes the checked typed reply and acknowledges the ticket. Cancelling
a task cancels an uncommitted send or pending receive; committed receives are
released without requeueing. Scope shutdown clears waits before destroying queues.
Full data queues do not prevent close, cancellation or task completion.

Close drains committed messages and then yields `None`. Release refuses busy
channels; stale aliases report ChannelReleased after retirement/reuse. Immutable
received data retains its shared snapshot charge while aliases live. Same-scope
Sender/Receiver tokens may travel through contexts, captures and channel messages,
including after their target channel has been retired. They grant no keepalive or
new authority. Scope, Task and channel control cannot enter messages. Task/scope
results still reject capabilities; ordinary snapshots remain unchanged.

Channel limits fit the scope's byte/node/work/depth limits. Errors distinguish
closed/released/foreign handles, busy release, channel/capacity/operation limits
and transfer bounds. In this non-nested owner, one wait per active task and
`pending_operations >= active_tasks` bound combined join/channel waits. PW3 must
compose this accounting for nested owners rather than duplicating allowances.

## Compiler and validation

The first example exposed a generic-default defect: an explicitly supplied type
argument was dropped when checking the omitted options helper, whose parameter and
return types did not mention that argument. Generated default calls now preserve
fully supplied explicit type arguments. An independent generic-default case and
the normal channel call cover the correction; existing record-update/default output
is retained.

The seed refresh reproduces identical stages 2, 3 and 4. Seed SHA-256:
`4d1e313abca7f8a0014b996f83060b9e8cab0149509cb67d3e4694e96de64dc9`.
The standard-library conformance artifact remains
`df69369eda57f39082deacf91602a670b5ddd738d700a75ad521db041883fb91`.
The seed remains encoded as v10; scoped programs use the unpublished v11 format.

Focused validation covers public source/source-free saved execution, queue drain,
retirement and reuse, delegated endpoints and retired aliases, cancelled senders
and receivers, byte/node/work/depth bounds, private representation and direction
refusals, malformed native operation contracts, controlled one-step lifetime
replays and allocation-failure injection. Existing PW1, schema, snapshot, queue,
v10 adapters, cache invalidation and native header checks remain in the worker route.
Native registry generation and portable browser source inventory are checked too.
Inventory is not browser runtime acceptance of this new candidate.

## Remaining acceptance

Public channel operations merged in #1038 as `e9c0ef7f`, after focused Linux/macOS
run 53188812723 passed on head `04bd6bd9183326e943cdd6a3fb2c20d4213bf9fe`.
The [streaming-pool acceptance record](public-worker-pool-acceptance.md) now covers
the multi-worker pipeline, failure/saturation and throughput/reclamation evidence.
The [PW2 acceptance ledger](public-worker-pw2-acceptance.md) records matching
browser #25, now merged as `5d204aa7`; PW2 implementation gates are met.
Nested scopes, owner-aware host I/O, developer-tool integration and array convenience
remain PW3–PW6. No full verification, stable installation or publication is included.
