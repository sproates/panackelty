# PW6: map assessment and handler forwarding

GI#1013. PW5 is integrated through #1049 (`44fb4a13`), with passing
[focused Linux/macOS acceptance](https://github.com/sproates/panackelty/actions/runs/53264026205).
Its functional gates and bounded measurements are complete; the owner's overall
performance acceptance remains open.

## Prerequisite found by the first executable probe

The reviewed `workers.map` design accepts an async handler and runs it from pool
workers. A generic wrapper that captured that handler failed at runtime before
its body could run. Direct named worker handlers already worked. The failure was
in capture transfer: ordinary snapshots reject callable values, and handler
captures used that same boundary. A closure containing another eligible closure
therefore could not be forwarded by a library wrapper.

This batch adds a dedicated internal capture-copy entry point. The scope adapter
checks every callable against the live verified program and its exact function
contract. The existing iterative snapshot traversal copies the entire capture
graph, checks member schemas and capabilities, rejects cycles, and charges the
same bytes/nodes/work/depth limits and ancestor budgets. Allocation failure rolls
back copied values and charges. No callable is invoked during admission.

Ordinary contexts, results and channel messages still reject callable types.
State and host resources remain ineligible captures. Ancestor channel endpoints
can be forwarded under the existing borrowing rule; an ancestor Scope cannot be
smuggled through a handler. Records or collections of callables are not added as
transferable data. A higher-order wrapper captures its handler directly.

There is no compiler seed or bytecode-format change. This native prerequisite is
not the public map implementation or final PW6/browser acceptance.

## Focused evidence

Nine source and source-free saved-bytecode cases cover named handlers, immutable
captures, nested forwarding, typed domain errors, State refusal, capture budgets,
channel refusal, borrowed ancestor endpoints and refused ancestor Scope captures.
Native snapshot tests cover independent copies, cycles, invalid callable identity,
depth ceilings and allocation-failure rollback. Existing snapshot, worker-owner,
channel, nested-scope and host tests retain their boundaries. A local ASan/UBSan
snapshot run passes; allocator fault tests separately check exact retained-memory
baselines. The focused worker-host profile includes the new checks.

## Remaining map implementation

Keep the reviewed API and semantics in [the design](public-worker-api-design.md#convenience-concurrent-map):

- An Isolate scope, bounded producer/worker pool and typed event channel.
- Claim records committed before handler execution, and terminal item results
  committed separately, preserving typed errors and input ordering.
- On the first observed failure under stop policy, stop admission, cancel and join
  producer/workers, then drain committed records. The collector/coordinator must
  remain alive to distinguish Succeeded, Failed, Cancelled and NotStarted.
- Explicit report-retention limits, including retained results after receipt;
  channel queue limits alone do not bound the returned report.
- Scope faults remain MapError rather than fabricated item outcomes. Collect-errors
  policy preserves all domain failures. The convenience inherits invocation authority.

The design leaves concrete option fields/defaults and report-budget accounting to
implementation. Settle those with executable boundary cases before exposing the
public convenience. Final PW6 work also includes the seven-scenario generality
matrix, reference/guides, matching browser acceptance and installed source/saved
acceptance. None of these is claimed complete by the handler-forwarding fix.
