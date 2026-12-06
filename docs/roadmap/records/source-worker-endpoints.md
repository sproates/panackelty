# Source worker endpoints

Development checkpoint, 6 December 2026. Refs
[GI#789: HTML toolkit and crawling framework](https://github.com/sproates/panackelty/issues/789)
and the [capability contract](source-worker-capability-contract.md).
The internal native owner can now supply opaque endpoints to compiled handlers,
which await byte-queue operations through `stdlib/internal/worker/async`.
This is an intermediate adapter delivery, not a public scheduler or completed
crawler. No release allocation is introduced.

## Source and ownership boundary

`WorkerEndpoint` has no source constructor. The trusted wrappers expose async
`send(WorkerEndpoint, Bytes): Result[Unit, Str]` and
`receive(WorkerEndpoint): Result[Bytes, Str]`. Send success means queue commitment,
not sink acknowledgement. Closed receives drain buffered data before returning
an error. Permission rejection, stale/cross-worker authority and configured
capacity limits produce distinguishable error strings. Terminal task cancellation
does not resume a handler. The removed fake-read primitive remains unavailable
to source code.

The native service reserves a generation and queue grants before worker admission,
then binds that generation once to the admitted task. Prepared reservations cannot
transfer data and must be ended on setup failure. Binding rejects an existing
invocation and undrained previous waits/outcomes. A successfully admitted task
still consumes its non-reclaiming slot if later setup fails. Only one source
adapter can enable a task group at a time; destruction clears that grant.

Endpoint values contain service/generation/queue identities, not pointers to the
service. Aliases remain safe to release after owner destruction. Every operation
uses the actual pending task and operation generation, rejecting active cross-task
use as well as stale authority. Permissions can shrink while another queue remains
usable. Group termination expires bound authority at the reconciliation barrier.
Prepared reservations remain explicit owner responsibilities.
Destruction also checks pending source requests directly in each owned task group,
including requests not yet observed by the first source poll and queued wakes.
The owner must complete or cancel those requests before destroying the service.

Endpoints cannot be captured, stored in State, compared or used as collection
keys, including inside containers. The compiler recognises the opaque type and
rejects these uses; runtime value checks enforce the same resource restrictions.
Rendering reveals only `<WorkerEndpoint>`, never authority fields. The byte-only
queue boundary excludes endpoints and other non-byte payloads. Existing legal
captures and State sharing are unchanged.
Compiler traversal distinguishes the resource contents of generic arguments when
revisiting a declaration. Recursive declarations use a finite set of argument
resource flags; unused parameters and callable signatures do not imply capture.

## Completion and owner progress

Typed Unit send and Bytes receive completions have distinct pending-operation
kinds. Legacy Void/read completions cannot complete them. Malformed typed
completions trap; duplicate and stale generations remain rejected. The bridge
retains a prepared result across event-ring pressure and preserves committed
transfer accounting if cancellation wins before the handler observes success.

The service reserves one source-operation record per configured worker plus three
shared immutable rejection results during construction. Rejection requires no
new allocation and no bridge/outcome slot. It never mutates the queue or retries
the rejected transfer. Cancellation drops readiness for the old generation.
Each group rotates delivery priority across transfer completions and rejections
after a successful enqueue, so repeated operations cannot monopolise a draining
event ring. Standalone bridge polling also rotates ready wait records.
Actual allocation failure remains fatal, including failure to copy a send payload;
the owner still drains the associated transfer outcome.
Normal transfer outcomes and received leases remain the native owner's separate
accounting responsibility.

The owner calls `vm_worker_service_source_poll` alongside bounded worker pumping
and drains `next`/received leases while workers are live. A subsequent operation
can receive a resource-limit error if its previous transfer outcome is still
undrained. Draining must not wait for handler completion. This is an explicit
native-owner loop, not an automatic scheduler or a guarantee that arbitrary
owner loops make progress.

## Validation evidence

Focused checks cover:

- Competing rejected senders, mixed successful transfers and rejection, repeated
  closed-queue operations and standalone bridge slot reuse with one event slot.
  Destruction before the first source poll and while wakes are queued, repeated
  generic nesting and recursive
  argument changes, plus send-copy/result/completion allocation-failure sweeps.
- Compiled catalogue/product handlers with distinct context types, a supplier
  and consumer, two bounded queues and one-instruction dispatch. The same saved
  artifact runs after source removal. The consumer demonstrably suspends on a
  source receive and all eight transfers are reconciled.
- Compiled source recovery from a fresh operation on a revoked discovery endpoint,
  followed by successful output through a different queue grant.
- A blocked sender resuming when an independently pumped consumer releases
  capacity; event-ring pressure, bridge/outcome exhaustion, consecutive calls
  before owner draining, cancellation on either side of commitment, deadlines,
  unbound endpoints, stale aliases after owner destruction and active cross-task
  misuse. Rejections have no transfer outcome.
- Prepared/legacy admission overlap in both orders, failed competing binding,
  undrained prior outcomes and successful binding after explicit expiry/draining.
- Invalid completion kinds/shapes, unavailable owners, source construction,
  direct/nested capture and State storage, nested equality, key eligibility,
  wrong context/payload types and direct reserved-native-name use.
- Allocation-failure sweeps across service setup, endpoint creation, worker
  admission and typed completion, with balanced allocation ownership.

Focused tests pass, including AddressSanitizer and UndefinedBehaviorSanitizer
execution. LeakSanitizer is unavailable on this Mac; allocation-failure counters
and explicit reference checks provide the focused leak evidence. Seed refresh
reached a fixed point and native-oracle artifact checks passed. The initial full local
`make check` passed in 883 seconds: unit 473 seconds, bootstrap 126 seconds
(in parallel with unit), and functional 298 seconds, followed by package, release
smoke and quick-start acceptance. Registry coverage has 758 passing assertions;
archive relocation and installed-file inventories include the new module.
The review corrections above passed focused regressions, allocation sweeps and
ASan/UBSan checks. Their final full `make check` passed in 907 seconds: unit 490
seconds, bootstrap 130 seconds in parallel, functional 295 seconds, plus setup,
package relocation, release smoke and quick-start acceptance.
[PR #798](https://github.com/sproates/panackelty/pull/798) merged into `next` at
`05371c290622f2937c08951f9859d53c6d31e0e1` after independent re-review found no
blocking issues. The initial hosted Check found a missing coverage-manifest entry
for the new wrapper module. The follow-up inventory correction lists that module
explicitly as unmeasured: its native embedding executions are outside the published
source-coverage corpus. Existing measured modules, sessions and exclusion policy
remain unchanged. No measured coverage percentage is claimed for the adapter.
The follow-up PR and its integration checks record the corrected hosted result.
The compiler's shared native contract registry remains authoritative; there is no
bytecode wire-format change. Existing-program artifact parity is part of the
compiler preflight, not evidence that older VMs support the new operations.

The change adds bounded per-worker metadata and preallocated rejection values to
the native service. Source polling scans configured workers and invocation records; completion
arbitration scans the bounded bridge records for each worker;
value containers track endpoint presence for comparison/key rejection. Correctness
checks do not establish crawler throughput or a whole-process memory bound. Queue
reservations and decoded copies have distinct lifetimes, as in the existing byte
service. Final crawler acceptance must measure the composed workload.

## Remaining scope

Generic composite transport, crawler follow/admission results, awaited sink
acknowledgement/finalisation, composed request/response/output progress and real
host cancellation/quiescence remain outstanding. The fixture uses one handler per
worker root; it does not establish long-lived worker reuse. Parser conformance and
the public `html`/`crawl` packages remain separate work. No website change is needed
for this internal development adapter.
