# HTML package

`panackelty.html` provides bounded document/fragment parsing, opaque values,
selectors, navigation and text extraction. It has no network dependency.

This package is in development on `next`. Use a matching development toolchain;
it is not included in the published alpha.16 release. The manifest follows the
checkout's version pin, which does not imply that older binaries support its
opaque records. Publication waits for a release containing this package.

## Use the package

Add a local dependency named `html` to your application's `panack.json`.
Its path is relative to that manifest. In a native distribution the package is
at `panackelty/packages/html`; keep the complete package directory.

```json
{"schema":1,"package":"my.html_app","version":"0.1.0","language":"modules-v1","toolchain":"0.1.0-alpha.16","source":"src","entry":"main.panack","exports":{},"dependencies":{"html":{"path":"../panackelty/packages/html"}}}
```

```text
import html/document as html

pure title(source: Str): Result[Str, Str] {
  document <- html.parse(source) or problem { return Error(problem.detail) }
  found <- document.select_first("h1") or problem { return Error(problem.render()) }
  Some(element) <- found {
    value <- element.text() or problem { return Error(problem.render()) }
    return Ok(value)
  }
  Error("No heading")
}
```

Create the lock with `panack deps lock --project path/to/app/panack.json`, then
run with `panack run --project path/to/app/panack.json`. Ordinary execution does
not download dependencies. The only exported module is `html/document`; parser,
query and storage internals are not package exports.

See the [API reference](https://github.com/sproates/panackelty/blob/next/docs/reference/html.md)
for the public contract (also installed as `API.md`) and `src/README.md` for
implementation limits.
The complete examples are `examples/html/extract_products` and
`examples/html/extract_by_id` in the checkout or native archive.
The [nested-section example](../../examples/html/extract_sections/README.md) adds
explicit ownership, inert-content policy and JSON Lines export.

Resource exhaustion and unsupported parsing behaviour return explicit errors.
Complete extraction is tested for recovered table fragments of 512 and 1,024
rows within the defaults; other shapes and larger inputs can still exhaust limits.
Package availability
does not establish complete HTML conformance or comparative acceptance against
Beautiful Soup/Scrapy. Crawling remains separate work.
