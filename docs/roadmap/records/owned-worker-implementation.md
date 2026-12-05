# Owned worker execution: initial native implementation

Implementation checkpoint, 5 December 2026. Refs
[GI#789](https://github.com/sproates/panackelty/issues/789), RM#191, and the
[supporting design in PR #790](https://github.com/sproates/panackelty/pull/790).
This is an intermediate native foundation, not a working crawler or a public
source task/channel API. [PR #791](https://github.com/sproates/panackelty/pull/791)
merged into `next` as `ad555693` on 5 December. The merged tree is identical to
the locally validated PR head `5ee27189`.

## Integrated scope

`worker_group` owns a fixed set of independent native tasks. Registration freezes
before dispatch. Expected completion, premature normal return, unexpected task
failure and requested shutdown are distinct terminal outcomes. Unexpected failure
stops the group while its service caller survives. Outcomes occupy preallocated
worker records and do not compete with a full data completion queue. Existing
parent/child task semantics and bytecode remain unchanged.

Failure observation occurs before dispatching after completion/deadline delivery,
and after each dispatched instruction. A sibling cannot consume the remaining
execution budget after an observed terminal failure. When no worker is ready,
pumping returns without spinning through the unused budget. Regression cases
cover traps, queued error completions, deadline expiry, premature returns and
large-budget failure/idle scenarios in a bounded subprocess.

A group is one failure domain: its unexpected terminal failure cancels remaining
members immediately. An adapter needing the sink to drain after a producer failure
must keep that sink in a separately owned group or service under the surviving
caller. Group stop is terminal cancellation, not the crawler's phased graceful
stop. Composing those failure domains and preserving their reserved control/output
capacity is part of adapter acceptance, not an implicit guarantee of this wrapper.

`worker_queue` provides bounded native byte messages with cancellable send and
receive tickets. FIFO commitment is distinct from sender observation and receiver
release. Close rejects uncommitted sends and drains committed messages; abort
preserves one discard disposition for each committed buffered message. Received
messages remain charged until explicitly released. Sender outcome records survive
receiver release until the sender acknowledges them. Queue-scoped monotonic ticket
IDs reject stale and foreign operations even as storage slots are reused.

The first payload interface copies raw bytes. This deliberately limits the
implementation to data without implicit language authority. It does not yet
transport arbitrary Panackelty records, callbacks, State or endpoint values.
Copied payload bytes and fixed ticket-array capacities are bounded separately;
allocator overhead, caller-owned aliases and application allocations are not a
claimed whole-process memory bound. An oversized message or exhausted waiter/
retained-message budget returns a limit outcome without partial admission.

Pending tickets represent native wait registration, not thread blocking. A service
adapter must connect ticket state changes to worker completions without busy
polling, and distinguish queue commitment from awaited sink acknowledgement. That
adapter, invocation authority and combined resource/wait-graph validation remain
work to implement; isolated queue correctness does not establish crawler progress.

## Validation and limits

`build/vm/test_modules worker-execution` checks supervised outcomes, premature
completion, deadlines, shutdown, duplicate completions, FIFO transfer, copied
payload independence, retained-byte accounting, repeated slot reuse, foreign and
stale tickets, send/receive cancellation, close, abort dispositions and zero-length
messages. The same contracts run in the normal native module suite. Full local
`make check` is required before this branch is reported validated.

No language, intrinsic, opcode, compiler seed or packaged standard-library API
changes. Existing functional suites remain the source/bytecode regression gate;
new behaviours are exercised through the native service interface because no
public source operation exposes them yet. No website or release allocation change
is needed for these internal primitives.

Allocation is bounded by configuration. Queue selection scans bounded slot arrays;
this prioritises explicit lifecycle/accounting over an unmeasured throughput claim.
There is no production caller yet, so existing programs do not execute this code.
Measure queue/worker throughput and retained memory when integrating the adapter.
Full local `make check` passed on 5 December in 880 seconds, including unit,
functional, bootstrap, release-smoke and quick-start checks. The focused native
contracts and documentation/link checks also passed. The historical timing-budget
warning is not evidence of a regression caused by these new primitives; no matched
performance comparison was performed.

The hosted [integration Check run](https://github.com/sproates/panackelty/actions/runs/47538826524)
passed on the merge commit. Under the current `next` push route, it runs
documentation/routing and source-coverage integrity checks; package builds,
full validation and the PR-only Linux smoke are skipped. Its successful gate
jobs do not establish fresh package or cross-platform worker validation.
The full runtime acceptance evidence for this slice remains the local run above.
The separate [bounded bytecode fuzzing run](https://github.com/sproates/panackelty/actions/runs/47538826633)
also passed its harness contracts, corpus replay and sanitizer campaign. This is
bytecode robustness evidence, not a test of a working crawler adapter.

## Next adapter boundary

Connect bounded queue tickets to suspended VM operations, retaining completion
notifications when the VM event ring is full. Cancellation must reconcile a
committed message without retrying its effects, and stopped workers must not be
revived by stale notifications. Keep the sink separately owned so producer
failure can still finish pending item acknowledgements and drain under a deadline.

Then exercise typed catalogue/detail dispatch with different context records,
per-invocation ownership and expiry, slow sink acknowledgement and finalisation.
Simultaneous request, response and output pressure must demonstrate progress with
bounded retained bytes and reserved control capacity. These are remaining
implementation gates, not guarantees supplied by the isolated primitives.

Real HTTP cancellation, backend quiescence, per-invocation authority, sink
finalisation and a complete crawl report are not validated by this delivery.
