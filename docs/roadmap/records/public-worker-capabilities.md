# PW1: verified scoped capabilities

GI#1013, 1 January 2027. Local implementation checkpoint on
`feature/public-worker-source`, following the [native owner](public-worker-scope-owner.md).
This is part of the requested source-operation integration, not completion of PW1.
No public `stdlib/workers` implementation, source scope entry or source spawn/join
execution is claimed by these checks. No release or seed promotion is included.

## Implemented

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

## Focused evidence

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

## Remaining in this batch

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

The branch stays open for that work. A capability fixture is not a replacement
for the first runnable public API.
