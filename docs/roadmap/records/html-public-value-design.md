# Public HTML values and private record representation

17 December 2026. RM#191 / GI#789. **Language direction approved; detailed design
remains subject to implementation review**, following
[PR #869](https://github.com/sproates/panackelty/pull/869). No new syntax, compiler
behaviour, bytecode version or public package is implemented by this document.
The owner selected this design work after the internal parser/query milestone.
The owner approved the `pub opaque record` direction: callers can name and use
the exported type through its public API, while fields and construction remain
private to its defining module. This approval does not settle every compiler or
bytecode detail below, or claim that the feature is implemented.

The goal is a convenient `html` API whose documents and elements remain valid
when retained, cannot be assembled from arbitrary node indices in ordinary source
code, and do not copy a whole tree on every navigation operation. This continues
the [representation comparison in draft PR #790](https://github.com/sproates/panackelty/blob/7daba5eef0f976699e53cdc9c4b6c23929de0c11/docs/roadmap/records/html-representation-choice.md).
That comparison's public-data and closure alternatives remain rejected as the
recommended representation, not as inherently unusable language features.

## Recommended language feature

Add **whole-record opacity**, spelled `pub opaque record`:

```text
record Tree { nodes: [StoredNode], mode: DocumentMode }

pub opaque record Document { tree: Tree, diagnostics: Diagnostics }
pub opaque record Element { tree: Tree, index: Nat }

impl Element {
  pub pure name(): Str { self.tree.nodes[self.index].name }
}
```

This is proposed syntax, not a runnable example. `opaque` is a contextual
modifier before `record`, not a new global ban on identifiers named `opaque`.
The first feature supports exported records, including generic records. It does
not add opaque enums, mixed public/private fields, inheritance, friend modules,
custom equality, a new resource type or dynamic dispatch. Existing `pub record`
remains fully transparent. Ordinary private records retain their current rules.
A standalone `opaque record` without `pub` is rejected as redundant in this first
feature; the diagnostic recommends an ordinary private record.

`pub` exports the nominal type and its generic arity. `opaque` leaves its entire
representation and constructor accessible only within its declaring source
module. Library factories and public owned methods provide the usable interface.
The rule applies to every function in that module, not just `impl` blocks.
Sibling files in the same package have no additional privileges.

| Operation | Declaring module | Other modules, including re-exports |
| --- | --- | --- |
| Name, annotate, pass, return or retain the value | Allowed | Allowed |
| Call a public owned method | Allowed | Allowed |
| Call a private method | Allowed | Rejected |
| Positional or named constructor | Allowed | Rejected |
| Contextual record literal | Allowed | Rejected, even if every field is supplied |
| Field read or field assignment/update | Existing record rules | Rejected |
| Record spread/update, including `{ ..value }` | Existing record rules | Rejected; ordinary binding/copy remains available |
| Record destructuring or representation pattern | Allowed | Rejected |
| Match a public enum containing the value | Allowed | Allowed; binding the opaque payload does not destructure it |
| Store in arrays, records, Options, Results and generics | Existing type/effect rules | Same rules |
| Equality and key eligibility | Existing record rules | Same rules; no allocation identity |

Access is checked against the canonical declaration's module identity, not the
import spelling, path basename or a re-exporting facade. A generic function is
checked in its definition module; instantiating it in the owner module grants
no extra access. Conversely, an owner-defined public helper can legitimately
use private fields internally. An owner can deliberately export a constructor
function, but callers cannot obtain the implicit record constructor as a
first-class callable to evade the same check.

Public methods/factories still cannot expose inaccessible types in parameters,
results, generic arguments or guards. The compiler must distinguish a public
nominal surface from private layout dependencies. Only the hidden fields of an
opaque record get the representation exception; existing signature reachability
checks remain in force everywhere else. Private imported backing types need not
be re-exported just because they appear in that hidden layout.

## Printing, validation and transport

Opacity is source encapsulation, not secrecy or runtime authority. Source files,
debug symbols, schema tooling and disassembly may reveal a layout. Nevertheless,
ordinary application printing must not accidentally dump an entire private tree.

Recommended generic display is `Element(<opaque>)`, using the declared nominal
name without backing fields, addresses, private type arguments or invented IDs.
Aliases do not change that name; this display is not a unique identity. This applies equally
inside/outside the owner module and through generic wrappers, arrays, records,
Options and Results. It does not call a user method implicitly. Explicit public
methods can produce a useful summary, text or a deliberately serialisable view.
Interpolation retains its current supported-type rules; opacity does not make a
record a scalar or add automatic method invocation.

`validate[Element](raw)` cannot manufacture an opaque record. `validate` remains
the existing guarded-type operation, not a universal cast or decoder. A guard
outside the owner cannot inspect private fields. JSON's existing `Value` API does
not reconstruct arbitrary nominal records; future derived decoders/serialisers
must require an owner-supplied conversion for opaque values and apply this rule
recursively. No reflection-based field enumeration is introduced by this feature.

Owned-value transport is different from decoding caller-supplied data. Existing
worker/State snapshot rules continue to inspect the full runtime representation,
including hidden stored fields and the existing stored-versus-phantom generic
parameter rules. A phantom argument is not newly rejected merely because the
record is opaque. Hiding a callable, endpoint,
resource or State does not make it snapshot-eligible. Eligible immutable data may
still be transported without a public constructor. Snapshot reconstruction is
an internal typed operation, not a public factory bypass. Transport cost remains
accounted: opacity does not promise zero-copy transmission or preserve allocation
sharing across a worker boundary.

Arbitrary externally supplied bytecode must still undergo ordinary schema,
type, bounds and resource validation. This feature does not authenticate a
module or make its factory unforgeable. HTML code must retain checked indices
and bounded traversal even when normal source construction is restricted;
malformed external artifacts may produce verification/runtime errors. It must
never turn a forged layout into unchecked native memory access. No native crawl
capability or endpoint-authority checks may be removed because a record is opaque.

## HTML ownership and equality

Use one immutable, canonical tree representation shared by `Document`, `Fragment`,
`Node` and `Element`. A node handle contains a retained tree value plus a checked
node index. These four public types have opaque representation; options,
diagnostics, attribute descriptions and extracted application records remain
ordinary public data where callers benefit from construction and inspection.

```mermaid
flowchart LR
  D[Document] --> T[Shared immutable tree]
  E[Element / Node / Fragment] --> T
  D --> G[Diagnostics]
  T --> N[Nodes and prepared links]
  E -. extraction returns .-> S[Plain Str or application record]
```

The extracted value has no backlink to the handle or tree.

The tree contains canonical nodes, namespace/name/value data, parent/child/sibling
indices and document mode. Canonicalisation at parse completion removes creation-
order differences, including recovered fragments and late-head insertion.
Navigation indices are deterministic derived data, not mutable query caches.
Original-source offsets and implied-node metadata, where retained by the parser,
are part of the tree value. Diagnostics and parser work counters live outside
the shared tree so changing a diagnostic cap does not change element equality.

`Document` carries its tree and retained diagnostics; its equality includes both.
An element compares equal when its tree value and canonical node index are equal.
Two separately parsed identical inputs with equivalent tree construction can
therefore yield equal corresponding elements. Two identical-looking siblings
in one document have different indices and compare unequal. Different source
positions or surrounding trees can make elements unequal even when their text
matches. This deliberately follows Panackelty's value semantics, not DOM identity
or markup-only equality. No process-global counter or random ID is added to pure
parsing. Different public nominal types remain distinct.

`Node` equality also compares tree value and canonical index, regardless of node
kind. `Element.as_node()` retains both unchanged; converting that result with
`Node.as_element()` returns an equal Element. Non-element nodes return None.
An Element and Node are different nominal types, so compare after an explicit
conversion rather than adding cross-type equality.

`Fragment` retains a tree and root index plus optional parse diagnostics. A
separately parsed fragment owns Some(diagnostics), including an empty successful
set. A template-content view owns None: document-wide diagnostics are not
mislabelled as a parse report for that subtree. Its owner document keeps those
notes. Fragment equality includes tree, root and this diagnostic value; two
views of the same template content compare equal, while two different template
roots do not. Independently parsed equal fragments with equal diagnostics may
compare equal. `Fragment.diagnostics()` exposes this distinction explicitly.
`Document.as_node()` and `Fragment.as_node()` provide root-node views without
copying diagnostics into Node; no inverse Node-to-Document/Fragment conversion
is proposed that would invent lost diagnostic ownership.

Declare the four public handle types in one facade module initially, so their
checked conversions can construct one another without friend-module privileges.

Same-tree comparisons should retain the existing shared-value fast path. Comparing
separately allocated equal trees can traverse their values; do not advertise all
handle equality as constant time. Query deduplication uses internal indices, not
repeated whole-value equality. Cache additions must not make equality depend on
query history or budget settings. If later work needs semantic markup comparison,
it should be an explicit operation with its own traversal budget.

Retaining an element keeps its tree alive after the original document goes out
of scope. Node indices avoid strong parent/child reference cycles. Copying a
handle or navigating to another node must not copy the tree. Releasing the last
handle releases the retained tree through existing ownership rules; no `close`,
finally block or application-managed lifetime token is introduced.

Keeping one element intentionally retains the whole tree. Extracted `Str` values
and ordinary application records must not retain a hidden document backlink.
Crawl handlers should emit extracted data by default. Emitting an element is an
explicit choice to retain/transport its tree and must be measured and charged.
A small extracted string retaining a large backing input buffer must also be
covered by memory tests; absence of a document backlink alone is not enough.

## Public API shape

Use ordinary methods and explicit `Result`/`Option` semantics. These are proposed
signatures; they refine the older draft's illustrative infallible query loops.

```text
html.parse(source, options = html.options()): Result[Document, ParseError]
Document.select(selector, options = html.query_options()): Result[[Element], QueryError]
Document.select_first(selector, options = html.query_options()): Result[Option[Element], QueryError]
html.identifier(value: Str, max_bytes: Nat = 4096): Result[Str, QueryError]
Element.text(options = html.query_options()): Result[Str, QueryError]
Element.attribute(name): Option[Str]
Element.parent(): Option[Node]
Element.previous_sibling(): Option[Node]
Element.next_sibling(): Option[Node]
Element.children(options = html.query_options()): Result[[Node], QueryError]
Element.element_children(options = html.query_options()): Result[[Element], QueryError]
Element.as_node(): Node
Element.template_content(): Option[Fragment]
Node.as_element(): Option[Element]
Node.value(): Option[Str]
Document.as_node(): Node
Fragment.as_node(): Node
Fragment.diagnostics(): Option[Diagnostics]
```

Public searching uses only `select` and `select_first`; the distinction is all
matches versus the first match, not literal names versus selector syntax.
[The identifier helper](html-selector-identifier-helper.md) handles dynamic
literal names without introducing another search vocabulary. Its parser support
must ship alongside it; the current internal `find` functions are not a public
contract.

Document, Fragment and Element share the search/text operations. Parent/sibling
operations use prepared links and return absent values at root boundaries.
Node supplies ordinary kind/value access and navigation appropriate to its kind;
`as_element` is checked conversion, not a record cast. `Node.value()` returns
text/comment content or processing-instruction data, and None for elements and
roots; it is distinct from concatenating descendant text. Other kind-specific
metadata uses explicit getters. `element_children` directly selects immediate
element children, avoiding repeated conversion over indentation text. It remains
fallible and bounded, unlike a prepared single-parent lookup. Attribute lookup preserves
absent versus empty and matches unqualified attributes; an explicit namespace
lookup is needed for qualified attributes. Names, namespaces and scalar getters
have no traversal or user-configurable work budget. Attribute lookup is bounded
by the stored attribute data; no source string is re-parsed to service it.

Searches exclude their receiver, return ordered deduplicated results and cannot
cross above their scope. Template content remains a separate fragment, explicitly
accessible; that fragment's parent navigation does not return its owner template.
A template fragment retains the owning tree. `parse_fragment` instead creates
an independent tree using a supplied context; these are distinct operations.

An empty result is ordinary success. Selector syntax, resource exhaustion and
parse failures remain explicit errors. Collection-producing operations and text
assembly remain fallible because allocation/traversal limits can be exceeded.
Ordinary scalar lookup and prepared parent/sibling navigation do not gain an
artificial Result solely because the underlying representation is now private.
Each query gets fresh options/counters; failures cannot poison the document.

The acceptance examples must also include nested records from whitespace-heavy
HTML: iterate `element_children` to avoid treating indentation as content, then
select fields within each child. Compare that with explicit `children` plus
`as_element`, retaining mixed-node traversal for callers that need comments/text.
Only add further element-only sibling/ancestor conveniences when this exercise
justifies them; any scanning operation keeps a work budget and Result.

A proposed application helper, once the public API exists:

```text
record Link { label: Str, address: Str }

pure links(source: Str): Result[[Link], Str] {
  document <- html.parse(source) or problem { return Error(problem.render()) }
  anchors <- document.select("article a[href]") or problem { return Error(problem.render()) }
  mut result: [Link] = []
  for anchor in anchors {
    label <- anchor.text() or problem { return Error(problem.render()) }
    Some(address) <- anchor.attribute("href") {
      result = result.append({ label, address })
    }
  }
  Ok(result)
}
```

Preparation must validate/canonicalise topology once at parse completion, charging
its storage/work against parse limits. Successful handles then use that prepared
representation. The internal query engine currently revalidates arrays because
its development records are editable; that is not the desired public per-method
cost. Refactor the common engine to accept an internal prepared representation,
with the public facade owning handle construction. In a multi-module library,
the shared engine can use a public development `PreparedTree` record in an
internal module, privately imported by the facade. This does not create package-
private privileges: direct importers can construct that internal data, but no
public factory may accept it unchecked or turn it into an opaque handle. Hidden
handle fields prevent callers from replacing a handle’s prepared tree. Keep the
private `Tree` sketch above illustrative rather than assuming an inaccessible
private type can appear in another module’s exported engine signature. Do not
retain two independent query implementations. Bounds/resource checks still apply during actual traversals.

## Compiler and bytecode implications

Inspection baseline: `c7e2a0ae96bb3904a16309ffb0bd049b370864e2`.

| Existing component | Required implementation work |
| --- | --- |
| `src/compiler/parser.panack`: declaration visibility and record syntax | Parse the modifier with a source span; carry representation visibility separately from `is_public` |
| `src/compiler/module_signatures.panack`: public reachability | Keep private layout dependencies distinct from the exported nominal surface and callable signatures |
| Module/body checking, constructor resolution and owned-method lookup | Apply canonical owner checks to every construction, access, update and pattern route, including generic and inferred forms |
| Module summaries/cache/reuse | Persist visibility; invalidate affected cached checks when an imported type changes visibility, including its transitive layout dependencies |
| `src/vm/value.c`: retained record children and structural equality | Reuse ordinary immutable values; retain current safety and key/equality restrictions |
| `src/vm/schema.c`: recursive snapshot eligibility | Traverse hidden layout normally; test forbidden values beneath opaque/generic/empty shapes |
| `src/vm/render.c`: structural generic rendering | Recognise opaque nominal values before traversing their fields, including nested/generic occurrences |

The existing `VMSchemaRecord` has identity/binder/field information but no opacity
flag. Hiding only source fields would not stop generic printing from revealing
them. The recommended display contract therefore needs runtime schema metadata,
with verifier, snapshot, schema comparison, native bridge and cache implications.
Do not claim that this is only a parser change or that v10 necessarily suffices.

**Preferred wire proposal: a bounded `OPQ1` schema extension in v10**, following
the existing optional `GRD1` precedent in `src/bytecode/FORMAT.md` and
`src/vm/decode.c`. This is a proposed extension to the checked schema profile,
not an already available capability and not an allocation of v11.

- Keep existing declaration rows and instruction encodings unchanged. Append
  `OPQ1`, a u32 count and that many u32 declaration indices, strictly increasing.
  Membership means whole-record opacity; there are no caller-supplied field masks.
- Omit the extension when no declaration is opaque. If guards are present, the
  canonical order is `GRD1` followed by `OPQ1`. Each tag appears at most once.
- Targets must be ordinary record declarations, never enums or guards. Reject
  duplicates, unknown targets, bad counts, truncated/trailing bytes and unknown
  tags. The existing declaration-count and schema-section byte budgets apply.
  Test no extension, `GRD1` alone, `OPQ1` alone and both together, plus rejected
  reversed/repeated tags and truncated counts.
- An updated reader accepts old v10 schemas with no opacity, treating their records
  as transparent. Existing readers reject the unknown extension before execution,
  as their current decoder does for unknown/trailing schema bytes. They must not
  run opaque artifacts while silently dropping the metadata. This is not a
  promise that a new artifact runs on every older v10 VM.
- Retain the flag in schema ownership, comparison, reconstruction and cache
  identities. Native schema constructors default existing records explicitly to
  transparent; opaque materialisation must use the checked opaque descriptor.

The implementation audit must confirm this path across compiler, verifier,
bootstrap, snapshots, native adapters, inspection and source-map/coverage tools.
If an additional format constraint defeats it, bring that evidence back before
choosing a new bytecode version. Do not silently reinterpret old bytes or broaden
accepted unknown extensions. Targets lacking opacity support must reject the new
feature rather than lowering it to a transparent record. Current tooling supports
v10 only; this proposal does not restore retired v9 output.

Opaque declarations must be materialised through paths that retain their trusted
nominal schema metadata. Missing or inconsistent metadata when admitting a value
against a known opaque descriptor is an error before that value can be rendered;
it must not fall back to a field dump. This differs from an old artifact that
legitimately declares transparent records without `OPQ1`. Stripping the extension
from unauthenticated bytecode changes that artifact's declarations; preventing
such tampering is outside the source-encapsulation guarantee.
Do not guess opacity from a record-name string or change legacy transparent
record display. Audit typed constructors, legacy schema-less record construction,
native return admission, schema conversion and snapshot reconstruction together.
The exact enforcement locations belong in the metadata checkpoint.

Keeping generic display structural is a smaller
alternative, but would expose backing trees and is not the recommended contract.

Source privacy is not a new native object system. The intended cost is ordinary
record retention plus small schema metadata, with no closure per getter and no
repeated tree copying. Verify that intention; do not assert zero overhead from
the design alone. Compiler/runtime changes require their full validation route,
not the isolated HTML-library exception.

## Delivery and acceptance

Proceed in three substantive batches, with review and applicable validation for
each. Do not create a separate delivery for every syntax spelling or accessor.

1. **Language contract and representation metadata:** agree the spelling and
   display/wire-format decisions, implement all access routes together, preserve
   existing records, refresh compiler/bootstrap and finish the full regression
   cycle. The feature is generic language functionality, not an HTML special case.
2. **Public HTML facade and prepared tree:** canonicalise once, add the opaque
   public values and methods, refactor the shared query engine, and prove lifetime,
   equality, bounded work and detached extraction with complete applications.
3. **Package and practical acceptance:** deliver the agreed `html` package with
   installed/source/saved-bytecode examples, compare real extraction tasks, and
   document the public contract. Crawler delivery remains its own workstream.

Required acceptance includes:

- Positive owner construction/access and negative external positional/named/
  contextual constructors, spreads, updates, destructuring, patterns and first-
  class constructor references, including aliases, re-exports, generics and nested
  public containers. Existing transparent records remain compatible.
- Public-signature/guard leak rejection without rejecting legitimate hidden
  layout dependencies. Visibility/cache invalidation across module edits must
  agree with a clean compilation.
- Source/saved-bytecode agreement; ordinary and nested generic display redaction, including after worker/State
  snapshots, native returns and schema reconstruction, with rejection of missing
  or inconsistent opaque metadata;
  validation/JSON paths cannot reconstruct opaque values; malformed bytecode
  remains memory-safe and bounded. Snapshot eligibility cannot hide forbidden
  stored values, including unused alternatives and empty containers; phantom
  generic arguments retain their existing eligibility treatment.
- Returned elements survive document scope exit; sharing is preserved within a
  tree; releasing the last handle releases it; extracted small strings/records
  do not retain a large tree/input buffer; independently parsed equal trees have
  the specified equality; different equal-looking siblings remain distinct; Node
  conversions round-trip and Fragment diagnostics/root identity remain explicit.
- Recovered/nonpreorder trees, templates, document/fragment boundaries and
  namespaces keep existing query results. Prepared navigation must avoid whole-
  document validation on every getter and retain exact/one-short resource tests.
- Measure compile time, parse plus preparation, query time, handle creation,
  retained/peak memory and cleanup. Separate startup/compilation from saved-code
  runtime. Include repeated cross-tree equality and eligible Map/Set key operations, plus
  many same-tree handles in one and multiple transport messages. Ordinary VM
  equality/key operations are not bounded by HTML query options: record their
  real costs, avoid using them for internal deduplication and do not claim the
  query budget covers them. Sharing across messages must not be assumed. Keep
  current accepted compiler/VM baselines; opacity is not permission
  to undo prior optimisations. A regression or repeated tree copying blocks
  acceptance until understood and resolved or explicitly accepted.

## Beautiful Soup comparison

The target is better complete-task ergonomics, predictable errors and competitive
correctness/performance. Encapsulation alone does not establish superiority.
Beautiful Soup documents both rich navigation/searching and the fact that a
retained NavigableString can keep a parse tree alive; converting it to a plain
string releases that relationship. Its tag equality is markup-oriented, which
is different from the tree-and-position value contract proposed here. See the
[official documentation](https://www.crummy.com/software/BeautifulSoup/bs4/doc/).

Pin versions and parser choices for comparison. Use equivalent HTML5 parsing
where claiming equivalent semantics, and report faster/different parser choices
separately. Include ordinary pages, malformed tables, templates/foreign content,
Unicode, large result sets and retained-small-extract workloads. Compare complete
programs for links, product records and nested sections, recording code required,
errors, correctness, latency and memory. Unsupported selectors stay visible;
passing the supported subset is not full CSS equivalence. No performance winner,
Beautiful Soup replacement claim or release allocation is asserted by this design.

This document is informational proposed design. It changes neither the current
language specification nor executable examples. Website publication follows the
actual public package/release, not approval of this proposal.

## Design review

Independent review found no blocking contradiction after clarifying stored versus
phantom generic parameters and internal prepared-tree sharing across modules.
Follow-up additions specify Node/Fragment equality and diagnostic ownership,
checked conversions, reconstruction/display admission, costs outside query
budgets and mixed-node navigation ergonomics. Re-review found no blocking
coherence or encoding issue with `OPQ1`; the complete extension-combination matrix
and distinction between old transparent artifacts and missing metadata at an
opaque admission boundary are explicit acceptance requirements.
This is review of the proposal, not implementation acceptance. The owner's
subsequent approval of the language direction is recorded above.
