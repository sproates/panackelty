# Body elements and ruby annotations

RM#191 / GI#789, 16 December 2026. Baseline `1e5eb2e5` (PR#855).
This batch broadens the internal parser's body content and removes conservative
parent restrictions where implemented HTML body rules already determine the tree.
It remains an internal development subset, not a public HTML API.

## Behaviour

Audio, video, canvas, picture, datalist, legend, slot and ruby use ordinary body
insertion and end-tag recovery. Their starts reconstruct pending formatting;
they create neither formatting markers nor scope boundaries. Media content and
fallback text are retained without fetching, playing or executing anything.
Menu and dir use block-container paragraph closure, scoped ends and special-node
barriers. They do not acquire ul/ol's additional list-item scope boundary.

Ruby's rb, rp, rt and rtc children share implied-end generation across ordinary,
scoped, form, select and table closure. Within ruby scope, rb/rtc starts generate
all implied endings; rp/rt preserve rtc. A remaining unexpected current element
diagnoses without discarding the new annotation. Outside ruby scope, annotation
starts insert without closing a preceding annotation. Annotation starts themselves
do not reconstruct formatting; subsequent text can do so. Ruby annotations are
HTML pronunciation markup, unrelated to the Ruby programming language.

Supported body elements and text can now occur directly inside lists, pre/listing,
headings and other admitted body parents. HTML tree construction follows insertion
rules, not a content-model validator. The parser still limits the set of element
names: unknown/custom names, additional raw-text families, self-closing non-void
starts, templates, foreign content, fragments and broader document-mode recovery
remain explicit Unsupported boundaries. Pre-body end-tag gates are unchanged.
The text-token boundary policy for existing list parents is retained, including
its conservative work accounting; this batch does not change text batching.

Rules were checked against the current [HTML body rules](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inbody).

## Evidence and delivery

Ten focused groups cover complete trees, strict and capped diagnostics, ordinary
end barriers, menu list scope, ruby omitted endings and scope, formatting,
implied endings through forms/cells/captions, table fallback and resource limits.
The extraction fixture combines menu navigation, media fallback, ruby text and
ordinary links directly inside a list. Pinned upstream cases 34 and 103 add
list-parent text and body recovery: 68/112 selected trees, 44 explicit exclusions.

Independent review found no production blocker. Added regressions cover select
implied endings and table scope even when fostered DOM parentage suggests a
different ancestor. Repeated annotation scans assert both node depths and the
exact first-text offset when the depth limit is one short. The former pre/div
Unsupported assertion now uses an unimplemented iframe, while the new suite
asserts the complete successful pre/div tree.

All 379 focused native assertions and 90 coverage-integrity tests pass, alongside
layout, shell and documentation checks. All retained HTML/tokenizer/reference,
text/script/opening, attribute, page-structure, topology, tree and end-tag suites
pass in source and verified saved v10. Complete extraction transcripts, error
paths, profile parity and wrong-oracle controls also pass. Independent review
approved the final implementation, tests, evidence and bounded performance
disposition; stale scope statements were corrected. Whole-project local acceptance
is not claimed. Delivery takes effect on validated integration into
`next`. No compiler/VM, installed API, published coverage policy, release allocation
or website change is selected. Website reference publication remains tied to the
future public API and release.

Remaining work includes unknown/custom names, additional text modes, document
recovery, templates, foreign content and fragments, then public navigation/query
APIs and the concurrency-backed crawler. Programme weights remain fixed and
comparative acceptance remains open.

The [focused coverage report](html-body-element-coverage.json) records 123/127
functions (four unavailable), 2,429/2,573 branch outcomes and 4,347/4,394 lines
(30 zero, 17 unavailable). Complete collection artifacts remain in
`build/html-body-element-final-coverage`; reproduce with
`sh tests/html_source_coverage.sh NEW_OUTPUT_DIRECTORY`. Compiler SHA-256 is
`19acde9db389b00e3f4c2223271e1e5884055bb1dcbcad62e34df08fad65466d` and VM SHA-256 is
`7d83d83e2958cfd63f450e2a70b7a3641c5c120e06eeb35e2bbabf7b36bc679c`.
Published coverage policy and its separate observation gap are unchanged.

## Retained performance controls

The [raw measurements](html-body-element-controls.csv) contain 252 samples from
ordinary-page, explicit/omitted-table and fostered-row controls, using the same
compiler/VM against `1e5eb2e5`. Baseline/candidate/candidate/baseline cohorts each
have three samples. Source construction and complete result assertions remain
outside timing; validation starts after measurements finish.

At size 512, median milliseconds are:

| Control | Baseline | Candidate | Change |
| --- | ---: | ---: | ---: |
| Div pages | 145.730 | 144.304 | -1.0% |
| Article pages | 148.438 | 142.549 | -4.0% |
| Recovery pages | 123.008 | 122.331 | -0.6% |
| Inline pages | 179.733 | 178.632 | -0.6% |
| Explicit tables | 230.584 | 248.488 | +7.8% |
| Omitted table wrappers | 179.797 | 182.762 | +1.7% |
| Fostered rows | 449.258 | 440.702 | -1.9% |

Small and medium controls are mixed, from -2.4% to +5.6%. This is not a general
speed claim. The explicit-table increase is about 18 ms; the parser maintainer
proposes accepting this bounded functional cost with the controls retained for
the next delivery. Investigate widening costs or practical-limit regressions.
The existing fostered-row work-budget breach remains open; the example allowance
and comparative criteria are unchanged. Nested annotation tests exercise
8/32/128 ordinary ancestor levels and repeated scope searches within the current
work allowance, with exact work/depth and one-short depth checks.

Reproduce by compiling `tests/html_page_profile.panack`,
`tests/html_table_profile.panack` and `tests/html_foster_profile.panack` with
`PANACKELTY_BOOTSTRAP_ROOT=$PWD ./bin/panack compile ENTRY -o OUTPUT.bc`, verifying
with `./panack-vm check OUTPUT.bc` and running with `./bin/panack run OUTPUT.bc`.
Baseline copies use the eight HTML production modules from `1e5eb2e5`, with
profile imports redirected to those copies. Use the same compiler/VM and recorded
cohort order without concurrent validation work.
