# PW2: scope-owned channel foundation

GI#1013. Builds on completed PW1 (core #1036, browser #24), using the
[reviewed implementation plan](public-worker-implementation.md). This batch
implements native channel ownership and accounting. It does not yet expose
channels to Panackelty source or complete PW2.

This foundation merged in #1037. The subsequent
[public channel integration](public-worker-channel-operations.md) connects its
native machinery to source operations; the boundary below describes this original
foundation revision.

## Implemented boundary

`VMWorkerScope` attaches a registry lazily on first channel admission. Existing
scopes allocate no channel table unless they use it. The public scope configuration
already carries channel, aggregate queued-capacity and operation limits; the
owner now retains those limits for this native registry.

Channel records have owner identities and slot generations. Closing stops new
sends, preserves committed messages for draining and resolves pending sends.
Release requires a closed, drained channel with acknowledged operations and no
outstanding message leases. Busy release preserves the record. Retired slots can
be reused without making stale identities valid. Close and scope cancellation
do not require spare operation capacity.

Each channel has a child snapshot budget. Immutable payloads are charged against
both the channel and the scope root, alongside task contexts and results. Received
aliases keep their charge until the final reference is released, including after
channel retirement or scope destruction. Cancellation releases uncommitted data;
committed handoff is not undone. Scope completion/cancellation aborts its queues;
native allocation failures during channel admission terminate the scope as faults.

Child budgets share the root traversal arrays, guarded against reentrant use.
Their byte/node/work/depth ceilings cannot widen the root's settings. This is a
single-owner, one-level budget relationship; nested scope composition is PW3 work.
Ordinary snapshot eligibility is unchanged. The current channel constructor
accepts ordinary immutable typed payloads, not delegated scoped endpoints.

## Focused evidence and cost

The focused worker route runs native channel tests and allocation-failure sweeps,
retains the 46 PW1 source/saved cases and existing scope, schema, snapshot, queue,
v10 adapter, cache, seed-equality and native-header checks. Portable browser source
inventory includes the new component; this alone is not browser runtime acceptance
of public channels. No compiler or seed change is needed for this internal batch.

Channel tests exercise aggregate and per-channel byte exhaustion, operation
pressure, mismatched payloads, foreign/stale records, close/drain/Busy release,
256 retire/recreate cycles, pending receive cancellation, committed send/receive
ordering, retained aliases after teardown, lazy scope attachment and normal or
cancelled owner completion. All 20 registry/send allocation positions and six
owner-admission positions restore the starting allocation count and requested bytes.

On the local 64-bit build, 32 channels share 852,072 bytes of traversal workspace
and add 3,328 bytes of child budget headers. Thirty-two independent workspaces
of the same size would use 27,266,304 bytes. This compares traversal storage only,
not total memory or throughput: each channel still has bounded queue/control
tables, and aggregate operation admission currently scans live queues. Streaming
throughput, saturation and reclamation measurements belong with the runnable
public PW2 example. PW1's earlier measurements remain revision-labelled baselines.

## Work remaining at this foundation checkpoint

The list below records the original boundary. Public operations and native
streaming acceptance subsequently merged in #1038/#1039. The
[current PW2 ledger](public-worker-pw2-acceptance.md) records matching browser #25
and the remaining integration gate.

- Verified `Channel[T]`, `Sender[T]` and `Receiver[T]` capabilities and same-scope
  endpoint delegation, preserving ordinary snapshot restrictions.
- Public library/compiler operations and owner-held asynchronous send/receive
  continuations, including cancellation and typed error mapping.
- The reviewed streaming pool from source and source-free saved bytecode,
  with saturation, failure, retirement and bounded performance acceptance.
- Matching native/browser acceptance and any compiler seed refresh required by
  those source operations.

PW3–PW6 remain separate. No full verification, stable installation, release or
website publication is included.
