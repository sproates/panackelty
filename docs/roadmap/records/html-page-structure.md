# HTML page structure

RM#191 / GI#789, 15 December 2026. This slice extends ordinary saved-page parsing
with semantic containers, void elements and preformatted content. It follows the
attribute-recovery delivery at `62761ea2840ea0c860523afb496009781d214b15`.

## Selected behaviour

Eighteen additional in-body containers share the existing bounded insertion
rules: address, article, aside, blockquote, center, details, dialog, fieldset,
figcaption, figure, footer, header, hgroup, main, nav, search, section and summary.
Their opening tags close a directly open paragraph; their matching end tags can
close a directly open paragraph before closing the container. Nested, explicitly
closed flow content retains exact parentage and source order.

Area, embed, input, param, source, track and wbr join the existing br/img body void
elements. Hr closes a directly open paragraph. Void nodes retain attributes but
never become the parent of following content; the self-closing flag is optional.
Input and embedded resources are inert parsed nodes, with no fetching or execution.

Pre and listing close a directly open paragraph and ignore exactly one initial LF
character token, including CR/CRLF normalisation and character-reference LF.
Other whitespace and markup remain ordinary parsed content. A comment or element
before a newline prevents that newline from being the ignored first token.
Ignored syntax that emits no token, such as `</>`, preserves the pending rule.

These rules follow the pinned WHATWG in-body entries at
[`f63f8faa`](https://github.com/whatwg/html/blob/f63f8faa86838bae5fc2cc168a12023c89733354/source).
This is not content-model validation or complete tree construction. Arbitrary
end-tag scope, active-formatting repair, general EOF recovery, tables, forms,
foreign content and fragments remain unsupported. In particular, nesting that
requires popping intervening elements is rejected explicitly. Public handle,
query and crawler design gates are unchanged.

## Acceptance

A generated matrix compares complete trees in both strict and permissive modes,
including all new containers, void flag spellings, paragraph siblings, retained
attributes, preformatted character tokens, exact resource boundaries and original
byte offsets. Unsupported repairs are checked explicitly. A saved-page example
extracts five links from semantic sections and preformatted markup.

All nine HTML suites passed, including source/verified saved-v10 execution,
complete examples and error paths, retained corpora, generator checks and negative
controls. Fresh native coverage passes 226 assertions and measures the five
production modules at 63/64 functions, 1,182/1,252 branch outcomes and 3,194/3,213
lines. Seventeen lines are uncovered and two unavailable; the un-emitted generated
`$default$text_part$8` wrapper remains unavailable. The [measurement record](html-page-coverage.json)
binds compiler, VM, source and session identities. This is focused assertion
coverage, not general HTML conformance or the published global suite. All 90
coverage-integrity tests, documentation/link checks and shell/diff checks pass.
Exact-head hosted checks remain required before integration.

Review found that an ignored empty end-tag result consumed the pending initial-LF
state. The correction preserves it across non-emitting results. Regressions cover
one and repeated ignored tags, both preformatted elements, detail caps zero/one,
complete trees and strict first-error positions. The first validation run was
stopped for this correction, not reported as passing; final checks use the corrected
source. The measured profile inputs contain no ignored empty tokens, so the
correction does not change their executed parser paths.
Follow-up independent review approved the correction and regression coverage,
with no remaining blockers. It also approved the bounded element scope and the
limited performance disposition below.

## Performance observations

The saved-v10 profile compares the previous parser at `62761ea2` with this slice
on the same Mac/runtime, with six samples per case in ABBA order. Inputs are
sibling containers each containing one paragraph and text node. Construction and
full node/parent verification are outside the parse timer. [Raw samples](html-page-profile.csv)
retain work counts and timings; the reusable driver is `tests/html_page_profile.panack`.

| Sections | Previous div, ms | Current div, ms | New article, ms |
| ---: | ---: | ---: | ---: |
| 32 | 10.128 | 9.277 | 8.840 |
| 128 | 46.557 | 44.020 | 43.973 |
| 512 | 335.009 | 318.897 | 329.166 |

No regression was established in this limited comparison. It does not establish
general speed gains or favourable scaling for arbitrary pages. Existing tree
storage, repeated-text assembly and attribute lookup costs remain subject to
offline-toolkit comparative acceptance; this slice changes no compiler/VM code.

This is intermediate internal implementation with no release allocation or
website change. Programme estimates remain provisional: weights 10/25/20/25/10/10,
completion 70/35/10/0/10/10%, and total 19.75 points for design, parser, queries,
crawler, applications/docs and comparative acceptance respectively. General
parser acceptance and comparative performance remain open, as does GI#833.
