# Crawl fetch and policy reference

These alpha.17 APIs are reached through `crawl/run`.
They do not add exported package modules called `crawl/site` or `crawl/scope`.
Use [execution and routes](crawl.md) for scheduling and the
[crawler playbook](../guides/CRAWL_PLAYBOOK.md) for a complete programme.

```panack
import crawl/run as crawl
```

## fetch

```panack
async fetch[C](request: Request[C]): Result[FetchResponse,Str]
```

**Parameters:** `request` is the route's resolved request/context/GET policy.

**Returns:** the bounded final HTTP response, including non-2xx statuses. Check
`status` according to application needs. This convenience requires a response.

**Errors:** robots/scope exclusions become diagnostic errors, as do invalid policy,
transport, deadline, redirect, pacing and response-limit failures. No partial
response or partial redirect history is returned on error.

```panack
response <- await crawl.fetch(request)
if response.status != 200 { return Error("Expected HTTP 200") }
```

## fetch_outcome

```panack
async fetch_outcome[C](request: Request[C]): Result[FetchOutcome,Str]
```

**Parameters:** `request` has the same meaning as for `fetch`.

**Returns:** `Fetched(FetchResponse)`, `Skipped(urls.Url)` for robots denial, or
`OutOfScope(urls.Url)` for an excluded initial/redirected destination. A skip makes
no request to that destination. A policy outcome is distinct from a failed request.

**Errors:** invalid policy, transport, deadline, redirect and limit failures.

```panack
outcome <- await crawl.fetch_outcome(request)
```

The fragments on this page assume an async function returning `Result[...,Str]`.
The complete playbook shows how response bytes become HTML and emitted records.

## Fetch values

| Type | Fields/variants |
| --- | --- |
| `Request[C]` | `url: urls.Url`, `original: Str`, `context: C`, `policy: FetchPolicy` |
| `FetchPolicy` | `timeout_ms: Nat`, `header_bytes: Nat`, `body_bytes: Nat`, `redirects: RedirectPolicy`, `scope: Option[scopes.Scope]`, `retries: RetryPolicy` |
| `FetchResponse` | `status: Nat`, `headers: [client.Header]`, `body: Bytes`, `requested_url: urls.Url`, `final_url: urls.Url`, `redirects: [RedirectHop]`, `retries: Nat` |
| `RedirectHop` | `from: urls.Url`, `to: urls.Url`, `status: Nat`, `location: Str` (original Location field) |
| `FetchOutcome` | `Fetched(FetchResponse)`, `Skipped(urls.Url)`, `OutOfScope(urls.Url)` |

There are no implicit `FetchPolicy` defaults. Allowed limits are timeout
1–60,000 ms, headers 1–65,536 bytes and body 1–1,048,576 bytes. Header/body limits
apply to each response, including intermediate responses. The HTTP client's raw
16 MiB response ceiling also remains in force. Bodies from followed redirects
are discarded; the bounded hop history is retained. Decode `body` explicitly;
HTTP fetching does not infer a legacy character encoding or parse HTML.

Resolve discovered links against `final_url`, retaining `original` as provenance.
The original request and final URL are not permanently aliased for deduplication.
HTML `<base>` is an explicit application policy. Custom headers/sessions and
response sharing are outside this API.

## RedirectPolicy

| Variant | Behaviour |
| --- | --- |
| `Refuse` | Return the original response, including 3xx, without following |
| `SameOrigin(Nat)` | Follow at most 1–16 hops retaining the original scheme/host/port |
| `InScope(Nat)` | Follow at most 1–16 hops within an explicit origin scope |

Only 301, 302, 303, 307 and 308 are followed. Every request stays a GET. Exactly
one valid Location is required per followed response. Relative references resolve
against the current response URL. Credentials, unsupported schemes, malformed
URLs, cycles and hop exhaustion fail before another request. A fragment-only
redirect is a cycle. HTTP-to-HTTPS is cross-origin.

