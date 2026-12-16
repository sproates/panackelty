# Embedded SVG and MathML

RM#191 / GI#789, 16 December 2026. The document parser now accepts embedded SVG
and MathML, including HTML descendants at their integration points. This removes
a practical limitation on parsing ordinary pages containing icons, diagrams and
mathematics. Delivery takes effect on validated integration into `next`.

`Node.namespace` distinguishes HTML, SVG and MathML elements. Non-element nodes
have no namespace. Attributes retain their namespace, prefix, local name and
value; ordinary HTML attributes remain unqualified, including literal colon
names. The unqualified `attribute` helper cannot confuse `href` with `xlink:href`.
HTML title/link extraction excludes SVG/MathML namesakes and includes HTML links
inside foreign integration points.

Foreign parsing implements self-closing elements, SVG name/attribute case
adjustments, MathML `definitionURL`, recognised XML/XLink/XMLNS attributes,
CDATA, integration-point dispatch, HTML breakouts and foreign end-tag recovery.
Scope and special-element predicates distinguish namespace from spelling.
Scripts and processing instructions stay inert. Namespace declarations do not
change parsing namespace; mismatched declarations diagnose and strict mode rejects
them. This follows the [current HTML parsing rules](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inforeign),
not XML parsing or browser script execution.

Independent review identified two defects before integration: literal NUL at an
integration point must follow HTML character handling, and invalid namespace
values require diagnostics. Both are corrected. Tests cover literal and CDATA
NUL, strict rejection, diagnostic caps and ordering, namespace metadata and
exact/work-minus-one limits for the new declaration checks. The follow-up review
found no remaining concrete implementation defect.

## Validation

Fifteen focused groups cover foreign parsing, HTML integration, recovery,
namespaces, extraction and limits. The native collection contains 452 assertions.
Three unchanged pinned upstream files contribute 66 complete tree comparisons,
with two frameset cases explicitly checked as unsupported. Attribute sorting is
confined to the upstream test serializer; production retains source order.
The saved-page `foreign.html` fixture checks the complete output for mixed HTML,
SVG and MathML, including HTML links inside both foreign namespaces.

All 452 native assertions pass. The [coverage collection](html-foreign-coverage.json)
records 150/153 functions (three unavailable), 3,284/3,573 branches and
4,879/4,932 lines (33 unobserved, 20 unavailable), with source/compiler/VM hashes.
All 90 coverage-integrity tests, layout and documentation checks pass.

Integration requires all retained HTML source and verified saved-v10 suites,
complete extraction/error outputs, profile parity, wrong-oracle controls and the
exact-head hosted Check. [PR #863](https://github.com/sproates/panackelty/pull/863)
records their final results; delivery is conditional on those gates and merge.
No full-project local validation or general HTML conformance is claimed.

## Programme position

The [milestone register](html-crawl-milestones.md) replaces stale percentage
reporting. Templates, fragments, framesets, remaining character recovery, public
queries, crawling, applications and comparative acceptance remain open. This is
an internal implementation change; no compiler, VM, bytecode, stable installation,
release allocation or website publication change is required.

## Performance disposition

The [fixed controls](html-foreign-controls.csv) retain 252 samples against
`d52673a32afe29b52b7aedf74c5e748ce6dc3656`, using the same compiler and VM.
Owned validation processes were paused during measurement and resumed afterwards.
Cohort order is baseline/candidate/candidate/baseline: six samples per variant
for each of 21 controls. Work and node counts match throughout.

At size 512, ordinary-page medians change by -2.30% (div), +3.96% (article),
+2.56% (recovered endings) and +3.47% (inline formatting). Explicit tables change
232.140 to 242.744 ms (+4.57%); omitted tables change 180.377 to 190.494 ms
(+5.61%). Fostered tables change 459.743 to 451.175 ms (-1.86%). The largest
small/medium relative increase is recovery128 at +5.27%, or 1.748 ms.

The maintainer's proposed disposition is to retain these mixed measured costs
for the functional addition and continue parser completion. Independent review
found no objection to that bounded disposition. This is not performance closure
or public-default acceptance. The maintainer owns the comparative acceptance
review, including these controls and the unchanged foster512 work use of
27,811,095 against the example's 16,777,216 allowance. That budget breach remains
open; no bound is raised. Optional optimisation studies are deferred while
functional scope is unfinished unless evidence shows a material usability risk.
