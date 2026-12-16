# Frameset document parsing

RM#191 / GI#789, 16 December 2026. This batch adds full-document frameset
parsing: nested framesets, void frame elements, inert noframes fallback and
recovery before and after the closing document element. Delivery takes effect
on validated integration into `next`.

The parser tracks frameset eligibility. An eligible implied body can be replaced;
an explicit body or disqualifying content prevents replacement. Hidden inputs,
foreign whitespace, literal foreign NULs and pending formatting retain the
specified distinctions. Foreign literal NUL replacements differ from literal
U+FFFD and character-reference replacements. No frame resource is fetched.

Arena identities remain stable during recovery. The replaced body is filtered
out after ordered topology projection, with all remaining parent indices remapped.
Discarded nodes and payloads still consume the cumulative allocation budgets.
The charged filtering pass runs only when a body was actually replaced.

The implementation follows the [HTML tree-construction rules](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inframeset).
Strict mode rejects the first syntax error. Permissive parsing diagnoses each
rejected character, including both scalars from a named reference, with the
reference's source offset. Diagnostic caps affect retention, not total counts.

## Review and validation

Independent review identified two defects before integration: foreign literal
NULs incorrectly disabled body replacement, and grouped rejected text produced
one diagnostic per run. Both have regression tests for diagnostic caps, exact
work bounds and contrasting character-reference behaviour.
Malformed numeric-reference fallback offsets were also corrected during follow-up
review. The final read-only review found no remaining concrete defect. Tests cover
self-closing diagnostic order, removal after formatting repair, trailing
reconstruction, extraction isolation and cumulative discarded-body quotas.

The focused launcher selects 82 complete upstream trees containing a frameset
start from ten unmodified pinned files. Unselected cases, including fragment
cases and unrelated end-tag sweeps, are not conformance passes. The existing
foreign corpus now accepts all 68 trees, and the template corpus accepts 111
with one fragment exclusion. Tree comparisons use the upstream expected output;
current diagnostics have separate focused assertions. Wrong-tree controls must
fail in both source and verified saved-v10 execution.

The final validation uses the combined parallel HTML runner, including the
focused native source-coverage session, all retained HTML suites and corpora,
complete extraction examples and failure paths. The frameset example contains
nested frame URLs and fallback markup without fetching or extracting them.
The first document group stopped at a stale block in the expanded foreign
corpus adapter. That block and the new launcher's expected negative-control
message were corrected and reviewed. The unchanged successful groups were
retained; foreign, template and frameset suites were completed separately.
Final results and integration evidence are recorded in the PR.

## Performance and remaining scope

Ordinary documents do not allocate a replacement map or run final filtering.
Once ordinary body content clears eligibility, the extra start-tag eligibility
scan and hidden-input attribute scan stop. The foreign provenance scan runs only
for still-eligible foreign nonwhite text. New scans and final copies are charged
against the existing work limit; no limit has been raised.

This is a functional batch, not comparative performance acceptance. The existing
large-foster work-budget breach and broader Beautiful Soup/Scrapy comparison
remain open. Fragment parsing, remaining input-character recovery, public
navigation/queries and crawling remain substantive unfinished capabilities.
There is no compiler, VM, bootstrap, public stdlib or released syntax change.
Website impact: no publication is required for this unreleased internal parser;
public documentation remains part of its eventual package/release acceptance.
