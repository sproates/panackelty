# Historical composite payload experiment

Retired on 14 December 2026 after production bytecode v9 removal. The old
`worker-payload-experiment` target, handwritten snapshot/type model, descriptor
exporter and v9 wrapper lowerer have been removed. The production implementation
now supplies checked schemas, snapshots, typed conversions and saved worker
execution. Maintaining the prototype would duplicate those mechanisms while
preserving assumptions that v10 deliberately removed.

The [complete experiment at its last retained revision](https://github.com/sproates/panackelty/tree/087e853445c048958c296b801d30f959636922e1/tests/experiments/worker_payload)
preserves its source and original account. That revision already rejects v9 in
the production VM, so its old target is not a supported command for that toolchain.
Historical execution evidence predates the production transition. The experiment
informed the [payload contract](../../../docs/roadmap/records/composite-worker-payload-contract.md)
and [typed artifact contract](../../../docs/roadmap/records/typed-artifact-execution-contract.md).

## Current regression evidence

Run `make check` for all the production checks below. The focused
`make snapshot-check typed-execution-check` targets cover snapshots and typed
execution. These tests exercise production mechanisms; the mapping does not
claim identical prototype assertion counts.

| Earlier investigation | Current production evidence |
| --- | --- |
| Shared nodes, escaped aliases, exact retained-allocation charges, hidden backing storage, cycles, budgets and allocation rollback | [Native snapshots](../../unit/vm/snapshot.c), including the fault-injected target |
| Nominal identity, closed generic environments, bounded schema admission and owner lifetime | [Native schema tests](../../unit/vm/schema.c) and [typed execution contracts](../../unit/vm/typed_execution.c) |
| Phantom Nat-to-Int widening, equality, original aliases and saved typed conversions | [Typed conversions](../../typed_conversions.cjs) |
| Generic payload passage, checked source rejection, native await contracts and execution after source removal | [Typed worker source](../../typed_worker_source.cjs) |
| Saved application with native-owned worker admission and completion | [Worker application](../../worker_application.cjs) |

## Historical findings retained

The prototype connected compiler-exported record/Str descriptors to saved
factory/handler functions under an independently retained SHA-256 pin. A changed
artifact or descriptor failed an existing pin. Deliberately pinning false metadata
still admitted it. The pin therefore established agreement with owner-selected
bytes, not proof that a descriptor represented the source type.

Two honestly checked phantom-type contracts could produce identical v9 code and
different descriptors. That erasure result justified carrying checked schemas in
the executable artifact. It is not an expected property of v10, whose schema
sections retain those distinctions.

A later prototype used ordinary strings and record wrappers as hidden type
arguments. It demonstrated a small generic construction and widening subset, but
those wrappers were forgeable. The v10 verifier, typed instructions and runtime
schema ownership supersede that approach. Prototype-specific pin and wrapper
assertions remain historical design evidence rather than production guarantees.

This retirement changes no production API, compiler output or runtime behaviour.
It adds no public task scheduler, multicore execution or release allocation.
