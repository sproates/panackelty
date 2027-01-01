# PW2 acceptance ledger

GI#1013. Native typed channels and streaming acceptance are merged through #1039
(`b200b7fb`). [Browser #25](https://github.com/sproates/panackelty-browser/pull/25)
merged as `5d204aa7f0dd23f2cc0a95ec612a6b2a97859bdc`. PW2's implementation
gates are integrated. This remains an unpublished development pair.

| Gate | Evidence |
| --- | --- |
| Scope-owned typed channels | #1037 native registry, snapshot quotas, close/drain/release and generation-safe retirement; [foundation record](public-worker-channels-foundation.md) |
| Public source operations | #1038 typed endpoints, asynchronous send/receive, same-scope delegation, private representation and direction refusals; 68 source/saved cases and refreshed compiler seed; [integration record](public-worker-channel-operations.md) |
| Runnable streaming pool | #1039 producer, 1/2/4/16 transforms and concurrent collector; exact IDs/values, empty input, bounded queues, explicit closure; [example](../../../examples/concurrency/streaming_pool/README.md) |
| Failure and reclamation | #1039 observes actual full queues and blocked sends, task failure/trap, cancellation/deadline, admission refusal and 40 retire/recreate cycles; seven instrumented repetitions return to the allocation baseline |
| Bounded measurements | #1039 separates normal-build timing from instrumented state observations; 0/64/256 items, serial comparison and 1/2/4 workers; [method and results](public-worker-pool-acceptance.md) |
| Matching browser candidate | Browser #25 pins `b200b7fb27c6997a8e7374601fe527d6222b6175`; native/WASI compiler bytes agree for the exact two-file pool and failure variant; source-free saved execution plus Chromium/Firefox/WebKit streaming, failure, cancellation and restart |

## Evidence reuse and limits

Core #1038 passed Linux/macOS run 53188812723 on
`04bd6bd9183326e943cdd6a3fb2c20d4213bf9fe`. Core #1039 passed focused
Linux/macOS run 53197184289 on `f535328b0fb91a6cd74ff9669155f4abede3ce02`.
No compiler, seed or production-runtime changes follow those results in this
reconciliation. Browser #25 builds the matched WASI consumer and records its
exact-head hosted result in the PR. Local public-worker runtime and six real-engine
cases pass. Native queue-pressure timing and allocation evidence are reused;
browser Stop proves invocation retirement, not a specific scheduler state.

The two-worker, capacity-one native pool takes a warm median 4.743 ms for 256 tiny
items, compared with 0.487 ms serially. Empty setup is 0.090 ms. These are measured
baselines, not performance acceptance thresholds or a multicore claim. No owner
acceptance of this overhead is implied. Practical overlap and numerical targets
remain part of PW4/PW5 and final acceptance; no further tuning search is selected.

Browser PR #25 passed required PR run 53202212639 on
`b5ba52032f0dd917432af24697e73b53d3cd6639` before merging; publication was
skipped. The earlier manual run passed but did not satisfy the PR merge gate.
PW2's implementation gates are met.
PW3 is next: nested ownership, shared ancestor budgets/deadlines, borrowed
endpoints and cancellation isolation. PW4–PW6 still cover host services, the
real developer-tool consumer and general-purpose convenience/acceptance. GI#1013
remains open. The examples programme's public-worker gap is therefore not closed.

No full verification, stable installation, release or website publication. The
existing website follow-up for public workers remains release-dependent; this
acceptance ledger introduces no new live-site claim.
