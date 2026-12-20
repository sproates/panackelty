# HTML reference

Use `html/document` to parse saved or fetched HTML, select elements and extract
application data. Parsing is pure and has no network dependency. For a complete
program, see the [HTML extraction guide](https://github.com/sproates/panackelty/blob/next/docs/guides/HTML_EXTRACTION.md).
Crawling is a separate [package](https://github.com/sproates/panackelty/blob/next/docs/reference/crawl.md).

```panack
import html/document as html
```

Add the `panackelty.html` package under the dependency alias `html`. The
[guide](https://github.com/sproates/panackelty/blob/next/docs/guides/HTML_EXTRACTION.md#setup)
shows project creation and dependency addition. Only `document` is an exported
module; implementation files are not supported imports.

## Supported behaviour

The parser repairs supported malformed HTML by default. Strict parsing reports
syntax errors instead. Neither mode promises complete HTML5 conformance. The
[conformance register](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-supported-conformance.md)
names supported cases and deliberate limits. Unsupported tree rules and exhausted
budgets return errors, never a successful partial tree. JavaScript execution, CSS
layout, browser DOM mutation, shadow roots and `<template for=...>` patching are
not supported. Beautiful Soup/Scrapy speed parity has not been achieved.

All functions and methods on this page are pure. Handle methods never mutate the
parsed tree. An error from one query leaves the handle usable for another query.
Code fragments below belong inside a function returning a compatible `Result`;
the guide supplies complete programs and error handling.

## parse

```panack
pure parse(source: Str, configuration: Options = options()): Result[Document, ParseError]
```

**Parameters:** `source` is decoded HTML text. `configuration` controls recovery,
scripting interpretation and resource bounds; see [Options](#options-type).
Decode input bytes explicitly before calling this function.

**Returns:** an immutable document, including implied structural elements,
document mode, doctype metadata and recovery diagnostics.

**Errors:** [ParseError](#parseerror-and-problem) for invalid options, syntax in
strict mode, unsupported behaviour or limits. Parsing and navigation preparation
share the same work budget. There is no partial document on failure.

```panack
document <- html.parse("<!doctype html><h1>Hello</h1>")
```

## parse_fragment

```panack
pure parse_fragment(source: Str, context: FragmentContext,
  configuration: Options = options()): Result[Fragment, ParseError]
```

**Parameters:** `source` is fragment text; `context` describes its existing
container, document mode and whether it has a form ancestor. The container is
not inserted into the result. `configuration` has the same role as in `parse`.

**Returns:** a fragment root with its own diagnostics. Context matters: table
content, raw text and foreign content are parsed according to their container.

**Errors:** the same categories as `parse`, including unsupported contexts.

```panack
context = html.FragmentContext(html.Namespace.Html(), "div", [],
  html.DocumentMode.NoQuirks(), false)
fragment <- html.parse_fragment("<p>Saved note</p>", context)
```

## options

```panack
pure options(): Options
```

**Parameters:** none. **Returns:** the default [Options](#options-type) value.
**Errors:** none. Use record updates to change only the limits you need.

```panack
configuration = { ..html.options(), input_bytes: 65536, nodes: 4096, depth: 64 }
```

## query_options

```panack
pure query_options(): QueryOptions
```

**Parameters:** none. **Returns:** default [QueryOptions](#queryoptions).
**Errors:** none. Each operation starts a fresh budget.

```panack
configuration = { ..html.query_options(), results: 100, output_bytes: 8192 }
```

## identifier

```panack
pure identifier(value: Str, max_bytes: Nat = 4096): Result[Str, QueryError]
```

**Parameters:** `value` is one literal name, ID or class value; `max_bytes` caps
the encoded UTF-8 output, not the full selector assembled around it.

**Returns:** selector identifier text which decodes to the original value.
This does not escape HTML, a whole selector or a quoted attribute value.
Do not trim, decode or escape its output again.

**Errors:** `InvalidIdentifier` for empty input or NUL; `SelectorLimit` when the
output would exceed the cap. Offsets refer to original UTF-8 bytes. No partial
string is returned. An earlier limit failure can precede a later NUL.

```panack
id <- html.identifier("order:1042")
found <- document.select_first("#${id}")
```

The resulting selector matches the literal ID `order:1042`. Interpolation alone
would give the colon selector meaning. Static selectors need no encoding helper.

## Selectors

Supported forms are tag and universal selectors, `#id`, `.class`, attribute
presence (`[href]`) and equality (`[role="note"]`), compounds, descendant and
child (`>`) combinators, and comma-separated groups. Pseudo-classes, sibling
combinators and other attribute operators are unsupported and return syntax
errors. HTML tag and unqualified attribute names match ASCII-insensitively;
foreign names are case-sensitive. IDs, classes and attribute values compare
exactly. Selector matching does not change with document mode and does not
implement browser quirks-mode matching.

Identifiers support Unicode, simple escapes and one-to-six-digit hex escapes
with an optional whitespace terminator. CRLF is one terminator. Numeric zero,
surrogates and out-of-range escapes decode to U+FFFD. Raw NUL, dangling escapes
and backslash-newline are syntax errors. Bare `-` and `-1` need escaping.
See the [identifier contract](https://github.com/sproates/panackelty/blob/next/docs/roadmap/records/html-selector-identifier-helper.md)
for the pinned Unicode ranges and differences from browser `CSS.escape`.

## select

**Receivers:** `Document`, `Fragment`, `Element`.

```panack
pure select(selector: Str, configuration: QueryOptions = query_options()): Result[[Element], QueryError]
```

**Parameters:** `selector` is a complete selector; `configuration` bounds its
compilation, traversal and result construction.

**Returns:** matching descendants in document order, deduplicated across groups.
The receiver itself is excluded. An empty array is success. Search stays inside
the receiver and excludes template contents until explicitly entered.

**Errors:** selector syntax or [query limits](#queryerror-and-code). The complete
selector is checked before traversal. No partial result is returned.

```panack
links <- document.select("article a[href]")
```

## select_first

**Receivers:** `Document`, `Fragment`, `Element`.

```panack
pure select_first(selector: Str, configuration: QueryOptions = query_options()): Result[Option[Element], QueryError]
```

**Parameters:** the selector and limits have the same meaning as for `select`.
**Returns:** the first match in document order, or `None()` when nothing matches.
Scope and template rules are identical to `select`.
**Errors:** invalid selector or exhausted query budgets. A match near the start
does not hide invalid syntax later in the selector.

```panack
found <- document.select_first("h1")
Some(heading) <- found { text <- heading.text() }
```

## text

**Receivers:** `Document`, `Fragment`, `Element`.

```panack
pure text(configuration: QueryOptions = query_options()): Result[Str, QueryError]
```

**Parameters:** `configuration` bounds traversal and UTF-8 output.
**Returns:** descendant text in tree order, preserving whitespace, without
invented separators and excluding template subtrees. Comments are not text.
This is tree text, not browser-rendered visible text; filtering scripts, styles,
hidden content and nested application records is the caller's choice.
**Errors:** work or output limits; no partial text.

```panack
label <- heading.text({ ..html.query_options(), output_bytes: 4096 })
```

## children

**Receivers:** `Document`, `Fragment`, `Node`, `Element`.

```panack
pure children(configuration: QueryOptions = query_options()): Result[[Node], QueryError]
```

**Parameters:** `configuration` bounds traversal, result count and storage.
**Returns:** immediate children in tree order, including text and comments;
empty is success. Template content is a separate fragment, not an ordinary child.
**Errors:** query budgets, without partial results.

```panack
children <- section.children()
for child in children {
  if child.kind() == html.Kind.Text() {
    Some(value) <- child.value() { print(value) }
  }
}
```

## element_children

**Receivers:** `Document`, `Fragment`, `Node`, `Element`.

```panack
pure element_children(configuration: QueryOptions = query_options()): Result[[Element], QueryError]
```

**Parameters:** `configuration` bounds the operation as for `children`.
**Returns:** immediate element children only, in tree order. Whitespace text and
comments are omitted; template contents remain separate. Empty is success.
**Errors:** query budgets, without partial results.

```panack
rows <- list.element_children()
```

## as_node

**Receivers:** `Document`, `Fragment`, `Element`.

```panack
pure as_node(): Node
```

**Parameters:** none. **Returns:** the same position as a node: a document root,
fragment root or element respectively. **Errors:** none.

```panack
root = document.as_node()
```

## Node.as_element

```panack
pure as_element(): Option[Element]
```

**Parameters:** none. **Returns:** `Some` for an element node and `None` for all
other kinds. The tree and position are preserved. **Errors:** none.

```panack
Some(element) <- node.as_element() { print(element.name()) }
```

## parent

**Receivers:** `Node`, `Element`.

```panack
pure parent(): Option[Node]
```

**Parameters:** none. **Returns:** the immediate parent, or `None` at a root.
A template-content root does not lead back to the owning template.
**Errors:** none.

```panack
Some(parent) <- element.parent() { kind = parent.kind() }
```

## previous_sibling

**Receivers:** `Node`, `Element`.

```panack
pure previous_sibling(): Option[Node]
```

**Parameters:** none. **Returns:** the previous sibling of any kind, including
text/comments, or `None` at the beginning or a root. **Errors:** none.

```panack
previous = element.previous_sibling()
```

## next_sibling

**Receivers:** `Node`, `Element`.

```panack
pure next_sibling(): Option[Node]
```

**Parameters:** none. **Returns:** the next sibling of any kind, or `None` at the
end or a root. **Errors:** none.

```panack
next = element.next_sibling()
```

## name

**Receivers:** `Node`, `Element`.

```panack
pure name(): Str
```

**Parameters:** none. **Returns:** the stored local name. HTML element names are
normalised by parsing; foreign names retain the parser's namespace adjustments.
For a processing instruction this is its target. Roots and text nodes may have
an empty name; use `Node.kind()` to interpret it. **Errors:** none.

```panack
if element.name() == "section" { sections = sections.append(element) }
```

## namespace

**Receivers:** `Node`, `Element`.

```panack
pure namespace(): Namespace
```

**Parameters:** none. **Returns:** the stored [Namespace](#namespaces-and-node-kinds).
Do not infer an HTML element merely from its name. **Errors:** none.

```panack
is_html = element.namespace() == html.Namespace.Html()
```

## Node.kind

```panack
pure kind(): Kind
```

**Parameters:** none. **Returns:** the [node kind](#namespaces-and-node-kinds).
**Errors:** none.

```panack
is_text = node.kind() == html.Kind.Text()
```

## Node.offset

```panack
pure offset(): Nat
```

**Parameters:** none. **Returns:** the parser-retained source byte offset.
Implied nodes carry construction positions, not a guarantee of a literal source
tag. This is not a full source span. **Errors:** none.

```panack
position = node.offset()
```

## Node.implied

```panack
pure implied(): Bool
```

**Parameters:** none. **Returns:** whether parsing inserted the node rather than
reading its explicit source form. **Errors:** none.

```panack
inserted = node.implied()
```

## Node.value

```panack
pure value(): Option[Str]
```

**Parameters:** none. **Returns:** text-node text, comment content or processing
instruction data. Elements, doctypes and roots return `None`. This does not
concatenate descendants; an empty stored value is `Some("")`. **Errors:** none.

```panack
Some(value) <- node.value() { print(value) }
```

## Element.attributes

```panack
pure attributes(): [Attribute]
```

**Parameters:** none. **Returns:** immutable attribute values in stored order,
including namespace and prefix metadata. An empty array means no attributes.
**Errors:** none.

```panack
for attribute in element.attributes() { print(attribute.name) }
```

## Element.attribute

```panack
pure attribute(name: Str): Option[Str]
```

**Parameters:** `name` is the stored local name, not a selector.
**Returns:** the unqualified attribute value, or `None` if absent. Present but
empty attributes return `Some("")`. Lookup does not case-fold the supplied name.
**Errors:** none.

```panack
Some(href) <- anchor.attribute("href") { print(href) }
```

## Element.attribute_ns

```panack
pure attribute_ns(namespace: Namespace, name: Str): Option[Str]
```

**Parameters:** `namespace` and `name` identify an attribute by namespace and
local name; do not include a textual prefix in `name`.
**Returns:** its value or `None`, preserving empty values. **Errors:** none.

```panack
link = element.attribute_ns(html.Namespace.XLink(), "href")
```

## Element.template_content

```panack
pure template_content(): Option[Fragment]
```

**Parameters:** none. **Returns:** a fragment view for a template with contents,
or `None` otherwise. Query it explicitly to enter the otherwise isolated subtree.
The view has no separate parse diagnostics. **Errors:** none.

```panack
Some(content) <- template.template_content() { items <- content.select("li") }
```

## diagnostics

```panack
// Document receiver
pure diagnostics(): Diagnostics
// Fragment receiver
pure diagnostics(): Option[Diagnostics]
```

**Parameters:** none. **Returns:** retained recovery notes, total count and
truncation flag. A separately parsed fragment returns `Some`; a template view
returns `None` because it has no independent parse operation. **Errors:** none.

```panack
notes = document.diagnostics()
if notes.truncated { print("Additional diagnostics were not retained") }
```

## mode

**Receivers:** `Document`, `Fragment`.

```panack
pure mode(): DocumentMode
```

**Parameters:** none. **Returns:** `NoQuirks`, `LimitedQuirks` or `Quirks`.
A template view inherits its owning document's mode. **Errors:** none.

```panack
mode = document.mode()
```

## Document.doctype

```panack
pure doctype(): Option[Declaration]
```

**Parameters:** none. **Returns:** retained declaration metadata, or `None`
when absent. The tree can contain a doctype node; this accessor supplies its
public/system identifiers. **Errors:** none.

```panack
Some(declaration) <- document.doctype() { print(declaration.name) }
```

## QueryError.render

```panack
pure render(): Str
```

**Parameters:** none. **Returns:** a readable diagnostic. Only syntax errors
label `offset` as a selector byte position. **Errors:** none.

```panack
matches <- document.select(selector) or problem { return Error(problem.render()) }
```

## Options type

`Options` is a record. All fields are required when constructing it directly.
Use `options()` and record updates to retain the defaults.

| Field | Default | Meaning |
| --- | --- | --- |
| `strict: Bool` | `false` | Refuse recoverable syntax errors instead of repairing them |
| `input_bytes: Nat` | 1,048,576 | UTF-8 source byte cap |
| `nodes: Nat` | 65,536 | Parsed nodes and prepared navigation entries |
| `depth: Nat` | 256 | Tree depth cap |
| `attributes: Nat` | 65,536 | Attribute budget |
| `output_bytes: Nat` | 1,048,576 | Retained text/output byte budget |
| `work: Nat` | 67,108,864 | Shared parser and preparation work units |
| `diagnostics: Nat` | 64 | Maximum retained diagnostics; total count is separate |
| `scripting: Bool` | `false` | HTML scripting-mode parsing, especially `noscript`; never executes scripts |

Limits are logical accounting bounds, not wall-clock or whole-process memory
promises. Increasing input size alone may expose another limit. Retaining many
independent documents or handles also retains memory outside one operation's budget.
`input_bytes`, `nodes`, `depth` and `work` must be positive. Zero attributes,
output bytes or retained diagnostics are valid budgets, not disabled limits.

## QueryOptions

| Field (`Nat`) | Default | Meaning |
| --- | --- | --- |
| `selector_bytes` | 4,096 | Complete UTF-8 selector bytes |
| `complexity` | 256 | Compiled selector complexity |
| `compile_work` | 1,048,576 | Selector compilation work |
| `work` | 16,777,216 | Traversal and result construction work |
| `storage` | 65,536 | Logical temporary/result storage slots |
| `results` | 16,384 | Result-count cap |
| `output_bytes` | 1,048,576 | Extracted UTF-8 text cap |

`select` and child-list methods reserve three slots per returned handle and
`depth + count * (depth + 2)` construction work, where `depth` is the smallest
integer for which `2^depth >= count`; zero results cost zero construction work.
These are accounting units, not exact heap bytes. Every operation starts fresh.

## Opaque handles and lifetime

`Document`, `Fragment`, `Node` and `Element` are opaque. Use factories and methods;
callers cannot construct them or access their fields. A handle retains its whole
immutable tree even after the original document variable leaves scope. There is
no explicit close; releasing the last handle releases the tree. Extracted strings
and application records containing only data do not retain a tree backlink.

Equality compares tree value and canonical position, including document mode and
retained source positions. Equal-looking siblings can be distinct; corresponding
handles from separately parsed equivalent trees can compare equal. Document
metadata and fragment diagnostics participate too. Query history does not.
`Node` and `Element` remain different nominal types. Generic display shows, for
example, `Element(<opaque>)`. Equality, Map/Set keys and worker snapshots have
ordinary language costs outside query budgets; snapshots may copy the tree.

## Namespaces and node kinds

`Namespace` variants: `NoNamespace`, `Html`, `Svg`, `MathMl`, `XLink`, `Xml`, `Xmlns`.
`Kind` variants: `DocumentRoot`, `Doctype`, `Element`, `Text`, `CommentNode`,
`ProcessingInstruction`, `TemplateContent`, `FragmentRoot`.
`DocumentMode` variants: `NoQuirks`, `LimitedQuirks`, `Quirks`.
Construct enum values with parentheses, for example `html.Kind.Text()`.

`Attribute { namespace: Namespace, prefix: Str, name: Str, value: Str }` keeps
namespace, source/normalised prefix, local name and decoded value separately.
`Declaration { name: Str, public_id: Option[Str], system_id: Option[Str],
force_quirks: Bool }` preserves absent versus empty identifiers and the parser's
force-quirks flag.

`FragmentContext { namespace: Namespace, name: Str, attributes: [Attribute],
mode: DocumentMode, form_ancestor: Bool }` describes the existing container and
its form ancestry, not a node to insert. `form_ancestor` changes form parsing;
`mode` supplies the enclosing document mode.
Context namespaces must be `Html`, `Svg` or `MathMl`. The local name must be
nonempty and contain no NUL, ASCII whitespace, `<`, `>` or `/`. HTML context
names must also contain no ASCII uppercase letters. Invalid contexts return
`InvalidOptions`; they are not silently normalised for the caller.

## ParseError and Problem

`ParseError { kind: Problem, offset: Nat, detail: Str }` gives the category,
source byte position and explanation. It has no public `render()` method;
use `detail`, optionally retaining `kind` and `offset` as structured data.

`Problem` variants are `InvalidOptions`, `InputLimit`, `NodeLimit`, `DepthLimit`,
`AttributeLimit`, `OutputLimit`, `WorkLimit`, `Unsupported`, `Syntax(Diagnostic)`
and `CommentError(CommentError)`. Syntax diagnostics retain their original span.
The nested `CommentError { kind: CommentFailure, position: Position }` uses
`InvalidLimits`, `InputLimit`, `OutputLimit`, `WorkLimit`, `NotComment` or
`Syntax(Diagnostic)`. These types describe parser failures; they do not export
an independent comment-scanning API.

## QueryError and Code

`QueryError { code: Code, offset: Nat, detail: Str }` has these codes:
`Syntax`, `SelectorLimit`, `ComplexityLimit`, `CompileLimit`, `WorkLimit`,
`StorageLimit`, `ResultLimit`, `OutputLimit`, `InvalidTree`, `InvalidScope`,
`InvalidIdentifier`. Syntax offsets identify selector UTF-8 bytes. Other offsets
may be a tree position or zero, so must not be presented as source-byte offsets.
Opaque factory-created handles prevent callers supplying arbitrary internal trees.

## Diagnostics and source positions

`Diagnostics { issues: [Diagnostic], count: Nat, truncated: Bool }` separates
retained notes from the total encountered. `Diagnostic { code: DiagnosticCode,
span: Span }` uses `Span { start: Position, end: Position }` and
`Position { offset: Nat, line: Nat, column: Nat }`: zero-based UTF-8 byte offset,
with one-based lines and character columns. Spans refer to the
original input, including after recovery.

`DiagnosticCode` variants are listed here so callers can match them without
importing tokenizer internals:

```text
AbruptClosingOfEmptyComment, EofInComment, NestedComment,
IncorrectlyClosedComment, UnexpectedNullCharacter, ControlCharacterInInputStream,
NoncharacterInInputStream, MissingSemicolonAfterCharacterReference,
UnknownNamedCharacterReference, AbsenceOfDigitsInNumericCharacterReference,
NullCharacterReference, CharacterReferenceOutsideUnicodeRange,
SurrogateCharacterReference, NoncharacterCharacterReference,
ControlCharacterReference, MissingDoctype, EofInTextElement,
UnexpectedHeadElementAfterHead, EofInTag, EofInScriptHtmlCommentLikeText,
EofBeforeTagName, InvalidFirstCharacterOfTagName, MissingEndTagName,
IncorrectlyOpenedComment, CdataInHtmlContent, EofInCdata,
UnexpectedEqualsSignBeforeAttributeName, UnexpectedCharacterInAttributeName,
DuplicateAttribute, MissingAttributeValue, UnexpectedCharacterInUnquotedAttributeValue,
MissingWhitespaceBetweenAttributes, UnexpectedSolidusInTag, EndTagWithAttributes,
EndTagWithTrailingSolidus, UnexpectedEndTag, EofWithOpenElements, UnexpectedStartTag,
UnexpectedContentAfterBody, UnexpectedTableContent,
NonVoidHtmlElementStartTagWithTrailingSolidus, InvalidDoctype, EofInDoctype,
MissingWhitespaceBeforeDoctypeName, MissingDoctypeName,
InvalidCharacterSequenceAfterDoctypeName, MissingWhitespaceAfterDoctypePublicKeyword,
MissingDoctypePublicIdentifier, MissingQuoteBeforeDoctypePublicIdentifier,
AbruptDoctypePublicIdentifier, MissingWhitespaceBetweenDoctypePublicAndSystemIdentifiers,
MissingWhitespaceAfterDoctypeSystemKeyword, MissingDoctypeSystemIdentifier,
MissingQuoteBeforeDoctypeSystemIdentifier, AbruptDoctypeSystemIdentifier,
UnexpectedCharacterAfterDoctypeSystemIdentifier, UnexpectedContentInHeadNoscript,
EofInProcessingInstruction, InvalidFirstCharacterOfProcessingInstructionTarget,
InvalidProcessingInstructionTarget, DisallowedProcessingInstructionTarget,
InvalidNamespaceDeclaration, UnexpectedFramesetContent
```
