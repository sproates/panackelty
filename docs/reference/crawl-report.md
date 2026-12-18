# Crawl report reference

Use these alpha.17 pure readers to distinguish
successful execution from partial output and failure. See [execution](crawl.md)
and the [crawler playbook](../guides/CRAWL_PLAYBOOK.md).

```panack
import crawl/report as reports
```

An `Ok(report)` result from the crawler means a report was returned, not that the
crawl succeeded. The records are opaque; access them through the functions below.
The native run supplies actual observations. Pure constructors accept caller
observations and do not authenticate them.

## Outcome types

| Type | Variants/fields | Meaning |
| --- | --- | --- |
| `HandlerOutcome` | `Completed`, `Failed(Str)`, `Trapped(Str)`, `Cancelled` | Returned success/error, runtime trap/exit diagnostic, or cancellation |
| `StopReason` | `NoneRequested`, `Requested`, `Deadline`, `LimitReached`, `HandlerFailure`, `SinkFailure` | First stop reason; later outcomes remain separately visible |
| `SinkOutcome` | `Finalised`, `FinalisationFailed(Str)`, `Unfinished` | Finaliser result, not individual item durability |
| `Delivery` | `accepted: Nat`, `acknowledged: Nat`, `rejected: Nat`, `failed: Nat`, `unknown: Nat` | Terminal disposition of accepted items |
| `ReportProblem` | `UnaccountedItems(Nat, Nat)` | Accepted count and sum of accounted outcomes differ |
| `Report` | Opaque single-invocation report | Read with handler/stop/delivery/sink/complete |
| `ScheduleReport` | Opaque whole-schedule report | Read with pages/offered/problem/drained/schedule_sink/schedule_complete |

An acknowledged item received sink `Ok(())` under that sink's contract. Rejected
items were accepted into the queue but stopped before sink submission. Failed
means known failed delivery, including a sink callback that could not start.
Unknown means external effects cannot be determined safely: a started callback
returning `Error`, trapping or being cancelled is conservatively unknown.
A sink error after a callback starts is not proof
that nothing was written. Admission failures before acceptance are not added to
these counters. Do not replay uncertain writes without an application-level
idempotency policy.

## handler

```panack
pure handler(report: Report): HandlerOutcome
```

**Parameters:** `report` is the single-page report to inspect.

**Returns:** The handler’s returned success, returned error, trap or cancellation. This alone does not establish successful delivery or finalisation.

**Errors:** none; this reads immutable report data.

```panack
value = reports.handler(report)
```

## stop_reason

```panack
pure stop_reason(report: Report): StopReason
```

**Parameters:** `report` is the single-page report to inspect.

**Returns:** The first stop reason. Later failures do not overwrite it.

**Errors:** none; this reads immutable report data.

```panack
value = reports.stop_reason(report)
```

## delivery

```panack
pure delivery(report: Report): Delivery
```

**Parameters:** `report` is the single-page report to inspect.

**Returns:** The accepted-item counters. Admission refusals are not accepted items.

**Errors:** none; this reads immutable report data.

```panack
value = reports.delivery(report)
```

## sink

```panack
pure sink(report: Report): SinkOutcome
```

**Parameters:** `report` is the single-page report to inspect.

**Returns:** Finalisation success, failure or unfinished state.

**Errors:** none; this reads immutable report data.

```panack
value = reports.sink(report)
```

## complete

```panack
pure complete(report: Report): Bool
```

**Parameters:** `report` is the single-page report to inspect.

**Returns:** True only for a completed handler, no stop request, finalised sink and zero rejected/failed/unknown items. An empty successful invocation can be complete. It does not promise whole-site coverage or durable external storage.

**Errors:** none; this reads immutable report data.

```panack
value = reports.complete(report)
```

## pages

```panack
pure pages(report: ScheduleReport): [Report]
```

**Parameters:** `report` is the whole-schedule report to inspect.

**Returns:** Terminal page reports in admission order, not item-delivery order.

