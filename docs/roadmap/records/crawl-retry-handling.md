# Bounded crawl GET retries

RM#191 / GI#789, 18 December 2026. This batch adds explicit retry policy to the
existing GET helper. It does not replay a page handler, discovered work or sink
writes. Delivery takes effect on validated integration into `next`.

## Contract

`FetchPolicy` now has a sixth field, `retries: RetryPolicy`:

```panack
policy = crawl.FetchPolicy(5000, 8192, 65536,
  crawl.RedirectPolicy.SameOrigin(8), Some(crawl.scopes.single(site)),
  crawl.RetryPolicy.Transient(2, 100, 1000))
```

`Never()` makes one attempt per redirect hop. `Transient(max_retries,
initial_delay_ms, max_delay_ms)` allows 1–8 additional attempts across the entire
fetch chain. Delays start at the initial value and double after each retry,
capped at the maximum. Both delays must be 1–60,000 ms and ordered. Invalid
policies fail before admission or HTTP. The complete retry policy participates
in processing identity, so otherwise identical requests with different retry
intent are distinct.

Retries apply to HTTP 408, 429, 500, 502, 503 and 504, and typed DNS, connection
and transport failures. TLS verification, malformed responses, unsupported
protocols and byte limits are not retried. Transport timeout uses the remaining
fetch budget, so it ends the fetch instead of obtaining a fresh timeout.

Every retry re-enters robots permission and the shared per-origin pacing gate.
Backoff uses the existing cancellable timer. Redirects and retries share the
original deadline, response limits and redirect history. Following a redirect
does not reset the retry allowance; retrying a hop does not create a redirect
cycle or reset the hop allowance. Neither retry nor redirect admission adds a
new scheduler page or registry entry.

For retryable HTTP statuses, one case-insensitive `Retry-After` field containing
non-negative decimal seconds raises the backoff to at least that delay. A delay
above the configured maximum is not shortened. Duplicate, malformed or HTTP-date
fields stop automatic retry and preserve the response, as does a requested wait
that cannot fit the remaining deadline. HTTP-date parsing is not implemented;
this conservative behaviour avoids issuing an early retry. A timer that actually
runs past the deadline fails the fetch. A transport failure without enough time
for another attempt returns an error.

When attempts are exhausted, HTTP callers receive the final response, including
its body and headers. `FetchResponse.retries` records additional attempts across
the chain; `redirects` remains the redirect trace. Transport exhaustion returns
an error containing the last transport diagnostic and retry count. Robots skips
remain skips and are never retried. Cancellation discards the wait and prevents
another attempt; already acknowledged sink items remain acknowledged.

The catalogue example opts into two retries with 100–1,000 ms backoff. Robots
preparation remains fail-closed on unsuccessful responses other than 404/410;
this page-fetch policy does not retry its control requests. Delays are per fetch,
not a shared origin cooldown or random jitter policy. Concurrent requests retain
the separate run-owned pacing guarantee.

## Evidence and remaining work

The focused crawl gate passed through source and verified saved bytecode, with
real connection failures exhausting eight retries, pure assertions for exact
backoff growth/capping and every transport-error class, transient/non-transient
HTTP statuses, recovery, exhaustion, disabled policy, whole-chain retry counts,
cumulative deadlines, Retry-After limits/duplicates/date forms, byte limits,
robots/pacing composition, cancellation and processing identity. The full
catalogue example and its redirected entry point passed in source and bytecode;
negative compilation cases still reject invalid sink and context signatures.
Existing native verifier, ownership, cancellation and descriptor checks passed.
The idle control recorded 0.535 seconds elapsed and 0.012 seconds CPU; this is a
lifecycle control, not comparative crawler performance acceptance. Documentation,
fixture inventory and all four coverage-manifest checks passed. No compiler, VM
or bootstrap implementation changes were needed, and no blanket local suite ran.

Independent review found missing transport, cumulative-deadline and backoff
coverage, a duplicate-header fixture that replaced rather than appended its
second header, a possible closed/live test-port collision and stale README
claims. Each was corrected and re-reviewed; no findings remain outstanding.
The primary author reviewed the complete diff and ran the final focused gate
after those changes. One earlier run was disrupted by editing its shell script
while running; it is not used as completed acceptance. The final gate ran from
an identical fixed copy and completed successfully.

The ordinary no-retry path adds bounded policy checks and a scalar counter.
Retry storage is constant apart from the existing bounded response/redirect
storage. The extra policy field increases per-request snapshots; the existing
1,024-request regression now allocates 3 MiB rather than 2 MiB for pending
contexts, retaining its workload and assertions. Production limits are unchanged.
Retry waits consume a configured active page slot but suspend the task,
allowing other pages to progress. There is no additional worker, persistent
queue, response cache or scheduler replay. Comparative crawler performance
acceptance remains separate.

Broader scope policy, direct route captures and practical/comparative crawler
acceptance remain ahead. The public website is unchanged: this is unpublished
development functionality, with reference publication tied to release allocation.
