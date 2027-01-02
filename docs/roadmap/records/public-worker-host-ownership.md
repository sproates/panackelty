# PW4: host ownership and process/timer workers

GI#1013. PW3 is integrated through core #1044 and browser #26. The process-owner
ledger is merged in #1045 (`140dac7c`). Process/timer integration is merged in #1046. The final filesystem/console
batch and matching backend acceptance are described below.
Performance acceptance remains separate; no release or publication is included.

## Implemented process/timer integration

Native root invocation grants now flow into its worker scope. Nested scopes
inherit that grant; they cannot manufacture permissions. A callback without a
worker bridge refuses scope entry before the scope body runs, even if the callback
itself has a process grant. WASI does not receive the native process grant.

Each task lazily creates a private `VMProcessOwner` on its first async process
call. Computation-only tasks allocate no process ledger. The execution borrows
its task's ledger slot; the task and admitted producers retain separate ledger
references. Producer input/environment copies, result and process-group cleanup
must be relinquished before that task becomes terminal and its slot can retire.
A cancelled frame can therefore remain `TASK_JOINING` while cleanup is pending.

Global process admission is returned before publishing owner quiescence. A join
followed by another launch can reuse the released slot. The existing four-process
bound, input/output bounds, exact/inherited environment behavior and process error
contract remain intact. The legacy unowned path still uses the same adapter.
Cancellation cannot undo a subprocess's external effects.

The scope pump recognises real process and timer waits and polls them
nonblockingly. Cancellation and inherited deadlines remain control operations;
they do not depend on a free channel slot. The CLI pauses for one millisecond
when the whole scope tree has no ready tasks, avoiding a busy loop while host
work is pending. This is an idle-polling policy, not a throughput guarantee.

A terminal outcome now retains its unsupported-service classification after
frame destruction. The original process batch left filesystem/console operations refused; the final
I/O batch below adds their owned native grants.
Ordinary blocking process APIs are not enabled by the async process grant.

The [complete process example](../../../examples/concurrency/process_workers/README.md)
shows explicit Command settings, concurrent admission, joins, error conversion and
reporting outside the scope. It runs through source and verified saved bytecode.
No new source syntax, public host handle, scheduler or bytecode format is needed.

## Acceptance evidence

`tests/public_worker_host.cjs` exercises source and source-deleted saved artifacts:

- Two processes rendezvous through separate marker files; neither can succeed if
  the scheduler serialises them to completion.
- Cancelling a task awaiting a child scope reaps its child. A probe inside the
  still-running outer scope confirms the child is gone and an unrelated peer is
  alive, before that peer is cancelled and joined.
- Repeated failed commands can be joined and followed by successful commands.
- A nested process deadline returns only after its child has been reaped; a
  subsequent command checks that fact before the outer scope returns.
- Launch failures remain typed process errors; inherited environment snapshots
  arrive intact. Async sleep and nested timer deadlines also complete correctly.
- Native embedded invocation tests refuse scope entry without a worker bridge,
  with and without an explicit process grant.

Native process tests retain independent owner quiescence, completed-result
ownership, admission limits, early reference release and allocator/syscall fault
coverage. A task-admission/process-launch allocation sweep covers lazy ledger
creation, cancellation while joining, destruction and exact allocation/byte
baselines. Retained task, scope and nested-owner contracts cover cancellation
ordering and shared-channel behavior. The focused `worker-host` route runs these
checks and the retained nested public cases on Linux/macOS without rebuilding the
compiler. Sanitizer and portable WASI compilation are additional local checks;
portable compilation alone does not establish browser runtime acceptance.

## Filesystem/console requirements carried into the final batch

Filesystem and console adapters need task-specific acknowledgement before their
public grants can be enabled:

| Adapter | Remaining ownership boundary |
| --- | --- |
| Root reads and filesystem calls | Retain producer accounting through result handoff and temporary-resource acceptance/cleanup |
| Staged files | Attribute deferred cleanup to its originating task instead of using a global drain to infer task completion |
| Console read/write | Preserve input arbitration and account for abandoned operations until producers release their data |