**Errors:** none; this reads immutable report data.

```panack
value = reports.pages(report)
```

## offered

```panack
pure offered(report: ScheduleReport): Nat
```

**Parameters:** `report` is the whole-schedule report to inspect.

**Returns:** Contexts offered to the scheduler. The final request-limit probe can consume one extra context without admitting it.

**Errors:** none; this reads immutable report data.

```panack
value = reports.offered(report)
```

## problem

```panack
pure problem(report: ScheduleReport): Option[Str]
```

**Parameters:** `report` is the whole-schedule report to inspect.

**Returns:** A scheduling/provider problem, or None. Inspect page reports too: a missing scheduling problem alone does not prove success.

**Errors:** none; this reads immutable report data.

```panack
value = reports.problem(report)
```

## drained

```panack
pure drained(report: ScheduleReport): Bool
```

**Parameters:** `report` is the whole-schedule report to inspect.

**Returns:** Whether the provider/frontier drained. This is scheduling state, not proof that the whole website was explored.

**Errors:** none; this reads immutable report data.

```panack
value = reports.drained(report)
```

## schedule_sink

```panack
pure schedule_sink(report: ScheduleReport): SinkOutcome
```

**Parameters:** `report` is the whole-schedule report to inspect.

**Returns:** The one shared finalisation outcome for the schedule.

**Errors:** none; this reads immutable report data.

```panack
value = reports.schedule_sink(report)
```

## schedule_complete

```panack
pure schedule_complete(report: ScheduleReport): Bool
```

**Parameters:** `report` is the whole-schedule report to inspect.

**Returns:** True only when drained, with no scheduling problem, a finalised shared sink and every page complete. An empty, successfully drained schedule can be complete.

**Errors:** none; this reads immutable report data.

```panack
value = reports.schedule_complete(report)
```

## terminal

```panack
pure terminal(handler: HandlerOutcome, stop: StopReason,
  delivery: Delivery, sink: SinkOutcome): Result[Report, ReportProblem]
```

**Parameters**

- `handler`: observed handler outcome.
- `stop`: first observed stop reason.
- `delivery`: accepted count and all terminal item dispositions.
- `sink`: observed finalisation outcome.

**Returns:** a report when
`accepted == acknowledged + rejected + failed + unknown`. It does not require
the report to describe success.

**Errors:** `UnaccountedItems(accepted, accounted)` for missing or excess accounting.
Resolve outstanding items first; preserve unknown effects rather than guessing.

```panack
report <- reports.terminal(reports.HandlerOutcome.Completed(),
  reports.StopReason.NoneRequested(), reports.Delivery(1, 1, 0, 0, 0),
  reports.SinkOutcome.Finalised())
```

This is useful for adapters/tests. It is not a way to convert uncertain external
work into verified success.

## terminal_schedule

```panack
pure terminal_schedule(pages: [Report], offered: Nat, problem: Option[Str],
  drained: Bool, sink: SinkOutcome): ScheduleReport
```

**Parameters**

- `pages`: terminal reports, supplied in admission order.
- `offered`: number of offered contexts, including any unadmitted limit probe.
- `problem`: provider/scheduling error, or `None()`.
- `drained`: whether the frontier/provider was drained.
- `sink`: shared finalisation outcome.

**Returns:** a schedule report recording these observations. This constructor
does not validate consistency between them or authenticate their provenance.

**Errors:** none.

```panack
summary = reports.terminal_schedule([report], 1, None(), true,
  reports.SinkOutcome.Finalised())
```

## Partial success

A handler can be `Completed` with every item acknowledged while
`complete(report)` is false because shared finalisation failed. Likewise,
earlier pages and records remain visible when a later page fails. Check the
whole-schedule predicate, then inspect scheduling, page and finalisation details.
The [catalogue application](../../examples/html/crawl_catalogue/README.md) keeps
successful JSON Lines on stdout, writes failure details on stderr and exits nonzero
for an incomplete crawl.
