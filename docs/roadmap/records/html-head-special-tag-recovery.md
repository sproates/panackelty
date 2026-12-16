# Head, document and special-tag recovery

RM#191 / GI#789, 16 December 2026. Baseline `54602921` (PR#857).
This batch extends the internal parser's recovery before the body and its head
metadata handling. It does not publish an HTML package or execute page content.

## Behaviour

Stray end tags before html, before head, in head and after head diagnose and are
ignored without advancing the insertion mode. Body/html/br ends instead create
or close the appropriate implied wrappers. Head ends do likewise before or in
head, but are ignored after head. Consequently,
following comments and head content retain the correct parents. Duplicate head
starts in or after head, and head/frame starts in body, diagnose and are ignored.

Base, basefont, bgsound, link and meta are void metadata nodes. They work inside
head, through the retained head pointer after its closure, and under body rules.
Late metadata diagnoses and does not prematurely create a body or reconstruct
active formatting. Attributes and source positions are retained; metadata stays
inert and cannot change the UTF-8 input contract or resolve URLs implicitly.

Image starts diagnose and become img nodes. Br ends diagnose and become br starts
without attributes; tokenizer errors for end-tag attributes or a trailing solidus
still precede that recovery. Keygen uses the current void-element rules, including
formatting reconstruction. Other supported void ends diagnose and are ignored.
Stray template ends diagnose without changing table, section, row or column-group
context. Template starts remain unsupported, so no live template can be closed.

A misplaced canonical doctype diagnoses and is ignored without changing the
already selected document mode. Other doctype forms remain unsupported. Duplicate
html/body attribute merging, self-closing non-void recovery, templates, foreign
content, fragments, noscript's scripting policy and framesets remain open.

Rules follow the current [HTML parsing standard](https://html.spec.whatwg.org/multipage/parsing.html),
including its before-html, before-head, in-head, after-head, body and table modes.

## Review and validation

Independent review identified the need to route stray template ends before
column-group fallback. The correction preserves the table stack and emits one
end-tag diagnostic, with complete-tree regressions for table, section, row and
column-group contexts. Review additions also prove strict early-end diagnosis
precedes implied-node allocation, and late metadata retains head parentage and
provenance even after an outer comment.

Ten focused test groups cover metadata placement, ignored and exceptional early
ends, aliases, special starts/ends, canonical doctypes, diagnostic ordering and
resource limits. Existing early-end boundary matrices now assert recovery,
strict errors and capped diagnostics rather than Unsupported. The pinned tree
selection adds nineteen cases: 89/112 selected, 23 excluded. The unchanged text
selection has fourteen cases and ten inapplicable initial states. Extraction
includes a complete head-recovery transcript with late title and metadata,
ignored tags and a real body link.

All 396 focused native assertions pass. The [coverage report](html-head-coverage.json)
records 126/130 functions (four unavailable), 2,497/2,641 branch outcomes and
4,379/4,425 lines (29 zero, 17 unavailable). The complete collection remains at
`build/html-head-final-coverage`; reproduce with
`sh tests/html_source_coverage.sh NEW_OUTPUT_DIRECTORY`. Compiler SHA-256 is
`19acde9db389b00e3f4c2223271e1e5884055bb1dcbcad62e34df08fad65466d`, and VM SHA-256 is
`7d83d83e2958cfd63f450e2a70b7a3641c5c120e06eeb35e2bbabf7b36bc679c`.
Published coverage policy and its separate observation gap are unchanged.

All retained HTML tokenizer, reference, text, script, opening, attribute,
page-structure, topology, tree and end-tag suites pass in source and verified
saved v10. Complete extraction transcripts and error paths, profile parity and
wrong-oracle controls pass. Coverage-integrity tests (90), layout, shell and
documentation checks pass. Independent review approves the corrected code,
tests, evidence and bounded performance disposition. This is focused component
validation, not a local whole-project acceptance claim.
No whole programme area is accepted by this intermediate delivery. Fixed scope
weights and the provisional 24.75-point estimate remain unchanged. Public queries,
crawling and comparative acceptance remain open; release allocation and website
publication are unchanged.

## Retained performance controls

The [raw controls](html-head-controls.csv) retain 252 samples across 21 cases,
with six samples per variant/case in baseline/candidate/candidate/baseline cohorts.
Both versions use the same compiler/VM. Source construction and complete result
oracles stay outside the timers; no validation ran concurrently with timing.
Work and node counts are unchanged in every case.

At size 512, median milliseconds are:

| Control | Baseline | Candidate | Change |
| --- | ---: | ---: | ---: |
| Div pages | 146.399 | 145.343 | -0.72% |
| Article pages | 150.093 | 145.383 | -3.14% |
| Inline pages | 176.788 | 184.032 | +4.10% |
| Recovery pages | 125.498 | 125.606 | +0.09% |
| Explicit tables | 231.718 | 251.895 | +8.71% |
| Omitted table wrappers | 172.571 | 181.942 | +5.43% |
| Fostered rows | 458.711 | 446.704 | -2.62% |

Every size-32 control is slower, by 1.54–9.28%. Explicit tables regress at all
three sizes: +8.60%, +8.53% and +8.71%, adding 20.178 ms at size 512. This is
another explicit-table increase following the [previous batch](html-generic-elements-text-modes.md#retained-performance-controls).
Both cohorts remain available; multiplying percentages from separate runs would
not establish a measured cumulative cost. Other medium results range from -4.19%
to +2.68%, excluding explicit tables.

Independent review recomputed the observations and supports this bounded
functional cost, with the deviations explicit and controls retained. This does
not establish overall performance acceptance. Maintainers retain responsibility
for investigating widening costs or practical-limit regressions. The existing
foster512 breach remains open at 27,811,095 work units, above the example allowance
of 16,777,216. No limit is raised by this change.

Reproduce with `tests/html_page_profile.panack`, `tests/html_table_profile.panack`
and `tests/html_foster_profile.panack`, compiled through `./bin/panack compile`
with `PANACKELTY_BOOTSTRAP_ROOT=$PWD`, verified by `./panack-vm check` and run with
`./bin/panack run`. Baseline copies use the eight HTML production modules at
`54602921`, with profile imports redirected to those copies. Preserve the same
compiler/VM and cohort order, without concurrent validation work.
