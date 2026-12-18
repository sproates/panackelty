# Immutable configuration in registered crawl routes

RM#191 / GI#789, 18 December 2026. Delivery takes effect on validated integration
into `next`; public package/release acceptance remains separate.

Registered handlers can now capture immutable configuration rather than repeating
it in every submitted request. The catalogue example captures a `ProductSelectors`
record in its product handler. Different routes still share the registry's item
type and may have different request context types.

## Contract and ownership

`crawl.route(registry, handler)` accepts valid typed async callables, including
closures returned from generic factories. Explicit arguments remain
`Request[Context]` and `WorkerEndpoint[Item]`, returning `Result[Unit, Str]`.
No public signature or bytecode version changes. Ordinary `run`, `batch` and
`schedule` retain their named, non-generic handler restriction in this slice.

Registration validates each captured schema recursively and snapshots its value.
State, nested callables and resource/route handles remain ineligible, even inside
empty collections. Failed copying releases partial reservations and consumes no
route slot. The existing registry `context_bytes` budget is shared by retained
captures and pending request contexts. `max_nodes` and `max_work` apply per captured
value or submitted context; capture count is bounded by verified function arity.
This is not an aggregate node/work limit across all captures.

The registered closure retains its resolved type environment and copied values.
Each active page frame retains those snapshots, so registry closure cannot leave
it borrowing freed storage. Snapshot reservations survive until their final owner
releases them. Captures are immutable and shared across pages; page contexts still
receive their own bounded copy at dispatch. Route identity already distinguishes
different registered handlers, so capture values need no additional deduplication
key component.

## Validation and review

Focused validation exercises source and verified saved execution, the complete
catalogue example, native lifecycle probes and AddressSanitizer/UndefinedBehaviorSanitizer.
The tests cover captured records/arrays, escaped generic environments, named route
coexistence, concurrent pages, cancellation, capability rejection, shared byte
limits and rollback after a later capture fails. The rollback test then registers
a second large capture which could not fit if the earlier reservation leaked.
A native probe mutates the original string and destroys the registry before its
page runs, checking both isolation and retained ownership.

Independent review found no blocking implementation defects and requested the
stronger rollback assertion described above. Task-core and worker-execution
regressions cover the existing callable scheduling dependency. No compiler or
snapshot algorithm changed; this slice reuses the existing typed worker machinery.
The focused checks do not claim whole-project or comparative acceptance.

Capture copying is paid once per route registration, with retained bytes bounded
by the registry budget. Repeated pages retain the same immutable values rather
than copying configuration on dispatch. This is an ownership/cost argument, not
a measured performance comparison against another crawler.

## Remaining programme work

Practical application acceptance, broader parser conformance, the known large-foster
work-budget issue and comparison with Beautiful Soup/Scrapy remain open. No claim
of superiority or release readiness follows from this slice. Website reference
publication remains part of the existing package/release follow-up, with route
capture semantics included when that API is published; no website files change.
