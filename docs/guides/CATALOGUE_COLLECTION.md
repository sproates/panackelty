# Collect a catalogue into usable records

The [catalogue collector](../../examples/html/catalogue_collector/README.md) turns
category and product pages into a deterministic data export. It builds on the
smaller `crawl_catalogue` and `extract_products` examples, adding a complete
command contract, exact price validation, category identity, structured findings
and installation. The site auditor asks whether pages are healthy; this application
asks which valid domain records can be extracted from them.

## Run and interpret it

From the repository root, against a catalogue you are authorised to collect:

```sh
bin/panack run --project examples/html/catalogue_collector/panack.json books http://localhost:8080/books --unit GBP --category gifts http://localhost:8080/gifts --json
```

The server must implement the documented page contract: category links are
`a.product[href]`, pagination links are `a.next[href]`, and products contain one
`h1` and one `.price`. Selectors are deliberately explicit. Adapt the extraction
module when integrating another site instead of assuming every shop shares them.

The required `--unit GBP` states how to interpret prices. A price such as `12.50`
is an exact value; `£12.50` is rejected because this application does not infer
currency or parse locale-specific display formats. Surrounding ASCII whitespace
is removed. `00012.500000` becomes `12.5`, without rounding. The accepted range of
spelling is 1–9 integer digits and, optionally, 1–6 fractional digits.

In JSON mode the report contains `version`, `unit`, `complete`, `product_count`,
`admitted`, `pending`, `duplicates`, `issues`, `scheduler_errors` and `products`.
Each product has `category`, requested `url`, `final_url`, `name` and numeric
`price`. Each finding has `category`, `url`, `code`, bounded `detail` and
`incomplete`. The [full contract](../roadmap/records/idiomatic-a2-catalogue.md)
defines the limits and exit statuses.

Without `--json`, stdout is CSV and stderr is the JSON summary. A row might be:

```csv
category,url,final_url,name,unit,price
"books","http://localhost:8080/p/1","http://localhost:8080/p/1","A book","GBP","12.5"
```

Quotes are doubled, embedded newlines remain inside quoted fields, and consumers
must use a CSV reader rather than split lines or commas. This is raw data export,
not a claim that arbitrary values are safe spreadsheet formulas.

## What concurrency changes

Two typed routes share one bounded scheduler. Listing workers discover products
and more listings. Product workers fetch, parse and validate one product. Both
emit messages to one serial sink. Route handles stay with that sink and the
orchestrator; they are not sent to workers.

The processing key includes category, route and canonical requested URL. Discovering
the same URL twice in books processes it once; discovering it in books and gifts
retains both meanings. Fragments do not create additional fetches. Redirect aliases
remain separate requested identities, while their final addresses are recorded.
Relative discoveries resolve against the response's final URL.

The sink accumulates bounded records and findings. Final sorting separates output
order from scheduling order, so `--concurrency 1` and the default four produce the
same successful report. Exceptional scheduler diagnostics may contain admission
order; those numbers are not persistent product identifiers.

Robots rules and 100 ms admission pacing still apply. More workers do not override
site policy or permit arbitrary origins. All category seeds must share an origin;
a discovery outside it is recorded and skipped. The crawler manages worker
shutdown. This example does not introduce a public task-spawning API.

## Good data and incomplete work are different

A missing name or invalid price produces a finding and omits that product.
Other products still appear. This is a complete crawl with findings (exit 1)
when every permitted page was processed successfully.

A failed fetch, bad response encoding, unusable HTML, invalid link or capacity
limit makes the report incomplete (exit 3). Valid records are retained; a consumer
can inspect them while deciding whether the incomplete result is acceptable.
Robots denials and out-of-scope discoveries are explicit policy findings.
Exit 0 means complete with no findings, 2 means bad arguments and 4 means output
failure. Always check exit status, especially when redirecting CSV to a file.

The first version allows eight categories, 128 processing requests, 256 links per
listing, 64 KiB response bodies, 1024 findings and 2 MiB output. These are visible
application bounds. A full report is rendered before writing; console failure can
still leave a partial byte stream. There is no transactional stdout guarantee.

## Follow the source

| Lesson | Source | Composition demonstrated |
| --- | --- | --- |
| B3-26: typed extraction routes | [collect.panack](../../examples/html/catalogue_collector/src/collect.panack) | Listing/product context types, worker messages and serial ownership |
| B3-27: processing identity | [collect.panack](../../examples/html/catalogue_collector/src/collect.panack) | Category keys, duplicate discovery, pagination and redirected references |
| B3-28: domain validation after parsing | [model.panack](../../examples/html/catalogue_collector/src/model.panack) | Exact decimal grammar, name limits and findings versus transport failures |
| B3-29: deterministic export and acceptance | [report.panack](../../examples/html/catalogue_collector/src/report.panack), [acceptance](../../tests/catalogue_collector.sh) | Sorted records, CSV escaping, JSON summaries, concurrent parity and installed use |

The [preparation utility](../../examples/html/prepare_application.panack) is shared
with site audit. It copies canonical public packages into a create-only staging
directory and writes a contained manifest. The [README](../../examples/html/catalogue_collector/README.md)
shows how to prepare, install and pack the command without depending on source
folders in a Panackelty installation.

## Verify and adapt

`sh tests/catalogue_collector.sh` uses a local Panackelty HTTP server. It checks
multiple categories, shared products, pagination cycles, recovered markup, exact
values, quotes/Unicode/newlines, actual request overlap, deterministic source/saved
reports, partial failures, bounds and installation after moving the distribution.
It does not crawl a live shop or claim arbitrary e-commerce compatibility.

To adapt this application, change selectors and the domain contract together,
then add representative saved/local fixtures. Keep processing identity explicit,
retain incomplete-result reporting, and test serial/concurrent parity. These are
properties of a usable collector, not merely details of a scraping demonstration.

The maximum-capacity concurrent fixture also exposed a pacing fairness risk:
later requests can obtain admission while an earlier waiter expires. The collector
retains a finding and marks the report incomplete. Serial capacity acceptance and
concurrent correctness are recorded separately. See [GAP-009](../roadmap/records/idiomatic-a2-catalogue.md#gap-009-per-origin-pacing-fairness)
for the evidence and proposed follow-up; this remains unclassified for release.
