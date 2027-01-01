# PW3: public nested scopes and borrowed channels

GI#1013. #1042 merged the native owner tree as `99e69aa8`. This slice connects
public `workers.scope` to that tree, adds typed capacity errors and enables
ancestor Sender/Receiver borrowing. It is native source/saved-bytecode acceptance;
matched browser acceptance and the remaining PW3 completion review are separate.
PW4–PW6 and publication remain outstanding.

## Behaviour

A nested scope suspends its calling task and runs under the same root scheduler.
Child creation checks enclosing active-task, retained-record, scope and pending
operation limits before admitting the body. The waiting parent still consumes a
task slot. Exhaustion returns `ScopeError.AtCapacity(LimitKind)` rather than an
invalid-option result or a trap. `LimitKind.Scopes` is appended; existing variants
keep their order. Exhaustive user matches on these enums must include the additions.

The continuation shares root option validation and outcome construction. It returns
the same typed body error, cancellation, deadline and fault categories, then retires
the child owner. Caller cancellation cancels and joins that caller's nested subtree
before making the caller's outcome observable. Scope-local ceilings may be tighter;
default child transfer limits are narrowed by ancestor limits.

Captures and task contexts may contain Sender/Receiver endpoints owned by their
scope or an ancestor. Borrowing includes close for a Sender. Scope, Task and Channel
control authority remains exact-owner. Endpoint messages are checked against the
destination channel's ancestry, so a child-owned endpoint cannot enter an ancestor
queue. Generation checks still reject retired aliases. Scope/task results and State
retain their existing escape restrictions.

Wait accounting follows the caller's branch; channel storage follows the channel
owner. Cancelling a borrower removes its pending operations without closing the
ancestor channel, discarding committed messages or cancelling unrelated tasks.
A child-scope wait consumes the parent's operation allowance, not the child's own
allowance. The native single-owner path remains available when no children exist.

## Examples and evidence

The [nested pipeline](../../../examples/concurrency/nested_workers/README.md)
keeps producer, collector and channels in the outer scope and runs two transforms
in a child scope. Capacity-one channels carry live traffic; protocol close/drain
and channel retirement are explicit. The producer and collector run while the
outer task awaits the child. Six active task slots cover the outer body, producer,
collector, child body and two transforms.

`tests/public_worker_nested.cjs` checks public source and source-free saved bytecode,
including three-level nesting, typed capacity refusal, retained-record recovery,
100 child retirements, captured/contextual endpoints, permitted downward message
transfer, refused upward transfer, ancestor control refusal, body errors, child
fault recovery, local deadlines, stale aliases and cancellation of borrowed sends
and receives. The pipeline also runs with zero, six and 256 inputs. Allocation
injection and interruption checks exercise nested completion and blocked-channel
cancellation. The focused worker route retains the existing public and native
worker suites, snapshot/channel checks and documentation/header contracts.

No compiler implementation, bootstrap seed or bytecode-format change is required.
The current compiler can compile the changed library. Inline async callbacks may
need explicit type arguments such as `workers.scope[Unit,Str](...)`; the example
uses a named closure for inference.

Focused measurements and hosted Linux/macOS results are recorded with the PR.
They describe implementation cost, not an accepted performance threshold. No full
verification, stable installation, release or website publication is included.
The existing public-worker website follow-up remains gated on release acceptance.

## Local bounded observations

On the M5 Pro, the unchanged two-worker, capacity-one, 256-item PW2 workload
measured 5.157 ms warm median (5.080–5.401 ms), compared with #1042's 5.032 ms
(4.879–5.266 ms). Peak requested bytes were 949,811, an increase of 368; snapshot
payload charges remained 82,795 bytes and teardown retained no allocations.
The new nested pipeline measured 8.338 ms (8.137–8.571 ms), with 1,473,083 peak
requested bytes and zero retained allocations/bytes. Each timing uses 18 warm
samples. The pipelines have different collector checks, so these figures are not
a matched flat-versus-nested overhead comparison or a performance acceptance.

The final owner and public nested contracts passed AddressSanitizer and
UndefinedBehaviorSanitizer. LeakSanitizer is unavailable on this Mac; exact
allocator accounting and allocation-injection sweeps provide the leak evidence.
Self-review corrected operation charging for the child's own scope wait and a
zero-step retirement path before the hosted candidate. Focused hosted results
are linked from the PR for its exact head.
