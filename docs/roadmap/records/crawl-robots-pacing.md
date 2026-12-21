# Robots rules and per-origin pacing

RM#191 / GI#789, 17 December 2026. Delivery takes effect on validated integration
into `next`. This batch combines robots policy with shared request-start pacing.

Prepare a site with `crawl.sites.load(url, crawl.sites.Policy(agent, interval_ms,
timeout_ms))`, then attach `Some(scopes.single(site))` to its `FetchPolicy`
under the current [scope API](crawl-scope-policy.md). Preparation fetches
`/robots.txt` using that product token as the HTTP User-Agent. It follows up to
five redirects, including across authorities, and applies the result to the
original origin. Requests and spacing share one preparation deadline. Missing
404/410 policies permit access; other unsuccessful responses, transport failures,
parsing limits and ambiguous redirects fail preparation closed. This is stricter
than the RFC's optional permission for other 4xx statuses.

The pure parser follows the [RFC 9309](https://www.rfc-editor.org/rfc/rfc9309.html)
model: case-insensitive exact product groups, merged matching groups, wildcard
fallback, case-sensitive paths, normalised octet specificity and Allow on ties.
It supports comments, CR/LF/CRLF, UTF-8, percent escapes, `*` and terminal `$`.
Unknown records do not end groups; invalid lines are ignored while valid rules
remain effective. Crawl-delay and Sitemap are not interpreted. The configured
interval is explicit, rather than inferred from a nonstandard record.

Limits are 512 KiB input, 4,096 retained applicable rules, 8,192 bytes per relevant
field/path and 8,388,608 matching steps per decision. Limit exhaustion is an error,
never permission to fetch. Rules are packed into an opaque byte buffer, assembled
with binary-carry concatenation, so their representation has a bounded snapshot
node count. File scanning uses byte offsets before decoding relevant fields;
a long Unicode line cannot trigger repeated scans from the start of the line.
This is a bounded supported profile, not a claim of complete web conformance.

Within one crawl run, all workers and serial callbacks share a gate for each
normalised scheme/host/port. A grant records the next admissible start. Waiters
reserve nothing, sleep through existing cancellable timers and recheck after
waking. Redirect hops use the same robots policy and gate. Distinct origins are
independent; conflicting intervals for one origin fail explicitly. The gate closes on stop and before finalisation. There are at
most 64 origin entries, released after all pages and callbacks are destroyed.
The interval may be 0–60,000 milliseconds. It spaces transport admissions, not
remote server receipt timestamps or completion times. Separate runs and custom
HTTP calls do not share this gate.

Prepared policy is immutable, expires after 24 hours, and is explicitly reused
for one origin. There is no persistent cache, background refresh or stale fallback.
Prepare each origin once before starting a run. Preparation itself is sequential
and spaces its control requests; the final spacing prevents an immediate first
page fetch. Snapshot byte/work limits still apply to requests carrying policies.
Policy identity includes origin, product token, interval and a SHA-256 digest of
the fetched rules. Robots redirects do not change the page's origin scope.

`fetch_outcome` returns either `Fetched(response)` or `Skipped(url)` inside Result;
errors remain distinct. The response-only `fetch` convenience reports a denial as
an error. The catalogue example uses `fetch_outcome`, counts skipped pages, and
leaves skips as successful handled page outcomes. Native delivery accounting is
unchanged. `None()` selects explicitly unmanaged fetching for existing consumers.

The pacing bridge uses existing typed host calls in bytecode v10. Compiler
contracts, verifier argument/result checks and the bootstrap seed are updated;
there is no new bytecode version. Independent review identified a host-result
bridge mismatch, preparation sleeps outside the deadline, Unicode scanning cost,
rule snapshot size and encoded-path specificity. These findings are addressed
with focused regressions. Follow-up review accepted the corrections and the
finalisation/group-transition regressions without remaining blocking findings.
Final acceptance is recorded at integration.

Remaining work includes retries, richer scope policy, direct route captures,
comparative applications and broader parser conformance. Website impact: this is
unpublished development functionality; public reference updates remain tied to
release allocation. No published article is changed.

Final focused acceptance passed source and verified saved bytecode, normal and
ASAN/UBSAN native lifecycle checks, pacing verifier mutations, direct/moved
catalogue outputs and negative type checks. All 798 native-contract assertions,
the native extension proof, compiler fixed points and standard-library parity,
task/worker checks, async HTTP success/chunking/timeout cases, fixture inventory,
coverage-manifest checks and documentation links passed. The retained idle
control measured 0.533 seconds elapsed / 0.013 seconds CPU normally and 0.544 /
0.025 with sanitizers. These are supporting lifecycle observations, not a
comparative crawler throughput result. No whole-project local suite is claimed.
