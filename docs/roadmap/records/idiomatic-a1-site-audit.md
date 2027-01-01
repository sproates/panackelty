# A1: bounded site-audit application

GI#310, 31 December 2026. First application increment after the B2 teaching batch
and GAP-008 compiler correction. The [application guide](../../../examples/html/site_audit/README.md)
is the canonical command/report contract and walkthrough. The source remains on
the development branch until integration; no release or website publication is
part of this batch.

## Delivered scope

`panack site-audit URL [--max-pages N] [--concurrency N] [--json]` audits a bounded,
same-origin set of discovered pages. It provides sorted text or schema-1 JSON
reports of HTTP failures, redirects, missing/blank title and description metadata,
HTML recovery, invalid UTF-8 and fetch/parse failures. Expected page failures are
retained as findings rather than cancelling unrelated pages.

The application uses the public HTML facade, HTTP URL/client types, crawler
frontier, managed robots/pacing policy and rolling scheduler. Typed events pass
from concurrent page handlers to a serial sink owning State. Command parsing,
crawling, report modelling/rendering and process exit policy have separate modules.
No native worker endpoint or private parser import is introduced.

The report distinguishes completed bounded work from incomplete work. Complete
means the observed permitted frontier drained without a capacity, depth,
link-extraction or scheduling stop. It is not a claim of complete website coverage.
The guide fixes exit statuses, field meanings, limits and output-failure behaviour.
Page reports sort by URL; a capacity-limited discovery subset can still depend on
completion order. Findings, policy exclusions and audit failures are distinct.

The B1 proposal called for a twelve-request bound. Inspection clarified that
crawler admission counts pages, while redirects and robots preparation can issue
additional requests. The public command therefore says `--max-pages`; its guide
also bounds those extra requests explicitly. The twelve-address fixture makes
exactly twelve page GETs, plus robots preparation, because one denied address is
not fetched and one admitted address follows a redirect.

## Installation and distribution

A raw checkout example refers to sibling packages outside its application root.
The existing installer correctly refuses those dependencies after copying the
project into its contained store. The application includes a small Panackelty
preparation programme that stages canonical app/public-package sources into a
self-contained distribution, rewrites only copied dependency paths and publishes
the directory create-only. The public package commands then lock, install or pack
it. No package sources are duplicated in Git and no installer policy is weakened.

The preparation programme uses checked filesystem operations, bounded file reads
and 64 KiB staging writes, refuses links/special files and cleans up an unsuccessful
stage explicitly. It is a developer distribution helper, not an extra executable
that recipients must put on PATH. Recipients install a prepared directory/archive
and use the registered `site-audit` command.

## Focused acceptance

`sh tests/site_audit.sh` builds the application, a local Panackelty HTTP server and
an independent Panackelty JSON oracle. It covers:

- Twelve admitted addresses: valid pages, duplicate/fragment links, external and
  invalid links, a redirect, robots denial, missing/blank metadata, recovered HTML,
  invalid UTF-8, HTTP 500 and non-HTML content.
- Exact page sets/order, metadata and summary counts; identical source/serial and
  saved/concurrent JSON. A server rendezvous proves overlapping requests and a
  request counter proves the denied address was not fetched.
- A smaller admission bound with incomplete results, link truncation, redirect
  cycle, out-of-scope redirect, parser depth exhaustion and bounded long titles.
- Argument failures before network use, clean text/JSON reports, unavailable
  robots handling, and failed output on Linux using `/dev/full`.
- Self-contained preparation, existing-destination and symlink refusal, installed named
  dispatch after moving the prepared source and invoking from another working directory.

The opt-in `site_audit` workflow runs these checks on Linux/macOS, with docs,
workflow and unchanged example-inventory checks. All other profile jobs are
excluded. Existing parser/crawler policy and runtime conformance evidence is
reused; no full verification or live internet crawl is requested.

## Programme effect and remaining work

A1 now supplies a substantial application for CLI validation, modules, typed
errors, JSON reporting, HTML selection, bounded I/O, explicit resource ownership
and supported concurrency. B3 can teach these patterns from working source rather
than inventing unrelated snippets. This is one application slot, not completion
of all six applications or the curriculum.

Public workers remain separate in GI#1013. Numeric conversion and collection API
proposals remain unclassified. No new language or stdlib feature was needed for
A1. Independent newcomer replay, representative larger workloads and release-
specific website handover remain part of the programme's later acceptance. The
website follow-up is the GI#310 catalogue/application guide handover at release;
no published article is edited here.

Local acceptance passed on macOS arm64 with the alpha.20 seed/library and the
current native VM. The final source check also covers page-address context in
unexpected handler errors; the focused hosted route validates the final PR head.
Workflow/exclusion tests, fixture inventory, harness layout, documentation links
and whitespace checks passed. The stable installation was compared with published
releases and was already current at alpha.20. No seed or stable installation was
changed. The application and fixture use the same public package baseline.
