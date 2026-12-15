# Body endings and ordinary end-tag recovery

RM#191 / GI#789, 15 December 2026. This slice builds on `975b37d7` and follows
paragraph/list recovery while keeping performance work alongside implementation.

## Behaviour and limits

Body and html end tags retain the open-element stack. They diagnose once when
non-optional elements remain, then move to the appropriate trailing-content mode.
EOF in that mode does not add another open-element error. Later content diagnoses
UnexpectedContentAfterBody and resumes in-body processing, so text can still
belong inside an open paragraph, container or live formatting element. Whitespace
does not change the trailing mode. Comments attach to html after body and to the
document root after html. This corrects the previous shortcut that closed an open
paragraph and attached all trailing whitespace directly to body.

Whitespace and substantive text are split before trailing-mode dispatch, keeping
the error at the first nonwhite source byte. Reference-generated whitespace follows
the same rules; a tab reference followed by a comment must not accidentally move
the parser back into body mode. Tokenizer diagnostics precede tree diagnostics,
retention caps preserve counts, and strict mode stops at the first error.

Ordinary end recovery is deliberately limited to the admitted span/head/text-element
family. A missing target or intervening special element diagnoses and preserves the
stack. Crossing live formatting to close an ancestor remains Unsupported; this
slice does not reconstruct formatting or implement arbitrary end-tag families.
Heading-family, void-end, unknown-element and other specialised recovery remains
outside the admitted subset. Late html start tags/doctypes and unsupported pre-body
contexts still fail explicitly rather than return a plausible but incorrect tree.

The rules follow the [HTML in-body](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inbody),
[after-body](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-afterbody)
and [after-after-body](https://html.spec.whatwg.org/multipage/parsing.html#the-after-after-body-insertion-mode)
algorithms for the admitted subset. The former body pointer is removed: trailing
text uses the retained current node; head/html pointers still place their special
content. Searches, stack visits and token reprocessing consume existing work units.

## Review and validation

The end-tag matrix grows from 23 to 37 groups, with full trees, optional-element
retention, live formatting, comments, ordinary barriers, late references, repeated
endings, strict/capped diagnostic order, original UTF-8/CRLF positions and exact
work bounds. A saved-page example extracts links on both sides of a misplaced body
end. Retained upstream corpora remain part of validation; no expanded conformance
claim is implied by manually added cases.

Independent review found that accepting an extra `</head>` after head could move
later styles into body. The AfterHead boundary now rejects that unsupported case,
with permissive and strict regressions. Requested reference/phase and repeated-end
diagnostic tests were added. All 275 native assertions and 90 coverage-integrity
checks pass. The [six-module native evidence](html-body-end-coverage.json) records
71/72 functions (one un-emitted generated wrapper), 1,375/1,448 branch outcomes
and 3,337/3,359 lines: 20 zero and two unavailable. Complete session artifacts
remain in `build/html-body-coverage`, separate from published global coverage.
Source/saved body-scope results agree on 27 samples, and the previous 36 deep-scope
saved cases still pass. All 37 end groups pass in both execution modes. Three
retained script cases previously marked unsupported now assert upstream text and
the extra unmatched-end diagnostic: 22 accepted, zero unsupported, 18 inapplicable,
with the wrong-oracle control retained. All ten HTML suites now pass, including
retained corpora, complete examples/error paths and generator consistency.
Documentation, shell syntax and diff checks pass. Self-review covered the complete
diff, removed pointer/comparison files, changed phase invariants and coverage
limits. Independent follow-up review approved the adapter and final records with
no outstanding blockers. Hosted checks on the final revision remain the
integration gate. No compiler/VM, bootstrap or whole-project local acceptance
is claimed for this isolated HTML change.

## Performance and programme position

The [raw measurements](html-body-end-profile.csv) retain paired ordinary-page and
text-merge controls, a second ordinary-page cohort prompted by the initial
article128 regression, and absolute depth controls. Each paired cohort uses six
samples per workload in baseline/current/current/baseline order. Both ordinary
cohorts are reported; the second does not replace the first.

| Ordinary context | Sections | First change | Repeat change |
| --- | ---: | ---: | ---: |
| div | 32 | -6.8% | -1.2% |
| article | 32 | -3.9% | +5.2% |
| recovery | 32 | -4.1% | -2.9% |
| div | 128 | +0.4% | -8.3% |
| article | 128 | +7.7% | -7.7% |
| recovery | 128 | -3.0% | +1.8% |
| div | 512 | -1.5% | +7.5% |
| article | 512 | -4.3% | +1.1% |
| recovery | 512 | -0.4% | +8.0% |

Merge512 medians change +0.4% for list, +2.2% for late-body and +0.4% for
many-edits. Smaller merge results range from -7.4% to +4.8%. These are mixed
observations, not uniform gains, proof of no regression, or proof that slower
samples are noise. Independent review supports accepting the bounded feature
trade-off with both cohorts retained. The parser implementation owner will rerun
ordinary/merge/depth controls during the next feature slice and investigate a
repeatable worsening before comparative acceptance. No global threshold or general
performance acceptance is established.

Measurements used this arm64 Mac on macOS 26.5, unchanged `bin/panack`,
`panack-vm` and `bootstrap/compiler-v10.bc`; compiler/VM identities are bound by
the native evidence above. Compile with `PANACKELTY_BOOTSTRAP_ROOT` set to the
checkout, verify each saved file using `./panack-vm check FILE.bc`, then run it
with `./bin/panack run FILE.bc`. Drivers are `tests/html_page_profile.panack`
and `tests/html_merge_profile.panack`. For the baseline, copy the six production
HTML modules from `975b37d7` into an ignored directory in this checkout and change
only the driver document import before compiling through the same toolchain.
The ordinary drivers are otherwise identical. Comparisons ran after compilation
and before full validation; desktop background activity and thermal state were
not controlled. Input construction and result verification are outside the timer.
Comparison sources were removed after measurement. A new `--body-scope` mode in `tests/html_page_profile.panack` exercises
body/html resumption and missing-span barriers at depths 8, 32 and 128, checking
all constructed ancestor links and final text outside the timed region. These
new inputs have no successful baseline result; absolute timings are not speedups.

Scope weights remain 10/25/20/25/10/10. On validated integration, the provisional
parser estimate advances from 40% to 45% for the combined paragraph/list and
body-ending recovery slices. Other estimates remain 70/10/0/10/10% for design,
queries, crawling, applications and comparative acceptance. The contribution is
22.25 points, about 22% overall, up from 21%; no whole area is accepted and the
scope denominator is unchanged. Public representation, broader tree repair,
selectors, crawling and comparative acceptance remain. GI#833 is separate.
No release allocation, stable installed API or website publication changes.
Next: assess heading/definition-list and remaining ordinary element support before
active-formatting reconstruction, retaining the same review and performance cycle.
