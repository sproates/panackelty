# PW6: map assessment and handler forwarding

Current status: handler forwarding (#1050), public map (#1051) and final functional
acceptance (#1052 and browser #28) are integrated. See the [completion ledger](public-worker-pw6-acceptance.md).
Overall performance acceptance remains open. The assessment and candidate evidence
below retain the implementation history.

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

## Original implementation requirements

Keep the reviewed API and semantics in [the design](public-worker-api-design.md#convenience-concurrent-map):

- A bounded producer/worker pool and typed event channel. The original Isolate
  choice is refined below for infrastructure failures.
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

## Public implementation candidate

The prerequisite is merged as #1050 (`8cd2f8eb`), using its passing focused
Linux/macOS checks. The public `workers.map` implementation now builds on those
scope, spawn, channel, cancellation and join operations. The
[reference](../../reference/worker-map.md) defines the options and exact outcome
semantics; [file inspection](../../../examples/concurrency/mapped_workers/README.md)
provides a complete consumer.

The implementation refines the earlier Isolate choice: domain errors are typed
message data, while infrastructure task failures trigger scope cancellation. This
avoids a collector waiting forever after a worker cannot send its terminal event.
Stop-on-error cancels producer/workers, joins them, then drains committed records.
Claim commitment, rather than a claim about executed effects, distinguishes
Cancelled from NotStarted.

A separate retention channel admits every indexed outcome under `report_bytes`.
Its capacity is the input count; it is drained only after all outcomes have been
admitted. Fixed bookkeeping remains bounded by `max_items`. This is a snapshot
budget, not an RSS claim. Final report transfer also obeys the scope limits.
The 128-item capacity-one case exposed the general scope's 65536 transfer-work
limit. Defaults retain the ordinary scope budget and accept up to 64 items, so
a default map also fits a default parent scope. The 128-item case explicitly
raises max_items and value_work to 262144; child limits still cannot raise
ancestor limits.

The compiler now permits an async function named `map` only in the exact trusted
`stdlib/workers` module. User declarations, spoofed project modules and non-async
reserved declarations remain rejected; bare `map()` stays the collection
constructor. The refreshed v10 seed carries that narrow allowance; worker programs
still use the existing v11 format. No native runtime change is needed in this batch.

Focused acceptance covers source execution and verified saved-bytecode replay
without source, ordered and delayed results, typed domain failures, captures,
empty and 128-item inputs, invalid options before effects, report exhaustion,
stop/cancelled/not-started outcomes, deadlines, borrowed ancestor endpoints,
infrastructure transfer failure and traps. The compiler binding suite and retained
callback checks cover the affected compiler/capture boundaries. Final PW6 matching
browser, installed-tool, generality and performance acceptance remain separate.

Local focused evidence: 4,138 compiler binding assertions pass; the candidate seed
reproduces byte for byte; 16 map cases pass in source and verified source-free saved
form, including aggregate retention exhaustion, repeated stop races and parent
cancellation. Nine retained higher-order callback cases also pass in both forms.
The file-inspection application compiles and runs from saved bytecode. Documentation,
workflow structure and diff checks pass. The focused worker-host route includes
these map/seed checks for Linux and macOS; hosted results remain a merge gate.
