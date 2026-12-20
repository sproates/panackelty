# Crawl fetching and site policy

```panack
import crawl/run as crawl
```

These helpers are part of the public `crawl/run` surface. Access policy modules
as `crawl.sites`, `crawl.scopes` and `crawl.robots`; they are not separately
exported package paths. All examples are fragments inside compatible functions.
See [execution](crawl.md) for typed requests, routes and ownership.

## fetch_outcome

```panack
async fetch_outcome[C](request: Request[C]): Result[FetchOutcome,Str]
```

**Parameter:** the request supplied to a registered handler, including its URL
and immutable `FetchPolicy`.
**Returns:** `Fetched(FetchResponse)`, `Skipped(urls.Url)` for robots denial, or
`OutOfScope(urls.Url)` for origin exclusion. A skip performs no page request to
the denied destination. HTTP errors such as 404/500 can be fetched responses;
the application decides whether their status is acceptable.
**Errors:** invalid policy, URL/transport/TLS/protocol failure, robots/pacing
failure, expiry, byte/redirect limits or deadline. Error text is diagnostic, not
a structured partial response. No partial redirect history is returned on error.

```panack
outcome <- await crawl.fetch_outcome(page)
match outcome {
  crawl.FetchOutcome.Fetched(response) => { status = response.status },
  crawl.FetchOutcome.Skipped(url) => {},
  crawl.FetchOutcome.OutOfScope(url) => {}
}
```

## fetch

```panack
async fetch[C](request: Request[C]): Result[FetchResponse,Str]
```

**Parameter:** the same request as `fetch_outcome`.
**Returns:** the fetched response when the caller requires one.
**Errors:** the same errors, with robots and scope skips converted to `Error`.
Use `fetch_outcome` when a skipped page is an expected application outcome.

```panack
response <- await crawl.fetch(page)
if response.status != 200 { return Error("Unexpected HTTP status") }
```

## FetchPolicy

```panack
record FetchPolicy {
  timeout_ms: Nat, header_bytes: Nat, body_bytes: Nat,
  redirects: RedirectPolicy, scope: Option[scopes.Scope], retries: RetryPolicy
}
```

There are no defaults. `timeout_ms` is 1–60,000 milliseconds for the entire
fetch, including redirects, response processing, pacing and retries.
`header_bytes` is 1–65,536; `body_bytes` is 1–1,048,576. Byte limits apply to each
response, including intermediate redirects. The underlying HTTP client's 16 MiB
raw-response ceiling also applies. Intermediate bodies are discarded.

`scope=None()` explicitly permits unrestricted initial destinations without
robots/pacing management. `Some(scope)` applies its origin and site policies on
every attempt. Custom HTTP calls made by a handler do not inherit these policies.
All policy fields participate in processing identity.

```panack
policy = crawl.FetchPolicy(3000,8192,65536,
  crawl.RedirectPolicy.InScope(8),Some(scope),crawl.RetryPolicy.Transient(2,100,1000))
```

## RedirectPolicy

- `Refuse()`: return the original response, including a 3xx status.
- `SameOrigin(hops)`: follow within the original normalised scheme/host/port.
- `InScope(hops)`: follow within an explicit scope; `scope=None()` is invalid.

`hops` must be 1–16. Followed statuses are 301, 302, 303, 307 and 308; every
request remains GET. Each followed response needs exactly one valid Location.
Relative locations resolve against the current response URL. Cycles, credentials,
unsupported schemes, invalid URLs and hop exhaustion fail before another request.
Fragment-only redirects are cycles because fragments do not change fetching.
HTTP-to-HTTPS is cross-origin and must be explicitly allowed with `InScope`.

An originally submitted URL and its final redirect target are not permanently
aliased. Submitting that final URL separately can cause another request. Extracted
links should resolve against `FetchResponse.final_url`; HTML `<base>` handling
is an explicit application choice.

## RetryPolicy

`Never()` disables retries. `Transient(max_retries, initial_delay_ms, max_delay_ms)`
allows 1–8 additional attempts across the entire redirect chain. Delay bounds
are ordered, positive and at most 60,000 milliseconds. Exponential backoff is
capped by `max_delay_ms`; waits are cancellable and share the original deadline.

HTTP 408, 429, 500, 502, 503 and 504, plus DNS/connection/transport failures,
are retryable. TLS, protocol and byte-limit failures are not. A timeout does not
renew the budget. Every attempt rechecks scope, robots and pacing. At most
`hops + 1 + max_retries` transport attempts occur when redirects are enabled.

