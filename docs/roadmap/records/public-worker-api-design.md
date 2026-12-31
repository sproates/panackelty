# Public workers: bounded concurrent tasks

Design proposal, 31 December 2026. [GI#1013](https://github.com/sproates/panackelty/issues/1013),
separate from GI#310's examples programme.
The first consumer is concurrent task execution in the developer tool. No public
API below is implemented or released by this document; no new keyword, exception
mechanism or `finally` block is proposed. Implementation requires owner acceptance
of the reviewed design and a bounded implementation assessment.

## What users should be able to do

A Panackelty program should start several independent jobs, supply a typed handler,
await their completion and inspect every outcome. It should not need a crawler,
C extension or access to internal worker endpoints. The caller chooses the work
and concurrency limit; the library owns scheduling and cleanup for that invocation.

The developer tool currently discovers files and processes them serially in
[commands.panack](../../../examples/tools/developer_tools/src/commands.panack).
Each subprocess has explicit arguments/environment, captured streams, a timeout
and an output limit. The proposed `build --jobs N` runs independent transforms
concurrently while retaining bounded capture, predictable reports and explicit
output publication. It is the acceptance consumer, not the definition of the API.

## Recommended first public surface

Use `stdlib/workers` with one scoped operation, `run`. This is a general finite
worker-pool API for source programs, not a process-specific helper. Avoid returning
raw task handles or opening a public channel API in the first delivery. A worker
exists only within one awaited run; no task can escape it.

Proposed signature, expressed using existing generic/callable notation:

```text
pub async run[J,R,E](jobs: [J], handler: AsyncFn[J,Result[R,E]],
  options: Options = defaults()): Result[Report[R,E], StartError]
```

Named async functions and supported closures are accepted. A non-generic wrapper
can specialise a generic function where required by existing callable rules.
Synchronous computations can use an async wrapper. The call is valid wherever
an async function may currently await a library operation; ordinary effect rules
still apply. This needs a public native owner behind the wrapper, not source code
calling today's internal endpoint constructor (there is none).

Proposed vocabulary:

| Type / field | Meaning |
| --- | --- |
| `Options.parallelism: Nat` | Maximum simultaneously active handlers; default 4, proposed supported range 1–16 |
| `Options.max_jobs: Nat` | Admission count limit; default 256, proposed maximum 4096 |
| `Options.timeout: Duration` | Shared work deadline; default 60 seconds; positive only |
| `Options.failure: FailurePolicy` | `StopOnError` (default) or `ContinueOnError` |
| `Options.input_bytes: Nat` | Aggregate existing snapshot charge for jobs plus one handler capture snapshot; default 16 MiB |
| `Options.result_bytes: Nat` | Aggregate retained result/domain-error snapshot charge; default 16 MiB |
| `Outcome[R,E]` | `Succeeded(R)`, `Failed(E)`, `Trapped(TaskFault)`, `Cancelled`, `NotStarted`, `ResultRejected(LimitProblem)` |
| `Report[R,E].outcomes` | Exactly one outcome per supplied job, in input order |
| `Report[R,E].stop` | `Completed`, `JobFailed(index)`, `TaskTrapped(index)`, `Deadline`, `ResultLimit(index)` or `OwnerFailure(RunFault)` |
| `StartError` | Invalid options, too many jobs, unsupported transfer/capture, input limit, nesting denied, deadline before first admission, or recoverable owner setup failure |

Names and defaults are proposed API decisions, not measurements. Options use the
language's existing record/default mechanisms. `TaskFault` and `RunFault` expose
stable categories and bounded diagnostic text, never raw runtime pointers.
`LimitProblem` identifies the affected limit without retaining the rejected value.
All records/enums need normal documented field definitions before implementation.

## How it would read

Illustrative consumer sketch: `workers.run` and its result types are proposed;
`process.run` and the explicit process command are existing public APIs.

```text
import stdlib/workers as workers
import stdlib/process/async as process

async transform(job: TransformJob): Result[process.ProcessOutput, BuildProblem] {
  output <- await process.run(job.command) or problem {
    return Error(process_problem(job.name, problem))
  }
  return check_exit(job.name, output)
}

async build(jobs: [TransformJob]): Result[Unit, BuildProblem] {
  report <- await workers.run(jobs, @transform) or problem {
    return Error(start_problem(problem))
  }
  return await publish_and_report(jobs, report)
}
```

The sketch uses the proposed defaults (four active handlers). A caller supplies
a complete `Options` record to choose different limits. `TransformJob`, conversion
helpers and publication policy belong to the application. The API itself knows nothing about
paths, subprocess exit codes, builds, URLs or crawler items.

## Preflight, scheduling and return contract

1. Validate options, handler signature/eligibility, every job and the aggregate
   input budget before starting any handler or external effect. Empty input returns
   `Completed` with an empty outcome array after option validation; it creates no
   worker and performs no snapshot traversal. Allocate bounded owner/outcome
   records before execution. A `StartError` means no handler ran.
   Invalid options take precedence over deadline checks. For nonempty input,
   check the shared deadline between bounded validation/snapshot steps and
   immediately before first admission. Expiry returns
   `StartError.DeadlineBeforeStart`, discarding prepared state without effects.
   A validation error already encountered wins over later expiry; after expiry
   do not continue scanning for another error. Once the first job is admitted,
   expiry instead produces a report with stop `Deadline` after cleanup.
2. Start eligible jobs in input order, at most `parallelism` at a time. Replace
   each completed job as capacity becomes available; this is rolling scheduling,
   not fixed waves. Invocation ownership and generations must be renewed on reuse.
3. Completion order and side-effect order are unspecified. Report order is input
   order. Every job starts at most once; there is no automatic retry or replay.
4. Snapshot/validate each R or E before retaining it. A result-budget refusal
   becomes `ResultRejected`, stops admission and cancels outstanding work.
   The same outcome applies to configured snapshot value/depth limits; an
   invalid result schema is a task fault rather than a resource-limit error.
5. Return only after all started tasks are terminal and owned host operations are
   quiescent, their resources reconciled, and no callback can access destroyed
   owner state. Caller-resumed code cannot race still-running pool jobs.

The normal result after work starts is `Ok(report)`, including job/domain failures,
traps, deadline and recoverable owner failures. `Ok` here means a report was
returned, **not that all jobs succeeded**. The developer tool must inspect outcomes
and stop reason; `Report` should provide a pure `all_succeeded(): Bool` convenience.
Fatal VM failure or allocation failure follows the runtime's existing terminal
policy; no promise is made that every fatal failure can allocate a report.

With `ContinueOnError`, ordinary `Error(E)` jobs do not stop unrelated jobs. With
`StopOnError`, the first failure observed by the owner stops further admission;
already-started jobs are cancelled. This is observation order, not the lowest
input index. Traps, deadline, result limit and owner failure stop the pool under
either policy. Already recorded outcomes are immutable. Completion committed before
stop remains recorded; other started jobs become Cancelled after quiescence;
unstarted jobs become NotStarted. Preserve the first observed stop reason.
Cancellation does not establish that an external effect never happened.

A nonzero process exit is a `ProcessOutput`, not automatically a worker failure.
The application's `check_exit` converts it to `Error(BuildProblem)` when appropriate.
A callback `Error(E)` is not an exception; other error categories are supervisor
outcomes and do not add exception catching to the language.

Terminal mapping is explicit: a VM trap maps to `Trapped(TaskFault.Runtime)`;
`host.exit`, including status zero, maps to `Trapped(TaskFault.Exit(status))`
because it bypasses the declared Result return; a schema-invalid return maps to
`Trapped(TaskFault.ResultSchema)`; an unsupported native operation maps to
`Trapped(TaskFault.UnsupportedOperation)`. All stop the pool under either policy.
An operation supported by the owner can still return its ordinary typed domain
error to the handler. Parent cancellation does not produce a report to a cancelled
caller; cancellation of a started peer is recorded only once it is quiescent.

## Ownership, data and capabilities

Use existing verified v10 schemas and bounded snapshot machinery. Jobs, returned
R/E and captures must be closed immutable transferable values supported by that
machinery: scalars, text/bytes and recursively eligible records, variants and
collections. Preserve nominal type identity and generic bindings, not structural
casts or serialisation guessed from values. Publish the exact supported-type
matrix during the implementation assessment, including Path, Duration and the
existing process Command/ProcessOutput families needed by this consumer.

V1 rejects State, worker endpoints, active streams/resource handles and callable
values nested in jobs/results. The handler itself is the explicit exception for
a callable; its captures must satisfy the same immutable transfer rule. Reject
ineligible types statically when known, with runtime validation at the public
boundary as a backstop. Do not relax existing internal endpoint restrictions.
A captured mutable State object cannot accidentally become shared pool state.

The caller retains its original immutable inputs. The owner snapshots them once
before admission and retains them until the scope ends; do not charge or copy one
full capture per waiting job. Input and result budgets reuse the existing snapshot allocation charge, including
copied nodes, container storage and record/field metadata, not just string/byte
lengths. Shared aliases follow that machinery's accounting; an equal-sized Bytes
payload need not fit the nominal byte budget. Record the accounting/version in
the reference so applications do not treat it as a portable wire-size promise.
Fixed task/outcome records have separate max_jobs/parallelism bounds. This is not
a whole-process memory limit: executing handlers, big exact arithmetic, native
libraries and subprocesses have their own allocation and resource behaviour.
Snapshot preflight is bounded by the same byte/value/depth discipline as existing
transport; byte budgets alone must not permit unbounded traversal or metadata.

The owner derives permitted host operations from the caller's actual invocation
capabilities, never broader ambient authority. V1 must support the process backend
needed by the developer tool. Other native operations need an explicit support
matrix; unsupported operations must fail through a defined task outcome rather
than hang. Pure Panackelty computation remains supported. There is no silent grant
of networking, listening, filesystem confinement or a different environment.
Direct host effects can interleave; deterministic console/filesystem publication
belongs in caller code after the report. Reject nested `workers.run` in V1 with
`StartError.NestingDenied`; also reject initiating it from an existing native-owned
worker invocation, including a crawler callback. The entry-context predicate must
be checked before creating the new owner.

## Cancellation, deadlines and external processes

The timeout is measured once at entry, covers bounded preflight and all work,
and is never reset per job. Pending process commands use the earlier of their own
timeout and the pool deadline. Expiry stops new work; it does not make cleanup
instantaneous. Cancellation of the awaiting parent stops and drains its owned
pool before the parent owner can be destroyed. A cancelled parent is not resumed
just to receive a report, and source cleanup handlers are not fabricated.

The runtime must terminate/reap owned subprocesses and reconcile in-flight
completions before releasing callback state. Validate actual descendant/pipe
cleanup against the process backend, not just fake completion events. Existing
`process_async_destroy` requests cancellation without establishing completion,
and `process_async_drain` waits on a global active count. Neither alone is a
per-run quiescence proof. The implementation must track this owner's pending
process completions and descendants, await only its own cleanup, and demonstrate
that unrelated invocations are neither drained nor blocked by pool destruction. Native
resources acquired by a handler require owner-driven release on cancellation;
source code after an await is not guaranteed to run. Files written or remote
effects already performed are not rolled back. Documentation must distinguish
'work deadline reached' from 'scope has finished cleaning up'.

V1 has no detached tasks, per-job cancel handle, separate public cancellation token
or unconditional hard return-time guarantee. A backend that cannot quiesce cannot
be accepted for V1; an unexpected failure to quiesce must not return a success
report or free live state. The implementation assessment must specify its terminal
failure behaviour and cleanup limitations before implementation is approved.

## Developer-tool behaviour

Propose `panack dev-tools build --jobs N ...`. Omitting `--jobs` preserves the
existing serial build path, its per-process timeouts and incremental publication.
Explicit `--jobs N`, including `--jobs 1`, selects the new bounded pool mode and
its all-transforms-before-publication contract. One worker is useful for comparison
and deterministic execution order, but is not a claim of identical old semantics. CLI option placement must be
specified against the existing argument parser, not forwarded to the child by
accident. Keep current include/exclude, path and process contracts.

The coordinator discovers and validates the complete plan first: distinct output
paths, input/output non-overlap, eligibility and bounded inputs. Each job performs
only a transform and returns captured output. It must not print progress or publish
its final output file. On `all_succeeded()`, the coordinator publishes outputs in
input order and then prints ordered per-file progress and summary. On transform
failure it publishes no transform outputs, reports failures/cancellations and exits
nonzero. Subprocesses themselves may have effects outside captured stdout; document
this clearly and do not advertise a sandbox or general transaction.

This intentionally strengthens failure behaviour in the explicit pool mode relative to the existing serial
build loop, which can publish earlier files before a later transform fails. It is
an application contract change requiring explicit acceptance and migration notes.
A publication failure can still leave earlier files published: atomic per-file
writes are not an atomic multi-file commit. Report the committed prefix and the
failed target; do not replay transforms automatically. The developer-tool pool sets both input and result snapshot budgets to 32 MiB,
not the library's 16 MiB defaults. The existing 256-file/64 KiB payload envelope
alone can consume 16 MiB; metadata, arguments and captures also count. Preflight
may still reject an oversized plan and must name the exhausted budget. These
are explicit pool-mode limits, not a guarantee that every formerly valid serial
command fits. Near-limit acceptance must exercise actual snapshot accounting.

Keep the existing five-second timeout per subprocess. The proposed shared pool
timeout defaults to `5 * max(1, job_count) + 30` seconds, allowing the serial
process-timeout envelope plus a bounded setup allowance; it is not the library's
60-second default. An optional `--timeout-seconds N` with positive N overrides
that overall work budget in pool mode; reject it without `--jobs`. It is measured
from pool entry, including snapshot preflight, not from CLI discovery. The
allowance is a documented proposed policy, not a measured cleanup bound or a
guarantee against slow filesystem/setup failures. Test overrides and expiry
without real five-second sleeps using controlled backend gates. No durable job
queue, incremental build graph, watch loop or persistence is part of this slice.

## Runtime reuse and implementation assessment

The existing `worker_group`, `worker_service`, wait and typed transport components
are reusable foundations, not an already complete source-level pool. In particular,
worker-group registration currently freezes at start. The owner must implement
rolling admission using safe slot recycling or coordinated groups; it cannot
pretend the existing `add` function admits arbitrary work after start.

Separate implementation responsibilities:

- Compiler/stdlib: public types and wrapper, callable/schema validation, checked
  generic await results and eligible capture diagnostics.
- VM owner: an awaited scoped operation, parent cancellation linkage, bounded
  rolling scheduling, exact-once outcomes and inherited capability validation.
- Host backends: process progression and real cancellation/quiescence; published
  support matrix and failures for unsupported operations.
- Developer tool: plan validation, handler conversion, ordered publication and CLI.

A dedicated new bytecode version is not assumed. Assess whether existing typed
await/native contract registration suffices, and state verifier, seed and saved
artifact compatibility implications before implementation. Do not claim a purely
source-library change or reuse the entire crawler as the worker owner.

Single-VM Panackelty execution remains cooperative. Overlapping I/O and external
processes can proceed concurrently; external processes may use multiple CPU cores.
This does not make CPU-bound Panackelty handlers run simultaneously on multiple
cores. No multicore VM promise is hidden in the word worker.

## Bounded delivery and acceptance

This design/review is documentation-only. A follow-up implementation assessment
must close the supported-type/host-operation matrix, rolling-owner mechanism,
cleanup failure policy and exact public records before selecting implementation.
Do not reopen the completed concurrency-performance programme wholesale.

Suggested implementation slices: (1) source-owned pool with pure async handlers
and lifecycle contracts; (2) process backend and cancellation integration; (3)
developer-tool CLI, publication semantics and installed acceptance. Re-evaluate
slice boundaries after the assessment; the first public release requires all three.

Focused acceptance must include:

- Named/captured/generic handlers, empty input, order, invalid options, forbidden
  capture/resource types, wrong schemas, nesting and no effects on preflight error.
- Rolling replacement with a gated slow job, exactly-once admission/outcomes,
  parallelism cap, domain-error policies, traps and deterministic stop races.
- Input/result/value/depth budgets; oversized success and error payloads; outcome
  capacity reserved independently so errors cannot deadlock a full data budget.
- Parent cancellation/deadline before admission, during a process and racing with
  completion; real child/descendant cleanup and no post-destruction callback.
- Source and saved-bytecode parity, relevant verifier rejection, installed-project
  execution and no capability escalation through closures or native wrappers.
- Real developer-tool fixtures: paths with spaces/Unicode, reordered completion,
  nonzero exit, invalid text, output cap, failed publication and exact reporting.
- A second small non-process workload (for example bounded in-memory record
  transforms) proving the public owner is not coupled to subprocesses or crawling.

Measure serial/default, one-worker and 2/4-worker execution on a fixed corpus.
Use deterministic gates for correctness and real elapsed measurements separately.
Report empty-call setup, scheduling/cleanup overhead, throughput and peak memory,
including a failing run. Recommend numeric acceptance limits from that baseline
for owner agreement; do not invent a pass threshold after observing results.
Reuse existing compiler/backend evidence and run checks appropriate to actual
changes. No full verification is authorised by this design request.

## Relationship to the examples programme

GI#310 continues to describe currently available public concurrency. This separate
proposal may later enable A3 and additional worker idioms; its implementation is
not silently a prerequisite for delivering the rest of that programme. No edits
to #1012, release allocation, stable installation or website publication are part
of this design. A later API release would need a worker reference, migration notes
and practical guide; record those as publication follow-ups, not current promises.

## Independent design review, 31 December 2026

Review found two required contract corrections: distinguish pool-mode budgets
and deadlines from the existing serial developer-tool behaviour, and classify
deadline expiry before first admission. Both are specified above. The optional
clarifications are also incorporated: reuse actual snapshot accounting, map
exit/schema/unsupported-operation outcomes explicitly, and require per-owner
process quiescence rather than equating destruction or global drain with cleanup.
The reviewer found the scoped pool, rolling-admission boundary and cooperative
execution claims sound. No implementation or execution evidence is claimed by
this design review. A follow-up review confirmed both required corrections and
all optional clarifications resolved, with no remaining contradiction in the
revised passages.
