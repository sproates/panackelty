# Concurrent crawling in bounded groups

17 December 2026. RM#191 / GI#789. Delivery takes effect on validated integration
into `next`.

Subsequent [rolling scheduling](crawl-rolling-scheduling.md) replaces the example's
group barrier. This record describes the finite-group delivery.

`crawl.batch` progresses 1–16 page contexts concurrently, with one shared serial
item sink and one finalisation callback. The linked-site example now defaults to
four pages per group and accepts concurrency from 1 to 16. HTTP requests overlap;
this is cooperative execution, not a multicore CPU executor.

## Ownership and outcomes

Admission validates and snapshots every context before starting any handler. A
later admission failure tears down all earlier prepared contexts without executing
handlers, the sink or finalisation. Per-page context/item byte, node and work
limits are unchanged and scale with the bounded group count. They do not bound
arbitrary application allocations. All pages share one invocation deadline that
includes admission time.

The existing single-page native owner remains responsible for each page. The group
pumps all owners with bounded work, selects ready output round-robin and allows
only one sink callback at a time. A waiting sink does not prevent HTTP progress
in other pages. Each page still waits for its item acknowledgement. There is no
cross-page arrival-order guarantee or automatic replay.

A handler failure, trap, deadline or adverse sink result stops unfinished peers.
Already-completed pages and acknowledged output remain recorded. An in-flight
sink settles under its existing deadline; caller cancellation instead quiesces
that sink before resolving its outstanding write and destroying all owners.
Finalisation runs once after every page and item settles, with a separate timeout
interval. Its outcome is shared across all page reports and does not erase delivery
counts. Reports retain input context order, regardless of completion order.

The typed native operation is restricted to the internal standard-library wrapper.
The compiler checks handler, context array, item sink and finalisation signatures.
Bytecode verification checks the canonical array-of-summary result contract;
runtime admission checks the actual contexts and callable relationships. The new
operation uses the existing v10 typed-native-await instruction. No bytecode version
change or general source task-spawning syntax is introduced.

## Application integration

The example forms groups from the same-origin frontier, admitting discoveries
through its shared sink. The next group starts after the current group settles.
A capacity stop prevents later groups while already-dispatched pages settle.
Output order is unspecified. Per-group finalisation is a no-op for the console;
a buffered whole-site sink would still need application-level finalisation.

Groups are deliberately finite. There is no rolling replacement of a completed
slot yet, so a slow page can leave capacity idle. Registered heterogeneous routes,
full processing identities, redirects/robots/retries, whole-run reporting and
comparative application acceptance remain programme work. The crawl package is
still local and unpublished; website/reference publication stays with release
work.

## Evidence

The focused source/saved fixture uses a server rendezvous that withholds responses
until both requests arrive, proving overlap without a timing threshold. A sink
suspends while marked busy and rejects overlapping callbacks. Assertions check
one finalisation, distinguishable reports in input order, successful groups of 1
and 16, empty/oversized refusal, rollback after a later oversized context, peer
failure, preservation of a completed page, uncertain writes and deadlines.
Negative source signatures reject incompatible sinks and finalisers.

Native embedding probes reject missing grants and foreign completions, cancel
with two HTTP requests in flight and verify descriptor balance. Mutated result
schemas, native arities and legacy await instructions fail verification. The
complete linked-site example retains source/saved cyclic traversal, capacity stop,
partial-output failure and redirect refusal checks. Existing single-page source
and native regressions remain required because both paths share the bridge.

Independent high-reasoning review found no blocking defect. The ordering wording
and all requested boundary/rollback/completion tests were corrected. The seed
refresh passed compiler fixed points and standard-library parity. Validation is
focused on the changed native bridge, typed operation, application and registries;
no full local project suite is claimed. Hosted exact-head checks remain required.

Final focused acceptance passed through the ordinary refreshed launcher, including
source and verified saved-bytecode execution, normal and address/undefined-behaviour
sanitizer execution of the source contract cases, verifier mutations and owned
cancellation. All 776 native-contract assertions, worker/task regressions, the
single-page HTTP gate, concurrent linked-site example, source manifest, fixture
inventory and documentation checks passed. Follow-up review accepted the added
coverage and contract wording; its final stale-description correction is included.

The two-page idle probe measured 0.535 seconds elapsed and 0.011 seconds CPU in
the normal build, and 0.544 seconds elapsed / 0.024 seconds CPU with sanitizers.
Both requests have a half-second server delay. Request rendezvous supplies the
correctness proof; these timings are supporting observations, not whole-crawler
throughput or Beautiful Soup/Scrapy comparative acceptance.
