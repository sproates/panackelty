# Typed async source crawl invocation

17 December 2026. RM#191 / GI#789. Delivery takes effect on validated integration
into `next`.

The local `crawl/run` module connects ordinary source code to the single-page
native owner. A caller supplies a named async handler, explicit typed context,
async item sink, async finalisation callback and limits. It receives the opaque
report from `crawl/report`. The package README contains a complete executable
example. This is usable single-page execution, not the full multi-page crawler.

## Execution and outcomes

The compiler checks the handler/context/item/sink relationship. The native
verifier checks the canonical result declaration, and runtime admission checks
callable schemas, canonical limits and the actual snapshotted context before
starting the handler. The internal intrinsic is restricted to its standard-library
wrapper. It uses the existing v10 typed-native-await instruction; no new bytecode
version is introduced. The compiler seed is refreshed through the reproducible
seed transaction so ordinary source execution can compile the new wrapper.

The bridge owns one extraction worker and at most one sink callback. Sends wait
for the sink's outcome. Successful callbacks acknowledge items; returned sink
errors, traps, exits and cancellation after submission conservatively record
uncertain writes. There is no replay. Failure to start a sink callback establishes
no write. The current handler is a named, non-generic function; arbitrary captured
handlers remain unsupported. Sink callbacks may capture values and are responsible
for bounding their retained state or buffering.

The invocation deadline covers handler execution and item delivery. Finalisation
starts after the handler and submitted output settle, with a separate interval of
the same configured timeout. Prior acknowledgements and the first observed stop
reason survive finalisation failure. Sink diagnostics are copied under the existing
1,024-byte bound; empty, oversized or NUL-containing finalisation diagnostics yield
an explicit diagnostic-limit message. Handler exits are reported as trapped outcomes
with a fixed diagnostic, rather than successful extraction.

The CLI grants network, filesystem and console services to the sink. Embedded
callers must explicitly enable crawl execution; sink service grants follow the
parent's existing permissions, and extraction workers receive only network access.
The crawl grant is not inherited, so callbacks cannot recursively start crawls.
Caller cancellation first stops the handler, then destroys the sink execution and
resolves a submitted item as uncertain before teardown. A cancelled caller cannot
receive a report or infer that external effects were rolled back.

Native polling performs bounded worker and callback steps. Embedded polling stays
nonblocking. The CLI waits briefly when both executions are idle, avoiding busy
polling during HTTP or timers. Limits bound context/item snapshots and time, not
all allocations made by user code. The package README records the numeric bounds.

## Acceptance

The HTTP fixture exercises ordinary source and saved-bytecode invocation, success,
uncertain sink writes, finalisation failure after acknowledgement, deadlines and
rejected context admission. Native tests also execute those source cases, including
under sanitizers. Additional embedding cases reject a missing crawl grant, reject
foreign print/read/worker completions, complete normally after rejection, and cancel
while the sink has a real HTTP request in flight. Descriptor counts return to baseline.
Malformed result schemas, native arities and legacy await substitutions are rejected
by the bytecode verifier. Wrong source context and sink/finalisation signatures are
compile-time negatives.

Independent review found two issues: the print-completion API could resume a
waiting crawl, and idle CLI polling could consume a CPU. Both are corrected with
regression evidence. A delayed HTTP probe measured 0.522 seconds elapsed and
0.003 seconds CPU in the normal build; the sanitizer probe measured 0.547 seconds
elapsed and 0.023 seconds CPU. These are targeted idle-behaviour observations, not
throughput or Beautiful Soup/Scrapy comparative acceptance.

Validation covers the complete focused HTTP fixture, native sanitizer cases,
native registry/ownership contracts, existing worker/task regressions, the README
example, documentation and fixture inventory. The seed refresh checks compiler
fixed points and standard-library output. Whole-project local validation is not
repeated: the changed compiler path is one intrinsic, exercised through type
checking, verified bytecode, source and saved execution, negative cases and the
seed transaction. Exact-head hosted integration checks remain required.

## Remaining programme scope

Frontier management, URL resolution and crawl policy, retries, multiple concurrent
pages, practical scraping applications and comparative acceptance remain open.
The local package remains unpublished and unbundled. Release reference updates and
website publication remain tied to the eventual release; this change publishes
neither.

Final local acceptance passed, including a captured sink and a finalisation
callback exceeding its deadline. The final normal idle probe measured 0.529 seconds
elapsed / 0.009 seconds CPU; sanitizer measured 0.540 / 0.019 seconds. All 773
native-contract assertions, registry checks, worker/task checks, fixture inventory,
docs/links, source-signature negatives and the README example passed. The ordinary
source/saved fixture passed before the last test-only additions; the added cases
were compiled with the refreshed normal launcher and exercised in final normal
and sanitizer native runs. Follow-up review accepted both runtime fixes with no
further findings. No full local project suite was run.

The source-coverage and installed-file inventories include the internal bridge
module. It is explicitly unmeasured in the separate bounded coverage corpus;
existing measured scope and assertion sessions are unchanged. All 81 hosted
coverage-integrity assertions pass locally after this registration correction.
