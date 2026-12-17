# Rolling crawl scheduling

17 December 2026. RM#191 / GI#789. Delivery takes effect on validated integration
into `next`.

`crawl.schedule` reuses up to sixteen page slots, asking an asynchronous `next`
callback for work when capacity becomes available. A slow page no longer holds
up a completed group. The linked-site example now uses this scheduler and one
whole-traversal finalisation callback.

## Provider and sink contract

The handler remains a named, non-generic asynchronous function. `next` returns
`Result[Option[Context], Str]` and can capture application state shared with the
item sink. Provider, sink and finaliser never run concurrently with each other;
active page workers continue progressing while one callback awaits.

`None` means empty now. The scheduler retries after an item settles or a page
retires, allowing discoveries to replenish an initially empty frontier. It does
not poll an unchanged empty provider repeatedly. `None` with no active pages means
drained. External producers that may add work later need a separate protocol;
this scheduler does not wait for them after drainage.

When both admission and ready output are available, the scheduler alternates
between them. Ready pages share a round-robin sink. Neither an endless producer
nor a stream of immediately completed pages can starve the other activity.
Reports retain admission order, not completion order.

## Bounds and outcomes

`ScheduleLimits(page, concurrency, requests, timeout_ms)` combines existing
per-page snapshot/item limits with concurrency 1–16, admitted requests 1–4096 and
a whole-schedule timeout of 1–3,600,000 milliseconds. Each page gets the smaller
of its own timeout and the remaining schedule interval. Finalisation gets a
separate interval of `page.timeout_ms`, including an empty schedule.

Retirement releases the worker, context and delivery owner, retaining a compact
summary with at most 1,024 bytes of handler diagnostic. Invalid or oversized
diagnostics receive a fixed explanation instead of unsafe truncation. Active
snapshot capacity scales with concurrency; report storage scales with the request
bound. Arbitrary allocations in handlers and callbacks remain outside these
snapshot bounds.

`ScheduleReport` exposes `pages`, `offered`, `problem`, `drained`, `schedule_sink`
and `schedule_complete`. Provider failure, failed context snapshot, a page/sink
failure or deadline stops further admission and unfinished peers. Completed pages
and acknowledged output remain in the report. Setup failures return `Error`.
Catastrophic runtime allocation/progress errors can still trap; reports are not
promised after caller cancellation.

Each `Some(context)` counts as offered before snapshot admission. At the request
limit one further provider call distinguishes exhaustion from excess work. `None`
can complete an exactly full schedule; another `Some` produces an explicit limit
problem and offered is admitted plus one. That offered context has been consumed
from the provider but not run. Applications needing its identity must retain their
own dispatch ledger. No silent retry or replay occurs.

The finaliser runs once after work settles, including provider failure and empty
input. Its outcome is recorded separately and shared by page reports. An uncertain
sink write is counted as unknown. Caller cancellation first stops pages, then
quiesces the live callback before resolving borrowed output and destroying owners.

The new internal operation uses the existing v10 typed-native-await instruction.
Compiler signatures, canonical result schemas and runtime callback relationships
remain checked. No bytecode version change is required.

## Programme boundary

This delivers rolling single-route execution and whole-schedule finalisation and
reporting. Registered heterogeneous routes, processing identities, robots/retry/
redirect policy, persistent resume and practical crawler comparison remain open.
`drained` describes provider exhaustion, not complete website coverage. The local
packages remain unpublished; website reference updates belong to release work.

## Validation

The focused concurrent fixture now covers both finite groups and rolling work.
An HTTP rendezvous makes a slow first page depend on a third page discovered by
another page's sink. Width-three coverage observes a transient empty provider
before discovery. Further cases cover fair delivery, serial callbacks, one
finalisation, empty input, provider errors, later oversized admission preserving
completed work, request/concurrency bounds, provider and finaliser deadlines,
uncertain writes without replay, typed verifier mutations and cancellation with
two live requests. The linked-site fixture checks complete traversal and partial
outcomes through source and saved bytecode.

Independent review identified provider starvation of pending output. Alternating
admission and delivery fixes it, with a regression that would fail under the
original ordering. Requested transient-empty, unknown-item accounting and
finalisation-timeout tests are included. Final execution evidence is recorded
with integration; no full local project suite is claimed.

Focused acceptance passed source and verified saved-bytecode contracts, normal
and address/undefined-behaviour sanitizer execution, including cancellation while
the provider or sink waits on HTTP. All 779 native-contract assertions passed,
along with the existing single-page HTTP gate, worker/task regressions, fixture
inventory, source manifest and documentation/registry checks. Compiler seed
refresh passed fixed points and standard-library parity. Review accepted the
implementation and follow-up coverage without remaining findings.

The two-request rolling idle probe measured 0.519 seconds elapsed / 0.006 seconds
CPU normally, and 0.524 / 0.011 seconds with sanitizers. Both requests have a
half-second server delay. The rendezvous establishes correctness; these timings
are supporting observations, not whole-crawler comparative acceptance.

The linked-site gate also passed cyclic source/saved traversal, serial capacity
closure with queued work, rolling closure with an already-dispatched child,
partial-output failure, redirect refusal and relocated package imports.
