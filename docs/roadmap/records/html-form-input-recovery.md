# HTML forms and table inputs

RM#191 / GI#789, 16 December 2026. Baseline: `e8ae2eac` (PR#853).
This slice adds form-pointer recovery and table input handling to the internal
document parser. Public queries and the crawler remain separate work.

## Behaviour

The parser retains a stable form identity independently of the open-element
stack. A nested form start is ignored before it can close a paragraph. A form
end clears the pointer even when its target is absent or out of scope. For an
in-scope target it generates admitted implied endings, then removes only the
form from the stack. Descendants retain their tree parents and remain open.
Forms stop list-start and ordinary-end scans as special elements. They also
participate in adoption, where a form can be the furthest block that triggers
formatting repair. They do not create formatting markers or general scope
boundaries.

A table form is inserted at the current node without remaining on the open
stack. Its pointer persists. In-table hidden inputs use direct insertion without
formatting reconstruction; ordinary inputs use the existing foster fallback.
The first decoded `type` attribute must equal `hidden` apart from ASCII case;
whitespace, non-ASCII lookalikes and longer values do not match. Input end tags
are diagnosed and ignored in body processing.

These rules follow the [HTML body](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inbody)
and [table](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-intable)
algorithms for the admitted subset. Templates, select contexts, fragments,
foreign content and broader document recovery remain gated. Form/input ends
before the body retain the explicit structural-end Unsupported boundary rather
than changing insertion phases incorrectly. This is tree construction, not a
DOM form-owner association, form submission or scripting API.

## Review and evidence

Independent review found that removing a middle form invalidates the old
negative depth shortcut for formatting lookup even without topology activation.
Depth now supplies only a positive hint; misses search the actual stack with
charged work. Tree parent/depth metadata is not rewritten to match the stack.
Review also identified premature wrapper creation on pre-body form/input ends;
the retained explicit boundary now covers both names in all four early phases.

Seven assertion groups cover complete trees, nested starts, retained descendants,
stale and out-of-scope pointers, identity after a second form, table rows and
sections, hidden-value matching, formatting/adoption, strict ordering, diagnostic
caps and exact/one-short resource budgets. Additional review regressions cover
li/dd/dt barriers, ignored nested starts inside a paragraph and strict syntax
before retained-stack copying. The saved-page example checks three ordered links
and four diagnostics across both normal and table forms.

All retained parser, topology and corpus suites pass in source and verified saved
v10, including wrong-oracle controls. The complete extraction transcripts, file
errors and usage checks pass, as do the 90 coverage-integrity checks, layout,
shell syntax and documentation checks. Independent review approved the corrected
code, tests and bounded performance disposition. Whole-project local acceptance
is not claimed; exact-head hosted checks remain the integration gate. The unchanged
pinned upstream corpus remains 63/112 trees; none of the remaining
cases becomes fully admitted solely through form/input handling. No global
coverage policy, release allocation or website content changes are selected.

The isolated mutation restored the negative lookup shortcut when stored depth
is at or beyond the open-stack length. It failed exactly the formatting group
(seven groups, one failure); the normal source passes all seven. The mutation
used copies of the production modules and test helpers, leaving the checkout's
implementation unchanged.

All 361 focused native assertions pass. The [coverage report](html-forms-coverage.json)
binds eight production modules and retained artifacts to compiler SHA-256
`19acde9db389b00e3f4c2223271e1e5884055bb1dcbcad62e34df08fad65466d`
and VM SHA-256
`7d83d83e2958cfd63f450e2a70b7a3641c5c120e06eeb35e2bbabf7b36bc679c`.
It records 118/122 functions (four unavailable), 2,373/2,517 branch outcomes and
4,287/4,334 lines (30 zero, 17 unavailable). The full collection remains in
`build/html-forms-final-coverage`; the report does not redefine published policy.
Reproduce with `sh tests/html_source_coverage.sh NEW_OUTPUT_DIRECTORY`.

## Performance and next work

The [retained controls](html-forms-controls.csv) compare ordinary pages, valid
tables and fostered rows against the baseline, with the same compiler/VM and
baseline/candidate/candidate/baseline order. Each cohort has three samples per
case; construction and result verification are outside timers. No validation
suite runs concurrently with those timings.

Reproduce controls by compiling `tests/html_page_profile.panack`,
`tests/html_table_profile.panack` and `tests/html_foster_profile.panack` with
`PANACKELTY_BOOTSTRAP_ROOT=$PWD ./bin/panack compile ENTRY -o OUTPUT.bc`, verifying
each with `./panack-vm check OUTPUT.bc`, then using `./bin/panack run OUTPUT.bc`.
For baseline controls, copy the eight `packages/html/src` production modules from
`e8ae2eac`, point copies of those profiles at the copied document module, and
compile with the same compiler. Run the recorded cohort order without concurrent
validation; retain all raw rows.

| Workload | Count | Baseline ms | Candidate ms | Change |
| --- | ---: | ---: | ---: | ---: |
| page / div | 32 | 10.704 | 9.418 | -12.0% |
| page / article | 32 | 9.877 | 9.482 | -4.0% |
| page / recovery | 32 | 10.579 | 9.778 | -7.6% |
| page / inline | 32 | 12.253 | 11.466 | -6.4% |
| page / div | 128 | 35.794 | 35.377 | -1.2% |
| page / article | 128 | 34.676 | 36.008 | +3.8% |
| page / recovery | 128 | 31.274 | 33.189 | +6.1% |
| page / inline | 128 | 43.338 | 46.647 | +7.6% |
| page / div | 512 | 135.642 | 139.525 | +2.9% |
| page / article | 512 | 138.943 | 142.772 | +2.8% |
| page / recovery | 512 | 118.069 | 127.307 | +7.8% |
| page / inline | 512 | 173.964 | 178.175 | +2.4% |
| table / explicit | 32 | 15.598 | 15.619 | +0.1% |
| table / omitted | 32 | 12.023 | 11.582 | -3.7% |
| table / explicit | 128 | 57.103 | 58.017 | +1.6% |
| table / omitted | 128 | 43.799 | 45.456 | +3.8% |
| table / explicit | 512 | 242.849 | 221.788 | -8.7% |
| table / omitted | 512 | 180.420 | 171.426 | -5.0% |
| foster / foster | 32 | 22.056 | 23.132 | +4.9% |
| foster / foster | 128 | 90.514 | 94.458 | +4.4% |
| foster / foster | 512 | 426.294 | 446.143 | +4.7% |

The mixed controls show no broad performance improvement. At size 512, ordinary
page medians cost 2.4–7.8% more (about 4–9 ms), valid tables cost 5.0–8.7% less,
and fostered rows cost 4.7% more (about 20 ms). Treat these as bounded evidence,
not isolated causal attribution or a general speed claim. Parser maintainers
propose accepting this functional trade-off, retaining these controls in the
next functional slice, and investigating a widening or practical-limit regression.
The existing 512-row foster work-budget breach remains open under GI#789;
neither example limits nor the comparative acceptance criteria are relaxed.

The lookup correction deliberately pays for a stack search when the positive
depth hint misses. The normal matching-depth path remains constant time. Final
comparative acceptance remains open; this slice does not claim general HTML
completeness or better performance than another toolkit.

Next: remaining body/select handling and document recovery, followed by public
query/navigation APIs and the concurrency-backed crawler. Programme scope
weights stay fixed; this bounded slice leaves the coarse parser estimate at
55%, or 24.75 earned programme points overall. No programme area is accepted.
