# Crawl reports

```panack
import crawl/report as reports
```

`Report` and `ScheduleReport` are opaque immutable values. An `Ok` returned by a
crawl operation means it produced a report; it does not mean every page or write
succeeded. The [crawler guide](../guides/CRAWLING.md#failures-and-partial-output)
shows how to inspect failures without discarding output already written.

All functions on this page are pure. Fragments assume existing `report` or
`schedule` values from [crawl/run](crawl.md).

## handler

```panack
pure handler(report: Report): HandlerOutcome
```

**Parameter:** `report`, one page invocation. **Returns:** its handler's terminal
outcome, independent of sink success. **Errors:** none.
Example: `outcome = reports.handler(report)`.

## stop_reason

```panack
pure stop_reason(report: Report): StopReason
```

**Parameter:** `report`, one page invocation. **Returns:** the first recorded stop
reason; a later finalisation failure does not replace it. **Errors:** none.
Example: `reason = reports.stop_reason(report)`.

## delivery

```panack
pure delivery(report: Report): Delivery
```

**Parameter:** `report`, one page invocation. **Returns:** terminal accounting
for accepted items, including uncertain external effects. **Errors:** none.
Example: `written = reports.delivery(report).acknowledged`.

## sink

```panack
pure sink(report: Report): SinkOutcome
```

**Parameter:** `report`, one page invocation. **Returns:** finalisation outcome.
For a group/schedule the shared outcome appears on each page; it does not imply
one finaliser call per page. **Errors:** none.
Example: `finalisation = reports.sink(report)`.

## complete

```panack
pure complete(report: Report): Bool
```

**Parameter:** `report`, one page invocation. **Returns:** true only for a
completed handler, no stop, successful finalisation and no rejected, failed or
unknown accepted items. An empty successful invocation can be complete.
This establishes neither website coverage nor storage durability.
**Errors:** none. Example: `successful = reports.complete(report)`.

## terminal

```panack
pure terminal(handler: HandlerOutcome, stop: StopReason,
  delivery: Delivery, sink: SinkOutcome): Result[Report,ReportProblem]
```

**Parameters:** caller-supplied handler/stop outcomes, accepted-item accounting
and finalisation result. **Returns:** a terminal report when accounting balances.
**Errors:** `UnaccountedItems(accepted, accounted)` if accepted differs from the
sum of acknowledged, rejected, failed and unknown items. This validates arithmetic,
not authenticity or success; ordinary callers should use runtime reports.

```panack
empty <- reports.terminal(reports.HandlerOutcome.Completed(),
  reports.StopReason.NoneRequested(), reports.Delivery(0,0,0,0,0),
  reports.SinkOutcome.Finalised())
```

## pages

```panack
pure pages(report: ScheduleReport): [Report]
```

**Parameter:** a schedule report. **Returns:** page reports in admission order.
An empty array can represent a drained empty schedule or an early failure;
inspect `problem` and `schedule_complete`. **Errors:** none.
Example: `for page in reports.pages(schedule) { success = reports.complete(page) }`.

## offered

```panack
pure offered(report: ScheduleReport): Nat
```

**Parameter:** a schedule report. **Returns:** contexts offered by the provider.
At the request limit an extra `Some` can be consumed but not admitted, so this
can exceed page count. **Errors:** none. Example: `count = reports.offered(schedule)`.

## problem

```panack
pure problem(report: ScheduleReport): Option[Str]
```

**Parameter:** a schedule report. **Returns:** provider/admission/scheduling
failure text or `None`. It does not replace page-level diagnostics.
**Errors:** none. Example: `Some(message) <- reports.problem(schedule) { print(message) }`.

## drained

```panack
pure drained(report: ScheduleReport): Bool
```

**Parameter:** a schedule report. **Returns:** whether the provider was empty
with no active pages. This is not a claim that an entire website was visited.
**Errors:** none. Example: `empty = reports.drained(schedule)`.

## schedule_sink

```panack
pure schedule_sink(report: ScheduleReport): SinkOutcome
```

**Parameter:** a schedule report. **Returns:** the single shared finalisation
outcome, even when there were no pages. **Errors:** none.
Example: `finished = reports.schedule_sink(schedule)`.

## schedule_complete

```panack
pure schedule_complete(report: ScheduleReport): Bool
```

**Parameter:** a schedule report. **Returns:** true when drained, without a
schedule problem, with successful shared finalisation and every page complete.
It does not inspect a caller's separate frontier closure or dispatch ledger.
**Errors:** none. Example: `ok = reports.schedule_complete(schedule)`.

## terminal_schedule

```panack
pure terminal_schedule(pages: [Report], offered: Nat, problem: Option[Str],
  drained: Bool, sink: SinkOutcome): ScheduleReport
```

**Parameters:** admission-ordered pages, offered count, optional scheduler
problem, drainage observation and shared finalisation outcome.
**Returns:** a report recording those caller-supplied observations.
**Errors:** none; unlike `terminal`, this constructor does not validate accounting
or provenance. It cannot authenticate runtime execution.

```panack
empty_schedule = reports.terminal_schedule([], 0, None(), true,
  reports.SinkOutcome.Finalised())
```

## Outcome types

| Type | Variants and meaning |
| --- | --- |
| `HandlerOutcome` | `Completed`: returned success; `Failed(Str)`: returned error; `Trapped(Str)`: runtime failure/exit; `Cancelled`: cancelled handler |
| `StopReason` | `NoneRequested`, `Requested`, `Deadline`, `LimitReached`, `HandlerFailure`, `SinkFailure` |
| `SinkOutcome` | `Finalised`, `FinalisationFailed(Str)`, `Unfinished` |
| `ReportProblem` | `UnaccountedItems(Nat,Nat)`: accepted count and accounted count |

Enum constructors use parentheses, for example `reports.StopReason.Deadline()`.
`Delivery { accepted: Nat, acknowledged: Nat, rejected: Nat, failed: Nat,
unknown: Nat }` describes accepted items only. Admission refusals are not accepted
items. `acknowledged` means sink success; `rejected` means queued work rejected
before submission; `failed` is a definite failure with no write; `unknown` means
external write effects are uncertain after submission.
Do not turn `unknown` into success or blindly replay it. See the execution
[delivery contract](crawl.md#callbacks-and-delivery) for the callback boundary.
