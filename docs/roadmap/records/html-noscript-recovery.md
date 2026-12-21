# HTML noscript policy and recovery

RM#191 / GI#789, 16 December 2026. This intermediate internal-parser batch adds
explicit noscript parsing policy and removes its previous unsupported gate.
The general HTML profile and public package remain unfinished.

## Policy and behaviour

`Options.scripting` selects the parsing policy independently of strictness.
Existing callers and saved-page extraction explicitly choose `false`: fallback
markup is parsed, so links inside body noscript elements can be extracted.
Callers can choose `{ ..options, scripting: true }` to retain noscript contents
as raw text. Neither policy executes scripts, fetches resources or runs a DOM.
The additional field belongs to the current internal options record; no released
standard-library contract changes.

With scripting disabled, head noscript accepts whitespace, comments and the
specified metadata/raw-text children. Nested head/noscript starts and unrelated
ends diagnose and are ignored. Other input diagnoses, closes noscript and is
reprocessed in head mode. End-of-file follows that recovery too. Body noscript
uses ordinary start/end handling and formatting reconstruction, but remains a
special-category element for scope/end-tag barriers and adoption. Paragraph
starts still find enclosing paragraphs through noscript.

With scripting enabled, noscript uses the existing RAWTEXT implementation in
head and body: references and markup stay literal, nulls recover, false closing
names stay text, matching ends are case-insensitive and EOF diagnoses. Disabled
data-state nulls retain the existing explicit unsupported boundary. Self-closing
flags do not close noscript; strict/capped diagnostics retain their existing
ordering. Table/foster processing and the later table continuation are covered
under both policies.

The [HTML head-noscript rules](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inheadnoscript)
provide the insertion-mode contract. Existing work, node, depth, attribute and
output accounting apply; no limits are raised. All previous callers are migrated
mechanically to the explicit disabled setting.

## Evidence

Eleven focused groups cover head/body behaviour, enabled literal text, fallback
extraction, EOF, formatting/scope, exact resource limits, both table policies,
source positions, strict precedence, self-closing flags, nulls and malformed end
tags. Independent review requested these boundary extensions; they are included.
The pinned upstream `noscript01.dat` adds 18 complete scripting-disabled trees,
with no exclusions and an independent wrong-tree control. Raw fixture bytes and
licensing remain intact. Source and verified saved-v10 checks are registered
through `tests/html_end_tags.sh`, and complete extraction adds a fallback fixture.

Native coverage passes all 426 assertions. The [retained report](html-noscript-coverage.json)
records 130/134 functions (four unavailable), 2,789/2,963 branches and
4,590/4,641 lines (32 zero-observation and 19 unavailable). It includes source,
compiler, VM and collection hashes. All 90 coverage-integrity tests, launcher
syntax, repository layout and documentation checks pass. All retained HTML
source and verified saved-v10 suites pass, including complete extraction/error
paths, profile parity, upstream corpora and wrong-oracle controls. Independent
review found no remaining implementation or evidence defect.
This is focused component validation, not a local whole-project acceptance claim.

## Performance

The [raw controls](html-noscript-controls.csv) retain 252 samples against
`1d28890a31fa0b7ee249ba4887787a104d9a5ef9`: 21 controls, six samples per variant,
ordered baseline/candidate/candidate/baseline. Both variants use the same compiler
and VM, with no validation running concurrently. Work and node counts are unchanged.

At size 512, ordinary-page changes range from -1.58% to +5.21%; explicit and
omitted tables add 1.53% and 2.11%. Fostered rows add 7.63%, from 438.298 ms to
471.745 ms (+33.448 ms). Both candidate cohort medians exceed both baseline
cohort medians. Small and medium foster controls add 3.03% (+0.683 ms) and
0.40% (+0.361 ms), which does not establish a consistent scaling change.

Independent review recommends retaining this measured cost without a speculative
implementation change. Inspection found additional fixed policy/classification
checks, with no new traversal, copying loop or allocation mechanism on these
paths. That observation does not establish the cause or negate the regression.
The implementation owner will repeat these controls at the next substantive
slice and investigate the affected path before further integration if the cost
persists or grows. The earlier small-foster regression is not proven resolved.
The existing foster512 work-budget breach (27,811,095 against 16,777,216) and
comparative acceptance remain open under RM#123; no limit or acceptance threshold
changes.

## Programme position

The provisional programme estimate stays at 24.75 points with unchanged weights.
Templates, foreign content, fragments, framesets and processing instructions
remain ahead, together with public queries/navigation, crawling, applications and
comparative acceptance. Release allocation and website publication are unchanged;
this internal development parser creates no new released website claim.
