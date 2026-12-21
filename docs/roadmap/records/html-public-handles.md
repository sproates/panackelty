# Public HTML handles and prepared navigation

17 December 2026. RM#191 / GI#789. This delivers the second batch in the
[public-value design](html-public-value-design.md), on validated integration into
`next`. The checkout facade is `packages/html/src/html.panack`; package publication and
`html.identifier` remain separate work. No release or website publication is
claimed.

`Document`, `Fragment`, `Node` and `Element` are opaque immutable values. Parsing
validates and orders the tree once, then builds paged navigation links within the
remaining parse-work budget. Scalar parent/sibling navigation reads those links.
Selectors and text extraction reuse the existing query engine, without repeating
whole-tree validation. The editable internal API retains its validation path.

Handles retain one shared tree. Template content has an explicit fragment root
whose parent/sibling navigation stops there. Independently parsed fragments own
`Some(diagnostics)`; template views have `None`. Parser diagnostics stay outside
the tree, so their retention cap does not change element equality. Document mode
is part of the tree. Equality remains ordinary tree-and-position value equality,
including offsets and implied-node metadata; it is not DOM allocation identity.

The [API reference](../../reference/html.md) describes the checkout interface.
The [product extraction example](../../../examples/html/extract_products/README.md)
uses element-only children to skip indentation/comments, then scoped selectors
to create detached application records. Missing data produces an explicit error
before any records are printed.

## Review and validation

Review found quadratic navigation construction, misleading byte-position wording
and missing public diagnostic types. Paged links replace growing maps/arrays;
query errors label bytes only for selector syntax; diagnostic position, span,
code and nested comment-error types are exported. Follow-up review established
that array `map` currently lowers through append, so result handles instead use
balanced concatenation with an explicit copy-work bound and temporary storage
allowance. The compiler and VM are unchanged.

Acceptance covers source/saved-bytecode behaviour, external construction/field
rejection, retained handles, canonical equality, mixed nodes, namespace-aware
attributes, recovered/fostered trees, multiple/nested templates, independent
budgets and exact/one-short limits. Native allocation tests assert shared tree
pointers, retained values after program release, independent small strings and
allocation counts returning to baseline after the last release.

Snapshot tests retain sharing within one message and observe separate copies
across messages. The small two-element fixture consumes 10,131 payload bytes per
message. A larger whole-tree payload reaches the existing snapshot limits and
releases its failed reservation completely. Opacity does not bypass those limits;
crawl extraction should emit application data rather than retained documents.
The ownership harness uses a larger test-only allocation bookkeeping table because
the parser artifact exceeds the small native-unit fixture inventory.

The final focused HTML cycle passed on 17 December, including all retained
corpora/oracle controls, source and verified saved-bytecode execution, 539 focused
coverage assertions and the complete extraction/error paths. All 81 report-integrity
checks, fixture-inventory mutation checks and documentation links also passed.
Final independent review found no remaining correctness or resource-accounting
blocker. Hosted results accompany the implementation PR. This is isolated
HTML/library work, not a whole-project compiler validation claim.

## Performance evidence and remaining limits

Three saved-bytecode samples at 32, 128 and 256 article cards separate compilation
from runtime. At 256 cards, medians were 95.8 ms for the existing parser, 33.0 ms
for preparation, 130.4 ms for public parse plus preparation, and 5.45 ms to select
and construct 256 handles. Preparation adds real up-front cost; it is not a free
wrapper. Sixty-four text queries on one small subtree took 123.5 ms with repeated
validation and 0.251 ms on the prepared tree. These are local workload observations,
not a Beautiful Soup comparison or a universal performance promise.

Sixteen comparisons of distinct handle arrays selected from the same document
took 0.031 ms at 256 cards; separately parsed equal documents took 212.4 ms.
Building a Set of those 256 handles took 0.313 ms. Equality/key costs are outside
HTML query budgets. Native ownership assertions establish that this path copies
handle references, not whole trees.

A synthetic 7,001-node natural-order tree prepares within 32 million work units,
and the 256-card complete page fits defaults. The remaining creation-order
fallback is still quadratic: 32 displaced table rows (161 nodes) prepared in
7.14 ms/495,278 work units; 128 rows (641 nodes) took 32.9 ms/6,223,556 units.
At 512 and 1,024 rows the remaining default parse budget rejects preparation
explicitly. This is a recorded bound, not general large-recovered-page acceptance.
Replacing that fallback with paged canonical ordering remains follow-up work;
no limit has been silently raised. Broader conformance, package acceptance and
complete-task comparisons with Beautiful Soup/Scrapy remain open.
