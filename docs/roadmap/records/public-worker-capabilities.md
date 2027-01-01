# PW1: verified scoped capabilities

Historical checkpoint and integration record. Core #1033 and #1034 are now merged;
the [current PW1 acceptance ledger](public-worker-pw1-acceptance.md) supersedes
the seed/browser follow-up and programme-status statements below.

GI#1013, 1 January 2027. Local implementation checkpoint on
`feature/public-worker-source`, following the [native owner](public-worker-scope-owner.md).
The capability checkpoint and subsequent runnable public integration are recorded
below. The public example now runs from source and saved bytecode. This is not full
PW1 acceptance; no release or seed promotion is included.

## Capability checkpoint

The candidate compiler recognises `Scope` and `Task[R,E]` only through the
canonical toolchain `workers.panack` identity. User records with those names retain
ordinary nominal semantics. Task payload types are invariant, including inside
records. Capability containment participates in the existing `State` and resource
checks; opaque representation alone is not used as lifetime enforcement.

Native values have a separate scoped kind and a retained closed schema. They hold
an owner identity, slot and generation, never a pointer to an owner. Ordinary
record construction cannot produce one. Rendering yields `<Scope>` or `<Task>`;
equality and key use remain prohibited. Owner admission mints task values only
with the task's actual result/error contract. Resolution distinguishes foreign,
closed and consumed identities, including aliases retained across record reuse.

The internal scoped snapshot path copies capabilities only for the supplied owner,
checks nested values, preserves resource flags and retains schema ownership.
Ordinary snapshots still reject them. State, host resources, legacy endpoints and
callables remain ineligible snapshot payloads. This primitive does not independently
prove that a task generation is live; actual control operations must resolve it
through the owner. It is not a source operation or a general capability constructor.

The candidate writer emits v11 when its type table contains a scoped descriptor.
Other artifacts remain v10 during integration. Native readers accept both; a v10
artifact carrying a scoped descriptor is rejected. The accepted compiler seed is
unchanged. This conditional writer is a transition mechanism, not a decision to
support two release defaults indefinitely. Browser v11 support and eventual seed
promotion remain explicit acceptance work in the [implementation plan](public-worker-implementation.md).

## Capability-checkpoint evidence

- `tests/worker_foundation.sh`: capability/owner contracts, existing task and worker
  execution regressions, allocation-failure sweeps, candidate compiler checks,
  saved-artifact replay and native-header checks passed locally.
- `build/vm/test_modules schemas`: existing schema contracts passed.
- Compiler fixtures provide only the proposed opaque declarations in an isolated
  toolchain directory. They verify v11 schema emission, source-free execution of
  an ordinary printing entry, malformed family/arity rejection, downgrade refusal,
  task invariance, State refusal, constructor privacy and ordinary lookalike types.
  They do not execute the reviewed public worker example.
- Native checks cover schema stamps, wrong families/payloads/owners, consumed and
  recycled task IDs, nested snapshot rejection, allocation failure and values
  surviving owner destruction. Existing v10 worker/crawler adapter replay remains
  part of the same focused route.

Self-review found and corrected snapshot flag propagation: copied collections
now derive their capability flags from copied children rather than trusting the
source container's flags. Tests were also tightened to assert the intended compiler
rejections rather than accepting an arbitrary failed compilation.

No full verification or hosted checks ran for this local checkpoint. This code
adds owner checks and a scoped transfer path; ordinary snapshot traversal keeps
its existing bounds and algorithm. No end-to-end worker performance claim is made
before source operations run.

## Integration work identified at the checkpoint

1. Add the verified owner-control operation encoding and closed intrinsic grants.
   Source spawn/cancel calls must suspend only to hand control back to the owner,
   never recursively execute child bytecode or wait for capacity.
2. Connect ordinary CLI scope entry, callable admission and pending joins to the
   native owner. Preserve same-scope peer lifetime, cancellation and typed errors.
3. Implement public options, error records and bounded failure summaries, with the
   reviewed budget checks. Add eligible closure/context transfer and escape checks.
4. Run the complete reviewed source and saved-bytecode example, supervision and
   refusal cases before opening the integration PR. Reuse the checks above for
   unchanged code; run only the additional affected checks.

The public integration below completes those operations and the runnable example.
Final programme acceptance remains separate.

## Public-operation integration

The subsequent work on this same branch implements the public `stdlib/workers`
module and typed owner-control operation. The [runnable example](../../../examples/concurrency/scoped_worker/main.panack)
prints `42` through the normal candidate compiler's source-running command and
through verified saved bytecode after its source copy is removed. The prerequisites
and remaining-work list above describe the earlier checkpoint, not the current
branch state.

Twenty-four public test cases cover typed failure recovery, cancellation, repeated joins and record
reuse, immutable and Scope captures, worker-created work, both supervision policies,
body failure, unsupported host operations, invalid options, deadlines, active-task
capacity, admission during draining, separate byte/node/work/depth transfer limits
and labelled, bounded failure summaries. Native owner, schema, task and execution
checks retain the generation, ownership and allocation-failure coverage. Existing
v10 worker and application adapters still pass with the candidate writer.

The example and development instructions are in `examples/concurrency/scoped_worker`.
The focused route is `tests/worker_foundation.sh`. No full verification, release,
stable installation or compiler-seed promotion is part of this branch. Browser v11
support, final candidate-seed/cache acceptance and the remaining programme gates
are still explicit follow-up work; this does not mark the whole public worker API
or all of PW1 accepted. Channels, nested scopes and owner-aware host I/O remain
later implementation batches.

Website follow-up: prepare the public worker reference and teaching guide after
PW1 consumer acceptance, tied to its eventual release. The current published
version does not expose this API, so no live website change is needed now.
