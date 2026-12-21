# HTML and crawler documentation coverage

This inventory maps the supported package surface to canonical repository
references. It accompanies the reference/playbook delivery, not a new parser or
crawler feature. Source baseline: `fba17d64` on `next`, 20 December 2026. None of
the implementation files listed below is changed by this documentation batch.

## Imports and aliases

The package manifests export HTML `document` and crawler `run`, `report`,
`frontier`. The public facade is `packages/html/src/html.panack`, not the internal
file named `document.panack`. Crawler policy modules are reached through public
module aliases. `retry.panack` exports helpers internally, but `crawl/run` imports
that module privately and re-exports only `RetryPolicy`; its helper functions
are not a public crawl package surface.

Repeated public module aliases refer to the same contract: `crawl.sites.robots`,
`crawl.scopes.sites`, their `urls` aliases, and `crawl.client`/`crawl.sites.client`.
They do not need copied entries. Re-exported HTTP types/callables use the canonical
HTTP pages below. Native bridge functions such as `pace` are not direct package
exports; the public policy entry is `sites.permit`.

## HTML callables

All entries are in [HTML reference](../reference/html.md). Shared methods have
one contract entry with an explicit receiver list; this is deliberate grouping,
not a signature-only inventory in place of documentation.

| Source surface | Reference headings |
| --- | --- |
| Top-level `parse`, `parse_fragment`, `options`, `query_options`, `identifier` | Same-named entries |
| `Document.as_node`, `Fragment.as_node`, `Element.as_node` | as_node |
| `Document.select`, `Fragment.select`, `Element.select` | select |
| `Document.select_first`, `Fragment.select_first`, `Element.select_first` | select_first |
| `Document.text`, `Fragment.text`, `Element.text` | text |
| `Document.children`, `Fragment.children`, `Node.children`, `Element.children` | children |
| `Document.element_children`, `Fragment.element_children`, `Node.element_children`, `Element.element_children` | element_children |
| `Document.diagnostics`, `Fragment.diagnostics` | diagnostics, with distinct return types |
| `Document.mode`, `Fragment.mode` | mode |
| `Document.doctype` | Document.doctype |
| `Node.kind`, `Node.offset`, `Node.implied`, `Node.value`, `Node.as_element` | Individual Node entries |
| `Node.name`, `Element.name`; `Node.namespace`, `Element.namespace` | name; namespace |
| `Node.parent`, `Element.parent` | parent |
| `Node.previous_sibling`, `Element.previous_sibling` | previous_sibling |
| `Node.next_sibling`, `Element.next_sibling` | next_sibling |
| `Element.attributes`, `Element.attribute`, `Element.attribute_ns`, `Element.template_content` | Individual Element entries |
| `QueryError.render` | QueryError.render |

The public data types are accounted for by Options type, QueryOptions, Opaque
handles and lifetime, Namespaces and node kinds, ParseError and Problem,
QueryError and Code, and Diagnostics and source positions. These cover all four
opaque handles, `Options`, `QueryOptions`, `FragmentContext`, `Attribute`,
`Declaration`, `Namespace`, `Kind`, `DocumentMode`, `ParseError`, `Problem`,
`QueryError`, `Code`, `Diagnostics`, `Diagnostic`, `DiagnosticCode`, `Position`,
`Span`, `CommentError` and `CommentFailure`. The diagnostic enum variants are
listed in full. Sources are the facade and its explicit type re-exports from
`document.panack`, `query.panack`, `diagnostics.panack` and `comment.panack`.

## Crawler callables and types

| Source | Public callables | Canonical page |
| --- | --- | --- |
| `packages/crawl/src/run.panack` | emit, run, batch, schedule, registry, route, submit, fetch, fetch_outcome, registry_status, run_routes | [Execution](../reference/crawl.md), [fetch policy](../reference/crawl-policy.md) |
| `report.panack` | terminal, handler, stop_reason, delivery, sink, complete, terminal_schedule, pages, offered, problem, drained, schedule_sink, schedule_complete | [Reports](../reference/crawl-report.md) |
| `frontier.panack` | create, admit, take, close, pending, admitted, retained_bytes, closed | [Frontier](../reference/crawl-frontier.md) |
| `site.panack` via `sites` | load, permit, origin, agent, identity | [Fetch policy](../reference/crawl-policy.md) |
| `scope.panack` via `scopes` | unmanaged, managed, single, contains, site, identity | [Fetch policy](../reference/crawl-policy.md) |
| `robots.panack` via `robots` | valid_agent, parse, decide | [Fetch policy](../reference/crawl-policy.md) |
| `packages/http/src/url.panack` via `urls` | parse, resolve, origin, fetch_address, render, fragment | [HTTP URLs](../reference/http-url.md) |
| `packages/http/src/client_async.panack` via `client` | get, get_with_limits, get_identified; HttpClientError.render from its type re-export | [HTTP client](../reference/http-client.md) |

