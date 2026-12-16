# Wrapper attributes and self-closing recovery

RM#191 / GI#789, 16 December 2026. Baseline `c48c8846` (PR#858).
This batch removes two document-recovery gates in the internal parser. Repeated
html/body starts retain useful attributes without creating duplicate wrappers;
self-closing non-void starts recover as open elements.

## Behaviour and bounds

A repeated html start diagnoses and merges missing attributes into the existing
html element, including before/in/after head and after body/html. A repeated body
start does the same in body mode. After-body/html fallback retains its separate
phase-transition diagnostic. First values and attribute order are preserved;
new names append in incoming order. Node identity, parent, depth, original offset
and implied provenance stay unchanged. Attribute updates affect arena payload,
not ordered topology or pending text. The root pointer is assigned only to an
html element, never to the canonical doctype whose name is also html.

Table/section/row fallback retains its table diagnostic before wrapper recovery.
Cells use body rules directly, and html starts in colgroup delegate without
closing the group. Raw-text modes continue to treat apparent wrapper markup as
text. Templates, foreign content, fragments, noscript policy and framesets remain
explicitly unsupported.

Each retained-name comparison is charged before equality is tested. A missing
name is appended only after document attribute/output checks and copy charges.
Only newly retained names and values consume those totals. Existing token-level
bounds still apply to incoming and discarded values. No-op merges avoid copying
the arena. Successful additions preserve all other node fields and charge the
arena copy. Strict duplicate-wrapper syntax precedes attribute application.

An emitted start tag's self-closing flag remains pending until tree processing
finishes. Successfully inserted void elements acknowledge it. Other starts,
including ignored tags, report `NonVoidHtmlElementStartTagWithTrailingSolidus`
at the original tag start before the next token is read. An inserted non-void element remains
open, with ordinary formatting, text-mode and leading-newline behaviour. Lexical
and earlier tree errors retain their order. Allocation can fail before this
post-processing diagnostic; strict mode does not bypass resource limits.
End tags keep their existing tokenizer solidus diagnostic. Unsupported special
starts are not silently admitted by this recovery.

Rules follow the current [HTML parsing standard](https://html.spec.whatwg.org/multipage/parsing.html),
including wrapper attribute merging, column-group delegation and self-closing
flag acknowledgement.

## Review and validation

Independent review found that building a temporary name map did not charge its
internal comparisons/copies fully. The final merge uses a directly charged scan.
A wide-wrapper regression independently derives a 4,734-unit work difference
between six early and late name matches over 128 retained attributes. The old
map strategy would report equal work for those cases and fail the assertion.
Review additions cover pre-scanned style starts following table text, tokenizer
errors before table-text flushing, and strict allocation failure before the
solidus diagnostic. A small guard avoids classifying every ordinary element a
second time solely to acknowledge an absent flag.

Ten focused groups cover wrapper phases, stable provenance, pending formatting,
active topology, table contexts, self-closing modes and ignored starts, diagnostic
order and independent retained/resource limits. Existing self-closing boundary
tests now assert permissive recovery and strict syntax. The unchanged attribute
fixture accepts 270 cases, including four formerly unsupported self-closing
starts; twenty input-stream cases remain unsupported and 1,316 are outside scope.
Pinned tree coverage adds case 88: 90/112 selected, 22 excluded. Complete
extraction includes `wrapper-recovery.html` and its expected transcript.

All 406 focused native assertions pass. The [coverage report](html-wrapper-coverage.json)
records 127/131 functions (four unavailable), 2,550/2,693 branch outcomes and
4,427/4,472 lines (28 zero, 17 unavailable). The complete collection is retained
at `build/html-wrapper-final-coverage`; reproduce with
`sh tests/html_source_coverage.sh NEW_OUTPUT_DIRECTORY`. Compiler SHA-256 is
`19acde9db389b00e3f4c2223271e1e5884055bb1dcbcad62e34df08fad65466d`, and VM SHA-256 is
`7d83d83e2958cfd63f450e2a70b7a3641c5c120e06eeb35e2bbabf7b36bc679c`.
Published coverage policy and the separate observation gap are unchanged.

Coverage-integrity tests (90), layout, shell and documentation checks pass.
All retained HTML suites pass in source and verified saved bytecode, including
complete extraction/error paths, profile parity and wrong-oracle controls.
Independent review findings are addressed. This remains focused component
validation, not a local whole-project acceptance claim.
This is an intermediate RM#191 / GI#789 delivery, not a public package or whole
programme acceptance. Fixed weights and the provisional 24.75-point estimate
remain unchanged. Further parsing contexts, public queries, crawling and
comparative acceptance remain open. Release and website publication are unchanged.

## Retained performance controls

The [raw controls](html-wrapper-controls.csv) retain 252 samples across 21 cases,
with six samples per variant/case in baseline/candidate/candidate/baseline cohorts.
Both variants use the same compiler/VM, with source construction and complete
oracles outside the timers. Validation ran only after timing finished. Work and
node counts are unchanged for every control.

At size 512, median milliseconds are:

| Control | Baseline | Candidate | Change |
| --- | ---: | ---: | ---: |
| Div pages | 142.153 | 142.623 | +0.33% |
| Article pages | 143.975 | 144.207 | +0.16% |
| Inline pages | 184.691 | 180.441 | -2.30% |
| Recovery pages | 128.787 | 124.212 | -3.55% |
| Explicit tables | 223.267 | 227.025 | +1.68% |
| Omitted table wrappers | 182.405 | 185.448 | +1.67% |
| Fostered rows | 460.233 | 446.089 | -3.07% |

Medium article and div cases are slower by 12.79% and 7.37%, adding 4.814 ms and
2.669 ms respectively. Other medium cases improve by 1.25–4.19%. Small cases
range from -7.34% to +5.48%. These mixed observations do not establish a general
speed improvement or explain away slower cases. The preceding table regressions
remain recorded in their original cohorts; separate runs do not establish a
cumulative percentage. Comparative performance acceptance remains open, including
the existing foster512 budget breach at 27,811,095 work units against the example
allowance of 16,777,216. No limits are raised. Independent review verified the
raw figures and supports the bounded functional cost with these deviations
explicit, retained controls and comparative acceptance still open.

Reproduce using `tests/html_page_profile.panack`, `tests/html_table_profile.panack`
and `tests/html_foster_profile.panack`, compiled with `./bin/panack compile` under
`PANACKELTY_BOOTSTRAP_ROOT=$PWD`, verified with `./panack-vm check` and run through
`./bin/panack run`. Baseline copies use the eight HTML production modules at
`c48c8846`, with profile imports redirected to those copies. Retain the same
compiler/VM and cohort order, without concurrent validation work.