All requests, response processing, robots/pacing waits and retry backoff share
one monotonic fetch deadline. There are at most `hops + 1 + max_retries` attempts.
Cancellation uses the worker-owned HTTP lifecycle; there is no implicit retry
of handler execution or item delivery.

## RetryPolicy

| Variant | Behaviour |
| --- | --- |
| `Never` | No retry |
| `Transient(max_retries, initial_delay_ms, max_delay_ms)` | 1–8 additional attempts; ordered delays in 1–60,000 ms |

HTTP 408, 429, 500, 502, 503 and 504, plus DNS/connection/transport failures, can
be retried. TLS, protocol and byte-limit failures are not retryable. Every attempt
checks scope, robots and pacing. Timeouts do not renew the remaining fetch budget.
All fields participate in processing identity.

Backoff doubles up to the cap. One decimal-seconds `Retry-After` can raise the
wait; a wait beyond the cap or remaining deadline preserves the response rather
than retrying early. Duplicate, malformed or HTTP-date values also preserve it.
Backoff is per fetch, not an origin-wide cooldown. Exhaustion returns the last
HTTP response or transport error. `FetchResponse.retries` counts additional
attempts separately from redirect hops. Robots skips are never retried.

## sites.load

```panack
async load(base: urls.Url, policy: Policy): Result[Site,Str]
```

Call as `crawl.sites.load`.

**Parameters**

- `base`: a URL whose normalised origin owns the robots/pacing policy.
- `policy`: `Policy { agent: Str, interval_ms: Nat, timeout_ms: Nat }`. Agent is a
  1–128-byte product token containing ASCII letters, `-` or `_`; interval is
  0–60,000 ms and preparation timeout is 1–60,000 ms.

**Returns:** an opaque immutable `Site`, prepared once for the origin. The token
is sent as User-Agent for robots and managed page requests. Policies expire after
24 hours; there is no automatic refresh or stale fallback.

**Errors:** invalid policy, clock/transport failure, invalid robots response/rules,
redirect/deadline/size exhaustion. 404/410 robots responses permit access;
other unsuccessful statuses fail preparation. Robots retrieval follows at most
five redirects, including across authorities, retaining the initial origin's rules.
Its timeout covers requests, parsing and preparation spacing.

```panack
site <- await crawl.sites.load(base, crawl.sites.Policy("Panackelty", 100, 10000))
scope = crawl.scopes.single(site)
```

Preparation is explicit, before the run; its HTTP control requests are distinct
from page admission and do not share the run's pacing gate.

## sites.permit

```panack
async permit(site: Site, url: urls.Url, deadline: Instant): Result[Bool,Str]
```

**Parameters:** `site` is the prepared policy; `url` must belong to that origin;
`deadline` is an absolute monotonic deadline from `stdlib/time/async`.

**Returns:** `false` for robots denial, or `true` after acquiring a paced transport
start within an active crawl run. Denials consume no start slot. `fetch_outcome`
already calls this; ordinary applications should not call it twice per request.

**Errors:** wrong origin, expired policy/deadline, robots budget failure, missing
run pacing capability, conflicting interval or timer/runtime failure.

Illustrative custom-fetch step: `allowed <- await crawl.sites.permit(site, url, deadline)`.
The call does not itself send a page request. Run-local pacing has at most 64
origins, spaces transport admission rather than remote receipt, and closes before
finalisation. Separate runs and arbitrary HTTP calls do not share the gate.

## sites.origin

```panack
pure origin(site: Site): Str
```

**Parameters:** prepared `site`. **Returns:** its normalised scheme/host/port origin.
**Errors:** none. Example: `origin = crawl.sites.origin(site)`.

## sites.agent

```panack
pure agent(site: Site): Str
```

**Parameters:** prepared `site`. **Returns:** its configured product token.
**Errors:** none. Example: `agent = crawl.sites.agent(site)`.

## sites.identity

```panack
pure identity(site: Site): Str
```

