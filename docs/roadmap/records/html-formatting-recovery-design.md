# Active-formatting recovery: representation and delivery plan

RM#191 / GI#789, 15 December 2026. Assessed against `48621a6b` (PR#845).
This is an implementation design checkpoint, not delivered formatting support.
The current explicit Unsupported boundaries remain until their replacement is
implemented, reviewed and validated.

Current delivery checkpoint: [wrapper attributes and self-closing recovery](html-wrapper-attribute-recovery.md)
merges missing html/body attributes without changing identity or reconstruction
state. Self-closing non-void starts remain open and diagnose after tree processing.
The preceding [head, document and special-tag recovery](html-head-special-tag-recovery.md)
adds early-end insertion-mode handling, inert void metadata and image/br aliases.
Late metadata uses the retained head pointer without reconstructing formatting.
Stray template ends preserve table context; starts remain unsupported.
The preceding [generic elements and text modes](html-generic-elements-text-modes.md)
extends ordinary recovery to unknown names while preserving specialised starts.
Dialog is non-special but must not reconstruct before insertion. Plaintext retains
body formatting processing while its tokenizer state persists independently of
the current node. The preceding [body-element recovery](html-body-element-recovery.md)
adds ordinary media/fallback elements, menu/dir and ruby annotation preparation.
Annotation starts do not reconstruct formatting; ruby itself does. Shared implied
endings cover annotations through form, select, cell and caption recovery.
The preceding [select/option recovery](html-select-option-recovery.md)
adds current body-based select rules, shared implied endings and a scope boundary
that deliberately creates no formatting marker. [Form/input recovery](html-form-input-recovery.md)
adds form pointers, retained open descendants and special table insertion.
Depth is a positive stack-position hint only, including before topology activation.
[Foster recovery](html-foster-recovery.md) adds
live insertion before tables, preceding-text coalescing, buffered characters and
formatting/adoption placement. [Structured tables](html-table-structure.md) adds
cell/caption markers, table scope, omitted wrappers and nested table contexts.
Templates and foreign content retain
their gates. [Marker/button recovery](html-formatting-markers.md) adds
applet/marquee/object boundaries and button scope behaviour. [F2 adoption](html-adoption-recovery.md) adds
ordered subtree moves, production activation/payload projection, all fourteen
formatting names and special anchor/nobr starts. It builds on delivered F0 tree
repair and F1 reconstruction. The detailed design below retains the original
programme rationale; its original estimates are historical. Functional delivery
takes priority over further backend experiments, with regression controls retained.

## Confirmed prerequisite

The current Node arena is in creation order. Parent indices describe the actual
tree, but `extract` scans forward until depth drops, assuming each subtree is
contiguous. That assumption already fails for admitted trailing-body recovery:

```html
<!doctype html><body><a href=/x>A</body><!--outside--><span>B</span></a>
```

At the assessed baseline, the parent-link tree serializer shows the span and B
inside the anchor, and the comment under html. Parsing reports two diagnostics.
Extraction returns `/x: A`; the correct link text is `AB`. The equivalent input
without the misplaced body ending/comment produces `AB`. A temporary Panackelty
probe using the existing parser, tree serializer and extractor verified both
results. No browser, network parser or alternative-language implementation was
used as the oracle. The regression is in extraction, not the observed tree.

Formatting adoption creates another incompatible assumption: `store_node` stops
searching for text siblings at `parent + 1`, because parents currently precede
their children. Moving an older node beneath a newer formatting clone invalidates
that bound. Cached depths and creation-order sibling ordering also cease to be
authoritative after moves. Changing only the end-tag dispatcher would therefore
produce incorrect documents or extraction even if stack operations looked right.

## Representation boundary

Keep stable private node identities during parsing. Formatting-list entries,
open-element stack entries and pending text edits refer to identities, never
positions that can change during recovery. Preserve immutable node payloads and
keep structural edits separate: parent, ordered children and insertion position
must have one authoritative representation.

The builder interface must support append child, insert before a sibling, detach,
move a subtree, replace a formatting-list/stack reference, and move all children
in order. Reparenting must preserve node identity and text edits, remove the old
edge exactly once, and reject cycles or duplicate attachment. A detached node
still consumes its allocation budget. Tests must distinguish structural child
order from allocation order; sorting IDs is not a repair algorithm.

