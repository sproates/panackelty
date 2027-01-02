# Catalogue collector

Collect a small catalogue into exact, validated product records. This application
uses the public HTML and crawler packages: category and product handlers run
concurrently, while a serial sink preserves category identity and collects results.

From the repository root:

```sh
bin/panack run --project examples/html/catalogue_collector/panack.json books http://localhost:8080/books --unit GBP --category gifts http://localhost:8080/gifts --json
```

Listing pages use `a.product[href]` and `a.next[href]`. Each product page must have
exactly one `h1` and `.price`. This is an explicit page contract to adapt for your
site, not a universal shop adapter. All seeds share one origin. The same product
in two categories produces two records; repeated links and fragments within a
category are deduplicated. Pagination cycles terminate.

Prices accept 1–9 unsigned integer digits and optionally 1–6 fractional digits.
Surrounding ASCII whitespace and leading zeroes are accepted; currency symbols,
exponents, grouping separators and signs are rejected. The required unit is your
label for all prices. Values use exact arithmetic and are emitted without rounding.
Names retain internal whitespace and decoded entities, including quoted/newline
content, with a 512-byte UTF-8 limit.

Default stdout is CSV with `category,url,final_url,name,unit,price` columns;
stderr carries a version-1 JSON summary and findings. `--json` emits one complete
report on stdout, including products and findings, and leaves stderr empty.
Products sort by category and requested URL regardless of completion order.
The requested and final URLs are both retained; redirect aliases are not merged.
CSV is raw export, not spreadsheet-formula sanitisation.

`--concurrency 1` selects serial execution; the default is four, and 1–4 is
supported. There are at most eight categories, 128 processing requests including
listings, 256 links per listing, 64 KiB response bodies and 1024 findings. Robots
rules, same-origin scope and 100 ms per-site admission pacing apply. Redirects
are bounded to five; there are no automatic retries. Fetches have five-second
and the schedule has 60-second deadlines. Reports are bounded to 2 MiB.

Exit 0 means complete with no findings; 1 means complete with findings; 2 means
invalid arguments; 3 means incomplete collection or preparation failure; 4 means
report/output failure. Invalid records are omitted and identified. Fetch/HTTP/
parse/limit failures retain other valid records but mark the report incomplete.
Policy exclusions are reported as findings. A report is prepared before any
output is written; a later console failure can still leave partial output.

## Install the named command

The repository manifest refers to canonical sibling packages. Prepare a contained
distribution before installation, using an existing output parent and unused name:

```sh
bin/panack run examples/html/prepare_application.panack "$PWD" /tmp catalogue-distribution catalogue_collector
bin/panack deps lock --project /tmp/catalogue-distribution/panack.json
bin/panack install --path /tmp/catalogue-distribution --offline
panack catalogue-collect books http://localhost:8080/books --unit GBP --json
```

The prepared project contains its public dependencies. It can be packed with
`panack pack` from that directory and installed independently of this checkout.
Preparation is create-only and discards its own stage on failure.

See the [worked guide](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/docs/guides/CATALOGUE_COLLECTION.md) for the
contracts, module tour and teaching units. `sh tests/catalogue_collector.sh` runs
focused local-fixture acceptance, including actual overlap and installed relocation.

A known pacing observation from the 128-request fixture is recorded as GAP-009:
under sustained same-origin concurrency, an earlier waiter can expire while later
requests obtain admission. Such results remain explicitly incomplete. Serial mode
avoids competing pacing waiters; it does not change fetch deadlines. This batch
does not claim a crawler fairness fix.

## Get the complete source workspace

The [source workspace ZIP](https://github.com/sproates/panackelty/archive/d2c2eb809434371eb8d28162c98902c92806191b.zip)
contains the examples, task files, sample data, public packages and full guides
used by these links. Extract it into a directory you own and work from its root.
Installing this application only installs its named command and selected files;
it does not create that authoring workspace. In particular, the ledger task
workflow and worker-batch inputs belong to the full workspace.

This snapshot is development source, not a native toolchain download. For the
post-alpha.20 examples, follow its [contributor setup](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/CONTRIBUTING.md)
and use the compiler, VM and library from that same snapshot. The current
manifest spelling of alpha.20 does not establish compatibility with the published
alpha.20 toolchain. Release-specific downloads and pins will be selected separately.