Execution documents `Limits`, `ScheduleLimits`, `RegistryLimits`, `Registry[I]`,
`Route[C,I]`, `RegistryStatus`, `Admission`, `Request[C]`, `RoutedReport`, plus
re-exported `Report`/`ScheduleReport` linked to Reports. Native limit/status field
signatures were checked against `src/stdlib/internal/crawl/async.panack` without
presenting that module as a supported user import.

Fetch policy documents `FetchPolicy`, `RedirectPolicy`, `RedirectHop`,
`FetchResponse`, `FetchOutcome`, `RetryPolicy`, `sites.Policy`, `sites.Site`,
`scopes.Scope`, `robots.Rules` and `robots.Decision`. Reports documents both
opaque reports, `Delivery`, `HandlerOutcome`, `StopReason`, `SinkOutcome` and
`ReportProblem`. Frontier documents its distinct `Limits`, `Request`, `Frontier`,
`Admission`, `Dispatch` and `Outcome`. URL and HTTP value/error types retain their
canonical references rather than being duplicated under crawler names.

## Guides and acceptance

[HTML extraction](../guides/HTML_EXTRACTION.md) contains a complete link extractor
and explains product scoping, missing values, template isolation, literal IDs,
recovery, retained-tree lifetime and nested-section JSON Lines. Its links lead
to the full product/handbook programs, inputs, expected outputs and application
limits. [Crawling](../guides/CRAWLING.md) contains a complete bounded title crawler,
a two-page local site and the full catalogue walkthrough, including routes,
processing identity, policies, exports and partial failure.

Validation checks the two complete guide programs from their marked Markdown
blocks with `sh tests/html_crawl_docs.sh`, using generated projects and the actual
local package sources. Separately, a fresh project successfully acquired both
HTML and crawl through the documented public GitHub `deps add --git ... --ref next
--subdir packages/...` commands, including the crawler's sibling HTTP dependency.
That acquisition used the matching development toolchain, not published alpha.16.
Source execution and verified saved bytecode use independently specified local
inputs/outputs. The crawler checks duplicate discovery and a robots-denied page;
the parser checks decoded text, empty matches and invalid input. Existing focused
handbook/catalogue acceptance covers the linked complete applications. No
compiler/VM implementation or parser conformance suite is needed merely because
the prose documents those APIs.

On 20 December 2026, `tests/html_crawl_docs.sh`, `tests/html_sections.sh` and
`tests/crawl_acceptance.sh` passed locally, covering source and verified saved
bytecode. `make docs`, shell syntax and whitespace checks passed. Independent
review covered all public exports and found no remaining blocker after corrections
to registry claim closure, key limits, selector case matching, URL host profile,
snapshot-node limits, API availability and fragment-context constraints.
Hosted integration remains the PR merge gate. Product runtime behaviour is
unchanged; this batch adds documentation and an explicitly invoked guide test,
not another default full-suite obligation or a performance benchmark.

The effective page snapshot-node limit is documented as 4,096. Review found that
the outer crawl guard permits up to 65,536, but the actual snapshot budget refuses
more than 4,096. This pre-existing discrepancy is not corrected by a documentation
change; callers should use the effective supported bound. No new VM work is
selected by recording it.

Package READMEs and reference/guide indexes point to canonical user pages.
`html.md` remains one self-contained API file because native packaging installs it
as `packages/html/API.md`; cross-document links from that file use repository URLs
so the installed copy does not acquire broken sibling references.

## Remaining website work

This batch completes repository content only after review and validation. The
website must consume a reviewed revision-pinned snapshot, render the full API and
playbooks with the existing stdlib/HTTP layout, and receive phone/desktop review.
That rendering/publication evidence is not claimed here. Publication remains
blocked on alpha.17 release, as directed by the owner. These references make no
new performance or conformance acceptance claim.
