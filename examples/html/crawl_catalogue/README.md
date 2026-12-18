# Crawl a catalogue and its products

From the development checkout:

```sh
./bin/panack run --project examples/html/crawl_catalogue/panack.json http://localhost:8080/catalogue
```

The catalogue route extracts `a.product[href]` links. The product route extracts
`h1` and `.price` text from each linked page. Their context types are different;
both emit the shared `Event` type. A serial sink submits discoveries to the typed
product route and prints completed products. The scheduler replaces finished
pages while other HTTP requests remain active.

Repeated links to the same product, including different fragments, produce one
processing request per category. Another category would use a different explicit
context key and preserve its own processing intent. Duplicate admission does not
replace the first context or imply that processing succeeded.

The example prepares robots rules as `Panackelty`, spaces requests to each origin
by at least 100 ms at admission, follows only explicitly allowed origins and
up to eight redirects within that scope, and resolves product links against the final
response URL and retries transient GET failures up to twice, with 100–1,000 ms
backoff inside the original fetch deadline. It refuses non-200 final responses. Output
order is unspecified. Finalisation runs once; the console sink has no buffered
output to flush. Partial output remains written after failure, and the final
summary includes admitted requests and undispatched pending work.

Route handles stay with the orchestrator and sink. Workers receive snapshotted
request/context data and emit discovery messages; they do not capture or transport
route handles. The product handler captures a `ProductSelectors` configuration
record, snapshotted once when its route is registered. The catalogue handler
remains a named function.

`tests/crawl_batch.sh` runs this complete example through source and saved bytecode
against a local catalogue with two products and a repeated link. The same gate
checks route typing, processing identities, bounds and owned cancellation.

Robots-denied pages are counted as skips, independently of extracted products
and failures. A robots preparation failure stops the example before page fetching.

To include another origin, pass it after the starting URL:

```sh
./bin/panack run --project examples/html/crawl_catalogue/panack.json https://shop.example/catalogue https://products.example
```

The starting origin is included automatically. Each additional URL contributes
its exact scheme, host and port, not a path restriction. Up to 64 distinct origins
are supported; duplicate origins are rejected before robots preparation. Each
origin gets its own robots policy. Excluded discoveries are counted as skips
without aborting, including repeated excluded links. The fixture tests both a
cross-origin product catalogue and the same catalogue with that origin excluded.

## Pagination and CSV

Listing pages also follow `a.next[href]` links through the catalogue route. The
same per-category processing identity rejects pagination cycles and repeated
product discoveries. Relative links use the final response URL after redirects.
The 128-request registry limit bounds the whole crawl, including listing pages;
reaching a limit is a failure, not a silently truncated successful export.

```sh
./bin/panack run --project examples/html/crawl_catalogue/panack.json --csv http://localhost:8080/catalogue > products.csv
```

CSV mode writes a `category,name,price` header followed by quoted records. Quotes
are doubled, and embedded newlines remain inside quoted fields. The summary and
errors go to stderr, leaving stdout suitable for a CSV reader. Product order is
unspecified. A failed crawl exits nonzero; consumers must check that exit status
because already-written rows are retained. Text mode remains the default.
This is raw data export, not spreadsheet formula sanitisation.

`tests/crawl_acceptance.sh` checks a complete two-page local shop with four
products, malformed HTML, redirects, duplicates, robots exclusions and a transient
failure. It checks exact expected records, actual overlapping requests, multiline
CSV and failure outcomes in source and saved bytecode. A gated later failure\nchecks that a previously written row is retained. The optional
[external comparison](../../../tests/comparisons/README.md) exercises the same
product records with Beautiful Soup and Scrapy.
