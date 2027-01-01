# PW1: reusable execution identity foundation

Historical checkpoint. The public integration and refreshed seed are now merged;
see the [current PW1 acceptance ledger](public-worker-pw1-acceptance.md) for what
has passed and what remains. The prerequisite list below describes this earlier slice.

GI#1013, 1 January 2027. This is an internal prerequisite within the
[PW1 implementation batch](public-worker-implementation.md), not the runnable
public scope API or completion of PW1. Compiler, standard library, bytecode v10
and the accepted seed are unchanged.

The existing task scheduler has fixed total admissions. A public scope needs to
finish and join tasks, retain outcomes independently where necessary, then reuse
execution slots without allowing stale handles or completions to act on a new task.

The new native `vm_tasks_create_reusable` mode admits only independent roots.
The future public owner supplies scope membership, sibling supervision and nested
ownership; scheduler parent links remain available only in the existing fixed mode.
This avoids giving a spawning task accidental cancellation authority over peers.
Admission and retirement occur between pumps, never during a reentrant dispatch.

`VMTaskId` now includes an incarnation. Pending-operation generation still identifies
successive waits within that task; both generations must match. Worker groups,
services, wait bridges and crawler emitter comparisons retain this complete identity.
The new `vm_tasks_retire` operation releases a terminal root's execution record;
callers must first retain its result or store the public outcome separately and
reconcile any real backend producers. Queued stale completions can only be discarded.
Slot generations never wrap; exhausted slots refuse reuse. Retirement is rejected
for live tasks and for the original fixed-admission mode.

The focused task tests run 512 cycles through a two-slot arena, preserve a retained
result across retirement, reject stale task handles, distinguish operation generations
from task incarnations, discard cancelled queued completions and preserve sibling
execution. Existing fixed admission, deadline, cancellation, queue/service and
source-worker contracts remain applicable. Allocation-failure sweeps cover creation,
admission, retirement and reuse alongside the existing task/async lifecycle cases.

`tests/worker_foundation.sh` runs those native checks, saved typed worker-source
acceptance and the existing source-free worker-application replay. It reuses the
accepted compiler seed and cached probe compilation; no full verification or compiler
fixed-point refresh is warranted by this native-only change. The manual
`application=worker-foundation` profile selects the same checks on Linux/macOS.

Still required for PW1: verified public capability descriptors and v11 integration,
the scope owner and outcome/join ledger, supervision/error records, source-level
scope/spawn/join/cancel operations, escape rejection, and the exact reviewed program
printing 42 from source and saved bytecode. This foundation does not expose native
handles to source or claim per-owner subprocess quiescence, channels or nesting.
