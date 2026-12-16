# Active formatting reconstruction

RM#191 / GI#789, 16 December 2026. F1 functional slice based on `03ed5ab2`.
Delivery takes effect on validated integration into `next`.

## Delivered behaviour

The development parser now reconstructs pending `a`, `b`, `i`, `em`, `strong`
and `code` formatting. For example, `<b><i>one</b>two</i>` produces an outer b
containing i/one, followed by a reconstructed i containing two. The crossed b end
is diagnosed. Paragraph, list-item, definition, heading and ordinary closures can
leave formatting pending instead of returning Unsupported.

Formatting state retains current and original node IDs separately from the open
stack. Clones preserve the original normalised attribute values and order, use
the insertion-trigger byte offset with `implied=true`, and consume node,
attribute, output and work budgets. The three-equivalent-entry rule compares
attribute sets independently of order. Original nodes remain allocated even when
their active-list entry is evicted.

Formatting ends handle absent entries, entries no longer on the stack and cases
without a furthest block. A matching current node evicted from the active list
is popped before looking for an older matching entry. This is essential when
repeated equivalent formatting entries surround a distinct outer element.

The implementation follows the [HTML active-formatting rules](https://html.spec.whatwg.org/multipage/parsing.html#the-list-of-active-formatting-elements)
and the initial [adoption-agency steps](https://html.spec.whatwg.org/multipage/parsing.html#adoption-agency-algorithm),
reviewed on 16 December. All admitted formats are in the HTML namespace.

## Reconstruction triggers and limits

| Token family | Reconstruct pending entries? |
| --- | --- |
| Body text, including trailing-body/html whitespace | Yes |
| Ordinary inline and supported formatting starts | Yes |
| area, br, embed, img, input, wbr | Yes |
| xmp | Yes, after paragraph closure |
| Structural starts and hr | No; later text can reconstruct inside them |
| param, source, track | No |
| textarea, style, script starts and raw/RCDATA contents | No |
| Comments, ignored syntax, end tags and EOF | No |

Token diagnostics precede tree diagnostics. Strict mode stops at the first syntax
error, including before a remaining adoption boundary would be reported.
Permissive diagnostic caps preserve the total count. Generated clones retain the
trigger's original byte position, including after Unicode and CRLF input.

This slice does not move existing nodes. Formatting entries are created only in
body mode; their stored depth therefore identifies their stack position while
live. The adoption implementation must replace that shortcut when it starts
reparenting nodes. Existing parent-aware extraction correctly follows the new
clones without activating the topology backend on the ordinary path.

Full adoption, nested anchors, additional formatting names, tables, templates,
foreign content and marker-creating contexts remain Unsupported. The list has a
marker-aware representation, but no admitted input creates markers. Marker-context
conformance is not claimed and remains with those insertion modes. General scope
barriers other than html require unsupported contexts in this subset.

## Validation and review

Ten new groups include a complete supported-name pair matrix, all ordinary inline
closure families, paragraphs/lists/definitions/headings, reconstruction triggers,
raw modes and initial LF, pending EOF, comments, trailing modes, attribute-set
equivalence, provenance, extraction and resource limits. Node limits hit each clone
and following text allocation. Work-limit checks cover the reconstruction region;
the depth control first admits the original tree, then fails in a deeper clone.

The tests compare complete trees in strict and permissive modes with zero,
one and multiple retained diagnostics. The profile driver checks every node field
in repeated reconstruction at 32/128/512 fragments; its wrong-text oracle must fail
in source and verified saved v10. Existing Unsupported tests now retain the
unimplemented boundaries, while the new complete-tree matrices cover the admitted
cases. Pinned upstream cases 53 and 58 extend tree acceptance from 20 to 22 of
112 cases; the remaining 90 are exclusions, not passes. The saved-page example
also verifies title, reconstructed links and the full diagnostic transcript.

Independent review identified the missing current-node/evicted-entry end-tag
rule. The correction and two regressions cover both a distinct outer entry and
pending inner entries after an ordinary closure. Review supports the remaining
bounded F1 semantics, trigger matrix, scope boundary and clone/resource handling.
All ten retained HTML parser suites and the topology suite pass in source and
verified saved v10 execution, including the retained corpora, complete example
transcripts and wrong-oracle controls. All 327 native assertions, 90 integrity
tests, affected layout/shell checks and documentation/local links pass. This is
focused component acceptance, not a whole-project local check.

## Performance disposition

The existing page controls were compiled against baseline `03ed5ab2` and the
candidate using the unchanged Mac arm64 compiler/VM. Two baseline and two candidate
cohorts ran in baseline/candidate/candidate/baseline order, with three samples per
case per cohort. Construction and complete result checks remain outside timers.
[Raw controls](html-formatting-controls.csv) retain all observations; background
load and thermal state were uncontrolled. This is a bounded regression check,
not proof of universal performance or noise as the cause of differences.

At 512 fragments, six-sample medians in milliseconds are:

| Existing page | Baseline | Candidate | Change |
| --- | ---: | ---: | ---: |
| div/p | 129.081 | 132.370 | +2.5% |
| article/p | 130.773 | 133.996 | +2.5% |
| ordinary closing recovery | 112.070 | 110.637 | -1.3% |
| inline links | 163.069 | 173.771 | +6.6% |

Inline links now maintain active-formatting entries. The approximately 11 ms
cost at 512 fragments is an explicit intermediate trade-off for added behaviour,
not a claim of unchanged performance. Smaller inline controls are 4.0–5.1% slower;
other controls range from -3.0% to +2.5%. The proposed disposition is to continue
functional delivery with these controls retained, rather than start another
optimisation study. The implementation owner retains performance responsibility
through adoption integration and final comparative acceptance under GI#789.

[New recovery observations](html-formatting-profile.csv) have no successful old
baseline. At 512 fragments, paragraph reconstruction has 75,011 logical work and
crossed formatting 83,715, both producing 2,565 nodes. Three-sample times are roughly
150–168 ms. This is a usability control, not a comparative speedup claim. Reproduce
with the existing `tests/html_page_profile.panack` and new
`tests/html_formatting_profile.panack`; `tests/html_end_tags.sh` verifies the latter
in source/saved modes and checks oracle sensitivity.

## Programme and next work

On validated integration, the new admitted formatting behaviour advances the
provisional parser estimate from 45% to 50%. Weights remain design 10, parser 25,
queries 20, crawler 25, applications/docs 10 and comparative acceptance 10.
Completion is 70%, 50%, 10%, 0%, 10% and 10%, contributing 23.5 points overall.
No whole area is accepted; GI#789 stays open and GI#833 remains separate.

Next is adoption recovery using the ordered tree layer, including supported
furthest-block moves and anchor/nobr starts, with production topology activation
and final payload projection. Public handles, queries, crawling and comparative
acceptance remain ahead. This is internal unreleased functionality: no compiler,
VM, installed API, release allocation or website publication changes. The website
continues to describe released functionality and needs no change for this slice.

The focused native collection passes all 327 assertions. Its
[eight-module report](html-formatting-coverage.json) records 100/101 functions
(one unavailable), 1,746/1,849 branches and 3,789/3,818 lines (23 zero, six
unavailable). Published source-coverage scope, exclusions, policy and assertion
sessions are unchanged. These focused observations are separate from published
coverage and do not imply marker/adoption conformance.

Validation found a stale fixed attribute-work oracle after removal of the
unrelated ancestor scan on every ordinary start. The explicit body contributes
two removed visits and p contributes three, reducing the two completed fixtures
by exactly five. The Unicode comparison occurs before p insertion and decreases
by two. Independent review confirmed the arithmetic; fixed totals, one-short
failures, offset and error-precedence checks are preserved. The corrected
attribute suite and fresh native collection pass.
