# PW3: ancestor snapshot quotas

GI#1013. This is the first accounting prerequisite for nested scopes, following
PW2's accepted native channels and matching browser candidate. It does not yet
enable nested `workers.scope`, endpoint borrowing or nested task scheduling.

## Why this comes first

The PW2 snapshot budget had one root and one child level for channels. A nested
scope needs its own local ceiling, the enclosing scopes' ceilings and the root
ceiling to hold simultaneously. Allocating independent budgets per scope would
multiply the permitted retained memory. Charging only the root would let a child
bypass its parent's smaller allowance.

The existing snapshot primitive now supports a bounded ancestor chain. Admission
uses the smallest remaining byte allowance in that chain; a successful reservation
charges every ancestor and its final release refunds exactly that charge to each.
Per-transfer limits can only narrow. Ancestor configuration is immutable while
children or retained snapshots depend on it. Every budget shares the root's serial
traversal workspace and its busy guard, including branches with different parents.

Closing a branch prevents new descendant snapshots without closing siblings.
Retained immutable values keep the budget chain alive after native owner references
are released. Root closure prevents admission anywhere in the tree. The chain is
bounded at 65 budget records: the supported maximum of 64 scope records plus a
channel quota. This is separate from the existing 32-level value traversal bound.
Ordinary snapshot eligibility and endpoint authority are unchanged.

## Focused evidence

Normal and allocation-instrumented tests cover an exhausted intermediate quota
while the root still has room, a root exhausted by siblings, limit narrowing,
ancestor reconfiguration refusal, root/branch closure and retained-value lifetime.
They exercise the 65-record boundary and reject a further child, with copies
charged to every ancestor. Allocation failures during root/child creation and
snapshot copying return to the exact allocation and requested-byte baseline.

A channel-level case creates two channels under one branch and a separate sibling
channel. Filling the first branch rejects another message through its other
channel. Aborting that branch releases its charges while the sibling's message
remains readable. Final disposal refunds the whole tree.

`sh tests/worker_pool.sh` now includes normal/instrumented snapshot and native
scope checks, then retains all 22 PW2 source/saved and controlled-clock cases,
queue observations, separate normal-build timing and header contracts. The compiler
and seed are unchanged, so their accepted evidence is reused. No full verification.

On the local M5 Pro, the fixed 256-item/two-worker/capacity-one replay measured
4.890 ms warm median (range 4.578–5.053 ms), against the revision-labelled PW2
baseline of 4.743 ms (4.460–4.993 ms). This is a bounded observation with overlapping
spread, not proof of zero cost or performance acceptance. Peak requested memory
was 949,155 bytes above the loaded-program baseline, 48 bytes above the prior
949,107: one root and two child headers each gained 16 bytes. Retained allocations
and bytes after teardown remain zero. Charged snapshot data remains 82,795 bytes.
No new tuning search or numerical acceptance target is selected.

## Remaining PW3 implementation

The [nested native owner slice](public-worker-nested-owners.md) now implements
owner links, aggregate admission, root scheduling and cancellation ownership. The
following public continuation and endpoint requirements remain the completion gate.

The next coherent slice must connect nested scope continuations to owner records,
reserve aggregate active-task/task-record/scope/channel/queue/operation capacity,
inherit the earlier deadline and attach child cancellation to its owning task.
Waiting callers must not recursively pump their children or starve peers. Failure
and retirement must refund reservations before reuse.

Ancestor endpoint borrowing then needs an explicit owner-tree check for contexts,
captures and messages, with child/sibling-to-parent escape refused. Native pointer
sharing is not a substitute for that authority check. The public completion gate
is a source and source-free saved pipeline carrying parent endpoints through nested
workers, with cancellation preserving parent messages and unrelated siblings,
followed by matched browser acceptance. Until then PW3 remains in progress.

No stable installation, release or website publication. Public guides follow the
complete reviewed API and eventual release, not this internal prerequisite.
