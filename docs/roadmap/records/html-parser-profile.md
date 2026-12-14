# HTML parser profile and offline toolkit

14 December 2026. Proposed decisions for batch 1 of the
[HTML/crawl plan](html-crawl-implementation-readiness.md#delivery-sequence-and-acceptance-gates),
under RM#191 / GI#789. These recommendations make the parser work concrete;
they are not claims of implemented support or owner acceptance.

## Recommended scope

Use one deterministic HTML parsing profile, with an immutable result and pure
queries. Implement the parser in Panackelty, using existing text/byte operations
and measured internal builders. This makes saved-page extraction a useful test
of the language without depending on the crawler or a foreign parser at runtime.
Do not select a native dependency merely to avoid an unmeasured implementation
problem. If a representation or performance probe exposes a substantial gap,
record that evidence and compare a targeted improvement with a parser dependency
before changing the implementation approach.

The standards reference is the [WHATWG HTML parsing model](https://html.spec.whatwg.org/multipage/parsing.html).
Its tokenizer and tree-construction rules cover malformed input as well as clean
markup. HTML parsing is distinct from XML parsing, browser rendering and full
authoring-conformance validation. This design adopts that separation.

| Area | Proposed first usable toolkit |
| --- | --- |
| Input | Already decoded `Str`; no fetching, encoding guessing or script execution |
| Documents | Full document parsing, including implied document structure and document mode |
| Recovery | Standard tokenisation and tree construction, including malformed nesting, tables and formatting reconstruction |
| Content | Character references, comments, doctype, raw text, script text, templates and SVG/MathML integration |
| Fragments | Explicit context-sensitive fragment parsing; never treat a fragment as a full document accidentally |
| Scripting flag | Disabled consistently, including `noscript` interpretation; no configurable active-browser behaviour in the first profile |
| Queries | Navigation, tag searches, attributes/text and the declared initial CSS subset from the main draft |
| Outside this profile | JavaScript/DOM mutation during parsing, rendering, custom-element execution, XML/XPath, editing/serialization and byte-encoding detection |

Tables, templates and foreign content aren't optional shortcuts in the first
general HTML claim. Internal development slices may support less, but must state
their limits and cannot be accepted as the general offline toolkit. The parser
must not return a plausible but knowingly incorrect successful tree for an
unimplemented construction. Development failures need explicit diagnostics.

`parse(Str)` never reinterprets text because of a `<meta charset>` declaration.
The offline application decodes bytes explicitly before parsing. The crawler's
future decoding layer must choose and document BOM/header/meta precedence and
supported encodings separately; this profile doesn't settle that policy.

## Permissive and strict are the same parser

Keep the concise `html.parse(source): Result[Document,ParseError]`. A successful
document owns bounded recovery diagnostics. Recommended configuration spelling:

```text
document <- html.parse(source, options: html.options(mode: html.Strict()))
```

`html.options` is a proposed pure constructor with named parameter defaults.
It produces a complete options value; it does not depend on partial record
literals. `parse` validates its limits before building a tree. No new syntax or
record-field default mechanism is selected by this API.

| Situation | Permissive | Strict |
| --- | --- | --- |
| No parse error | Return the document | Return the same tree and document mode |
| Recoverable parse error | Follow recovery rules; retain diagnostics up to the configured cap | Return the first encountered syntax diagnostic; expose no partial document |
| Valid omitted tags | Parse normally | Parse normally; omission alone is not an error |
| Resource limit or invalid configuration | Return an explicit error | Return an explicit error |

Strictness covers errors raised by both tokenisation and tree construction in
the chosen profile. It does not mean all elements need explicit closing tags,
and it doesn't validate accessibility, application schemas or all HTML authoring
rules. For example, document parsing without a required doctype can fail in
strict mode; a valid fragment does not acquire a doctype requirement. Use the
fragment API for snippets rather than silently relaxing document rules.

Proposed error categories are syntax, invalid options, input limit, tree limit
and work limit. Keep stable structured codes and positions separate from rendered
messages. Diagnostics in a permissive result expose retained entries, total
encountered errors and whether detail was truncated. A zero detail cap may omit
entries but must not hide that recovery occurred. Reaching the diagnostic cap
doesn't stop parsing or turn a recovered document into a clean one.

Strict mode stops at the first error in algorithm execution order. It needn't be
the leftmost source position, because tree construction can diagnose an earlier
token after additional input. A limit reached first is a limit error; it must
not be relabelled as malformed HTML.

## Positions and bounded work

Use zero-based half-open UTF-8 byte spans into the original supplied `Str`.
Display positions use one-based lines and Unicode-scalar columns, not grapheme
or terminal widths. CRLF is one line break; lone CR and LF also advance the line.
Normalisation during parsing must retain a mapping to original offsets.
EOF diagnostics use a zero-width span at the end of input. Where the algorithm
identifies a token rather than one offending character, report that token's
source span and describe the precision honestly.

The first public model promises source positions for diagnostics, not a lossless
source map for every node. Implied, reconstructed and moved nodes do not always
have one contiguous source span. Source-preserving editing is outside this
milestone; don't invent spans to make that feature appear available.

Options must bound input bytes, created nodes, attributes, retained text/attribute
bytes, tree depth, diagnostic detail and parser work. Counts include temporary
parser structures such as open elements and active formatting entries. Charge
reprocessing, character-reference lookup and formatting/table repair to the work
budget; input size alone doesn't establish bounded processing cost. Tree
construction failure returns no usable partial document.

Before implementation acceptance, publish measured defaults and their units
using ordinary pages and adversarial fixtures. Limit values cannot be zero or
unlimited accidentally: each option defines whether zero disables retained
detail or is invalid. Ordinary resource limits must be fallible outcomes, not
VM traps. These are framework bounds, not a promise that an application retaining
arbitrarily many documents has bounded total memory.

## Document model and query semantics

Recommend one immutable indexed node arena shared by its document and handles.
Nodes represent document/fragment roots, elements, text, comments and doctype.
Store parent/child/sibling relationships as validated internal indices, avoiding
recursive copies or strong-reference cycles. An element handle retains the
arena; dropping the original document must not invalidate it. Queries return
handles into that arena rather than copies of entire subtrees.

Elements retain namespace and local name, with ordered attributes and their
namespaces. Attribute lookup distinguishes absent from present-but-empty. The
tree reflects parser normalisation and duplicate-attribute recovery, not the
original spelling of every token. Expose document mode for inspection even
though the toolkit doesn't render.

Public constructors must not permit an index from one document to be attached
to another. Don't expose bare indices as globally unique node identities.
Within one document, traversal and selector deduplication use node indices.
Cross-document equality must follow Panackelty's existing value semantics; no
random IDs, process-global counter or observable allocation identity is added to
a pure parser. The representation probe must establish encapsulation, equality
behaviour and retention using current language capabilities before freezing the
public handle types. If opaque handles require a new facility, identify that
specific gap rather than silently exporting forgeable records.

Ordinary child/descendant navigation excludes the receiver. Document searches
start at its children. Parent and sibling navigation returns `Option`; empty
collections are ordinary successful results. Template contents have a separate
fragment root and an explicit access operation; normal descendant searches and
`text()` don't implicitly cross into it. This avoids hidden template products
appearing in a catalogue search. Fragment roots similarly have no invented
document element.

`text()` concatenates descendant text in tree order, including script/style text
when those elements are in the selected subtree. It inserts no separators and
doesn't collapse whitespace beyond parsing normalisation. Comments and doctype
contribute no text. A later cleaned-text operation needs an explicit name and
rules; it must not silently change this primitive.

Fragment parsing takes an explicit context element from a document, so namespace,
document mode and relevant ancestor/form state are available. It returns an
independent fragment and leaves the context document unchanged. A convenience
context constructor can follow once its defaults are specified; a tag name alone
must not silently pretend to describe every context. Test `tbody`, `select`,
`textarea`, template and foreign contexts, not only a neutral `div`.

## Offline authoring target

Proposed API notation, not an executable example. Error conversion stays explicit
at the application's boundary. This pure helper can be used with an explicitly
decoded file or with an in-memory fixture, without importing `crawl`.

```text
import html as html

record Link { label: Str, address: Str }

pure links(source: Str): Result[[Link],Str] {
  document <- html.parse(source) or problem {
    return Error(problem.render())
  }
  mut found: [Link] = []
  for anchor in document.find_all("a") {
    Some(address) <- anchor.attribute("href") {
      found = found.append({ label: anchor.text(), address: address })
    }
  }
  Ok(found)
}
```

This returns raw attribute addresses. Resolving them against a file or URL and
honouring document base information remains a separate operation. The helper
chooses to tolerate recovery; applications requiring clean source use strict
options or inspect `document.diagnostics()` before extracting.

## Reproducible acceptance

The [html5lib test repository](https://github.com/html5lib/html5lib-tests) now
directs tree-construction maintenance to Web Platform Tests. Pin both inputs;
don't assume an old html5lib checkout remains the current tree corpus.

| Corpus | Selected revision and scope |
| --- | --- |
| Tokenisation | [html5lib-tests `c5495c53`](https://github.com/html5lib/html5lib-tests/tree/c5495c539ca8a79c3c5107f5f14010bcff9a35d5/tokenizer), following its fixture format and input preprocessing requirements |
| Tree construction | [WPT `914ed2a2`](https://github.com/web-platform-tests/wpt/tree/914ed2a2d461c65f1639db5cee112107ba6fffb3/html/syntax/parsing/resources), including document and context-fragment `.dat` cases applicable to the profile |
| Application and limits | Repository-owned catalogue/link pages, recovery examples, Unicode positions, retained handles, deep/wide trees, oversized values and exhausted work budgets |

No corpus is vendored or executed by this documentation change. The implementation
batch must record source paths, hashes and licence notices, and create a case
inventory before selecting tests. Each case is applicable, excluded by a named
profile boundary, or an unresolved discrepancy. Run all applicable cases and
report every exclusion. Script execution and `document.write` harness behaviour
are outside scope, but script-text tokenisation and disabled-scripting cases are
not. Pending-spec-change and encoding-only cases need explicit classification.
Unrepresentable Unicode fixture inputs must be accounted for at the `Str`
boundary, not silently coerced or omitted.

Compare expected trees, namespaces, attributes and template/fragment boundaries;
compare tokenizer diagnostics where the corpus supplies them. Add local tests
for tree-construction diagnostics, strict first-error behaviour and original
source positions. Beautiful Soup comparisons must pin its parser backend too:
[its documentation explains](https://www.crummy.com/software/BeautifulSoup/bs4/doc/#differences-between-parsers)
that malformed input can produce different trees with different backends.
Corpus expectations and the selected profile remain the correctness authority.

Build in three internal steps: tokenizer and diagnostics; tree construction and
fragment handling; offline navigation/query extraction. Each step carries its
relevant tests. Before accepting the offline toolkit, run source and saved-v10
examples on supported native platforms and measure parser/query time and peak
memory, including scaling and retained-handle release. Compare a shared arena
with repeated whole-tree copying; don't assume persistent arrays make building
a large tree cheap. No crawler route, network grant or sink probe gates this work.

## Remaining decisions and status

The next bounded implementation preparation is a representation/options authoring
probe and corpus inventory. It must verify encapsulation, arena sharing and
release, pure API expressibility and the fragment context shape. Numeric defaults
and a CSS-subset semantics table remain acceptance work for the offline toolkit.
Those are narrower tasks than selecting another concurrency mechanism.

This record advances design only. The original 10/25/20/25/10/10 programme weights
and 0/100 accepted HTML/crawl delivery remain unchanged. No release allocation,
website publication, runtime dependency or new language feature is authorised
by the proposal. Documentation and local-link checks apply; parser correctness
and performance remain untested until implementation.