The selected output boundary is canonical preorder materialisation after parsing:
export root-reachable nodes in ordered-child traversal, preserving existing offsets
and implied flags and recomputing parent indices and depths. Detached nodes remain
budgeted but are not appended to output. First-title selection and link order use
the final tree order. This preserves the simple internal
Document/Node result for consumers while keeping builder identities private.
No public stable-handle API is selected here. All live internal references are
consumed or remapped before returning; pending text edits are applied by stable
identity before flattening. Neither extraction nor later queries may infer tree
relationships from pre-finalisation arena positions.

The first implementation batch must prototype the topology backend and measure
its cost before selecting it. Prefer an append fast path with repair state added
only when needed, but do not assume a persistent Map update is constant-time.
Existing collection write/copy costs are part of the measured budget. No new VM
primitive or general collection API is preselected. If existing capabilities
cannot meet the measured requirements, record the concrete gap before selecting
a separate language/runtime change.

The extraction bug is fixed in that first batch. A bounded parent-aware traversal
may be the initial correction while canonical materialisation is implemented;
its limits and performance must be explicit. A fast contiguous-tree path may be
retained only after validating its invariant, with a correct fallback. Do not
turn the confirmed loss of link text into Unsupported merely to preserve the
existing extractor.

## Formatting state and recovery

Maintain an ordered active-formatting list separately from the open-element
stack. An entry retains the element identity and the original normalised start
token needed to clone it. A marker bounds reconstruction and matching. Adding an
entry applies the three-equivalent-entry rule after the last marker; equivalence
uses tag, namespace and the attribute set, independent of attribute order. This
rule limits equivalent entries, not total list size: resource/work limits still
bound the whole list.

Reconstruction starts at the earliest pending suffix after a marker or an entry
still on the stack. Clone and insert in list order, updating each entry to its new
identity and pushing the clone. Repeated reconstruction with nothing pending is
an inexpensive no-op. Clones preserve normalised names/attributes, have no copied
children, and consume node/attribute/output/work budgets. Use the triggering token
offset with `implied=true` for generated output nodes; retain the original start
token/provenance privately so cloning never fabricates an explicit source tag.

Reconstruction is token-specific, not a blanket action before every token. The
implementation must audit text and each admitted start family against the
[in-body rules](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inbody).
Comments, EOF and raw-text contents must not accidentally trigger it. Special
category membership alone does not determine reconstruction: xmp starts explicitly
reconstruct, whereas other special starts have different rules. Include whitespace
routed through trailing-body modes, void-family differences,
head/text modes and the initial-LF rule in the trigger matrix.

Formatting ends implement the required list/stack/scope checks, including absent
entries and entries no longer on the stack. The no-furthest-block case pops the
appropriate stack suffix and removes the matching formatting entry; other entries
can remain pending for later reconstruction. For example:

```html
<b><i>one</b>two</i>
```

The body has a b containing i/one, followed by a reconstructed i containing two.
The misnested b end diagnoses. This is an acceptance oracle, not current support.
F1 also replaces the formatting-crossing guards in close_scoped/close_ordinary
where ordinary closures can safely leave entries pending. Tests must cover a
paragraph/list or ordinary closure followed by later reconstruction. F2 audits
allowed() so selected block contexts reach adoption; parent-context rejection
must not silently make the claimed recovery paths unreachable.

Full adoption additionally moves existing nodes and children in order, updates
the common ancestor, stack, formatting list and bookmark, and applies the
specification's bounded outer loop and inner-loop removal rule. Nested anchor and
nobr starts need their own handling; they cannot be delegated blindly to ordinary
formatting insertion. Table foster parenting, templates, foreign content and
marker-creating contexts remain explicit gates until their insertion modes exist.
An intermediate implementation may reject a genuinely unimplemented furthest-block
case, but must never return a plausible partial repair as a successful document.

