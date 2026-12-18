# Crawl package

`panackelty.crawl` provides typed asynchronous handlers, acknowledged item delivery,
rolling scheduling, typed routes and bounded GET policies. HTML parsing is a
separate dependency. The first implementation is accepted; documentation is being
prepared for alpha.17. This package currently requires a matching development
checkout and is not bundled in published native distributions.

## Use the package

Declare `crawl`, `http` and (for HTML extraction) `html` local dependencies in your
application's `panack.json`. Paths are relative to that file. For an application
next to the core checkout:

```json
{"schema":1,"package":"my.crawler","version":"0.1.0","language":"modules-v1","toolchain":"0.1.0-alpha.16","source":"src","entry":"main.panack","exports":{},"dependencies":{"crawl":{"path":"../panackelty/packages/crawl"},"http":{"path":"../panackelty/packages/http"},"html":{"path":"../panackelty/packages/html"}}}
```

The manifest's toolchain field follows the development checkout's current pin;
it does not imply an older published alpha.16 binary supports these APIs. Create
the dependency lock using the matching toolchain:

```sh
panack deps lock --project path/to/app/panack.json
panack run --project path/to/app/panack.json
```

The public imports are `crawl/run`, `crawl/report` and `crawl/frontier`. The run
module exposes robots/site/scope helpers as namespaces; their implementation
filenames are not additional package exports. Ordinary execution does not download
dependencies.

## Documentation

- [Crawler playbook](../../docs/guides/CRAWL_PLAYBOOK.md): run a local catalogue crawl,
  connect fetching to parsing, discover products and write JSON Lines.
- [Execution and typed routes](../../docs/reference/crawl.md): signatures, parameters,
  callbacks, resource limits, delivery and finalisation.
- [Fetch and policies](../../docs/reference/crawl-policies.md): redirects, retries,
  robots, origin scopes and pacing.
- [Reports](../../docs/reference/crawl-report.md): complete versus partial execution.
- [Pure frontier](../../docs/reference/crawl-frontier.md): optional same-origin FIFO.
- [HTML extraction playbook](../../docs/guides/HTML_PLAYBOOK.md): saved-page extraction
  and nested-section ownership.

The complete [catalogue project](../../examples/html/crawl_catalogue/README.md)
uses the public packages. The [same-origin site walk](../../examples/html/crawl_site/README.md)
shows a pure frontier connected to rolling scheduling. API contracts live in the
references above rather than duplicated here.
