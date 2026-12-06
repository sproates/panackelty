# Typed native byte service

Development checkpoint, 5 December 2026. Refs
[GI#789](https://github.com/sproates/panackelty/issues/789), RM#191 and
[the owned-worker foundation](owned-worker-implementation.md). This is an
intermediate native service, not a public task API or a working crawler.

Integration takes effect on [PR #794](https://github.com/sproates/panackelty/pull/794)'s
merge into `next`. Its merge record and attached hosted checks establish the
integration result; GI#789 remains open for the wider toolkit/crawler work.

## Delivered on the development branch

`worker_wait` now accepts the existing experimental typed read protocol alongside
Void waits. Reads complete with `Ok(Bytes)` or `Error(Str)` under the existing
runtime validator. Closed queues drain committed messages before returning
`Error("worker queue closed")`; abort returns `Error("worker queue aborted")`.
These are experimental transport outcomes, not the crawler's final error model.
A received empty byte sequence remains distinguishable from closure.

A typed result is prepared once and retained while the VM event ring is full.
Retrying completion admission never repeats the transfer or copies the payload
again. Cancellation releases the bridge's prepared value; queued values remain
owned by the VM event mechanism until delivery or cancellation cleanup. Allocation
failure follows that protocol's existing null-completion trap. Queue outcomes
still distinguish commitment from notification, and never claim notification was
observed merely because it was enqueued.

`worker_service` exclusively owns queues and their wait bridges, borrowing a fixed
set of distinct worker groups. Its interface exposes queue indices and correlation
or lease tickets, never queue pointers. Before every queue mutation it reconciles
all bridges, including when a caller pumped or stopped a borrowed group directly.
This enforces the cancellation barrier identified during PR #793 review: a later
send cannot match an ended receiver, nor can a receive admit an ended sender's
previously uncommitted message. The low-level bridge still requires that ordering
from direct native callers; the service supplies it centrally for its owned queues.

Groups remain separate failure domains. A producer may stop or expire while the
sink drains committed bytes, then observes closure as a typed error value. The
service does not stop the sink when a producer stops. The owner decides when to
close or abort each queue, and when to pump each group. No source busy-poll loop,
autonomous event loop, real HTTP backend or scheduler thread is added.

Submission reserves bounded outcome capacity before queue mutation. Native group
and operation-generation checks reject cross-group operations, stale operations
and mismatched Void/read waits. These identify native service calls; they are not
per-handler invocation capabilities or source-level authority checks. The native
owner must exclusively complete bound operations and preserve borrowed group
lifetimes. Sender correlation IDs do not confer receive/release ownership.

Destruction refuses outstanding waits, unreported outcomes, committed buffered
messages and unreleased leases. The owner must stop groups, drain outcomes, report
abort dispositions and release leases before destroying the service. It then
owns destruction of the borrowed groups. Discard identities remain correlatable
to the original send even when cancellation wins after commitment.

## Memory and performance limits

Queue payload bytes and fixed record counts retain their existing separate bounds.
A typed receive copies bytes into a language value while the original queue lease
remains charged. Prepared bridge payload copies are bounded by the corresponding
retained queue data, plus fixed error strings and per-value metadata. The event
ring retains the same prepared value, rather than making another payload copy.
Once delivered, the VM/application may retain its copy after queue release; that
memory is outside the queue byte counter. No whole-process or decoded-application
memory bound is claimed. The future adapter must account for application values,
parsed documents and transformed output separately.

Service calls scan a bounded number of bridges; those in turn scan bounded worker
and queue tables. This favours explicit lifecycle correctness over an unmeasured
throughput claim. Existing programs have no production caller for this service.
Representative throughput and end-to-end retained memory remain adapter acceptance
work; native correctness tests are not performance evidence.

## Validation and remaining work

The [native invocation-authority follow-up](worker-invocation-authority.md) extends
the service with task-bound permission guards. This record preserves PR #794's
byte-transport scope; source capability construction remains unimplemented.

Focused native contracts pass for embedded-NUL/non-UTF-8 and empty byte delivery,
a one-event completion ring, copy lifetime after queue release, stop/deadline
cancellation before cross-group transfer, independent sink drain, typed close and
abort errors, cancellation after typed enqueue, abort correlation, invalid group/
queue indices, duplicate groups, capacity overflow and destruction refusal.
All leases and sender/receiver metadata return to zero in these scenarios.

Full local `make check` passed in 885 seconds on 5 December, including unit
(475 seconds), bootstrap (115 seconds), functional, release-smoke and quick-start
checks. Focused native contracts and documentation/link checks also passed.
Hosted integration evidence is recorded with PR #794. Historical validation timing warnings are not
current acceptance criteria; no matched performance comparison was performed.
There is no compiler, intrinsic, bytecode or
public source API change, so the new behaviour is tested through the native
interface; existing source/saved-bytecode suites remain the regression gate.
No website update or release allocation is introduced.

Remaining gates include typed catalogue/detail application contexts and a common
item type, payload eligibility for composite values, per-invocation ownership and
expiry, awaited sink acknowledgement/finalisation, shared drain deadlines and
composed request/response/output progress. Real host-operation cancellation and
backend quiescence remain separate acceptance. No part of that wider scope is
claimed complete by this byte-transport slice.
