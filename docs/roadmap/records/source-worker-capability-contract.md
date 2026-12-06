# Connecting source handlers to owned worker queues

Implementation proposal, 6 December 2026, for
[GI#789: HTML toolkit and crawling framework](https://github.com/sproates/panackelty/issues/789).
This develops the supporting runtime design in
[PR #790](https://github.com/sproates/panackelty/pull/790), following
[PR #796: Context-bound worker admission](https://github.com/sproates/panackelty/pull/796).
It proposes the next implementation batch. It does not describe implemented
source operations, approve a public scheduler API or allocate a release.

## The remaining connection

Compiled async handlers can now become owned worker roots and retain their
application contexts. Native services can already bind queue permissions to a
worker and invocation generation. Source handlers cannot yet use those queues.
The current native invocation API begins authority at an existing pending wait,
whereas a source handler needs its capability as an explicit argument before
its first queue operation. Closing this lifecycle gap is part of the adapter,
not something a record containing an integer token can safely hide.

The proposed boundary is an experimental internal byte-queue adapter. The native
owner creates workers, queues and invocation authority. Source code receives an
opaque endpoint and can await its permitted operations. It cannot create an
owner, start workers, mint endpoints, choose another queue or expand permissions.
The eventual crawler wraps these operations with request and item semantics.

## Source contract

Proposed internal names, pending implementation review:

| Operation | Contract |
| --- | --- |
| `send(endpoint: WorkerEndpoint, data: Bytes)` | Async `Result[Unit, Str]`; success means queue commitment |
| `receive(endpoint: WorkerEndpoint)` | Async `Result[Bytes, Str]`; success returns a copied payload |

Put the wrappers in `stdlib/internal/worker/async.panack`, with closed native
wrapper grants in the existing shared contract registry. The `WorkerEndpoint`
type is opaque and has no source constructor. The names are implementation
proposals, not documented stable APIs. Ordinary CLI execution cannot create the
owning service; an operation without the authorised execution adapter must fail
closed. Do not restore `async_fake_read` as a source primitive.

A conceptual handler shape is:

```text
async handle(context: ProductContext, output: WorkerEndpoint): Result[Unit, Str] {
  data = encode_product(context)
  await worker.send(output, data)
}
```

This notation illustrates the boundary only. `encode_product` and the worker
module are not existing APIs. A generic binding helper may capture the approved
application context and registered callback, but the endpoint remains an explicit
argument to the resulting async callable. It must not be captured by that helper.
Catalogue and product contexts retain their distinct source types; the low-level
queue remains byte-only for this batch.

Queue closure, revoked permission and resource limits return ordinary `Error`
values, preserving the native queue's distinguishable diagnostic reasons.
Receiving from a closed queue drains committed buffered messages before reporting
closure. Traps, owner destruction and terminal cancellation remain execution
outcomes; a cancelled worker is not resumed just to return an error. There is no
exception or finally mechanism.

`send` is deliberately not called `emit`: queue commitment does not acknowledge
a sink write. Recoverable source sends require a new typed Unit completion path;
the experimental Void-send failure path cannot establish this contract.

## Prepare, bind and expire authority

Use one bounded native admission transaction for an invocation:

1. Reserve an invocation record and fresh generation, with selected queue grants.
   Create endpoint values in a prepared, unusable state. Each endpoint fixes one
   queue and is associated with that invocation; source code supplies no queue ID.
2. Admit the handler callable with its context and explicit endpoints. Admission
   retains its arguments through the existing frame path. The owner does not pump
   the worker during this transaction.
3. Bind the prepared invocation once to the admitted task identity. Only the native
   owner can do this. A different task cannot claim or rebind the same generation.
4. Enable group execution after successful binding. On any failure, cancel an
   already admitted task if necessary, expire the prepared record and release its
   resources. No queue mutation is permitted by an unbound endpoint.

State transitions are `Prepared -> Bound -> Ended`, or `Prepared -> Ended` on
failure. Generations never repeat. A prepared invocation consumes the same bounded
authority capacity as a bound invocation; failed preparation cannot leak slots.
The existing wait-based native admission path must preserve its contracts.
The task session still counts total admissions and does not reclaim a successfully
admitted task's slot. If binding fails after admission, cancel that task and fail
owner setup; do not promise a retry in the same exhausted task session. Failure
before successful task admission must preserve its available slot.

The endpoint's representation must not hold a dereferenceable pointer to a freed
service. Use opaque runtime identity backed by the live owner registry, or an
equivalent lifetime-safe handle. The live adapter validates service identity,
invocation generation, bound task, endpoint queue and current permissions before
queue admission. An expired alias remains safe to inspect or release after owner
destruction, but can never regain authority in another service.

Source cannot modify the endpoint's identity. The actual caller task and operation
generation come from the executing VM, never from source arguments or a payload
record. This check is required while the endpoint is valid, so handing an active
endpoint to another task still fails. A trusted native embedder remains outside
the adversarial boundary.

Permissions only shrink. Closing discovery can revoke the discovery endpoint
without revoking a separate output endpoint on the same invocation. Each queue
mutation still runs the shared reconciliation barrier. Revocation cancels
uncommitted waits; committed transfers retain their outcomes and accounting even
if their source caller never observes success.

The initial integration can use one handler invocation per worker root. A later
long-lived worker adapter must explicitly end each handler invocation and drain
its waits/outcomes before preparing the next one. Task liveness alone does not
identify handler boundaries. This batch must not claim reusable-worker dispatch
from the root-per-invocation fixture.

## Runtime and compiler enforcement

The VM needs separate pending-operation kinds for typed Unit sends and typed Bytes
receives, with validators on completion. A queued result for one kind cannot
complete the other, and neither can complete a legacy fake read or Void wait.
Preserve stale-generation, duplicate-completion and bounded-event-ring checks.
Source errors are values; invalid native completion shapes trap before resuming
the handler.

Pending-operation records retain the endpoint and submitted payload for their
documented lifetimes. Queue copies, blocked-send reservations, received leases
and decoded result copies remain separately accounted. Owner-visible transfer
outcomes must remain drainable after caller cancellation. There is no automatic
resubmission after commitment.

Add the opaque resource to the compiler's type recognition and resource checks,
and to native value handling. Reject direct and nested endpoint capture and State
storage, including paths through records, variants and collections. Runtime
validation must enforce this for untrusted bytecode too. Do not grant equality,
ordering, key eligibility or serialization merely because a numeric identity is
used internally. The implementation must review each of those value operations.

The byte-only signatures exclude endpoints, callbacks and State from queue data
at both source and runtime boundaries. A future generic data queue needs its own
recursive whitelist and retained-size accounting; serializing opaque authority
is not a substitute. Existing approved State sharing for application code remains
unchanged.

## Acceptance for one implementation batch

Implement the opaque resource, admission transaction, trusted wrapper contracts,
VM operation kinds, recoverable send/receive delivery and source adapter together.
Use focused checks during development, refresh the compiler seed once these
changes settle, then run the applicable full validation once.

Acceptance must include:

- Compile distinct catalogue/product context handlers and reject a mismatched
  context. Execute their saved artifact through the owner after removing source.
  Both handlers must actually suspend on the source queue operations.
- Use a one-message queue and constrained event ring. Show a blocked sender
  resuming after capacity becomes available, with typed success and error results
  in both source handlers and native owner accounting.
- Exercise discovery revocation followed by explicit recovery and a successful
  send through the still-authorised output endpoint. Verify that this demonstrates
  queue acceptance only, not sink acknowledgement.
- Reject fabricated resource values, unsupported operation/result shapes,
  wrong-direction permissions, cross-service and active cross-task use. Reject
  expired aliases after cancellation, task completion and owner destruction.
- Check failures at each preparation/admission/binding boundary, including
  allocation and coverage setup, with balanced references and bounded slot use.
- Cover cancellation before commitment, after commitment and after completion
  enqueue; close/abort with pending sends and receives; and retained leases after
  the source caller ends. No transfer or disposition may be reported twice.
- Reject source and bytecode attempts to capture or store endpoints in State,
  directly and nested. Confirm existing legal captures and State usage still work.
- Reject calls outside an enabled owner and direct use of the reserved native
  names from unauthorised modules. Preserve ordinary source and bytecode behaviour.

These are implementation gates, not completed tests. Measure added per-operation
work and bounded metadata as part of that delivery. Do not infer a whole-process
memory bound from queue-byte limits.

## Work remaining beyond this adapter

Composite request/context transport, the crawler's follow/admission result model,
awaited item acknowledgement, sink finalisation, independent admission/sink/control
progress and real host cancellation/quiescence remain separate acceptance work.
The parser and crawler package APIs also retain their design work. This proposal
does not turn an internal byte queue into the crawler or add a website/release claim.
