# Audit a website

`site-audit` checks a bounded set of linked pages and reports HTTP failures,
redirects, missing titles/descriptions and HTML recovery. It uses public HTTP,
HTML and crawler APIs. Ordinary page failures become findings, allowing other
pages to finish. It does not execute JavaScript or claim to inspect an entire site.

This application is available in the development source tree, using alpha.20
language and package APIs. It is not yet included in a published release archive.

## Run and install

From the repository root:

```sh
panack run --project examples/html/site_audit/panack.json https://example.com/ --max-pages 64
panack run --project examples/html/site_audit/panack.json https://example.com/ --json
panack run examples/html/site_audit/prepare.panack . /tmp site-audit
panack deps lock --project /tmp/site-audit/panack.json
panack install --path /tmp/site-audit --offline
panack site-audit https://example.com/ --max-pages 64 --concurrency 4
```

Use the checkout's `./bin/panack` in place of `panack` when developing locally.
The preparation programme copies the canonical app and its three public packages\ninto a self-contained directory. It changes only dependency paths in the copied\nmanifest; it does not modify the checkout or keep a second checked-in package\ncopy. Use an existing output parent and a new directory name. It refuses existing\ndestinations, links, special files and excessive copy depth/count/file size. Keep\nthe checkout unchanged while preparing; this is not an atomic source snapshot.\n\nTo distribute it, run `panack pack --output ../site-audit.tar.gz` inside the\nprepared directory. Recipients can use `panack install ./site-audit.tar.gz\n--offline`, then `panack site-audit URL`. Packaging is local and publishes nothing.\n\nInstallation takes a private copy; subsequent source edits do not change the
installed application. No extra executable needs to be added to PATH. Normal
application update/removal commands are described in [Applications](https://github.com/sproates/panackelty/blob/next/docs/guides/APPLICATIONS.md).
Only audit sites you are authorised to access. The checks use a local fixture;
no public website is contacted by repository acceptance.

## Command contract

```text
site-audit URL [--max-pages 1..128] [--concurrency 1..16] [--json]
site-audit --help
```

The URL is required first. Defaults are 64 admitted pages and four active page
invocations. Options may follow in any order, once each; unknown/duplicate flags,
missing values, non-digit numbers, zero and values above the bounds reject before
network access. The URL must satisfy the HTTP package's ASCII URI contract.
Fragments do not distinguish pages. Admission is restricted to the seed's origin,
including its scheme and port; a seed path is not a directory restriction.

`--max-pages` includes the seed, denied and failed pages. It is not a count of
transport requests: each admitted page may follow up to five redirects, and robots
preparation may make up to six control requests. Retries are disabled. Page starts
are paced at least 100 ms apart per origin; robots rules for `Panackelty` apply.
Page redirects stay within the seed origin and are checked against robots rules.
Robots preparation uses the crawler's existing control-request redirect policy,
which can follow redirects to another origin. Failure to prepare robots stops the
audit rather than silently ignoring the rules.

Each page has a five-second fetch budget, 8 KiB response headers and 64 KiB body
limit. The scheduler has a 60-second deadline and a ten-second invocation budget.
Discovery uses a 1 MiB frontier-text budget and depth limit 16. At most 256 anchor
links per page are considered. These are explicit first-version limits, not
recommended settings for every website.

## Report contract, schema 1

The default text report contains one entry per observed page and a summary.
`--json` writes one JSON document with a final newline. Stdout contains only the
report; usage/setup/output errors go to stderr. Reports are assembled before
writing, not streamed as each page finishes. Output failure may leave partial
bytes and returns 4; it never claims that a complete report was delivered.

Top-level JSON fields are `schema`, `seed`, `complete`, `admitted`, `pending`,
`duplicates`, `excluded`, `invalid_links`, `depth_limited`, `refused`, `findings`,
`pages` and `problems`. `pages` is sorted by UTF-8 URL bytes, independently of
completion order. Each page has `url`, `final_url`, `status`, `outcome`, `redirects`,
`title`, `issues` and `detail`. Missing HTTP status/title values are JSON null. `final_url` is null when a fetch\nfails without a response; a policy skip names the denied/out-of-scope target.\nRedirect counts are retained for completed responses, not reconstructed after\na failed fetch or a policy skip.
Titles and diagnostic detail are limited to 512 characters, with an ellipsis when
truncated. All external text is escaped in JSON and quoted safely in text output.

Outcomes are `html`, `http_error`, `fetch_error`, `decode_error`, `parse_error`,
`non_html`, `robots_denied` and `out_of_scope`. A response without Content-Type is
inspected as HTML; an explicitly different type is reported without parsing.
For HTML, the first title and first `meta[name=description]` are inspected. Empty
or whitespace-only values count as missing. HTML recovery is a finding, not a
claim of standards conformance. Recovered pages can still supply links.

Issue codes are `redirect`, `http_error`, `fetch_error`, `invalid_utf8`,
`parse_error`, `html_recovery`, `missing_title`, `missing_description`,
`title_truncated` and `links_truncated`. `findings` counts page issue codes plus
invalid discovered links. Robots exclusions and non-HTML pages are visible
outcomes but not findings. A redirect is an observation, not necessarily a defect.

`complete=true` means the observed, permitted frontier drained without a capacity,
depth, link-extraction or scheduler stop. It does not mean every page succeeded,
every link on the website was found, or anything behind a failed/non-HTML/denied
page was inspected. At capacity the frontier stops further dispatch; already active
pages may finish. `pending` reports admitted work not dispatched, while `refused`
counts discoveries refused after capacity closure, including repeated references.
The selected subset at a limit can depend on concurrent completion order; sorting
makes report order deterministic, not discovery under a stop.

| Exit | Meaning |
| --- | --- |
| 0 | Completed bounded audit, no findings; also successful `--help` |
| 1 | Completed bounded audit with findings |
| 2 | Invalid command; no network work started |
| 3 | Incomplete audit, with available results and reasons; takes precedence over 1 |
| 4 | Setup, report construction or output failure |

## Architecture and adaptation

`command.panack` validates input, `audit.panack` owns the frontier and concurrent
page work, `report.panack` defines data/rendering/exit policy, and `main.panack`
connects them. Page handlers emit typed findings and discoveries to one serial
sink. The sink updates application-owned State; the public rolling scheduler
keeps the configured number of invocations active. No private worker API is used.

Useful adaptations include adding a metadata check to the HTML handler or a new
report field. Preserve the distinction between a site finding and a failure of
the audit itself. Keep limits and report ordering explicit. `<base>`, JavaScript,
external origins, persistent resume, authentication and site-wide SEO assertions
are outside this version. Relative links resolve against the final response URL.

## Focused verification

Run `sh tests/site_audit.sh` from the repository root. The controlled fixture
covers twelve admitted addresses, redirects, duplicates, missing/blank metadata,
malformed HTML, invalid UTF-8, robots exclusion and a failing endpoint. Acceptance
compares serial/concurrent reports, source/saved execution, smaller capacity,
invalid commands and installed named dispatch. It does not run full verification.
