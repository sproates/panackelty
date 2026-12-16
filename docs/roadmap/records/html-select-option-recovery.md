# Select and option recovery

RM#191 / GI#789, 16 December 2026. Baseline: `8d6ab10b` (PR#854).
This slice adds select, option and optgroup handling to the internal document
parser, including omitted endings and interactions with existing body/table rules.

## Behaviour and boundaries

The implementation follows the current [HTML body rules](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inbody),
which admit ordinary element children inside selects. It does not implement the
older dedicated select insertion mode. Select is a general-scope boundary and
special element, but creates no active-formatting marker. Formatting entries
can therefore reconstruct outside a closed select.

A nested select start closes the in-scope select and is ignored. An in-body input
start closes an in-scope select before reconstruction and insertion. Textarea
keeps its existing RCDATA behaviour. Option starts generate implied endings
except optgroup; optgroup and separator starts generate all admitted implied
endings. Remaining option/group scope determines whether to report a parse error.
Outside selects, an option/group start only pops a current option. Option and
optgroup end tags use ordinary end handling, not a special scope boundary.

Table fallback retains foster insertion. Hidden inputs still use the direct
table rule; ordinary inputs reach body recovery. Cells and captions retain their
own table rules. Early select/option/group ends remain explicit Unsupported
boundaries, alongside templates, foreign content, fragments and broader document
recovery. This adds tree construction, not browser selection or form submission.

## Review and validation

Review identified two errors that can arise at the same separator: closing a
misnested paragraph, then finding an option still in scope. Permissive mode now
retains both diagnostics; strict mode skips later scope work once the first error
is known. Option/group preparation also avoids a redundant group search once an
option already establishes the error condition.

Eight groups assert complete trees, omitted endings, ordinary children, nested
select/input recovery, separators, options outside selects, scope, formatting,
table placement, strict/capped diagnostics and exact/one-short resource budgets.
Review additions exercise retained formatting after explicit closure, nested
select recovery and input popping, plus implied option/group endings through
form, object, cell and caption closures. The extraction fixture checks three
ordered links and six table-content diagnostics.

The pinned corpus adds cases 30, 35 and 100: 66/112 complete trees, with 46
exclusions. Their expected trees agree with the current rules despite older
diagnostic wording in the unchanged fixture. Source/saved profile checks assert
every select/option/text field and reject a deliberately wrong text oracle.

All retained HTML suites pass in source and verified saved v10, including the
66-tree corpus, full extraction transcripts/error paths and profile wrong-oracle
controls. The 90 coverage-integrity tests, layout/shell and documentation checks
pass. Independent review approved the corrected implementation, tests and bounded
performance disposition. Whole-project local acceptance is not claimed; exact-head
hosted checks remain the integration gate. No published coverage policy,
compiler/VM, release allocation or website changes are selected.

The strict budget regression derives its first-error budget from an otherwise
identical `<dl>` token, whose lexical cost and paragraph closure match `<hr>`.
The separator must return Syntax at that budget and WorkLimit one unit below.
Removing its strict guard fails exactly the limits group; removing the diagnostic
count increment fails exactly the separator group. Both isolated mutants report
eight groups with one failure; the normal implementation passes all eight.
Independent review verified these outcomes and the performance disposition.

All 369 focused native assertions pass. The [coverage report](html-select-coverage.json)
binds eight production modules and retained artifacts to compiler SHA-256
`19acde9db389b00e3f4c2223271e1e5884055bb1dcbcad62e34df08fad65466d`
and VM SHA-256
`7d83d83e2958cfd63f450e2a70b7a3641c5c120e06eeb35e2bbabf7b36bc679c`.
It records 121/125 functions (four unavailable), 2,433/2,579 branch outcomes and
4,337/4,384 lines (30 zero, 17 unavailable). Complete evidence remains in
`build/html-select-final-coverage`. Reproduce with
`sh tests/html_source_coverage.sh NEW_OUTPUT_DIRECTORY`; published policy is
unchanged.

## Performance and next work

Retained ordinary-page, valid-table and fostered-row controls compare the same
compiler/VM against `8d6ab10b`, in baseline/candidate/candidate/baseline order with
three samples per cohort. A separate option workload measures 32/128/512 choices
within the saved-page example's work allowance. Source construction and complete
result verification stay outside timers; validation runs after timing completes.

The [raw controls](html-select-controls.csv) retain every sample:

| Workload | Count | Baseline ms | Candidate ms | Change |
| --- | ---: | ---: | ---: | ---: |
| page / div | 32 | 9.419 | 9.403 | -0.2% |
| page / article | 32 | 9.325 | 9.425 | +1.1% |
| page / recovery | 32 | 9.812 | 10.008 | +2.0% |
| page / inline | 32 | 11.553 | 11.896 | +3.0% |
| page / div | 128 | 36.228 | 36.211 | -0.0% |
| page / article | 128 | 36.464 | 36.545 | +0.2% |
| page / recovery | 128 | 33.450 | 32.645 | -2.4% |
| page / inline | 128 | 45.425 | 45.975 | +1.2% |
| page / div | 512 | 145.649 | 146.201 | +0.4% |
| page / article | 512 | 147.560 | 148.603 | +0.7% |
| page / recovery | 512 | 124.502 | 126.363 | +1.5% |
| page / inline | 512 | 183.766 | 187.222 | +1.9% |
| table / explicit | 32 | 14.769 | 15.130 | +2.4% |
| table / omitted | 32 | 11.469 | 11.520 | +0.4% |
| table / explicit | 128 | 59.353 | 57.609 | -2.9% |
| table / omitted | 128 | 49.162 | 44.713 | -9.0% |
| table / explicit | 512 | 235.685 | 231.006 | -2.0% |
| table / omitted | 512 | 183.577 | 180.113 | -1.9% |
| foster / foster | 32 | 22.521 | 23.236 | +3.2% |
| foster / foster | 128 | 91.632 | 94.832 | +3.5% |
| foster / foster | 512 | 452.536 | 447.482 | -1.1% |

At size 512, ordinary-page medians cost 0.4–1.9% more (0.6–3.5 ms); valid tables
cost about 1.9–2.0% less and fostered rows about 1.1% less. These are bounded
mixed observations, not a general speed claim. The parser maintainer proposes
accepting the functional slice with controls retained in the next delivery and
investigation if costs widen or threaten practical use. The existing fostered-row
work-budget breach remains open; example limits and comparative criteria do not
change.

The new [option workload](html-select-profile.csv) has medians of 4.346, 16.821
and 64.305 ms for 32, 128 and 512 choices. It uses 28,134, 36,198 and 68,454 work
units respectively, all within the example's 16,777,216 allowance. This is a
bounded flat-choice control, not evidence for arbitrary nesting or all select
interactions.

Reproduce by compiling `tests/html_page_profile.panack`,
`tests/html_table_profile.panack`, `tests/html_foster_profile.panack` and
`tests/html_select_profile.panack` with `PANACKELTY_BOOTSTRAP_ROOT=$PWD ./bin/panack
compile ENTRY -o OUTPUT.bc`, verifying with `./panack-vm check OUTPUT.bc`, and
running with `./bin/panack run OUTPUT.bc`. Baseline controls copy the eight HTML
production modules from `8d6ab10b`, redirect the existing profile imports to those
copies and use the same compiler/VM. Run the recorded cohort order without other
validation work.

Next: remaining body families and document recovery, followed by public
navigation/query APIs and the concurrency-backed crawler. Fixed programme weights
and the coarse parser estimate remain unchanged: 55% parser completion and 24.75
earned programme points. No whole area has final acceptance.
