# HTML values (development checkout)

The `panackelty.html` package exports `html/document`. Add it as a local
dependency named `html`; see the [package guide](https://github.com/sproates/panackelty/blob/next/packages/html/README.md).
It is included in development native archives, but has not yet been published. The parser remains a bounded development implementation;
unsupported rules and resource exhaustion return errors. See the
[conformance register](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-supported-conformance.md) for tested scope and
remaining limits.

Template DOM patching (`<template for=...>`) returns `Unsupported`. Browser DOM
mutation, shadow-root instantiation and complete HTML5 conformance are not promised.

```text
import html/document as html

document <- html.parse(source) or problem { return Error(problem.detail) }
anchors <- document.select("article a[href]") or problem { return Error(problem.render()) }
for anchor in anchors {
  label <- anchor.text() or problem { return Error(problem.render()) }
  Some(address) <- anchor.attribute("href") {
    print("${label}: ${address}")
  }
}
```

## Parsing and configuration

- `parse(source: Str, configuration: Options = options()): Result[Document, ParseError]`
- `parse_fragment(source: Str, context: FragmentContext, configuration: Options = options()): Result[Fragment, ParseError]`
- `options(): Options`
- `query_options(): QueryOptions`

`Options` contains `strict`, `input_bytes`, `nodes`, `depth`, `attributes`,
`output_bytes`, `work`, `diagnostics` and `scripting`. Defaults are permissive,
1 MiB input/output, 65,536 nodes/attributes, depth 256, 67,108,864 work units,
64 retained diagnostics and scripting disabled. Preparation shares the parse
work budget; the node limit also bounds prepared navigation entries.

`FragmentContext` contains `namespace`, `name`, `attributes`, `mode` and
`form_ancestor`. It describes the existing container; it is not inserted into
the returned fragment. For example:

```text
context = html.FragmentContext(html.Namespace.Html(), "div", [], html.DocumentMode.NoQuirks(), false)
fragment <- html.parse_fragment("<p>Hello</p>", context)
```

`QueryOptions` contains `selector_bytes`, `complexity`, `compile_work`, `work`,
`storage`, `results` and `output_bytes`. Defaults are 4,096 selector bytes,
256 complexity units, 1,048,576 compile-work units, 16,777,216 execution-work
units, 65,536 storage slots, 16,384 results and 1,048,576 output bytes. Each call
starts fresh counters; a failed query leaves the document usable. Result-handle
construction reserves three slots per result for indices and temporary/result
arrays. Its conservative work allowance is `depth + count * (depth + 2)`, where
`depth` is the smallest integer with `2^depth >= count`; empty results cost zero
handle-construction work. These budgets do not bound wall-clock time or process
memory.

## Search and extraction

`Document`, `Fragment` and `Element` provide:

- `select(selector: Str, configuration: QueryOptions = query_options()): Result[[Element], QueryError]`
- `select_first(selector: Str, configuration: QueryOptions = query_options()): Result[Option[Element], QueryError]`
- `text(configuration: QueryOptions = query_options()): Result[Str, QueryError]`
- `children(configuration: QueryOptions = query_options()): Result[[Node], QueryError]`
- `element_children(configuration: QueryOptions = query_options()): Result[[Element], QueryError]`
- `as_node(): Node`

Selectors support Unicode and escaped tag/ID/class identifiers, universal selectors,
unqualified attribute presence and quoted equality, child/descendant combinators
and comma-separated groups. Unsupported syntax is an error, including in an
unused group passed to `select_first`. There is no public `find` API.

`identifier(value: Str, max_bytes: Nat = 4096): Result[Str, QueryError]` encodes
one literal name for a tag, ID, class or attribute-name position:

```text
id <- html.identifier("order:1042")
order <- document.select_first("#${id}")
```

This returns `order\:1042`, preserving the colon as part of the ID. It does not
escape whole selectors, HTML text or quoted attribute values. Static selectors
need no helper. Do not trim, decode or escape its output again.

Empty input and NUL return `InvalidIdentifier`; an exceeded UTF-8 output cap
returns `SelectorLimit`. Offsets from this helper refer to the original input's
UTF-8 bytes. An encountered NUL takes precedence at that scalar, but a prior
limit failure stops processing. No partial successful string is returned.
The completed selector separately obeys its query limits, including any added
`#`, `.`, brackets or combinators. Decoded identifier bytes count towards query
storage alongside selector parts; decoding/copying counts towards compile work.
These are accounting units, not an exact peak-memory measure. Temporary leaf
buffers and balanced join copies remain proportional to the bounded decoded size.

Name decoding accepts simple escapes and one-to-six-digit hex escapes with an
optional whitespace terminator; CRLF counts as one terminator. Numeric zero,
surrogates and out-of-range values decode to U+FFFD. Raw NUL, dangling backslashes
and backslash-newline are syntax errors. Bare `-` and `-1` require escaping.
Unicode identifier ranges follow the pinned CSS Syntax draft of 29 November 2026.
The [design record](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-selector-identifier-helper.md) defines
those ranges and the intentional differences from browser `CSS.escape`.

Assembly takes O(B log B) time and O(B) live storage in the bounded processed
size B. A small cap inspects only a bounded prefix even for a large input string.
See the [dynamic-ID example](https://github.com/sproates/panackelty/blob/next/examples/html/extract_by_id/README.md).

Search excludes its receiver, deduplicates in document order and stays inside its
scope. Template content is excluded until explicitly entered. Empty results are
successful; text preserves whitespace and excludes template subtrees. Extracted
strings and application records do not retain a document backlink.

## Nodes and elements

`Node` provides `kind()`, `name()`, `namespace()`, `offset()`, `implied()`,
`value(): Option[Str]`, `as_element(): Option[Element]`, `parent()`,
`previous_sibling()`, `next_sibling()`, `children()` and `element_children()`.
Parent/sibling results are `Option[Node]`; roots have no external relatives.
`value()` returns text, comment content or processing-instruction data, and None
for elements and roots. It does not concatenate descendants. `name()` supplies
kind-specific names, including a processing instruction's target.

`Element` also provides `name(): Str`, `namespace(): Namespace`,
`attributes(): [Attribute]`, `attribute(name: Str): Option[Str]`,
`attribute_ns(namespace: Namespace, name: Str): Option[Str]`, parent/sibling
navigation and `template_content(): Option[Fragment]`. Attribute lookup uses the
stored local name and preserves absent versus empty values; ordinary `attribute`
only matches unqualified attributes. `attributes()` returns immutable value data.

`children()` includes text and comments. `element_children()` is useful for
whitespace-heavy lists of application records. Template-content roots are accessed
through `template_content()`, not as ordinary children. Their parent/sibling
navigation does not lead back to the owning template.

The [nested-section handbook example](../../examples/html/extract_sections/README.md)
combines these operations to keep parent/child prose separate and export JSON Lines.

## Diagnostics, metadata and value behaviour

`Document.diagnostics(): Diagnostics`, `mode(): DocumentMode` and
`doctype(): Option[Declaration]` expose document metadata.
`Fragment.diagnostics(): Option[Diagnostics]` is Some for separately parsed
fragments and None for template views. `Fragment.mode()` returns the owning tree's
mode. `Diagnostics` contains `issues`, total `count` and `truncated`.
`Diagnostic`, `DiagnosticCode`, `Position`, `Span`, `CommentError` and
`CommentFailure` are available through the facade, alongside `ParseError` and
`Problem`. Diagnostic spans retain original input positions.

`QueryError` contains `code: Code`, `offset: Nat` and `detail: Str`, and provides
`render(): Str`. Syntax offsets are selector-byte positions. Other errors may
carry a tree position or zero and must not be treated as source-byte offsets;
the renderer deliberately omits a byte label for those codes.

The four handle types are opaque: callers can retain them and use their methods,
but cannot construct them or access their fields. Generic display is
`Document(<opaque>)`, `Element(<opaque>)`, and the equivalent other type names.
A handle retains its whole immutable tree after the original document leaves
scope. Releasing the last handle releases that tree; no explicit close is needed.

Equality compares tree value and canonical position, including document mode and
retained source-position metadata. Equal-looking siblings are distinct; separately
parsed equivalent trees may produce equal corresponding handles. Node/Element
conversion preserves position, but the two nominal types remain distinct.
Document equality also includes diagnostics/doctype metadata; fragment equality
includes its root and optional diagnostics. Query history does not affect equality.
Equality and Map/Set key operations retain ordinary language costs, outside query
budgets. Worker snapshots retain the usual transport limits and may copy the tree.
