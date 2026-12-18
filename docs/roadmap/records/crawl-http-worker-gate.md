# HTTP access for owned crawl workers

17 December 2026. RM#191 / GI#789. Delivery takes effect on validated integration
into `next`.

The live extraction example proves HTTP and HTML composition in an ordinary
program. The next crawler gate requires that same operation inside an owned
worker. Inspection found that task sessions already poll network operations but
had no native API to grant transport access to an admitted worker. Embedded
executions correctly rejected HTTP by default.

## Implementation boundary

`vm_tasks_enable_network` grants TCP/HTTP client access to one admitted task,
only before the session's first pump. Even a zero-budget pump freezes grants.
`vm_worker_group_enable_network` exposes that operation to the native group owner
only before group start. Wrong-session and unknown task IDs are rejected.

The permission is not inherited by child tasks, exposed to source, or extended
to listening, console or filesystem operations. It is an all-destination native
transport permission, not a URL scope policy. The future crawl owner must apply
its configured request policy separately. Existing execution destruction owns
cancellation and release of the task's HTTP resources.

A source-authored probe defines listing and detail routes with different context
types and a common item type. Both fetch a local page through `http/client/async`,
parse it through `html/document`, and return extracted title records. The native
probe releases its original callback/context values after admission, so successful
execution also checks the captured values' lifetime.

## Acceptance and scope

The focused checks exercise source and saved-v10 route output, wrong-context
compile rejection, actual HTTP under native ownership, denied access without a
grant, rejected late/wrong-session grants, child non-inheritance, HTTP error
responses, and stop/deadline cancellation while a real HTTP read is pending.
The fixture server is Panackelty and serves a delayed response for cancellation.
Cancellation waits for the server's receipt notification, then checks that live
worker descriptors return to their baseline after teardown. This observes the
test process's handles, not the unrelated template VM's resource table; it is
not a general heap-leak measurement.
Existing task/worker regressions cover supervision and queue authority; their
assertions remain unchanged.

The source/saved and native HTTP probe passed, including wrong-context rejection
and descriptor balance. Native task and worker-execution regressions, fixture
inventory checks, shell syntax and documentation/link checks passed. Independent
review accepted the grant boundary; both findings about cancellation evidence
and worker-resource observation were corrected and reviewed again. Self-review
found no additional scope or default-permission change.

This closes the HTTP-permission integration gap, not the whole one-page crawler
adapter. Typed payload eligibility and bounds, invocation-scoped route authority,
item acknowledgement, sink finalisation and their failure paths still need to be
composed into that adapter. Existing queue-send commitment is not sink
acknowledgement. No public `crawl.run`, relative-link resolution or browser URL
semantics are implied.

The change adds one private session flag and an explicit setup operation. It does
not change compiler output, bytecode, dispatch order, poll cadence or default
permissions. Focused native worker and HTTP integration checks are appropriate;
no full compiler rebuild or whole-project validation is needed for this boundary.
No throughput or comparative-performance acceptance is claimed.

No release or website publication is included. The grant is internal, so the
published source API remains unchanged. The next functional batch remains the
bounded one-page adapter and its acknowledged item-delivery contract.
