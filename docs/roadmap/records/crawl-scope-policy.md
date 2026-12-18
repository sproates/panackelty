# Explicit crawl origin scope

RM#191 / GI#789, 18 December 2026. This batch adds bounded origin allowlists to
routed submission and page fetching. Delivery takes effect on validated
integration into `next`.

## Public API

`crawl.scopes.Scope` is opaque. Constructors accept 1–64 distinct canonical
origins, defined by HTTP/HTTPS scheme, host and port:

- `scopes.unmanaged([url, ...])` restricts destinations without enabling robots
  or pacing. Paths, queries and fragments in these URLs do not narrow the scope.
- `scopes.managed([site, ...])` restricts destinations and requires a prepared
  robots/pacing policy for every origin. Missing origins never fall back to
  unmanaged requests.
- `scopes.single(site)` is the one-site convenience and has the same identity as
  `managed([site])`.
- `scopes.contains(scope, url)` checks the exact origin, allowing an application
  to count or discard excluded discoveries before submission.

Duplicate origins, including equivalent spelling/default ports, are errors.
Canonical ordering makes identity independent of input order. A SHA-256
fingerprint of the length-delimited canonical configuration keeps registry
identity bounded while including each prepared site's policy identity. Scope
payloads still consume ordinary context byte/node/work budgets; a short identity
does not bypass snapshot accounting.

The fifth `FetchPolicy` field is now `scope: Option[scopes.Scope]`, replacing its
single-site field. Existing unmanaged callers keep `None()`. They have no initial
origin restriction and no robots/pacing policy; redirect behaviour remains
explicit. Managed callers use `Some(scopes.single(site))` or construct a scope
covering all intended origins.

```panack
shop <- await crawl.sites.load(shop_url, crawl.sites.Policy("Panackelty", 100, 10000))
products <- await crawl.sites.load(product_url, crawl.sites.Policy("Panackelty", 200, 10000))
scope <- crawl.scopes.managed([shop, products])
policy = crawl.FetchPolicy(5000, 8192, 65536,
  crawl.RedirectPolicy.InScope(8), Some(scope),
  crawl.RetryPolicy.Transient(2, 100, 1000))
```

## Admission and fetching

`submit` resolves the URL and checks scope before native admission. An excluded
submission returns an error without consuming a request ID, deduplication key or
pending-context budget. Expected excluded discoveries can be filtered with
`contains`; the catalogue example counts them as skips. Changing the discovery
base does not broaden the fixed scope.

`fetch_outcome` checks initial and redirected destinations before opening HTTP
and returns `OutOfScope(url)` for exclusion. This is separate from robots
`Skipped(url)` and `Fetched(response)`. The response-only `fetch` convenience
converts either exclusion into an error. These are source-level helper contracts;
custom HTTP calls remain outside them.

`RedirectPolicy.InScope(hops)` follows 1–16 hops and requires an explicit scope.
`SameOrigin(hops)` remains stricter, even if the scope lists other origins.
`Refuse()` still returns redirects without following them. Scheme changes,
subdomains, aliases and different ports require their own allowlist entries;
there is no inferred same-site, wildcard or registrable-domain permission.
Explicitly listing both HTTP and HTTPS permits transitions in either direction
with `InScope`.

Every permitted attempt selects the destination's prepared site, including its
User-Agent, robots rules, expiry and pacing interval. Retries repeat that check;
redirects preserve the original deadline, retry allowance, cycle ledger and hop
limit. Origins and redirect modes participate in processing identity. Original
and final URLs remain independently admissible.

Scope covers page fetching and routed admission. Robots preparation retains its
separate documented control-request policy, including bounded cross-authority
redirects, and takes place before constructing a managed scope. The pure
`crawl/frontier` convenience remains same-origin; broader scopes use typed routes.
Path filters, wildcard domains, automatic site preparation and mixed managed/
unmanaged entries are not part of this batch.

## Complete example and acceptance

The catalogue example accepts `URL [ALLOWED_ORIGIN ...]`, up to 64 origins in
total. It validates the whole allowlist before fetching robots, prepares each
site once, follows redirects within scope and counts excluded product discoveries
without aborting. Each excluded discovery is counted, including repeated links;
deduplication applies to admitted work.

The complete focused crawl gate passed in source and verified saved bytecode.
It covers canonical identity and limits, initial/admission/redirect exclusion
without target requests, destination robots and identification, retry/pacing
composition, cross-origin cycles, retained SameOrigin restrictions, unmanaged
fetching, scope/redirect processing identity and the existing native verifier,
ownership, cancellation and descriptor checks. Complete catalogue runs cover
ordinary and redirected listings, included secondary origins and excluded
secondary origins, with exact products, duplicates, admissions and skip counts.
Negative compiler cases still reject invalid sink and context signatures.
Documentation, fixture inventory and all four coverage-manifest checks passed.
No blanket full local suite was run.

Independent review found that concatenated scope identities could exceed the
native 8,192-byte component limit even with ample aggregate key budget. Canonical
SHA-256 fingerprints fix this without relaxing native limits. A 64-origin
allowlist whose raw identity exceeded that ceiling now submits and dispatches
under an 8 KiB key budget, retaining snapshot accounting. Review also requested
explicit catalogue exclusion coverage; both source and saved modes now assert
Tea only and `products=1 duplicates=0 admitted=2 pending=0 skipped=2`.
Both findings were corrected and re-reviewed, with none outstanding. The primary
author reviewed the complete diff and ran the final focused gate after those
changes. An earlier development run was stopped to correct a fixture path typo;
it is not counted as completed acceptance.

The native idle control recorded 0.532 seconds elapsed and 0.011 seconds CPU.
This confirms the retained lifecycle control, not comparative crawler performance.

The membership lookup is bounded by 64 entries and the identity is computed once
at construction. Sorting is bounded by the same origin limit. No runtime,
compiler, bootstrap or bytecode changes are required. Existing context and key
budgets remain enforced. Broader performance/comparative application acceptance
remains outstanding.

Direct route captures, broader parser conformance, the known large-foster budget
issue and practical/comparative acceptance remain ahead. This is development
functionality; release allocation and website reference publication are unchanged.
