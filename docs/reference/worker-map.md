# Concurrent array processing

`stdlib/workers` provides scoped cooperative tasks, typed channels and a finite-array
convenience, `workers.map`. This API is on `next` after alpha.20 and needs its
matching compiler, runtime and standard library. It is not a multicore executor.

```panack
import stdlib/workers as workers

async double(value: Nat): Result[Nat,Str] { Ok(value * 2) }

async example(): Result[workers.MapReport[Nat,Str],workers.MapError] {
  await workers.map([3,1,2],@double,
    options:{..workers.map_defaults(),policy:workers.MapPolicy.CollectErrors()})
}
```

The report contains `Succeeded(6)`, `Succeeded(2)` and `Succeeded(4)`, in input
order. Handler execution and external effects need not follow that order. Use
async host operations to overlap waits. Pure computation still shares one thread.
See the complete [file inspection example](../../examples/concurrency/mapped_workers/README.md).

## Contract

```text
async workers.map[J,R,E](inputs: [J], handler: AsyncFn[J,Result[R,E]],
  options: MapOptions = map_defaults()): Result[MapReport[R,E],MapError]
```

`MapReport[R,E]` has `outcomes: [MapOutcome[R,E]]` and `stopped: Bool`.
Each accepted report has exactly one outcome per input:

| Outcome | Meaning |
| --- | --- |
| `Succeeded(value)` | A successful handler result was committed |
| `Failed(problem)` | A typed handler error was committed; its type is E |
| `Cancelled()` | The worker committed its claim, but no terminal result survived cancellation |
| `NotStarted()` | No claim was committed |

A claim precedes the handler call. Cancellation can occur between those two steps,
so `Cancelled` does not prove the handler performed any effects. A committed
result survives sender cancellation. A report does not roll back external effects.

`StopOnError` is the default: the first observed domain error cancels and joins
the producer and workers, then drains committed records. `stopped` records that
policy decision, even if other results had already completed. `CollectErrors`
continues after domain errors and preserves every typed result. Neither policy
converts runtime faults or transfer failures into item failures. Such failures
return `Error(MapError)` without a partial report. Deadlines and parent cancellation
also remain failures of the whole operation.

## Limits and defaults

| MapOptions field | Default | Contract |
| --- | --- | --- |
| `jobs` | 4 | 1–16 worker tasks |
| `capacity` | 4 | 1–64 messages in each input/event queue |
| `max_items` | 64 | Positive bound on the input and report item count |
| `report_bytes` | 1 MiB | Positive retained-snapshot budget, at most scope.snapshot_bytes |
| `policy` | `StopOnError()` | Or `CollectErrors()` |
| `scope` | scope_defaults() | Ordinary scope limits, authority and optional deadline |

The scope needs the workers plus a producer and coordinator, three channels and
at least `inputs.len() + 2 * capacity` queued-message slots. Options and the item
limit are checked before handler execution. Empty input returns an empty report.

An indexed outcome is admitted to a dedicated retention channel before the report
can succeed. `report_bytes` bounds the charged snapshots retained there, including
cancelled/not-started entries and each entry's index. It is not a process RSS limit:
ledger and array metadata are separately bounded by `max_items`; scope snapshot,
per-value, node, work and depth limits also apply. Final report transfer must fit
those limits. Large payloads may therefore fail even when the item count fits.
`ReportLimit` contains the transfer failure from retention admission.

Nested calls consume ancestor budgets. Configure the enclosing scope with sufficient
limits, for example `options:workers.map_defaults().scope`, or lower the map's
scope limits to fit its parent. Raising child options cannot raise ancestor limits.
For unbounded streams or incremental publication, use scope/spawn and channels
with an incremental collector instead of retaining a complete array.

Handlers may capture eligible immutable values, other eligible handlers and borrowed
ancestor channel endpoints. State, host resources and ancestor Scope controls cannot
be forwarded. Contexts, results and messages retain their existing transfer rules.
Map inherits invocation authority; it does not grant filesystem or process access.

Call the function through a namespace, such as `workers.map`. Bare `map()` remains
the core collection constructor. Only the trusted toolchain workers module may
declare this async function under that reserved name.