A single decimal-seconds Retry-After can raise the wait. A delay beyond the cap
or remaining deadline preserves the HTTP response rather than retrying early.
Duplicate, malformed and HTTP-date Retry-After values also preserve it; HTTP-date
parsing is unsupported. Backoff is per fetch, not an origin-wide cooldown.
Exhaustion returns the last response or transport error. Handler calls, discovered
requests and sink writes are never replayed. Robots preparation is a separate
operation and is not retried by this policy.

## Response types

`FetchResponse { status: Nat, headers: [client.Header], body: Bytes,
requested_url: urls.Url, final_url: urls.Url, redirects: [RedirectHop], retries: Nat }`
retains complete bounded bytes, original/final URLs, ordered redirect history
and the count of additional attempts. Decode `body` explicitly before parsing.

`RedirectHop { from: urls.Url, to: urls.Url, status: Nat, location: Str }` retains
both resolved addresses and the original Location field. `FetchOutcome` variants
are `Fetched(FetchResponse)`, `Skipped(urls.Url)` and `OutOfScope(urls.Url)`.
HTTP header and diagnostic types belong to the [HTTP client](http-client.md).

## sites.load

```panack
async load(base: urls.Url, policy: Policy): Result[Site,Str]
```

**Parameters:** `base` identifies an origin; its path is not a scope restriction.
`policy` supplies a product token, minimum request interval and preparation timeout.
**Returns:** an immutable `Site` containing prepared robots rules for that origin.
Prepare once per origin and reuse it. Policies expire after 24 hours, with no
automatic refresh or stale fallback.
**Errors:** invalid policy, network/parse/limit failure, deadline or unsuccessful
robots response except 404/410, which permit access. Up to five robots redirects
are followed, including across authorities, while retaining the original origin's
rules. Preparation timeout includes requests, parsing and spacing. It also waits
the interval before returning so the first page cannot immediately follow robots.

```panack
site <- await crawl.sites.load(base, crawl.sites.Policy("Panackelty",100,10000))
```

## sites.permit

```panack
async permit(site: Site, url: urls.Url, deadline: Instant): Result[Bool,Str]
```

**Parameters:** a prepared `site`, a URL of that same origin and an absolute
monotonic `deadline`. Usually `fetch_outcome` calls this for you.
**Returns:** false for robots denial without reserving a request start; true after
permission and pacing admission. This does not perform the HTTP request.
**Errors:** wrong origin, expired policy, deadline, matching limits, unavailable
run pacing gate or clock/timer failures. Waiting consumes the deadline.

```panack
allowed <- await crawl.sites.permit(site, target, deadline)
```

Workers in a run share one gate per origin; starts are spaced by `interval_ms`.
Conflicting intervals for one origin are errors, and at most 64 origins can be
paced per run. The gate closes on stop and before finalisation. This spaces local
transport admission, not remote receipt times. Separate runs, robots preparation
and custom HTTP calls do not share this gate.

## sites.origin

```panack
pure origin(site: Site): Str
```

**Parameter:** prepared site. **Returns:** canonical scheme/host/port origin.
**Errors:** none. Example: `address = crawl.sites.origin(site)`.

## sites.agent

```panack
pure agent(site: Site): Str
```

**Parameter:** prepared site. **Returns:** product token sent as User-Agent for
robots and managed page requests. **Errors:** none.
Example: `agent = crawl.sites.agent(site)`.

## sites.identity

```panack
pure identity(site: Site): Str
```

**Parameter:** prepared site. **Returns:** identity used for request policy
deduplication, incorporating origin, agent, interval and rules digest.
Treat it as an opaque key, not a serialisation to edit. **Errors:** none.
Example: `key = crawl.sites.identity(site)`.

## Site and Policy

`Site` is opaque and produced by `sites.load`.
`Policy { agent: Str, interval_ms: Nat, timeout_ms: Nat }` has no defaults.
Agent is 1–128 ASCII bytes containing letters, hyphen or underscore.
Interval is 0–60,000 ms; timeout is 1–60,000 ms. The interval is explicit policy:
robots `Crawl-delay` is not interpreted. Snapshotting a Site/Scope charges its
actual retained data to the ordinary worker budgets.

## scopes.unmanaged

```panack
pure unmanaged(origins: [urls.Url]): Result[Scope,Str]
```