**Parameters:** prepared `site`. **Returns:** its policy identity, incorporating
origin, agent, interval and rules digest. Treat it as opaque identity data, not a
serialised policy or a stable display format. It does not extend policy expiry.
**Errors:** none. Example: `key = crawl.sites.identity(site)`.

## scopes.unmanaged

```panack
pure unmanaged(origins: [urls.Url]): Result[Scope, Str]
```

**Parameters:** `origins` contains 1–64 URLs with distinct normalised origins.
Paths, query and fragments do not restrict scope.

**Returns:** an opaque allowlist with no prepared robots/pacing policy. This is
explicit unmanaged access, not implicit permission to ignore managed rules.

**Errors:** empty/oversized list or duplicate origin.
Example: `scope <- crawl.scopes.unmanaged([base])`.

## scopes.managed

```panack
pure managed(policies: [sites.Site]): Result[Scope, Str]
```

**Parameters:** `policies` contains 1–64 prepared sites with distinct origins.

**Returns:** an allowlist where every destination has its own robots, User-Agent
and pacing policy. There is no unmanaged fallback.

**Errors:** empty/oversized list or duplicate origin.
Example: `scope <- crawl.scopes.managed([catalogue_site, products_site])`.

## scopes.single

```panack
pure single(site: sites.Site): Scope
```

**Parameters:** one prepared `site`. **Returns:** its one-origin managed scope.
**Errors:** none. Example: `scope = crawl.scopes.single(site)`.

## scopes.contains

```panack
pure contains(scope: Scope, url: urls.Url): Bool
```

**Parameters:** `scope` is the allowlist; `url` is a resolved destination.
**Returns:** whether its scheme/host/port appears in the allowlist. There are no
wildcards, implicit subdomains or implicit port/scheme changes.
**Errors:** none. Example: `allowed = crawl.scopes.contains(scope, target)`.

## scopes.site

```panack
pure site(scope: Scope, url: urls.Url): Option[sites.Site]
```

**Parameters:** `scope` and resolved `url`.
**Returns:** the destination's prepared managed policy, or `None` for excluded
or unmanaged origins. Use `contains` to distinguish those two cases.
**Errors:** none. Example: `prepared = crawl.scopes.site(scope, target)`.

## scopes.identity

```panack
pure identity(scope: Scope): Str
```

**Parameters:** `scope` is a prepared allowlist. **Returns:** a digest of its
canonical configuration; equivalent origin orderings have equal identity.
Treat it as opaque data. Scope payloads still consume snapshot budgets.
**Errors:** none. Example: `key = crawl.scopes.identity(scope)`.

Attach `Some(scope)` to `FetchPolicy`. `submit` rejects excluded discoveries
before admission, while `fetch_outcome` independently checks every destination.
`None()` means unrestricted initial destinations and unmanaged fetching.
`InScope` redirects require `Some`; `SameOrigin` retains its stronger restriction.
These helpers do not constrain custom handler HTTP calls.

## robots.valid_agent

```panack
pure valid_agent(value: Str): Bool
```

**Parameters:** proposed product-token `value`.
**Returns:** true for 1–128 UTF-8 bytes consisting only of ASCII letters, `-` and `_`.
**Errors:** none. Example: `valid = crawl.robots.valid_agent("Panackelty")`.

## robots.parse

```panack
pure parse(source: Bytes, agent: Str): Result[Rules,Str]
```

**Parameters:** `source` is robots.txt bytes; `agent` is a valid product token.

**Returns:** opaque `Rules` for merged exact agent groups, falling back to wildcard
groups where applicable. Unknown records are ignored, including Crawl-delay and
Sitemap. An empty rules file permits access.

Malformed/un-decodable recognised records, including invalid UTF-8 field values,
are ignored rather than making the whole file fail. Invalid or non-path rule
patterns are also ignored. Do not use this tolerant parser to validate a file.

**Errors:** invalid agent or resource bounds. Input is limited to
512 KiB, retained rules to 4,096 and relevant fields to 8,192 bytes. This helper
performs no network requests and does not implement an automatic robots cache.

