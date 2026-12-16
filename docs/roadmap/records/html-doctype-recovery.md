# HTML doctype recovery and document modes

RM#191 / GI#789, 16 December 2026. This intermediate internal-parser batch
extends the canonical doctype path to all doctype tokenisation states and the
three document modes. General HTML profile and public package acceptance remain
open.

## Behaviour and bounds

The scanner retains a name, optional public/system identifiers and force-quirks
flag. Names fold ASCII capitals; identifiers retain case and literal references.
CR/CRLF normalise, nulls recover with diagnostics, and malformed quotes, missing
names/identifiers, bogus tails and EOF follow their distinct state rules.
`Document.doctype` retains only the initial declaration. Its tree node retains
original parentage and byte provenance; identifiers are metadata, not attributes.
Missing versus explicitly empty identifiers remain distinguishable.

The initial insertion mode selects no-quirks, limited-quirks or quirks. The
[current HTML parsing rules](https://html.spec.whatwg.org/multipage/parsing.html#the-initial-insertion-mode)
select quirks for HTML 4.01 transitional/frameset IDs with either a missing or
empty system ID. A nonempty system ID selects limited quirks. Exact and prefix
compatibility comparisons are ASCII case-insensitive. An invalid initial
declaration diagnoses separately from lexical errors. Later declarations cannot
change mode or retained metadata. A doctype named head/body cannot replace the
corresponding element pointers.

Every scanner transition charges before work. Field text uses the existing
bounded binary-carry builder. The combined transient name/identifier bytes obey
the output allowance; retained IDs add to document output once, and node
allocation charges the name once. Identifier classification reserves four times
the input identifier byte length plus 8,192 units for the fixed compatibility
table, copying and comparisons. Canonical declarations with absent IDs bypass
that table. Strict lexical errors stop in the scanner; strict initial-mode errors
precede retained allocation and classification. No limits are increased.

## Validation

Nine focused groups cover standard and legacy spellings, literal identifiers,
all document modes, exact/prefix boundaries, force-quirks precedence, table
placement, misplaced declarations, provenance and exact/one-short limits.
The unchanged pinned `test3.test` fixture contributes 824 doctype cases: 772
supported, 52 explicitly unsupported input-character cases, and 782 other tokens
outside this adapter. Original token payloads, force-quirks flags and diagnostic
coordinates are asserted. The fixture uses UTF-16 columns for supplementary
characters; the adapter converts them to UTF-8 offsets and scalar columns.
Both diagnostic caps and strict first-error behaviour are checked. A deliberately
wrong expected declaration must fail exactly one case.

Independent review requested additional mode-boundary tests and documentation
of metadata/byte accounting; both are included. All 415 focused native assertions
pass. The [focused coverage report](html-doctype-coverage.json) records 130/134
functions (four unavailable), 2,731/2,905 branch outcomes and 4,577/4,628 lines
(32 zero, 19 unavailable). This excludes upstream corpus executions and does not
change published coverage policy or close the separate observation gap.
The complete collection is retained at `build/html-doctype-final-coverage`;
reproduce with `sh tests/html_source_coverage.sh NEW_OUTPUT_DIRECTORY`.
Compiler SHA-256 is
`19acde9db389b00e3f4c2223271e1e5884055bb1dcbcad62e34df08fad65466d`, and VM SHA-256 is
`7d83d83e2958cfd63f450e2a70b7a3641c5c120e06eeb35e2bbabf7b36bc679c`.
All 90 coverage-integrity tests, layout, shell and documentation checks pass.
All retained HTML suites pass in source and verified saved v10, including
complete extraction/error paths, the doctype corpus and wrong-oracle control,
and recovery profile parity/sensitivity checks. Independent review is complete
with findings addressed. This is focused component validation, not a local
whole-project acceptance claim.

## Programme position

The fixed programme weights and provisional 24.75-point estimate are unchanged.
Remaining specialised parsing contexts include templates, foreign content,
fragments, noscript policy, framesets and processing instructions. Public queries/navigation, crawling,
applications and comparative acceptance remain ahead. Release allocation and
website publication are unchanged: this internal development component has no
new released website claim.

## Retained performance controls

The [252 raw samples](html-doctype-controls.csv) compare baseline `384f1d1b` with
this implementation, using the same compiler and VM, with no concurrent
validation. Four cohorts run baseline/candidate/candidate/baseline; each of the
21 controls has six samples per variant. Work and node counts remain unchanged.
Size-512 medians in milliseconds are:

| Control | Baseline | Candidate | Change |
| --- | ---: | ---: | ---: |
| Div pages | 151.351 | 144.127 | -4.77% |
| Article pages | 145.968 | 150.639 | +3.20% |
| Recovery pages | 123.580 | 128.196 | +3.74% |
| Inline pages | 179.981 | 183.251 | +1.82% |
| Explicit tables | 239.767 | 230.274 | -3.96% |
| Omitted table wrappers | 175.297 | 179.559 | +2.43% |
| Fostered rows | 445.828 | 440.936 | -1.10% |

The small foster case is slower by 19.33%, adding 4.293 ms (22.202 to 26.495 ms).
Both candidate cohorts are slower; this is an observed regression, not dismissed
as noise. Medium foster adds 2.47% and large foster improves 1.10%, so this run
does not show worsening scaling. Other small cases range from -1.27% to +7.35%;
medium ordinary pages add 1.23–2.09%, while explicit/omitted tables improve
9.39%/6.08%. These mixed results do not establish a general speed improvement.

Independent review supports continuing the functional delivery with this bounded
cost explicit. The implementation owner retains the small-foster regression in
RM#123's standing performance record and will compare it again with the next
substantive HTML implementation. Comparative acceptance remains open. Prior
cohorts retain their original observations, without combining percentages across
runs. The existing foster512 breach remains at 27,811,095 work units against the
example allowance of 16,777,216. No allowance is raised.

Reproduce with `tests/html_page_profile.panack`, `tests/html_table_profile.panack`
and `tests/html_foster_profile.panack`. Compile with `./bin/panack compile` under
`PANACKELTY_BOOTSTRAP_ROOT=$PWD`, verify with `./panack-vm check`, and execute with
`./bin/panack run`. For baseline builds, copy the eight HTML production modules
from `384f1d1b` and redirect profile imports to those copies. Keep the compiler,
VM, cohort order and controls fixed, without concurrent validation.
