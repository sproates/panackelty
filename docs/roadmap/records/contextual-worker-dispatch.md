# Context-bound async worker admission

Development checkpoint, 6 December 2026. Refs
[GI#789](https://github.com/sproates/panackelty/issues/789) and RM#191.
Owned workers can now admit existing async callable values, including closures
that bind an application context. Previously admission accepted only a bare
function and explicit arguments, despite the VM already supporting captured
async execution.

`vm_tasks_spawn_callable` resolves the callable in the owning program and checks
its async effect and explicit arity. It uses the existing captured-frame path,
which retains captured values and explicit arguments. The caller can release the
closure immediately after successful admission. Failed admission consumes no
worker slot. `vm_worker_group_add_callable` applies the same fixed-registration
rules as ordinary worker admission. Deadlines, supervision and cancellation use
the existing task machinery; capture eligibility and State rules are unchanged.

## Evidence

The functional fixture constructs `Route[CatalogueContext]` and
`Route[ProductContext]`, binds each handler to its context and returns two
`AsyncFn[Result[Item,Str]]` closures. Source execution and saved bytecode produce
the same output. A negative fixture rejects passing a catalogue context to the
product route. The native adapter loads that same verified bytecode after the
source files have been removed, calls the factory, admits both closures and
releases the factory's array before running either worker. Both workers return
their expected records under one-instruction scheduling.

Separate native tests suspend a captured callable on the internal fake host-read
operation. They cover normal typed delivery, cancellation before and after
completion enqueue, deadline expiry, invocation-token expiry and retained-value
release. Invalid arity, missing arguments and a synchronous callable are rejected
without consuming the only available slot. A named async callable is also covered.
The fake host-read operation remains unavailable to source programs.

Follow-up regression coverage supplies a non-null argument vector containing a
null element, forcing rejection after the capture has been retained in a partial
frame. Reference counts return to their previous values and the one-slot group
accepts a subsequent valid call. With coverage enabled, the rejected call has a
closed trap record and the successful call has its own closed completion record.

Focused native and source/bytecode checks pass. Full local `make check` passed
on 6 December in 942 seconds, including unit (508 seconds), bootstrap
(126 seconds), functional (301 seconds), release smoke and quick-start checks.
The subsequent fixture-only formatting pass uses focused source/bytecode and
native-admission validation; runtime and harness logic are unchanged. Historical
timing warnings are not current acceptance criteria. No matched performance
comparison was performed.

The subsequent admission-cleanup regression tests passed under `worker-execution`
and `coverage-session`, alongside the source/bytecode dispatch check and final
documentation checks. This follow-up changes tests and informational records
only; runtime and shared harness logic remain at the fully validated revision.

## Boundaries and remaining work

This establishes compiler-produced typed callbacks as owned worker roots. It does
not yet connect source handlers to queue capabilities or transport composite
contexts through queues. Native argument admission does not add nominal runtime
type checking; source context compatibility is enforced by the existing compiler.
Source capability construction and non-transfer checks, recoverable follow/emit
operations, sink acknowledgement/finalisation, composed progress and drain
deadlines, and real host cancellation/quiescence remain outstanding. GI#789 stays
open, with no release allocation introduced by this checkpoint.

Admission reuses existing closure/frame allocation and value retention. There is
no new per-instruction work or queue storage, and existing source programs have
no production caller for the new native entry points. Correctness evidence does
not establish crawler throughput or a whole-process memory bound; those require
the complete adapter. No compiler, intrinsic or bytecode changes require a seed
refresh. No website change is needed for an internal development API.
