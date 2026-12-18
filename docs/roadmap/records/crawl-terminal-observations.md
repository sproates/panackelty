# Native crawl terminal observations

17 December 2026. RM#191 / GI#789. Delivery takes effect on validated integration
into `next`.

The single-page owner now retains the facts needed to construct a source report.
Previously the fixture supplied the stop reason from its selected scenario. It
now reads the reason and sink diagnostic from the invocation itself. The source
async execution bridge remains unfinished.

## Observation contract

Admission requires the standard `Result[Unit, Str]` handler result, in addition to
the existing typed context and output endpoint. This lets the owner distinguish
a returned error from successful VM termination without interpreting arbitrary
user-defined variants. Wrong result contracts fail before execution.

The first observed stop reason is retained. Explicit stops accept requested stop
or limit reached. Pumping observes deadline cancellation, handler traps/exits and
returned errors. A successfully resolved failed or uncertain item records sink
failure. Failed sink finalisation also records sink failure if no earlier reason
exists. Reasons describe owner observation order, not a wall-clock ordering of
external events. Recording an adverse item outcome does not itself cancel the
handler; its send receives the existing typed error.

Later sink failure cannot erase an earlier request, limit, deadline or handler
failure. Acknowledged items remain acknowledged after failed finalisation. An
invalid or duplicate operation cannot change the retained reason. Explicit stop
is rejected after sink finalisation ends.

Finalisation accepts a null diagnostic for success or a nonempty UTF-8 diagnostic
of at most 1,024 bytes for failure. Failure text is copied into fixed owner storage
and survives changes to caller storage. Oversized, empty or invalid UTF-8 text is
rejected without changing finalisation or observations. There is no truncation or
per-finalisation allocation. The diagnostic borrow ends at owner destruction.

## Validation and remaining work

The real HTTP invocation fixture checks source-report projections for successful
listing/detail extraction, denied network access, returned fetch errors, failed
and uncertain item delivery, pre-start request/limit stops, deadline cancellation,
submitted-item cancellation, and failed finalisation after acknowledgement,
request or handler failure. It also checks rejected lifecycle calls and diagnostic
bounds/ownership, exact 1,024-byte multibyte acceptance, and explicit stop
preservation when a finite deadline later expires. A completed handler does not
become deadline-cancelled when the owner is subsequently pumped at its deadline. Existing source and saved-bytecode report assertions remain.

Focused normal and address/undefined-behaviour sanitizer execution cover the
changed native lifetime and copied diagnostics. Worker/task regressions and
documentation checks cover affected integration. Compiler and parser behaviour
are unchanged; no whole-project local suite is needed for this owner-only change.
Validation and review outcomes are recorded on the integration PR.

The owner adds a fixed 1,025-byte diagnostic buffer and constant-time stop state.
No parser algorithm or bytecode format changes. No throughput improvement or
comparative acceptance is claimed.

Next is the typed async source bridge, including caller cancellation, sink
execution and construction of the source report from these owner observations.
Frontier/URL policy, retries, full crawling and comparative acceptance remain
open. The local crawl package is still unpublished and unbundled, so there is no
website or release change in this batch.

Focused local acceptance passed: source/saved HTTP fixture, final native HTTP
cases in normal and address/undefined-behaviour sanitizer builds, worker execution
and task-core regressions, documentation links and whitespace. Final native runs
reuse the unchanged validated source artifact after native-only test additions.
Independent review found no blocking defects; both boundary-coverage observations
were addressed before integration.
