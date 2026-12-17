# Extract a saved page

This development example reads a local UTF-8 HTML file, parses its supported
structure and prints the first title plus links in document order. Link text
includes nested text and excludes comments. An empty `href` is retained; an
anchor without `href` is omitted. Targets are decoded attribute values, not
resolved or fetched URLs.

Run from the repository root with its development compiler:

```sh
PANACKELTY_BOOTSTRAP_ROOT="$PWD" ./bin/panack \
  examples/html/extract_saved_page/main.panack \
  tests/fixtures/html_document/page.html
```

The explicit root enables imports from the repository's internal `packages/html/src`
component. This is not an installed `html` package or a stable public API.

```text
Title: A small guide to Jerez & Cádiz
a walk in Jerez -> [/jerez?day=1&walk=yes]
Cádiz ☀ -> [/cadiz]
This page -> []
Diagnostics: 0
```

The [component contract](../../../packages/html/src/README.md) lists the supported subset
and development restrictions. The parser accepts omitted document wrappers,
simple omitted paragraph/list-item endings and the full named-reference table.
Try `tests/fixtures/html_document/ordinary.html` for these cases. A missing
doctype selects quirks mode with a diagnostic. The `scripts.html` fixture shows
inert script text, including apparent links and embedded JSON. Script contents
are retained without execution or external fetching. Tables, formatting recovery, embedded SVG/MathML and template contents are supported.
Fragments, framesets and remaining input-character recovery are still unfinished.

The `malformed-openings.html` fixture demonstrates recoverable invalid openings
and declaration comments, preserving real link extraction and diagnostic counts.
The `attributes.html` fixture recovers malformed attributes and preserves the first
`href` when a duplicate follows. Its four diagnostics cover duplication, missing
whitespace, a misplaced solidus and a missing value. Processing instructions are inert distinct nodes; formatting and table tree
repair are supported within the documented subset.

The example limits input to 64 KiB, 4,096 nodes, depth 64, 1,024 attributes,
64 KiB of retained names/values/text, 16,777,216 parser work units and 16 retained
diagnostics. Extraction gets 1,048,576 work units. These are explicit example
settings, not measured public defaults or whole-process memory guarantees.

`tests/fixtures/html_document/semantic-page.html` demonstrates header/navigation,
main/article/section, figure/caption, aside, footer/address and preformatted markup.
The complete-output check requires all five links in source order, including
leading spaces in the preformatted link text. Input and embedded resources remain
inert parsed nodes; this example does not fetch them.

`recovered-endings.html` demonstrates structural end-tag and EOF recovery. It
retains two link results while reporting three diagnostics: an intervening span,
an unmatched structural end tag and elements still open at EOF.

`definition-list.html` extracts links from a glossary with omitted dt/dd endings
and a recovered consecutive heading. The output retains both guide links and
reports the single heading-start diagnostic.

`inline-elements.html` extracts a highlighted guide link and a keyboard-shortcut
link from trip notes containing time, abbreviation and inserted/deleted text.
Nested inline text is retained in link order, with no diagnostics.

`tree-order.html` retains text added to an earlier anchor after an early body end
and an outer comment. Complete-output checks require `ABCD`, then the independent
`E` link, and both recovery diagnostics.

`tests/fixtures/html_document/formatting.html` demonstrates formatting recovery.
An anchor closed implicitly by a paragraph end is reconstructed for later text,
so extraction returns two links with the same target and their respective text.
The fixture also crosses bold/italic end tags and reports two syntax diagnostics.
This covers reconstruction, not full adoption-agency tree moves or nested anchors.

`adoption.html` demonstrates both subtree repair and nested-anchor recovery.
An anchor crossing a div yields separate `First` and `Second` links to `/one`;
a later nested anchor yields `Last` and `Next` with their own targets. The complete
output includes all four links and two diagnostics. Tables, templates and foreign
content have their own fixtures below.

`markers.html` retains an outer anchor across an object containing an independent
inner anchor. A button closes through a link without clearing its formatting
entry, which reconstructs for the following text. The transcript contains four
links and one diagnostic. Objects/applets are inert nodes: the parser neither
loads their resources nor executes embedded code.

`tables.html` covers captions, omitted cells and nested tables, returning five
ordered links and one diagnostic. `foster.html` places an anchor directly inside
a table; recovery moves it before the table and reconstructs it around later
text. Its four links appear in document order (`A`, `C`, `B`, `D`), with three
grouped table-content diagnostics. This is the order of the recovered tree,
which can differ from the source order.

`forms.html` retains links before and after a misnested form end, then a link
inside a table cell. It also includes a table form, a hidden input and an
ordinary input. The three links retain document order, with four diagnostics.
This demonstrates tree recovery; the example does not submit forms.

`select.html` retains links inside three options, including a select recovered
from a table context. Its transcript checks `Red`, `Blue` and `Green` in tree
order and six table-content diagnostics. Select content follows the current
body-based HTML rules; ordinary child elements are retained.

The `body-families.html` fixture demonstrates menu navigation, media fallback,
ruby pronunciation text and a link directly inside a list. Extraction retains
all descendant text, including ruby fallback parentheses; it does not fetch media
or imitate browser visual presentation. See the [body-element record](../../../docs/roadmap/records/html-body-element-recovery.md).

The `generic-text.html` fixture finds a link inside a custom element and excludes
apparent links inside iframe/noembed/noframes raw text and plaintext. No custom
constructors execute and no embedded resource is fetched. Plaintext retains its
ordinary EOF diagnostic because it has no closing-tag syntax.

The `foreign.html` fixture mixes an SVG diagram and a MathML formula with HTML.
Their HTML integration points contain normal links, so the output includes
`/diagram`, `/formula` and the ordinary `/next` link. The SVG title and anchor
remain in the parsed tree but are not mistaken for the document title or HTML
links. No diagram, script or external resource is executed or fetched.

The `templates.html` fixture retains nested template content and a template row
inside a table. Its output includes only the visible title and links. A template
inside a visible anchor contributes no text to that anchor. Templates are parsed
without instantiation, script execution or shadow-root creation.