Complete these hooks and grants together, retaining the process/timer evidence.
Test cancellation, stale completions, failed cleanup and full data queues while
unrelated owners continue. Finish native/browser capability acceptance against
the capabilities each adapter actually supplies. Cleanup timeout must never make
live producer state reclaimable; fatal shutdown retains producer ownership until
it has relinquished that state.

PW5's developer-tool overlap and PW6's convenience operation, guides and broader
acceptance remain separate. This batch does not settle worker performance or
complete GI#1013. The existing release-dependent website follow-up is unchanged.

## Filesystem/console integration and PW4 acceptance candidate

The final implementation batch adds a lazy task-local I/O ledger shared by
filesystem operations, console reads/writes and deferred staged-directory cleanup.
An admitted producer retains its ledger through descriptor, result and temporary
resource release. The task remains joining until both its process and I/O ledgers
are quiet. Completing or cancelling one owner never drains unrelated owners.

Staged tables acquire a cleanup charge before being queued. Their final lease
release, rather than queue removal, discharges it. Failed temporary/staged cleanup
marks the owner as failed and produces a backend fault instead of successful task
completion. Cleanup faults remain visible through cancellation of an enclosing
nested scope. Native cleanup warnings retain their path/error information.

Native invocation grants cover asynchronous filesystem, console output and console
input. Nested scopes inherit them; an unbridged callback cannot establish a scope.
The ledger is allocated on first I/O, not on every computation-only task. Staged
resources remain local capabilities and cannot be transferred through snapshots.
Accepted temporary paths transfer responsibility to the caller, which must remove
them explicitly; unaccepted temporary results remain producer-owned.

Cancellation prevents further task effects and waits for producer acknowledgement.
It does not interrupt an arbitrary blocked host syscall or roll back a write that
has already happened. A scope deadline stops task work but may wait longer for
such cleanup. There is no timeout that frees state still in use by a producer.
Console input remains globally serialised, with unaccepted bytes available to the
next reader. Concurrent output is not promised to have a deterministic order.

| Backend | Worker filesystem/staging | Worker console output | Worker console input | Worker subprocesses | Async sleep |
| --- | --- | --- | --- | --- | --- |
| Native CLI | Granted, task-owned cleanup | Granted, bounded adapter | Granted, shared input arbitration | Granted, four retained processes | Supported |
| Browser playground | Refused | Bounded captured output | Refused | Refused | Refused by current host adapter |
| Embedded callback without worker bridge | Scope entry refused before body effects | Same boundary | Same boundary | Same boundary | Same boundary |

The browser keeps its existing capabilities; native grants do not cross the WASI
boundary. This matrix is about the tested playground adapter, not a claim that
all possible WASI hosts have identical services.

Focused acceptance now includes nine native source/saved cases plus the complete
process example: concurrent file operations, nested-stage cancellation with an
empty directory observed after join, input/output inside workers, and the retained
process/timer cases. Native fault tests cover paused reads, paused writes,
independent owners, deferred staged cleanup, cleanup failure, cancelled input and
allocation failures. Existing channel/nested-owner tests retain stale-completion,
capacity and cancellation coverage. The browser candidate adds scoped output and
four explicit backend refusals in source, source-free bytecode and real engines.

PW4's implementation is ready for integration once the core and matching browser
candidates pass their focused hosted checks. PW5, PW6 and performance acceptance
remain separate. No release, stable-installation change or publication is included.

## Integrated PW4 acceptance

Core #1047 merged as `183c7c15`; browser #27 merged as `6b3bc3de` with the
core implementation pinned to `8cd5de3b`. The exact-head
[Linux/macOS host checks](https://github.com/sproates/panackelty/actions/runs/53236409973)
and [browser checks](https://github.com/sproates/panackelty-browser/actions/runs/53236445701)
passed. Browser acceptance includes WASI source/saved execution and Chromium,
Firefox and WebKit. The retained local public-worker suite passed all 66 cases.
PW4 implementation and backend acceptance are integrated; PW5/PW6 and performance
acceptance remain open. No full verification or publication was run for integration.
