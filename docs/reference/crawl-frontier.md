# Crawl frontier reference

This optional alpha.17 pure helper maintains a
same-origin FIFO queue and a fetch-address deduplication ledger. It performs no
HTTP requests. Use [typed routes](crawl.md) when processing identity needs distinct
handlers, contexts or policies. The [crawler playbook](../guides/CRAWL_PLAYBOOK.md)
explains when each approach fits.

```panack
import crawl/frontier as frontier
```

## create

```panack
pure create(seed: Str, limits: Limits): Result[Frontier, Str]
```

**Parameters**

- `seed`: supported absolute HTTP/HTTPS URL; it fixes the allowed origin.
- `limits`: total admitted requests, retained text bytes and maximum supplied depth.

**Returns:** an opaque frontier with the seed admitted at depth zero.

**Errors:** invalid URL/limits or a byte budget too small to retain the seed.

```panack
queue <- frontier.create("https://example.org/catalogue",
  frontier.Limits(128, 1048576, 8))
```

## admit

```panack
pure admit(frontier: Frontier, base: urls.Url, reference: Str, depth: Nat): Admission
```

**Parameters**

- `frontier`: current immutable queue value.
- `base`: fetched page's resolved URL, used for relative links.
- `reference`: discovered URL/reference; preserved alongside the resolved URL.
- `depth`: application-supplied traversal depth; normally parent depth plus one.

**Returns:** `Admission { frontier: Frontier, outcome: Outcome }`. Always retain
the returned frontier. Outcomes are listed below; there is no outer `Result`.
Duplicate identity is the fragment-free fetch address, retained after dispatch.

**Errors/refusals:** invalid URL, excluded origin or excessive depth leave the
frontier unchanged. Capacity exhaustion closes it. A closed frontier stays closed.

```panack
admission = frontier.admit(queue, page_url, href, depth + 1)
queue = admission.frontier
```

The example assumes `queue` is mutable. Equality of origin means normalised
scheme, host and port; subdomains and HTTP-to-HTTPS changes are not implicit matches.
The helper does not process HTML `<base>` or constrain arbitrary handler HTTP calls.

## take

```panack
pure take(frontier: Frontier): Option[Dispatch]
```

**Parameters:** `frontier` is the current queue.

**Returns:** `Some(Dispatch { frontier, request })` for the next FIFO request and
advanced queue; `None` if closed or empty. Retain the returned queue. Previously
admitted records/keys remain retained and charged after dispatch.

**Errors:** none.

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

**Parameters:** `frontier` is the queue to stop.

**Returns:** a closed value, preserving queued records/counters. Further admission
and dispatch are refused; pending can remain nonzero. Existing snapshots are not
revoked, and this operation does not cancel already running workers.

**Errors:** none. Example: `queue = frontier.close(queue)`.

## pending

```panack
pure pending(frontier: Frontier): Nat
```

**Parameters:** `frontier` is the queue to inspect.
**Returns:** admitted requests not yet dispatched, including work blocked by closure.
**Errors:** none. Example: `left = frontier.pending(queue)`.

## admitted

```panack
pure admitted(frontier: Frontier): Nat
```

**Parameters:** `frontier` is the queue to inspect.
**Returns:** total retained admitted requests, including dispatched ones.
**Errors:** none. Example: `total = frontier.admitted(queue)`.

## retained_bytes

```panack
pure retained_bytes(frontier: Frontier): Nat
```

**Parameters:** `frontier` is the queue to inspect.
**Returns:** charged retained text bytes: origin string, rendered URLs, original
references and fetch keys. This is not total VM memory or caller-held snapshots.
**Errors:** none. Example: `bytes = frontier.retained_bytes(queue)`.

## closed

```panack
pure closed(frontier: Frontier): Bool
```

**Parameters:** `frontier` is the queue to inspect.
**Returns:** whether explicit closure or capacity exhaustion prevents admission
and dispatch. Empty and closed are different states.
**Errors:** none. Example: `stopped = frontier.closed(queue)`.

## Public types and bounds

| Type | Fields or variants |
| --- | --- |
| `Limits` | `requests: Nat` (1–4,096), `bytes: Nat` (1–16,777,216 retained text bytes), `depth: Nat` (0–1,024) |
| `Request` | `url: urls.Url` (resolved, including fragment), `original: Str` (discovered reference), `depth: Nat` |
| `Admission` | `frontier: Frontier` (next value), `outcome: Outcome` |
| `Dispatch` | `frontier: Frontier` (advanced value), `request: Request` |
| `Frontier` | Opaque immutable queue and ledger; no public field construction |

| `Outcome` variant | Meaning |
| --- | --- |
| `Admitted(Request)` | New request added |
| `Duplicate(urls.Url)` | Fragment-free fetch address already admitted |
| `OutOfScope(urls.Url)` | Normalised origin differs from the seed |
| `DepthLimit(urls.Url)` | Supplied depth exceeds the configured maximum |
| `Invalid(Str)` | URL resolution failed |
| `CapacityLimit` | Request/text limit exhausted; returned frontier is closed |
| `Closed` | Input frontier was already closed |

The re-exported `urls` namespace is the same [HTTP URL helper](crawl-policies.md#url-values)
used by the crawler. URL resolution has its own 8,192-byte input/output bound.
Queue count bounds collection entries; retained text accounting does not cover
caller-held older frontier snapshots or outcome values. Because this is a pure
value transformation, callers can replay an old snapshot or supply a misleading
depth. It is not a linear capability or a whole-site coverage guarantee.
