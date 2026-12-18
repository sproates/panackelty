# Wider document and fragment conformance

RM#191 / GI#789, 18 December 2026. Delivery takes effect on validated integration
into `next`. This batch checks every case in the already-pinned html5lib
`tests2.dat` and `tests6.dat`: 102 documents and 13 context-aware fragments.
Both scripting modes are exercised, giving 230 tree comparisons per execution.
The 17 document cases already selected by the frameset adapter overlap this
coverage; they are not claimed as new unique inputs.

The exploratory run against `1442d696` passed all fragment cases and 101 document
cases. The remaining comparison exposed an omission in the test serializer:
public and system doctype identifiers were retained by the parser but omitted
from the comparison. The serializer now accepts the document's declaration and
prints both identifiers when either is nonempty, as required by the pinned
[upstream format](https://github.com/html5lib/html5lib-tests/blob/9329e64694e7835d0dcff9811e22856ef6ad16f9/tree-construction/README.md).
Hand-written controls cover absent, empty, public-only, system-only and combined
identifiers, plus wrong or missing identifiers and mismatched declaration names.
Node-only callers retain their existing output.

The new Panackelty adapter preserves input newlines, uses the specified fragment
context, compares complete trees and checks the exact document/fragment inventory.
Neither file contains scripting directives; unexpected directives fail rather
than silently choosing a mode. Fixture bytes and upstream expectations are
unchanged. The launcher verifies their hashes and compares source execution with
verified saved v10. Deliberately wrong document and fragment expectations must each fail exactly
once, with scripting disabled and enabled respectively, in each execution form.

This is tree-construction coverage, not a claim that historical diagnostic
vocabulary, every upstream file or all HTML behaviour conforms. Existing focused
checks retain responsibility for diagnostics, limits and strict-mode precedence.
The existing three historical processing-instruction exclusions in `tests1.dat`
are unchanged. Wider corpus and practical/comparative acceptance remain open.

Validation is scoped to the tree suite, serializer controls, fixture registration
and documentation. No parser, compiler, VM, public API or packaged implementation
changes, so there is no product performance impact and no new benchmark cycle.
Independent review found no correctness blocker. Its coverage-register and
fragment-negative-control suggestions are addressed. The focused tree suite,
fixture inventory, source-coverage manifest and documentation checks pass; the
added fragment negative control is checked in source and saved v10 before
integration.
