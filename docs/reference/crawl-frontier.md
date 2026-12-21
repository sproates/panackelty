# Pure crawl frontier

```panack
import crawl/frontier as frontier
```

This is a pure same-origin FIFO queue for one fixed route/context. It does no
fetching, parsing or scheduling. Use [typed routes](crawl.md#route) when different
page types need different handlers or processing keys. The complete
[crawl_site example](../../examples/html/crawl_site/README.md) combines this
frontier with rolling scheduling.

All functions are pure value transformations. Always retain the returned frontier;
reusing an older snapshot can replay work. The caller supplies correct child depth
and chooses how redirects and HTML `<base>` affect link resolution.

## create

```panack
pure create(seed: Str, limits: Limits): Result[Frontier,Str]
```

**Parameters:** an absolute supported HTTP(S) seed and explicit bounds.
**Returns:** a frontier with the seed admitted at depth zero, scoped to its
normalised scheme/host/port.
**Errors:** invalid URL/limits or insufficient byte capacity for the seed.

```panack
queue <- frontier.create("https://example.org/", frontier.Limits(128,1048576,8))
```

## admit

```panack
pure admit(frontier: Frontier, base: urls.Url, reference: Str, depth: Nat): Admission
```

**Parameters:** current frontier, fetched page's URL, discovered reference and
caller-computed child depth.
**Returns:** `Admission { frontier: Frontier, outcome: Outcome }`; always retain
`frontier` even on refusal. Fragment-free fetch address is the duplicate key,
remembered after dispatch. Original references and fragments remain on requests.
**Errors:** expressed by `Outcome`, not `Result`. Capacity exhaustion closes
admission and prevents dispatch; other refusals preserve the existing frontier.

```panack
admission = frontier.admit(queue, page.url, href, page.depth + 1)
queue = admission.frontier
```

## take

```panack
pure take(frontier: Frontier): Option[Dispatch]
```

**Parameter:** current frontier.
**Returns:** `Some(Dispatch { frontier: Frontier, request: Request })` for the
next FIFO request, or `None` when drained or closed. Keep the advanced frontier.
Queued records remain retained and charged after dispatch. **Errors:** none.

```panack
Some(dispatch) <- frontier.take(queue) {
  queue = dispatch.frontier
  request = dispatch.request
}
```

## close

```panack
pure close(frontier: Frontier): Frontier
```

**Parameter:** current frontier. **Returns:** a closed value with queue and
accounting preserved. Further admission and dispatch are refused.
**Errors:** none. Example: `queue = frontier.close(queue)`.

## pending

```panack
pure pending(frontier: Frontier): Nat
```

**Parameter:** current frontier. **Returns:** admitted requests not yet dispatched,
including retained pending work on a closed frontier. **Errors:** none.
Example: `remaining = frontier.pending(queue)`.

## admitted

```panack
pure admitted(frontier: Frontier): Nat
```

**Parameter:** current frontier. **Returns:** total admitted requests including
the seed and dispatched work; not a successful-fetch count. **Errors:** none.
Example: `total = frontier.admitted(queue)`.

## retained_bytes

```panack
pure retained_bytes(frontier: Frontier): Nat
```

**Parameter:** current frontier. **Returns:** logical retained text charge: scope,
rendered URLs, original references and duplicate keys. This is not total VM heap
usage. **Errors:** none. Example: `size = frontier.retained_bytes(queue)`.

## closed

```panack
pure closed(frontier: Frontier): Bool
```

**Parameter:** current frontier. **Returns:** whether closure prevents admission
and dispatch. A drained open frontier is different from a closed frontier.
**Errors:** none. Example: `stopped = frontier.closed(queue)`.

## Types and limits

`Limits { requests: Nat, bytes: Nat, depth: Nat }` has no defaults: requests
1–4,096; retained text bytes 1–16,777,216; depth 0–1,024. URL resolution has an
independent 8,192-byte input/output bound. Caller-retained old snapshots and
outcomes are outside a frontier's accounting.

`Request { url: urls.Url, original: Str, depth: Nat }` retains the resolved URL,
original reference and supplied depth. `Frontier` is opaque.
`Dispatch { frontier: Frontier, request: Request }` combines the advanced value
and selected request. `Admission { frontier: Frontier, outcome: Outcome }` uses:

| Outcome | Meaning |
| --- | --- |
| `Admitted(Request)` | New request added |
| `Duplicate(urls.Url)` | Fetch address already admitted; not proof of success |
| `OutOfScope(urls.Url)` | Different canonical origin |
| `DepthLimit(urls.Url)` | Supplied depth exceeds configured maximum |
| `Invalid(Str)` | Reference resolution failed |
| `CapacityLimit()` | Request/text capacity exhausted; frontier now closed |
| `Closed()` | Already closed |

`frontier.urls` re-exports [http/url](http-url.md). Admission scope does not
constrain arbitrary HTTP requests a handler might make. Neither a drained queue
nor successful schedule proves full website coverage.
