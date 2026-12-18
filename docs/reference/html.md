# HTML reference

This reference describes the alpha.17 HTML API, with the supported scope and
performance limits below. It is not a browser DOM or a claim of complete HTML5/CSS
compatibility. APIs may change during alpha.

Use the [HTML playbook](https://github.com/sproates/panackelty/blob/next/docs/guides/HTML_PLAYBOOK.md) for a complete saved-page
extraction workflow, or the [crawler playbook](https://github.com/sproates/panackelty/blob/next/docs/guides/CRAWL_PLAYBOOK.md) to fetch
pages concurrently. Parsing and crawling are separate packages.

## Import and dependency

```panack
import html/document as html
```

Add a dependency named `html` pointing to `packages/html` in the development
checkout. Paths are relative to your application's `panack.json`. See the
[package setup](https://github.com/sproates/panackelty/blob/next/packages/html/README.md).
`html/document` is the only exported module. Use the matching toolchain and
package files; the playbook's commands run from the core checkout.

All operations on this page are pure. They return immutable values and perform no
network, filesystem or browser work. Byte offsets refer to the original UTF-8
input unless a query entry states otherwise.

## parse

```panack
pure parse(source: Str, configuration: Options = options()): Result[Document, ParseError]
```

**Parameters**

- `source`: decoded HTML text. Decode file/HTTP bytes as UTF-8 before calling.
- `configuration`: recovery, diagnostic and resource settings; defaults are permissive.

**Returns:** `Ok(Document)` containing the recovered tree, prepared navigation,
diagnostics, document mode and optional doctype. Missing HTML/head/body wrappers
can be inserted. Success does not mean the input was conforming HTML.

**Errors:** `ParseError` for invalid options, resource exhaustion, unsupported
behaviour or strict syntax failures. Preparation shares the parse work budget;
there is no partially successful document on error.

```panack
document <- html.parse("<!doctype html><p>Hello &amp; welcome</p>")
```

This fragment belongs inside a function returning `Result[..., html.ParseError]`.
The [playbook](https://github.com/sproates/panackelty/blob/next/docs/guides/HTML_PLAYBOOK.md) shows mapping different errors to one
application error type.

## parse_fragment

```panack
pure parse_fragment(source: Str, context: FragmentContext,
  configuration: Options = options()): Result[Fragment, ParseError]
```

**Parameters**

- `source`: HTML to interpret inside an existing container.
- `context`: the container's namespace, local name, attributes, document mode and
  whether a form ancestor exists. The container itself is not inserted.
- `configuration`: the same settings and shared parse/preparation budget as `parse`.

**Returns:** a fragment root with context-aware children and `Some` diagnostics.
Use it for table, select, template, raw-text or foreign-content contexts rather
than wrapping input in guessed markup.

**Errors:** the parse errors above, including unsupported/invalid context behaviour.
The context namespace must be `Html`, `Svg` or `MathMl`; the name must be nonempty
and canonical, without NUL, whitespace, `<`, `>` or `/`. HTML context names must
be lowercase. Invalid contexts return `InvalidOptions`.

```panack
context = html.FragmentContext(html.Namespace.Html(), "div", [],
  html.DocumentMode.NoQuirks(), false)
fragment <- html.parse_fragment("<p>Hello</p>", context)
```

## options

```panack
pure options(): Options
```

**Parameters:** none.

**Returns:** the following defaults. This is an infallible factory; change selected
fields with a contextual record update, such as `{ ..html.options(), strict: true }`.

| Field | Type | Default | Meaning |
| --- | --- | ---: | --- |
| `strict` | `Bool` | `false` | Stop on a syntax diagnostic instead of recovering |
| `input_bytes` | `Nat` | 1,048,576 | UTF-8 input bytes |
| `nodes` | `Nat` | 65,536 | Tree nodes and prepared navigation entries |
| `depth` | `Nat` | 256 | Tree depth |
| `attributes` | `Nat` | 65,536 | Retained attribute count |
| `output_bytes` | `Nat` | 1,048,576 | Retained decoded output allowance |
| `work` | `Nat` | 67,108,864 | Charged parse and preparation work |
| `diagnostics` | `Nat` | 64 | Retained diagnostics; total count remains available |
| `scripting` | `Bool` | `false` | HTML parsing mode for `noscript`, not JavaScript execution |

Limits are accounting bounds, not a total VM heap or wall-clock guarantee.
Changing a budget does not add support for an unsupported parser rule.
`input_bytes`, `nodes`, `depth` and `work` must be positive; the other numeric
budgets may be zero. Invalid options return `InvalidOptions` from parsing.

## query_options

```panack
pure query_options(): QueryOptions
```

**Parameters:** none. **Returns:** the following infallible defaults.

| Field | Type | Default | Meaning |
| --- | --- | ---: | --- |
| `selector_bytes` | `Nat` | 4,096 | Encoded selector bytes |
| `complexity` | `Nat` | 256 | Selector complexity |
| `compile_work` | `Nat` | 1,048,576 | Selector compilation work |
| `work` | `Nat` | 16,777,216 | Query/navigation/text work |
| `storage` | `Nat` | 65,536 | Temporary/result storage slots |
| `results` | `Nat` | 16,384 | Returned results |
| `output_bytes` | `Nat` | 1,048,576 | Extracted text bytes |

Each operation starts fresh counters. Errors leave the immutable tree usable.
Handle-list construction reserves three slots per result, and work of
`depth + count * (depth + 2)`, with `depth` the smallest integer for which
`2^depth >= count`; empty lists cost zero construction work. These are conservative
accounting units, not exact peak-memory measurements.

## select

Available on `Document`, `Fragment` and `Element`.

```panack
pure select(selector: Str, configuration: QueryOptions = query_options()): Result[[Element], QueryError]
```

**Parameters**

- `selector`: a selector in the supported grammar below.
- `configuration`: compilation, result, storage and execution bounds.

**Returns:** matching descendant elements, deduplicated in document order. The
receiver is excluded. No matches is `Ok([])`. Searches remain inside the receiver's
scope and exclude template contents until explicitly entered.

**Errors:** selector syntax/limits or query resource failures. Every selector group
must be valid; an unused group is not ignored.

```panack
products <- document.select("article.product")
```

## select_first

Available on `Document`, `Fragment` and `Element`.

```panack
pure select_first(selector: Str, configuration: QueryOptions = query_options()): Result[Option[Element], QueryError]
```

**Parameters:** `selector` and `configuration` have the same meanings as `select`.

**Returns:** the first matching descendant in document order, or `Ok(None())`.
Missing data is distinct from an invalid query. The receiver and template-content
exclusions are the same as `select`.

**Errors:** the same selector and query errors as `select`; the entire selector is
validated even when the first group already finds a match.

```panack
found <- document.select_first("h1") or problem { return Error(problem.render()) }
Some(title) <- found {
  // Use title here; the missing branch is an application decision.
} or {
  return Error("Missing page title")
}
```

## Supported selectors

| Form | Example | Meaning |
| --- | --- | --- |
| Tag or universal | `article`, `*` | Element local name or any element |
| ID or class | `#catalogue`, `.price` | Exact ID or class-token match |
| Attribute | `[href]`, `[rel="next"]` | Unqualified presence or quoted equality |
| Compound | `a.product[href]` | Conditions on the same element |
| Descendant or child | `main article`, `ul > li` | Ancestor or direct-parent relationship |
| Group | `h1, h2` | Union in document order, without duplicates |

Unicode and escaped identifiers are supported. Pseudo-classes, sibling
combinators, namespace selector syntax and unsupported attribute operators are
errors; do not assume browser selector coverage. HTML name matching is
ASCII-insensitive where applicable; foreign names retain case sensitivity.
There is one selector-based search API, not a separate `find` interface.

## identifier

```panack
pure identifier(value: Str, max_bytes: Nat = 4096): Result[Str, QueryError]
```

**Parameters**

- `value`: one literal tag, ID, class or attribute local name.
- `max_bytes`: maximum encoded UTF-8 output bytes.

**Returns:** an identifier that can be interpolated into one selector position.
It is not a complete-selector or HTML/attribute-value escaping function.

**Errors:** `InvalidIdentifier` for empty input or NUL, `SelectorLimit` for output
exhaustion. Offsets refer to the original identifier's UTF-8 bytes. An encountered
NUL wins at that scalar; a preceding limit failure stops processing earlier.

```panack
id <- html.identifier("order:1042") or problem { return Error(problem.render()) }
order <- document.select_first("#${id}") or problem { return Error(problem.render()) }
```

The helper produces `order\:1042`. Do not trim, decode or escape it again. The
completed selector still obeys its own limits, including added punctuation.
Simple and one-to-six-digit hexadecimal escapes are decoded; an optional whitespace
terminator can follow a hex escape, with CRLF counting as one terminator. Numeric
zero, surrogates and out-of-range escapes decode to U+FFFD. Raw NUL, a dangling
backslash and backslash-newline are errors. Bare `-` and `-1` need escaping.
Identifier assembly is O(B log B) time and O(B) live storage in the bounded
processed size B. A small cap inspects a bounded prefix of a large input.

## text

Available on `Document`, `Fragment` and `Element`.

```panack
pure text(configuration: QueryOptions = query_options()): Result[Str, QueryError]
```

**Parameters:** `configuration` bounds traversal and output.

**Returns:** concatenated descendant text with whitespace preserved and no inserted
separators. Template subtrees are excluded. This is tree text, not rendered text:
CSS visibility and application-specific script/style exclusions are not inferred.
The returned string does not retain the tree.

**Errors:** query work/storage/output limits and invalid internal tree/scope.

```panack
label <- heading.text() or problem { return Error(problem.render()) }
```

For section-owned text that must omit nested sections or scripts, traverse direct
children instead; the [playbook](https://github.com/sproates/panackelty/blob/next/docs/guides/HTML_PLAYBOOK.md) explains this distinction.

## children

Available on `Document`, `Fragment`, `Element` and `Node`.

```panack
pure children(configuration: QueryOptions = query_options()): Result[[Node], QueryError]
```

**Parameters:** `configuration` bounds work, temporary storage and result count.

**Returns:** immediate child nodes in order, including text and comments. It does
not flatten grandchildren. Template-content roots are accessed explicitly through
`template_content()`, not as ordinary children.

**Errors:** query work/storage/result limits or invalid internal tree/scope.

```panack
children <- section.children() or problem { return Error(problem.render()) }
```

## element_children

Available on `Document`, `Fragment`, `Element` and `Node`.

```panack
pure element_children(configuration: QueryOptions = query_options()): Result[[Element], QueryError]
```

**Parameters:** `configuration` has the same role as for `children`.

**Returns:** immediate element children only, preserving order; whitespace-only
text nodes and comments are omitted. Empty lists are successful.

**Errors:** the same bounds/tree failures as `children`.

```panack
items <- list.element_children() or problem { return Error(problem.render()) }
```

## as_node

Available on `Document`, `Fragment` and `Element`.

```panack
pure as_node(): Node
```

**Parameters:** none. **Returns:** the same position in the same tree, as a `Node`.
Document/fragment receivers produce their root node. Infallible; no copy of the
tree is required. Example: `root = document.as_node()`.

## Node.as_element

```panack
pure as_element(): Option[Element]
```

**Parameters:** none. **Returns:** `Some` only for an element node; roots, text,
comments, doctypes and processing instructions return `None`. Infallible.
Example: `Some(element) <- node.as_element() { print(element.name()) }`.

## Node.kind

```panack
pure kind(): Kind
```

**Parameters:** none. **Returns:** the node kind listed under types below.
Infallible. Example: `node.kind() == html.Kind.Text()`.

## name

Available on `Node` and `Element`.

```panack
pure name(): Str
```

**Parameters:** none. **Returns:** the stored local/kind-specific name; for a
processing instruction this is its target. It does not include a namespace prefix.
Infallible. Example: `element.name() == "section"`.

## namespace

Available on `Node` and `Element`.

```panack
pure namespace(): Namespace
```

**Parameters:** none. **Returns:** the stored namespace. Infallible. Check it when
an application should process only HTML rather than SVG/MathML integration content.
Example: `element.namespace() == html.Namespace.Html()`.

## Node.offset

```panack
pure offset(): Nat
```

**Parameters:** none. **Returns:** the stored original-input byte offset for the
node, including an insertion position for implied nodes. It is not a byte-length
or an exact source slice for a recovered subtree. Infallible. Example: `node.offset()`.

## Node.implied

```panack
pure implied(): Bool
```

**Parameters:** none. **Returns:** whether the parser inserted the node rather
than reading an explicit start token. Infallible. Example: `node.implied()`.

## Node.value

```panack
pure value(): Option[Str]
```

**Parameters:** none. **Returns:** text, comment content or processing-instruction
data, otherwise `None`. Unlike `text()`, it never concatenates descendants.
Infallible. Example: `Some(value) <- node.value() { print(value) }`.

## parent

Available on `Node` and `Element`.

```panack
pure parent(): Option[Node]
```

**Parameters:** none. **Returns:** the immediate parent, or `None` at a root.
Infallible. Template-fragment roots do not lead back to their owning template.
Example: `parent = element.parent()`.

## previous_sibling

Available on `Node` and `Element`.

```panack
pure previous_sibling(): Option[Node]
```

**Parameters:** none. **Returns:** the preceding sibling, including non-elements,
or `None`. Infallible. Example: `previous = element.previous_sibling()`.

## next_sibling

Available on `Node` and `Element`.

```panack
pure next_sibling(): Option[Node]
```

**Parameters:** none. **Returns:** the following sibling, including non-elements,
or `None`. Infallible. Example: `next = element.next_sibling()`.

## Element.attributes

```panack
pure attributes(): [Attribute]
```

**Parameters:** none. **Returns:** immutable attribute value data in retained order.
Infallible; the returned values do not retain a document backlink.
Example: `for attribute in element.attributes() { print(attribute.name) }`.

## Element.attribute

```panack
pure attribute(name: Str): Option[Str]
```

**Parameters:** `name` is the stored local name of an unqualified attribute.

**Returns:** `Some(value)` for an exact stored name in `NoNamespace`; `None` for
absence. `Some("")` means present but empty. This is not a selector. Infallible.
Example: `href = anchor.attribute("href") ?? ""`.

## Element.attribute_ns

```panack
pure attribute_ns(namespace: Namespace, name: Str): Option[Str]
```

**Parameters:** `namespace` selects the attribute namespace; `name` is its stored
local name without a prefix.

**Returns:** its exact stored value or `None`. Infallible; absent and empty remain
distinct. Example: `link = element.attribute_ns(html.Namespace.XLink(), "href")`.

## Element.template_content

```panack
pure template_content(): Option[Fragment]
```

**Parameters:** none. **Returns:** the separately owned content root of a template,
or `None`. Infallible. Enter it explicitly before querying template descendants.
Its `diagnostics()` is `None`; its tree mode is inherited from the owner.
Example: `content = template.template_content()`.

## diagnostics

```panack
// Document
pure diagnostics(): Diagnostics
// Fragment
pure diagnostics(): Option[Diagnostics]
```

**Parameters:** none. **Returns:** retained parse diagnostics, total count and
truncation status. A separately parsed fragment returns `Some`; a template view
returns `None`. Infallible. Example: `notes = document.diagnostics()`.

## mode

Available on `Document` and `Fragment`.

```panack
pure mode(): DocumentMode
```

**Parameters:** none. **Returns:** the tree's document mode. Infallible. A fragment
uses its context/owning tree mode. Example: `mode = document.mode()`.

## Document.doctype

```panack
pure doctype(): Option[Declaration]
```

**Parameters:** none. **Returns:** the retained doctype declaration or `None`.
Infallible. Missing, malformed and quirks-inducing declarations are distinguished
through metadata and diagnostics. Example: `declaration = document.doctype()`.

## QueryError.render

```panack
pure render(): Str
```

**Parameters:** none. **Returns:** a human-readable error. `Syntax` includes a
selector-byte label; other codes deliberately omit it because their offset may
be a tree position or zero. Infallible. Example: `problem.render()`.

## Types and errors

`Document`, `Fragment`, `Element` and `Node` are opaque. They cannot be constructed
or have their private fields inspected by application code. Each handle retains
the whole immutable tree; releasing the last handle releases that tree. No
explicit close is needed. Extracted strings/records do not retain the tree.

| Public value | Fields or variants |
| --- | --- |
| `Namespace` | `NoNamespace`, `Html`, `Svg`, `MathMl`, `XLink`, `Xml`, `Xmlns` |
| `Kind` | `DocumentRoot`, `Doctype`, `Element`, `Text`, `CommentNode`, `ProcessingInstruction`, `TemplateContent`, `FragmentRoot` |
| `DocumentMode` | `NoQuirks`, `LimitedQuirks`, `Quirks` |
| `Attribute` | `namespace: Namespace`, `prefix: Str`, `name: Str`, `value: Str` |
| `Declaration` | `name: Str`, `public_id: Option[Str]`, `system_id: Option[Str]`, `force_quirks: Bool` |
| `FragmentContext` | `namespace: Namespace`, `name: Str`, `attributes: [Attribute]`, `mode: DocumentMode`, `form_ancestor: Bool` |
| `Diagnostics` | `issues: [Diagnostic]`, `count: Nat`, `truncated: Bool` |
| `Diagnostic` | `code: DiagnosticCode`, `span: Span` |
| `Span` | `start: Position`, `end: Position` |
| `Position` | `offset: Nat` (zero-based byte), `line: Nat`, `column: Nat` (one-based) |
| `ParseError` | `kind: Problem`, `offset: Nat`, `detail: Str`; no public `render` method |
| `QueryError` | `code: Code`, `offset: Nat`, `detail: Str`; use `render()` |
| `CommentError` | `kind: CommentFailure`, `position: Position`; retained in a parse failure |

`Problem` variants are `InvalidOptions`, `InputLimit`, `NodeLimit`, `DepthLimit`,
`AttributeLimit`, `OutputLimit`, `WorkLimit`, `Unsupported`, `Syntax(Diagnostic)`
and `CommentError(CommentError)`. `CommentFailure` variants are `InvalidLimits`,
`InputLimit`, `OutputLimit`, `WorkLimit`, `NotComment` and `Syntax(Diagnostic)`.

Query `Code` variants are `Syntax`, `SelectorLimit`, `ComplexityLimit`,
`CompileLimit`, `WorkLimit`, `StorageLimit`, `ResultLimit`, `OutputLimit`,
`InvalidTree`, `InvalidScope` and `InvalidIdentifier`. Treat these typed categories
as the contract; `detail` is diagnostic prose, not a string-matching protocol.

Handle equality compares tree value and canonical position, including mode and
source-position metadata. Equal-looking siblings remain distinct; corresponding
handles from separately parsed equivalent trees may compare equal. Document
equality includes diagnostics/doctype metadata; fragment equality includes root
and optional diagnostics. Query history does not affect equality. Generic display
shows e.g. `Document(<opaque>)`. Equality/Map/Set costs are outside query budgets;
worker snapshots may copy a tree under their own transport limits.

## Supported behaviour and performance

The parser supports document recovery, named/numeric references, attributes,
formatting recovery, tables/fostering, forms/selects, SVG/MathML integration,
framesets, context-aware fragments, template contents and input diagnostics.
Template DOM patching (`<template for=...>`) returns `Unsupported`. There is no
JavaScript execution, CSS layout, browser DOM mutation or shadow-root instantiation.
The [conformance register](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-supported-conformance.md)
distinguishes tested subsets from general compatibility claims.

The accepted first version has a known speed limitation: the fixed 1,024-card
complete extraction takes about 1.55 seconds in the latest diagnostic run. The
historical matched comparison was about 45.8 times Beautiful Soup/lxml; that
external comparison was not rerun in the latest pass. Do not infer latency for
all pages or promise competitive speed. See the [recorded evidence](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-performance-feasibility.md).

## DiagnosticCode variants

These categories identify retained syntax/recovery diagnostics. Spans locate the
original input; their prose is not a replacement for the typed category. EOF
categories identify incomplete input; missing/unexpected categories identify the
recovery condition named by the variant. Not every malformed document produces
all applicable diagnostics: strict mode stops, and retained diagnostics are capped.

```panack
enum DiagnosticCode {
  AbruptClosingOfEmptyComment, EofInComment, NestedComment,
  IncorrectlyClosedComment, UnexpectedNullCharacter,
  ControlCharacterInInputStream, NoncharacterInInputStream, MissingSemicolonAfterCharacterReference, UnknownNamedCharacterReference,
  AbsenceOfDigitsInNumericCharacterReference, NullCharacterReference, CharacterReferenceOutsideUnicodeRange,
  SurrogateCharacterReference, NoncharacterCharacterReference, ControlCharacterReference, MissingDoctype,
  EofInTextElement, UnexpectedHeadElementAfterHead, EofInTag, EofInScriptHtmlCommentLikeText,
  EofBeforeTagName, InvalidFirstCharacterOfTagName, MissingEndTagName,
  IncorrectlyOpenedComment, CdataInHtmlContent, EofInCdata,
  UnexpectedEqualsSignBeforeAttributeName, UnexpectedCharacterInAttributeName,
  DuplicateAttribute, MissingAttributeValue, UnexpectedCharacterInUnquotedAttributeValue,
  MissingWhitespaceBetweenAttributes, UnexpectedSolidusInTag,
  EndTagWithAttributes, EndTagWithTrailingSolidus, UnexpectedEndTag, EofWithOpenElements,
  UnexpectedStartTag, UnexpectedContentAfterBody, UnexpectedTableContent,
  NonVoidHtmlElementStartTagWithTrailingSolidus, InvalidDoctype,
  EofInDoctype, MissingWhitespaceBeforeDoctypeName, MissingDoctypeName,
  InvalidCharacterSequenceAfterDoctypeName, MissingWhitespaceAfterDoctypePublicKeyword,
  MissingDoctypePublicIdentifier, MissingQuoteBeforeDoctypePublicIdentifier,
  AbruptDoctypePublicIdentifier, MissingWhitespaceBetweenDoctypePublicAndSystemIdentifiers,
  MissingWhitespaceAfterDoctypeSystemKeyword, MissingDoctypeSystemIdentifier,
  MissingQuoteBeforeDoctypeSystemIdentifier, AbruptDoctypeSystemIdentifier,
  UnexpectedCharacterAfterDoctypeSystemIdentifier, UnexpectedContentInHeadNoscript,
  EofInProcessingInstruction, InvalidFirstCharacterOfProcessingInstructionTarget,
  InvalidProcessingInstructionTarget, DisallowedProcessingInstructionTarget, InvalidNamespaceDeclaration,
  UnexpectedFramesetContent
}
```
