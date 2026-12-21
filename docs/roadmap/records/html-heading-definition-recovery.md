# Heading and definition-list recovery

RM#191 / GI#789, 15 December 2026. Baseline `f9a45775` (PR#843).

## Behaviour and boundaries

The internal parser admits dl/dt/dd. Definition starts search for the nearest
dd or dt, stopping at special elements other than address, div and p. Explicit
definition ends require the same name and use HTML scope, which can cross a dl.
The shared implied-ending logic includes dd/dt alongside p/li. Definition elements
are optional at EOF or body/html endings and are special barriers for new list
items and ordinary end-tag searches.

A heading start closes a current heading after paragraph closure. A heading end
finds the nearest heading of any rank; a different rank diagnoses while retaining
the recovered tree. Intervening ordinary descendants diagnose; optional endings
are generated without an extra error. These rules follow the admitted parts of
the [HTML in-body algorithms](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inbody).

Formatting reconstruction, arbitrary block insertion beneath phrasing elements,
tables, templates, foreign content and unsupported pre-body recovery remain
explicit Unsupported results. This is an internal subset expansion, not a stable
public package or general HTML conformance claim. The parser remains independent
of networking and the future crawler.

## Validation and independent review

The end-tag suite grows from 37 to 52 groups. Matrices cover every heading-rank
pair, all dd/dt transitions, exact-name versus family matching, special barriers,
optional EOF/body endings, strict/capped diagnostics and exact/one-short work and
node bounds. Independent review found no implementation blocker and requested three additional
cross-family implied-ending/scope tests; all three are included. One new test's
manually counted diagnostic offset was corrected from 12 to 13 during validation.

The unmodified pinned tree corpus adds its two consecutive-heading cases (22 and
95): 20 selected and 92 excluded. Excluded cases are not passes. The wrong-oracle
control remains. A complete glossary extraction fixture checks both links and the
heading-recovery diagnostic in source and saved bytecode. The new
`html_page_profile.panack --family-scope` control checks heading/dt/dd recovery
at depths 8, 32 and 128, verifying every ancestor and final text outside timing.
Existing paragraph/list/body depth controls remain.

All 290 native assertions and 90 coverage-integrity checks pass. The
[six-module native evidence](html-heading-definition-coverage.json) records
73/74 functions (one un-emitted generated wrapper), 1,399/1,472 branch outcomes
and 3,345/3,367 lines: 20 zero and two unavailable. Complete session artifacts
remain in `build/html-family-coverage`; published global coverage is unchanged.
All 52 end groups pass source/saved execution, and the 27 new depth samples agree
on trees, counts and work. All ten HTML suites pass, including retained corpora,
complete examples/error paths, generator consistency and wrong-oracle controls.
Documentation, affected shell syntax and diff checks pass. Follow-up independent
review found no code/test/profile blockers; its two documentation corrections
are addressed. Independent final review supports integration with the recorded
performance trade-off; exact-head hosted checks remain
the integration gates. No full local compiler/VM validation is required for this isolated slice;
the compiler, VM and bootstrap inputs are unchanged.

## Performance and programme position

Ordinary-page comparisons use six samples per workload in baseline/current/
current/baseline order, with input construction and tree verification untimed.
At size 512, div changes 0.0%, article +0.9% and recovery -1.1%; smaller controls
range from -11.9% to -2.8%. These observations do not establish uniform gains or
settle general parser performance. The [raw evidence](html-heading-definition-profile.csv)
also retains both merge cohorts. The initial list512 slowdown prompted a second
ABBA cohort; both remain part of the assessment:

| Merge context | Count | First change | Repeat change |
| --- | ---: | ---: | ---: |
| list | 32 | -5.2% | +3.7% |
| late-body | 32 | +1.2% | +3.2% |
| many-edits | 32 | +1.1% | +1.1% |
| list | 128 | -2.4% | +1.9% |
| late-body | 128 | -6.2% | +2.8% |
| many-edits | 128 | +0.8% | +8.9% |
| list | 512 | +9.0% | +2.9% |
| late-body | 512 | -1.4% | +6.1% |
| many-edits | 512 | -3.1% | +1.5% |

List512 is slower in both cohorts, with varying magnitude. Other results also
vary; this is not proof that the slower samples are noise. The bounded feature
trade-off is accepted with independent review support. The parser implementation
owner will retain ordinary/merge/depth controls in the next recovery slice and
investigate repeatable worsening before comparative acceptance.
New family recovery inputs have no successful baseline result;
their absolute depth measurements are not speedups.

The environment is this arm64 Mac with macOS 26.5 and the unchanged v10 compiler
and VM. Desktop background activity and thermal state are uncontrolled. Baseline
modules are copied from `f9a45775` into an ignored comparison directory; only the
driver's document import changes. Compile with `PANACKELTY_BOOTSTRAP_ROOT=$PWD`,
verify saved files with `./panack-vm check`, and execute with `./bin/panack run`.
Temporary comparison sources are removed after measurement. Source/native
coverage evidence binds the compiler and VM identities.

Scope weights remain design 10, parser 25, queries 20, crawling 25, applications/
docs 10 and comparative acceptance 10. Completion estimates remain respectively
70%, 45%, 10%, 0%, 10% and 10%: 22.25 points, about 22% overall. This bounded
expansion does not change that coarse estimate or accept any whole area. Public
representation, broader tree repair, selectors, crawling and comparative
acceptance remain; GI#833 is separate. No release allocation or website publication
changes. Next: assess remaining ordinary-element support and active-formatting
reconstruction, retaining focused review and early performance controls.
