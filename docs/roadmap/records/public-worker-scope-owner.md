# PW1: native scope owner and typed outcomes

Historical checkpoint. Source integration and seed/browser checks have since been
delivered. The [current PW1 acceptance ledger](public-worker-pw1-acceptance.md)
supersedes the remaining-integration list below.

GI#1013, 1 January 2027. This continues the
[execution identity foundation](public-worker-task-foundation.md) with an internal
scope owner. It is not completion of [PW1](public-worker-implementation.md): source
capabilities, the public library and the ordinary CLI scope-entry bridge remain
unimplemented. Bytecode, compiler and the accepted seed remain v10.

## Implemented boundary

`VMWorkerScope` owns a reusable execution arena and a separate bounded outcome
table. Named async handlers receive copied data contexts and retain their closed
generic environment. Admission checks the verified function contract and canonical
`Result[R,E]`, including both payload types, before executing user code. The existing
synchronous typed entry remains synchronous; existing worker endpoints are unchanged.

Every coordinator and child consumes an active slot and an outcome record. Terminal
execution releases its active slot immediately after its result has been copied;
a join transfers the retained payload and recycles only that outcome record.
The two generations are independent. An old joined alias remains consumed after
record reuse. Closing the scope takes precedence over other handle errors.

A join is claimed once, including while its target is pending. Cancelling or finishing
the claimant does not observe the target's failure. Isolate retains typed errors for
join and refuses successful scope completion if failures remain unobserved.
CancelOnError stops the coordinator and peers before another bytecode step runs.
Body errors, explicit cancellation, deadlines and VM faults also quiesce active work.
Normal body completion drains existing children and permits further admissions by
those live children. Individual task cancellation leaves its peers running.

The owner copies contexts and outcomes through the existing schema-checked snapshot
budget. Returned immutable data can outlive owner teardown. Resource refusal leaves
admission uncommitted; allocation failure closes the owner and is a fatal integration
result, not a recoverable application error. Fault categories and exit status are
retained separately from typed user failures.

No real host service is granted in this batch. Unsupported waits fault explicitly;
there is no process producer whose cancellation could be mistaken for quiescence.
Terminal collection and join claims use the reserved record table rather than a
possibly full data queue. The wider public control-capacity reservation remains part
of source-operation and channel integration.

## Evidence and remaining integration

`tests/worker_foundation.sh` now includes owner contracts, allocation-failure sweeps
and a compiler-produced generic async fixture replayed from saved bytecode after its
source is removed. That replay obtains 42 through a native owner. It is deliberately
not presented as the reviewed public example, which must create its owner from
ordinary source code.

Contracts cover 512 joined tasks through two execution slots, separate active/outcome
limits, stale/foreign/self/duplicate joins, abandoned claims, fail-fast and isolated
errors, coordinator failure, draining, cancellation, deadlines, transfer limits and
retained values. Existing task, worker, saved-source and application checks stay in
the focused gate. No full verification is required for this internal native batch.

The next integration must add verified scoped-family values and v11 descriptors,
static and recursive escape checks, source control/await continuations, eligible
closure captures, canonical public error payloads and bounded diagnostic previews.
The coordinator currently receives ordinary native test data; public entry must
supply the verified Scope capability. Native IDs and join claims are trusted adapter
records, never forgeable source integers or a substitute for that capability layer.
All public options and per-transfer ceilings must be enforced at that boundary.
The existing native node/work/byte budget is not advertised as the complete public
ScopeOptions contract. Channels, nesting and worker host I/O remain later batches.
