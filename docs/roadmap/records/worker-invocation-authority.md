# Native worker invocation authority

Development checkpoint, 6 December 2026. Refs
[GI#789](https://github.com/sproates/panackelty/issues/789), RM#191 and the
[typed byte service](typed-worker-service-implementation.md). This delivery adds
native enforcement needed by the crawler adapter. It does not expose a source
capability type, start typed application dispatch or complete the crawler.

Integration takes effect on [PR #795](https://github.com/sproates/panackelty/pull/795)'s
merge into `next`. Its merge record and attached hosted checks establish the
integration result; GI#789 remains open for the wider toolkit/crawler work.

## Ownership and permissions

A trusted native owner begins an invocation at a worker's current unqueued wait.
The service records its worker identity, group, a fresh generation and explicit
send/receive permission bits for each queue. Tokens carry service identity and
invocation generation. Service identities and generations never reuse values;
exhaustion refuses admission. A token valid for one task does not authorise a
second task, even while the original invocation remains active. Operation IDs
must come from the VM's pending-operation interface, never from source-controlled
fields. The VM still validates the exact current operation generation and its
Void/read kind before a transfer is registered.

There is at most one active invocation per task. Starting a new one requires all
previous bridge waits and outcomes for that task to have been drained. The fixed
invocation capacity is group count times per-group wait capacity. Grant storage
is that capacity times queue count, with overflow checks before allocation. The
service copies grants; caller changes to the original array cannot change rights.

The guarded send/receive entry points check token, worker and queue permission
before queue admission. The trusted-owner transport entry points refuse a task
with an active invocation, preventing accidental bypass within this API. Beginning,
ending and narrowing invocations remain trusted native-owner operations. This is
not protection against arbitrary native code forging IDs or controlling the owner.
The future source adapter must supply the actual calling worker and must not
expose trusted-owner entry points or treat an untrusted token record as authority.

Permissions can only shrink during an invocation. For example, the owner can
remove send permission for a discovery queue while retaining it for an output
queue. Rights cannot be restored on that token; a new invocation needs a new
generation. Normal completion, trap, cancellation and deadline expiry invalidate
tokens when the service reconciles worker status, before further queue mutation.
A long-lived worker requires an explicit end at each handler boundary; task
liveness alone cannot tell the service that one handler invocation has ended.

## Revocation and transfer commitment

Narrowing a permission cancels matching uncommitted send/receive waiters before
any subsequent queue matching. Ending an invocation revokes every permission.
The owner cannot undo a transfer that has already committed: the byte message or
received lease, its correlation identity and its outcome remain accounted for.
Nothing is silently resubmitted. A committed completion may still be observed
after the token expires; expiry prevents new authority, not observation of an
already committed effect.

Cancellation outcomes retain the transport's existing behaviour. A typed read
returns `Error("worker queue wait cancelled")`; the experimental Void send path
reports an error through its host protocol and can fail its worker group. This
is not yet the crawler's recoverable `follow`/`emit` result model. In particular,
closing discovery while preserving handler emission at source level still needs
typed operation integration; the native permission test proves only that the
remaining queue grant stays usable before an operation is registered.

Service destruction refuses active invocations as well as outstanding transfer
accounting. The owner ends invocations or stops groups, reconciles, drains all
outcomes and releases leases before destruction. Borrowed groups must remain
alive throughout. The queue reconciliation barrier from PR #793 remains central
and applies to revocation as well as task termination.

## Validation and limits

Focused contracts pass for active cross-worker and cross-service use, invalid
permission bits/counts, bounded capacity, trusted-owner bypass rejection, permission
narrowing without restoration, independent queue grants, send revocation before
and after commitment, pending/committed receive revocation, automatic normal,
stop and deadline expiry, destruction refusal and 200 generations on one reusable
worker. Stale tokens remain invalid and transfer accounting returns to zero.
Full local `make check` passed in 883 seconds on 6 December, including unit
(475 seconds), bootstrap (114 seconds), functional, release-smoke and quick-start
checks. Documentation/link and whitespace checks passed. Hosted integration
evidence is recorded with PR #795. Historical timing warnings are not current acceptance criteria; no
matched performance comparison was performed.

The change adds fixed native metadata and bounded scans proportional to configured
invocations and queues. Existing programs have no production caller for this
service. No representative throughput comparison or whole-process memory bound
is claimed. Final adapter acceptance must measure permissions and decoded-value
accounting in the complete request/response/output flow.

No compiler, intrinsic, bytecode or public source API changes. Existing functional
source/bytecode suites remain the regression gate; new behaviour is tested through
the native interface. No website change or release allocation is introduced.

Remaining work includes source capability construction and non-transfer checks,
typed catalogue/detail application contexts, composite-payload eligibility,
awaited sink acknowledgement/finalisation, composed progress and shared drain
deadlines, followed by real host cancellation and quiescence. Native token checks
alone do not satisfy those gates.