```panack
rules <- crawl.robots.parse("User-agent: *\nDisallow: /private\n".encode_utf8(), "Panackelty")
```

## robots.decide

```panack
pure decide(rules: Rules, path: Str): Result[Decision,Str]
```

**Parameters:** `rules` is parsed policy; `path` is the request path/query, not a
complete URL. `fetch_outcome` supplies it from the destination's fetch address.

**Returns:** `Decision { allowed: Bool, matched: Bool }`. Matching supports
Allow/Disallow, longest normalised-octet match, `*`, terminal `$`, UTF-8 and percent
paths. Allow wins an equal-specificity tie. The exact path `/robots.txt` is always
allowed with `matched: false`. `matched` otherwise distinguishes a matching rule
from the default allowance.

**Errors:** path/normalisation/limit failures; a path is limited to 8,192 bytes
and matching to 8,388,608 steps. Exhaustion is an error, never implicit permission.

```panack
decision <- crawl.robots.decide(rules, "/private/report")
```

`Rules`, `Site` and `Scope` are opaque immutable values and use ordinary worker
snapshot limits. They are not invocation-owned registry handles.

## URL values

`crawl.urls` and `frontier.urls` re-export `http/url`; `crawl.client` and
`crawl.sites.client` re-export the [diagnostic HTTP client](http-client.md).
These aliases have the underlying module contracts, not extra crawl guarantees.
The URL helpers used by these examples are:

| Signature | Parameters, result and errors |
| --- | --- |
| `pure parse(value: Str): Result[Url,Str]` | Parse an absolute supported HTTP/HTTPS URL; invalid/oversized/credential-bearing input returns an error |
| `pure resolve(base: Url, value: Str): Result[Url,Str]` | Resolve a relative or absolute reference against `base`; invalid/oversized input returns an error |
| `pure origin(url: Url): Str` | Return normalised scheme/host/port; infallible |
| `pure fetch_address(url: Url): Str` | Render without the fragment for fetching/deduplication; infallible |
| `pure render(url: Url): Str` | Render including the retained fragment; infallible |
| `pure fragment(url: Url): Option[Str]` | Read the retained fragment without `#`, or `None` when absent; infallible |

For example: `base <- crawl.urls.parse("https://example.org/catalogue")`, then
`target <- crawl.urls.resolve(base, "../product/1#details")`. The request retains
the fragment but its fetch address does not send it. URL input/output is bounded
to 8,192 bytes. These helpers do not fetch, apply robots or enforce a crawl scope.

## client.get_identified

```panack
async get_identified(url: Str, limits: ClientLimits, agent: Str): Result[Response,HttpClientError]
```

This is the HTTP client helper exposed through `crawl.client` (also
`crawl.sites.client`). It is a direct HTTP operation, not a managed crawl fetch.

**Parameters**

- `url`: absolute supported HTTP/HTTPS address.
- `limits`: client timeout/header/body limits, as in the [HTTP client reference](http-client.md#clientlimits).
- `agent`: at most 256 printable ASCII bytes (32–126). An empty string omits
  the User-Agent header. This direct client accepts more than the managed site's
  stricter product-token grammar.

**Returns:** one bounded HTTP response, including non-2xx status codes.

**Errors:** invalid URL/limits/agent, transport/TLS/protocol/deadline/response-size
failures as `HttpClientError`. It does not add redirect, robots, scope, pacing or
retry policy. Normal crawl applications should use `fetch_outcome`, which composes
those policies explicitly.

Illustrative direct request:

```panack
response <- await crawl.client.get_identified(address,
  crawl.client.ClientLimits(3000, 8192, 65536), "Panackelty")
  or problem { return Error(problem.render()) }
```

The same aliases expose `get`, `get_with_limits`, `Header`, `Response`,
`HttpError`, `HttpClientError` (including its `render()` method) and `ClientLimits`
with their [existing HTTP contracts](http-client.md). No additional crawl-specific
wrappers or defaults are introduced for these re-exports.
