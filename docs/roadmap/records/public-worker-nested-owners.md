# PW3: nested native owners

Historical native foundation, merged in #1042. The follow-on
[public integration](public-worker-nested-public.md) implements the source
continuations, capacity mapping and borrowing described below as next work.

GI#1013. #1041's ancestor snapshot quotas are merged as `87a4d6e7`.
This slice adds the native owner tree, aggregate admission, root scheduling and
cancellation ownership. It does not connect public nested `workers.scope` calls
or allow ancestor endpoint borrowing yet. PW3 remains in progress.

## Ownership and execution

A child owner attaches to an active task's generation-checked identity. Foreign,
retired and terminal task identities cannot create children. Creating an owner
reserves a scope record; admitting its body is a separate native operation which
can fail promptly. The eventual public adapter must complete both before exposing
the nested invocation. Child owners cannot pump themselves. One root scheduler
rotates bounded instruction turns across live owners and uses the existing task
scheduler within each owner, without recursive child pumping.

Parent tasks remain charged while their nested scopes run. Admission checks active
tasks and retained task records against every enclosing scope, not just the root.
Scope counts include retained child owner records, even after their work finishes.
Channel creation checks aggregate channel counts and reserved queue capacity.
Owner-dispatched channel waits, join claims and live child-scope waits share
ancestor operation ceilings. Registry primitives retain their local checks; the
scope adapter supplies the tree-wide admission boundary.

Scope-local limits may be tighter. Children inherit the earlier absolute deadline
and narrowed snapshot limits. The native owner count is bounded at 64, matching
the existing supported scope option. The source root adapter now configures that
option on its owner; this does not enable source nesting by itself.

Cancelling a task cancels the scopes owned by that exact task generation. It does
not cancel same-scope peers or scopes owned by a different task. Terminal task
outcomes are not joinable until their descendant executions are quiescent. The
root processes cancellation and terminal notices between instruction turns.
Children retire before parent resources are destroyed; immutable result snapshots
can outlive retired owners through the existing retained budget chain. Native
callers explicitly retire completed child owner records, or destroy the ancestor
which owns them. Public continuation cleanup must perform that retirement.

A child fault remains a child-scope outcome, ready for the eventual typed parent
continuation. It does not silently become an unrelated parent's fault. No host
service grants, detached tasks, OS threads or new bytecode format are introduced.
Scope/Task authority remains exact-owner; this slice does not broaden endpoint
transfer rules.

## Evidence and cost

`tests/unit/vm/worker_nested.c` runs in normal and allocation-instrumented builds.
It covers three-level task cancellation and sibling progress, narrower ancestor
limits, root active/record exhaustion, scope and operation exhaustion, join-claim
refunds, stale/foreign owner refusal, local and inherited deadlines, child faults,
128 child retire/recreate cycles and the 64-owner boundary. A queued parent message
remains readable after child cancellation. Allocation injection covers 43 sites
and returns to the exact allocation and requested-byte baseline.
The native contracts also pass AddressSanitizer and UndefinedBehaviorSanitizer.
LeakSanitizer is unavailable on this Mac; leak evidence comes from the normal
allocation-instrumented tests, not from LeakSanitizer.

The focused route retains normal/instrumented snapshot, channel and scope tests,
68 public source/saved worker cases, all 22 streaming fixtures and header checks.
`worker-nested-check` also registers the new contracts in normal native validation;
that registration does not require running the full suite for this slice. The
compiler and seed are unchanged. Hosted Linux/macOS results are linked in the PR.

The single-scope path keeps its constant-time completion check. Tree scans are
used for actual descendant accounting, rather than on each ordinary VM step.
On the local M5 Pro the final fixed two-worker, capacity-one, 256-item replay had
a 5.032 ms warm median (4.879–5.266 ms), compared with #1041's 4.890 ms
(4.578–5.053 ms). This is an observation with overlapping spread, not a performance
acceptance threshold. Peak requested memory was 949,443 bytes above the loaded
program baseline, 288 bytes above #1041, including the retained VM template and
owner-tree fields. Charged snapshot data remained 82,795 bytes and teardown
retained zero allocations/bytes. Nested-source throughput is not measured before
there is a public nested-source consumer.

## Next integration boundary

The public continuation must connect SCOPED_RUN to this tree, reserve before body
execution, return typed child outcomes after quiescence, and retire child owner
records on success, failure and caller cancellation. A full ancestor budget must
be reported as capacity exhaustion, not an invalid option or an arbitrary trap.
The existing public ScopeError has no capacity variant. The recommended mapping
is `ScopeError.AtCapacity(LimitKind)`, adding `LimitKind.Scopes`; this source API
mapping remains to be implemented and checked against exhaustive matches.

Ancestor Sender/Receiver borrowing also remains: contexts/captures and messages
need explicit ancestry checks, while Scope/Task/Channel control handles stay
exact-owner and child-owned endpoints cannot escape into ancestor queues. The
borrowed-operation accounting must charge waits to the caller's branch, while
message storage and queue capacity belong to the channel owner. Current registry
location accounting is valid for exact-owner endpoints only. The
public completion gate remains the nested streaming example from source and
source-free saved bytecode, cancellation isolation, bounded measurements and the
matched browser consumer. PW4–PW6 remain separate. No release, stable installation,
website publication or full verification is included.
