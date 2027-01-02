# Crawl package

`panackelty.crawl` runs typed asynchronous extraction handlers with bounded
concurrency, a serial acknowledged sink and explicit finalisation. It supplies
URL admission, redirects, robots policies, per-origin pacing and GET retries.
HTML parsing remains a separate package used by the handler.

Start with the [crawler guide](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/docs/guides/CRAWLING.md), including a complete
local two-page crawler and the catalogue's listing/product workflow.

## Public modules

- [`crawl/run`](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/docs/reference/crawl.md): handlers, items, scheduling and typed routes.
- [Fetch and site policy](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/docs/reference/crawl-policy.md): helpers reached through `crawl/run`.
- [`crawl/report`](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/docs/reference/crawl-report.md): page/schedule outcomes and accounting.
- [`crawl/frontier`](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/docs/reference/crawl-frontier.md): pure same-origin FIFO admission.

Add the package as dependency alias `crawl`, then `import crawl/run as crawl`.
The guide shows Git and local-source setup using project commands. This package
is included by the development native install recipe alongside HTTP and HTML.
Published alpha.20 distributions do not include it; use a matching toolchain and preserve
the resolved dependency lock. `sites`, `scopes` and `robots` are re-exported
modules, not independent package import paths.

The complete [catalogue example](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/examples/html/crawl_catalogue/README.md)
exports text, CSV or JSON Lines. The [single-route example](https://github.com/sproates/panackelty/blob/d2c2eb809434371eb8d28162c98902c92806191b/examples/html/crawl_site/README.md)
shows a pure frontier with rolling scheduling. Their bounded contracts and
failure outcomes are documented alongside the programs.

An acknowledged item follows the sink's contract, not an implied durability
promise. Failures can leave earlier output written; caller cancellation does not
guarantee finalisation. A complete schedule does not prove whole-site coverage.
See the references for exact limits, ownership and report semantics.
