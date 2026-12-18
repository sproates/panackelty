# HTML navigation and selectors

RM#191 / GI#789. Internal implementation; delivery takes effect on validated
integration of [PR #869](https://github.com/sproates/panackelty/pull/869).

Parsed documents and fragments can now be queried for elements and text rather
than being limited to the original title/link extraction example. The internal
`packages/html/src/query.panack` module accepts the parser's nodes and a subtree index.
It returns document-local indices. These are development data, not the proposed
public `Document`/`Element` handles. Module-private representation remains an
unresolved language-design prerequisite for those handles; this work does not
select a privacy syntax or substitute publicly forgeable records for them.

## Behaviour

- `find` and `find_all` take a literal tag name; `select_first` and `select`
  accept selectors. First-result operations return zero or one index.
- The selector subset includes tag names, `*`, IDs, classes, attribute presence
  and quoted equality, compounds, descendant/child combinators and comma groups.
  Identifiers use ASCII letters, underscore or hyphen initially, then those
  characters or digits. Quoted values may contain Unicode. Escapes, namespace
  prefixes, pseudo-classes, other combinators/operators and ASCII control bytes/DEL
  in quoted values are rejected with a selector byte offset. This is an explicit
  subset, not a claim of full CSS selector conformance.
- HTML element and unqualified attribute names compare ASCII-insensitively.
  Foreign names are exact. Attribute values, IDs and class tokens are exact in
  every document mode, including quirks. Class boundaries use HTML whitespace.
  Namespace-qualified attributes do not match unqualified attribute selectors.
- Searches exclude the receiver, include descendants in document order and
  deduplicate selector groups. The receiver can satisfy an ancestor part of a
  selector, but ancestors outside the scope cannot. Descendant matching retains
  alternative ancestors when a later child constraint requires backtracking.
- Ordinary queries, children and text do not enter template contents.
  `template_content` explicitly obtains the fragment scope. Its parent navigation
  stops there. Searching within that scope excludes nested template contents.
- `children` and `relative` include text/comments and other ordinary node kinds.
  Relative navigation supports parent, previous sibling and next sibling.
- `text` concatenates descendant text exactly, including script/style data,
  without inserted separators or whitespace normalisation. Comments, processing
  instructions, doctypes and template contents contribute no text.

## Bounds and representation

Each operation has fresh deterministic work accounting. Selector UTF-8 bytes,
selector complexity, compilation work, traversal/matching work, collection
storage, result count and text output bytes have independent limits. Errors
are explicit and never a successful partial result. `select_first` validates
the entire selector before touching the tree; a later invalid group cannot be
hidden by an early match.

Compilation reserves four units per selector byte for scanning and text copying,
then charges collection copies. Complexity counts compound parts and their
qualifiers. The storage limit bounds plan complexity and each retained search
or result collection. Matching charges node visits, name/value byte comparisons
and collection copies. Text charges UTF-8 output and concatenation copying.
These are reproducible logical costs, not elapsed-time limits. Defaults are
4,096 selector bytes, 256 complexity units, 1,048,576 compile units,
16,777,216 query units, 65,536 collection entries, 16,384 results and
1,048,576 text bytes. They are development defaults, not comparative acceptance.

Each operation checks root, parent, depth and container invariants
before indexing caller-provided internal records. A charged order index supports
valid creation-order arenas whose subtrees are not contiguous, preserving
original node IDs; natural preorder avoids that allocation. Indices belong only to that
particular node array; they are not durable identities. This validation is not
an opaque-handle or provenance guarantee. No public package is installed.

## Evidence and remaining work

The focused query suite covers scopes, ordering/deduplication, mixed
child/descendant backtracking, templates, namespaces/case, recovered trees,
malformed selectors/trees, resource limits and repeatability after failure.
The complete `examples/html/query_saved_page` program reads a local file and
accepts a selector, with source and saved-bytecode output/error-path checks.
Final validation and exact-head acceptance are recorded in
[PR #869](https://github.com/sproates/panackelty/pull/869). The local focused
session is retained under `build/html-query-final/coverage`; it is not a
published whole-project coverage claim.

The parser itself is unchanged. Queries add work only when invoked; independent
compiler inputs and bootstrap artifacts remain unchanged. Public handles,
packaging, broader conformance, crawler implementation and comparative
acceptance remain open. No website publication is included: this internal API
is not part of the site's released standard-library contract.

## Review

Independent review found that valid parser results are not always contiguous
preorder. The implementation now builds a charged order index only when needed,
retaining original IDs. Regression checks cover fragment foster fallback and
late retained-head insertion, including a scope whose preorder position differs
from its index, plus nested template exclusion. The follow-up review found no
remaining blocker. All 19 focused groups pass after the correction.

The source-coverage inventory explicitly records the new internal module. Its
reviewed manifest hash changes; existing published measured modules, exclusions
and assertion sessions do not. The initial policy check correctly rejected the
unreviewed manifest hash; the updated policy check passes.
