# PW4: host ownership assessment and process ledger

GI#1013. PW3's implementation gates are integrated through core #1044
(`167607c5`) and browser #26 (`7fcc012a`). Performance acceptance remains separate.
PW4 connects useful host services to scoped tasks while preserving cancellation
ownership. This first implementation adds native subprocess completion accounting;
it does not enable public-worker host I/O yet.

## What the current adapters actually do

| Boundary | Existing behaviour | Required integration |
| --- | --- | --- |
| Task admission | `tasks.c` creates embedded executions with the worker bridge; its template clears mutable resource tables. Network enablement is a separate native grant | Carry an explicit invocation-derived service set into scoped tasks; never invent ambient permissions for a server/crawler callback |
| Process lifetime | `process_async_destroy` requests cancellation and may return before the detached producer finishes. `process_async_drain` waits globally | Track each task's retained producers and gate its retirement/join on its own acknowledgement, while other tasks continue |
| Filesystem operations | `root_read_destroy` can abandon a producer; temporary results have an acceptance/cleanup handshake | Retain per-task completion accounting through result handoff and temporary-resource cleanup |
| Staged files | Embedded execution destruction queues deferred cleanup; `filesystem_stage_drain_cleanup` is global | Acknowledge the originating task's deferred cleanup without draining unrelated tables |
| Console | Read/write operations can outlive execution destruction; input admission is globally serialised | Account for the caller's operations, preserve input arbitration and do not acknowledge cleanup merely because an operation was abandoned |
| Time and polling | The existing task pump polls real services nonblockingly through `vm_execution_poll_network`; that dispatcher also handles process, filesystem, console and timers. Sleep/instant dispatch is not gated identically to filesystem/process | Preserve existing timer behaviour, make the service contract explicit and test backend refusals; a second scheduler is unnecessary |

The useful boundary is the **task invocation**, not just the enclosing scope.
If two tasks in one scope own subprocesses, joining the cancelled task must not
wait for its unrelated peer. The scope aggregates task completion through the
existing ownership tree. A terminal VM frame is therefore necessary but not
sufficient for a joinable task result when real producers remain.

## Implemented prerequisite

`process_async.h` now provides a private `VMProcessOwner` ledger, owned admission
and nonblocking active-count observation. Each globally admitted process retains
the ledger until its result, copied invocation data and process-group cleanup
have been released. Completed but still retained process handles remain charged.
Rejected admissions do not acquire a producer reference. Releasing the caller's
reference early is safe because admitted producers retain their own references.

Cancellation still goes through the existing process handle. The ledger does not
cancel a group of unrelated processes or wait globally. The legacy entry point
uses the same implementation with no ledger; existing global shutdown remains
available for its current callers. No new ledger allocation occurs on that path.
The native global four-process admission bound remains unchanged.

This API is an internal prerequisite, not a public embedding contract or source
capability. The next integration must attach it to task retirement before granting
process access. Observing its count alone does not enable a host service.

## Remaining implementation batches

1. **Invocation grants and runnable process/timer workers.** Derive supported
   services from the actual caller and backend. Attach the producer ledger to
   each task; retain it after frame cancellation and delay task/scope completion
   until the producer acknowledges release. Use the existing nonblocking pump,
   never a global drain. Add a complete source/saved program with overlapping
   subprocess tasks, nested cancellation that reaps only its own child, a live
   unrelated peer and timer/deadline cases. Existing callback owners without a
   verified bridge must refuse scope entry before body effects. Filesystem and
   console grants remain off until their corresponding cleanup accounting exists.
2. **Filesystem/console ownership and PW4 acceptance.** Carry acknowledgement
   through root-read handoff, temporary results, staged-file deferred cleanup and
   console operations. Add the remaining service grants together, preserving
   backend restrictions and child grant narrowing. Test cancellation, stale
   completions, failed cleanup and full data queues while unrelated owners make
   progress. Reuse the process evidence and finish the native/browser capability
   matrix in one batch. Browser support must remain limited to its actual adapter
   capabilities; enabling a native service must not silently enable it there.

Both batches reuse existing stdlib APIs. No new source `finally`, implicit
exception, public host handle or bytecode format is proposed. A cleanup timeout
must not turn live producer state into a recoverable scope result. If a backend
cannot honour its completion contract, retain ownership and report the terminal
failure instead of reclaiming memory still in use.

## Validation and boundaries

`tests/unit/vm/process_async.c` adds two real, separately owned child processes.
It observes each PID, cancels the first, polls only its ledger, verifies it has
been reaped and confirms the second remains alive. It then cleans up the second.
Other cases retain a completed result before retirement, reject an admission at
the existing global limit and release the caller's ledger reference before the
producer finishes. Allocation sweeps cover both retained and early-release
owners with exact allocation/byte baselines. Injected thread creation, pipe,
fork, poll and read failures retain the owned cleanup checks.

The focused `worker-host` route runs native process contracts, allocator and host
process/group/clock failures, ordinary/async source and saved-bytecode process
examples, header checks and documentation/workflow contracts on Linux and macOS.
It reuses the compiler seed and does not repeat the public worker-pool suite or
full verification. The portable process source also compiles with WASI SDK 34.0;
that is a compile check, not new browser runtime acceptance.

PW5's developer-tool overlap and PW6's convenience/general acceptance remain
separate. No performance threshold is declared passed by this ledger change.
There is no public-worker API change, release, stable installation or publication.
The existing release-dependent website follow-up remains sufficient.
