# HTML/crawl documentation coverage inventory

This is the review map for the alpha.17 documentation batch, not another user
reference. Public signatures are verified against the defining sources; examples
and review findings are recorded in the delivery plan. External HTTP aliases keep
their underlying contract. No private parser/query/storage function is promoted
into the package API.

## HTML facade

`packages/html/panack.json` exports only `document`, defined by
`packages/html/src/html.panack`. Every row maps to an entry in the
[HTML reference](../../reference/html.md).

| Public surface | Reference entries |
| --- | --- |
| Module functions | `parse`, `parse_fragment`, `options`, `query_options`, `identifier` |
| `Document` | `as_node`, `diagnostics`, `mode`, `doctype`, `select`, `select_first`, `text`, `children`, `element_children` |
| `Fragment` | `as_node`, `diagnostics`, `mode`, `select`, `select_first`, `text`, `children`, `element_children` |
| `Node` | `kind`, `name`, `namespace`, `offset`, `implied`, `value`, `as_element`, `parent`, `previous_sibling`, `next_sibling`, `children`, `element_children` |
| `Element` | `as_node`, `name`, `namespace`, `attributes`, `attribute`, `attribute_ns`, `parent`, `previous_sibling`, `next_sibling`, `template_content`, `select`, `select_first`, `text`, `children`, `element_children` |
| `QueryError` | Fields and `render` |
| Configuration | `Options`, `QueryOptions`, `FragmentContext` |
| Data/metadata | `Namespace`, `Kind`, `Attribute`, `DocumentMode`, `Declaration`, `Diagnostics`, `Diagnostic`, `DiagnosticCode`, `Position`, `Span` |
| Errors | `ParseError`, `Problem`, `Code`, `CommentError`, `CommentFailure` |

That is 50 callable declarations, counting a shared method once per receiver.
Shared method entries explicitly list their receivers; different diagnostic return
types are shown separately. The re-exported types originate in document, query,
diagnostics and comment source files; opaque facade handles are not the internal
indexed-tree records with similar names.

## Crawler package

`packages/crawl/panack.json` exports only `run`, `report`, `frontier`.

| Defining file | Public callables | Reference |
| --- | --- | --- |
| `run.panack` | `emit`, `run`, `batch`, `schedule`, `registry`, `route`, `submit`, `registry_status`, `run_routes` | [Execution](../../reference/crawl.md) |
| `run.panack` | `fetch`, `fetch_outcome` | [Policies](../../reference/crawl-policies.md) |
| `report.panack` | `terminal`, `handler`, `stop_reason`, `delivery`, `sink`, `complete`, `terminal_schedule`, `pages`, `offered`, `problem`, `drained`, `schedule_sink`, `schedule_complete` | [Reports](../../reference/crawl-report.md) |
| `frontier.panack` | `pending`, `admitted`, `retained_bytes`, `closed`, `close`, `create`, `admit`, `take` | [Frontier](../../reference/crawl-frontier.md) |
| `site.panack`, reached as `crawl.sites` | `origin`, `agent`, `identity`, `load`, `permit` | Policies, `sites` entries |
| `scope.panack`, reached as `crawl.scopes` | `unmanaged`, `managed`, `single`, `contains`, `site`, `identity` | Policies, `scopes` entries |
| `robots.panack`, reached as `crawl.robots` or `crawl.sites.robots` | `valid_agent`, `parse`, `decide` | Policies, `robots` entries |

This accounts for 46 package-owned callable declarations (11 run, 13 report,
8 frontier, 5 site, 6 scope, 3 robots). Internal retry helper functions are not
re-exported; only `RetryPolicy` is public through `crawl/run`.

| Public types | Reference |
| --- | --- |
| Re-exported `Limits`, `ScheduleLimits`, `Registry`, `RegistryLimits`, `RegistryStatus`, `Admission`; opaque `Route`; `RoutedReport` | Execution fields, bounds and lifecycle |
| `Request[C]`, `FetchPolicy`, `RedirectPolicy`, `RetryPolicy`, `RedirectHop`, `FetchResponse`, `FetchOutcome`, `sites.Policy`, `sites.Site`, `scopes.Scope`, `robots.Rules`, `robots.Decision` | Policies and execution |
| `HandlerOutcome`, `StopReason`, `SinkOutcome`, `Delivery`, `ReportProblem`, `Report`, `ScheduleReport` | Reports |
| `frontier.Limits`, `frontier.Request`, `frontier.Frontier`, `frontier.Admission`, `frontier.Dispatch`, `frontier.Outcome` | Frontier |

## Existing HTTP re-exports

`crawl.urls`, `crawl.sites.urls`, `crawl.scopes.urls` and `frontier.urls` refer to
`http/url`: opaque `Url` and six functions `parse`, `resolve`, `origin`,
`fetch_address`, `render`, `fragment`. The policy reference documents these helpers.
`crawl.scopes.sites` is the same site namespace, not another implementation.

`crawl.client` and `crawl.sites.client` refer to `http/client/async`: `get`,
`get_with_limits`, `get_identified`, `ClientLimits`, `Header`, `Response`,
`HttpError`, `HttpClientError` and its renderer. Existing HTTP documentation covers
the released operations/types; the policy page adds the unreleased identified
request entry. The aliases do not silently add crawler policy enforcement.
