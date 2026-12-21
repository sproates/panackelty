# HTML package

`panackelty.html` provides bounded document/fragment parsing, opaque values,
selectors, navigation and text extraction. It has no network dependency.

Start with the [extraction guide](https://github.com/sproates/panackelty/blob/next/docs/guides/HTML_EXTRACTION.md): create a
project, add the dependency, extract links and handle nested sections.
The [API reference](https://github.com/sproates/panackelty/blob/next/docs/reference/html.md)
is also installed as `API.md` in native distributions containing this package.

The only package export is `document`; use dependency alias `html` and
`import html/document as html`. The guide shows explicit Git/local acquisition
with `panack deps add`, without a handwritten manifest or an installation path.
Ordinary project runs prepare missing dependencies while preserving existing
lock pins; use frozen mode when acquisition must not happen.

Use a matching toolchain. Published alpha.16 does not contain the new opaque
HTML API; the source manifest's version pin does not imply otherwise. Keep the
complete package directory if supplying a local source. The implementation
[notes](src/README.md) are for contributors, not an alternative public API.

Complete examples cover [product cards](https://github.com/sproates/panackelty/blob/next/examples/html/extract_products/README.md),
[literal IDs](https://github.com/sproates/panackelty/blob/next/examples/html/extract_by_id/README.md) and
[nested-section JSON Lines](https://github.com/sproates/panackelty/blob/next/examples/html/extract_sections/README.md).
[Crawling](https://github.com/sproates/panackelty/blob/next/packages/crawl/README.md) connects fetching, parsing and delivery explicitly.

Unsupported rules and resource exhaustion return errors. Supported recovered
fragments of 512 and 1,024 rows are tested within defaults; other shapes and
larger inputs can exhaust limits. Complete HTML5 conformance, browser rendering
and Beautiful Soup/Scrapy speed parity are not promised.