**Parameter:** 1–64 URLs with distinct canonical origins.
**Returns:** an origin allowlist without robots or pacing management.
Paths, queries and fragments do not narrow permission.
**Errors:** empty/oversized list or duplicate canonical origins.

```panack
scope <- crawl.scopes.unmanaged([base])
```

## scopes.managed

```panack
pure managed(policies: [sites.Site]): Result[Scope,Str]
```

**Parameter:** 1–64 prepared site policies, one per distinct origin.
**Returns:** an allowlist with destination-specific robots, agent and pacing
rules. There is no fallback to unmanaged access.
**Errors:** empty/oversized list or duplicate origins.

```panack
scope <- crawl.scopes.managed([site])
```

## scopes.single

```panack
pure single(site: sites.Site): Scope
```

**Parameter:** one prepared site. **Returns:** its one-origin managed scope.
**Errors:** none. Example: `scope = crawl.scopes.single(site)`.

## scopes.contains

```panack
pure contains(scope: Scope, url: urls.Url): Bool
```

**Parameters:** an allowlist and target URL. **Returns:** whether canonical
scheme/host/port is listed. No implicit subdomains, wildcards, port changes or
HTTP-to-HTTPS permission. **Errors:** none.
Example: `included = crawl.scopes.contains(scope, target)`.

## scopes.site

```panack
pure site(scope: Scope, url: urls.Url): Option[sites.Site]
```

**Parameters:** an allowlist and target URL. **Returns:** its managed site,
or `None` for an excluded origin or an unmanaged scope. Use `contains` to
distinguish those cases. **Errors:** none.
Example: `prepared = crawl.scopes.site(scope, target)`.

## scopes.identity

```panack
pure identity(scope: Scope): Str
```

**Parameter:** opaque scope. **Returns:** a bounded canonical configuration
identity. Equivalent origin orderings have the same identity; different policies
remain different. This is not a resumable crawl or an authentication token.
**Errors:** none. Example: `key = crawl.scopes.identity(scope)`.

## robots.valid_agent

```panack
pure valid_agent(value: Str): Bool
```

**Parameter:** candidate product token. **Returns:** whether it meets the
1–128-byte ASCII letters/hyphen/underscore rule. **Errors:** none.
Example: `valid = crawl.robots.valid_agent("Panackelty")`.

## robots.parse

```panack
pure parse(source: Bytes, agent: Str): Result[Rules,Str]
```

**Parameters:** robots UTF-8 bytes and a valid product token.
**Returns:** opaque rules, without network effects. Exact matching agent groups
are merged; wildcard groups are the fallback. Allow/Disallow, comments, `*`,
terminal `$` and normalised UTF-8/percent paths are supported. Unknown records,
including Crawl-delay and Sitemap, are ignored.
Malformed or undecodable records and invalid rule patterns are ignored; this is
a permissive record parser, not strict UTF-8 validation of the whole file.
**Errors:** invalid agent or limits: 512 KiB input, 4,096 retained rules,
8,192-byte relevant fields. Limit refusal does not silently become permission.

```panack
rules <- crawl.robots.parse("User-agent: *\nDisallow: /private\n".encode_utf8(), "Panackelty")
```

## robots.decide

```panack
pure decide(rules: Rules, path: Str): Result[Decision,Str]
```

**Parameters:** parsed rules and a request path (including query when present),
not a whole URL. **Returns:** `Decision { allowed: Bool, matched: Bool }` from
longest normalised-octet matching; Allow wins equal specificity. No matching
rule permits access with `matched=false`.
The exact path `/robots.txt` is permitted without matching, with `matched=false`.
**Errors:** malformed/oversized path or matching work exhaustion. Paths are
bounded to 8,192 bytes and matching to 8,388,608 steps. **Example:**

```panack
decision <- crawl.robots.decide(rules, "/private/report")
```

`Rules` is opaque immutable data suitable for ordinary bounded snapshots.
`Decision` distinguishes default permission from permission granted by a match.

## Re-exported HTTP helpers

`crawl.urls`, `crawl.sites.urls`, `crawl.scopes.urls` and `frontier.urls` expose
the same `http/url` API. See [URL reference](http-url.md) for its six functions
and opaque `Url`. `crawl.client` and `crawl.sites.client` expose the existing
[diagnostic HTTP client](http-client.md). These aliases do not apply crawler
scope/robots policy to direct HTTP calls. `crawl.sites.robots` and
`crawl.scopes.sites` alias the policy modules documented above.