Reference algorithms: [active formatting and reconstruction](https://html.spec.whatwg.org/multipage/parsing.html#the-list-of-active-formatting-elements)
and [adoption agency](https://html.spec.whatwg.org/multipage/parsing.html#adoption-agency-algorithm).
Recheck exact classifications during implementation; dialog already demonstrated
that start/end families and special search barriers are different categories.

## Limits and invariant checks

Charge before each list/stack scan, attribute comparison and copied byte, topology
lookup/update/copy, clone, move and materialisation visit. Count actual work done
by the chosen persistent structures. Resource exhaustion returns an error with
no successful partial document. This remains a logical parser budget, not a
wall-clock, RSS or allocation-before-validation guarantee.

Node/attribute/output budgets include generated clones and retained builder
payloads; moves must not double-count existing payloads or refund allocations.
Depth checks cover an entire moved subtree, not just the new parent/root.
Materialisation has an explicit work charge and must check final depths, unique
attachment, acyclicity and valid parent references. Prove or validate the
invariants needed by any fast path. Moves preserve text-node identities and may
leave adjacent Text nodes. Only character insertion coalesces at the appropriate
insertion location, consulting pending edits before reading their content. Test
both adjacent preserved text nodes after moves and insertion-time coalescing.

Tokenizer diagnostics precede tree diagnostics for the same token. Strict mode
stops at the first syntax diagnostic; permissive caps preserve total counts and
original source positions. Specify resource-versus-syntax precedence at each
operation and test it, rather than changing it incidentally during refactoring.

## Delivery batches and acceptance

These are substeps of RM#191 / GI#789, not additional roadmap outcomes.

| Batch | Required result | Acceptance gate |
| --- | --- | --- |
| F0: tree order and extraction | Fix the confirmed AB/A bug, then implement and measure ordered topology/materialisation primitives; the bounded extraction correction may integrate first | Multiple-link ordering and full trees agree for late content; topology gate adds old-child/new-parent moves and sibling insertion; exact/one-short bounds; ordinary extraction and parser controls |
| F1: formatting list and reconstruction | Integrate token-specific reconstruction and no-furthest-block recovery for the admitted formatting family | Complete pair/nesting matrices, marker and equivalent-entry rules, cloned attributes/provenance, strict/capped errors, source/saved examples; explicit rejection of remaining adoption cases |
| F2: adoption and broader formatting | Implement supported furthest-block moves, anchor/nobr special starts and remaining formatting names | Pinned upstream tree expectations, independent complete-tree oracles, repeated repair/depth limits and extraction after reparenting; remaining insertion-mode exclusions recorded |

Each batch includes implementation, focused validation, independent review,
feedback correction, exact-head integration and post-merge bookkeeping. Batch
related cases together; do not run a full project check for each small helper.
The first batch's backend measurement is a decision gate for F1/F2, not permission
to describe their algorithms as implemented.

The common regression suite must include: clean formatting; every supported
formatting pair; ordinary descendants; formatting crossing paragraphs and lists;
missing/out-of-scope formatting ends; nested anchors; equivalent attributes in
different orders; four or more equivalent entries; markers; comments/whitespace
between closure and reconstruction; Unicode/CRLF positions; EOF with pending
entries; clone and moved-subtree limits; and deterministic complete extraction.
Retain all existing corpus and wrong-oracle checks. A tree serializer and the
extractor must not share the same untested ordering assumption.

## Performance and programme position

Measure F0 extraction separately from parsing: ordinary links, many short links,
deep descendants and the late-comment regression. Add reconstruction-heavy and
adoption-heavy workloads as those algorithms arrive. Construction and complete
result verification stay outside timers. Retain ordinary/inline/merge/depth parser
controls and rejected candidates. Comparisons claiming a speedup or investigating
a recurring regression use stronger case-interleaved sampling; the previous mixed
cohorts do not establish measurement noise as the cause of slow samples.

The parser implementation owner owns these measurements and the disposition of
repeatable regressions before comparative acceptance. Do not add per-token maps
or whole-arena rebuilding to ordinary pages without evidence for their cost.

This design checkpoint and confirmed defect do not advance implementation credit.
Weights remain design 10, parser 25, queries 20, crawler 25, applications/docs 10
and comparative acceptance 10. Completion remains 70%, 45%, 10%, 0%, 10% and 10%:
22.25 points, about 22% overall. No whole area is accepted. Public handles,
selectors, crawling and comparative acceptance remain; GI#833 is separate.
No release allocation, installed API or website publication changes.

At the original checkpoint, independent design review supported this direction after clarifying move-versus-
insertion text handling, root-reachable materialisation/provenance, token-specific
triggers and the guards being replaced. F0 then corrected extraction and supplied
the ordered tree layer. The current delivery checkpoint above identifies the
remaining adoption integration.
