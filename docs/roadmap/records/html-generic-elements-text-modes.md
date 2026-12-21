# Generic elements and additional text modes

RM#191 / GI#789, 16 December 2026. Baseline `d5ea6694` (PR#856).
This batch removes the per-name gate for ordinary HTML elements and adds inert
iframe/noembed/noframes text and plaintext tokenisation. It remains an internal
parser, not a public HTML package or browser runtime.

## Rules and boundaries

Unknown names, including custom-element names and obsolete ordinary names, use
ordinary insertion/end recovery, formatting reconstruction and existing table
fallback. Names retain ASCII normalisation, ordered attributes and source
positions. The existing common-name classifier remains a fast path; recognised
special families cannot fall through it. Dialog needs an explicit distinction:
it is not a special stack barrier, but its start still uses block-container
rules and must not reconstruct formatting before insertion.

Iframe, noembed and noframes use RAWTEXT: references and apparent child markup
stay literal, NUL recovers with a diagnostic, newlines normalise, and a matching
end tag or EOF restores the enclosing insertion phase. Noframes works in the
head and through late-head restoration. Title uses its existing RCDATA mode in
the body and the retained head when encountered after head closure. Late head
elements diagnose, including when EOF closes their text.

Plaintext closes an in-scope paragraph, then consumes all remaining input as
text, including apparent closing tags and references. Tokenisation is permanent
and independent of the current tree node. Body/table processing still runs, so
pending formatting can reconstruct inside plaintext and foster placement remains
applicable. EOF uses the ordinary open-element diagnostic, not the temporary
text-mode EOF diagnostic. No scripting, media fetch, custom-element constructor
or DOM execution is introduced.

Templates, foreign content, fragments, noscript's scripting policy, framesets,
additional head/document rules and self-closing non-void recovery remain gated.
Recognised pending names including base/basefont/bgsound, frame/frameset, image,
keygen, math/svg, noscript and template are not treated as unknown ordinary names.
Pre-body end recovery remains explicitly unsupported.

Rules were checked against the current [HTML parsing standard](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inbody),
including the distinct [after-head rules](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-afterhead).

## Review and evidence

Independent review identified premature reconstruction on dialog starts and
incorrect parentage for a title after head closure. Both are corrected, with
complete-tree tests for empty/content-bearing dialogs, late-head closure/EOF
restoration and strict first-error provenance.

Seven focused groups cover generic names/ends, paragraph/list/formatting/table
interactions, raw text and plaintext, diagnostics under strict/capped policies,
source positions and exact/one-short work and node limits. The extraction fixture
proves links inside custom elements are found while apparent links inside raw
text or plaintext are not elements. Pinned text coverage executes 14 cases,
with ten inapplicable initial states and no remaining selected Unsupported case.
Pinned tree coverage adds cases 77 and 83: 70/112 selected, 42 excluded.

All 386 focused native assertions and 90 coverage-integrity tests pass, alongside
layout and shell checks. The former tag-name NUL rejection now asserts the
normalised ordinary node, both permissive diagnostics and strict error position.
All retained HTML tokenizer, reference, text, script, opening, attribute,
page-structure, topology, tree and end-tag suites pass in source and verified
saved v10. Complete extraction transcripts/error paths, profile parity and
wrong-oracle controls also pass. Documentation checks pass. Independent review
approved the corrected implementation, tests, coverage evidence and bounded
performance disposition. Whole-project local acceptance is not claimed.
Delivery takes effect on validated integration into `next`. This is an intermediate
RM#191 / GI#789 slice: no compiler/VM, stable installed API, published coverage
policy, release allocation or website publication change. Website reference
publication remains tied to the future public API and release. Fixed programme
weights and the coarse 24.75-point estimate remain unchanged; no whole area is
accepted.

The [focused coverage report](html-generic-coverage.json) records 124/128
functions (four unavailable), 2,491/2,635 branch outcomes and 4,359/4,406 lines
(30 zero, 17 unavailable). The complete collection is retained at
`build/html-generic-final-coverage`; reproduce with
`sh tests/html_source_coverage.sh NEW_OUTPUT_DIRECTORY`. Compiler SHA-256 is
`19acde9db389b00e3f4c2223271e1e5884055bb1dcbcad62e34df08fad65466d`, and VM SHA-256 is
`7d83d83e2958cfd63f450e2a70b7a3641c5c120e06eeb35e2bbabf7b36bc679c`.
Published coverage policy and its separate observation gap are unchanged.

## Retained performance controls

The [raw controls](html-generic-controls.csv) contain 252 samples from 21 cases,
with six samples per variant/case in baseline/candidate/candidate/baseline cohorts.
Both versions use the same compiler/VM, with source construction and full result
assertions outside timers. Validation starts only after timing is complete.
Work and node counts are unchanged for every control.

At size 512, median milliseconds are:

| Control | Baseline | Candidate | Change |
| --- | ---: | ---: | ---: |
| Div pages | 147.832 | 146.814 | -0.7% |
| Article pages | 148.943 | 154.070 | +3.4% |
| Inline pages | 181.194 | 181.972 | +0.4% |
| Recovery pages | 128.702 | 122.809 | -4.6% |
| Explicit tables | 225.945 | 238.929 | +5.8% |
| Omitted table wrappers | 174.465 | 188.756 | +8.2% |
| Fostered rows | 447.797 | 432.966 | -3.3% |

Every size-32 control is slower, from +2.16% to +25.32%. Inline32 adds 2.866 ms,
without a sustained increase across the larger inline cases. Explicit tables are
slower at all three sizes: +2.16%, +6.26% and +5.75%. Other medium results are mixed.
These observations are not attributed to noise and do not establish a general
speed improvement. Independent review recomputed all medians/deltas and supports
accepting this bounded functional cost, with these deviations explicit and the
controls retained. Investigate widening costs or practical-limit regressions.
The existing foster512 budget breach remains open at 27,811,095 work units;
example limits and comparative acceptance criteria are unchanged.

Reproduce by compiling `tests/html_page_profile.panack`,
`tests/html_table_profile.panack` and `tests/html_foster_profile.panack` with
`PANACKELTY_BOOTSTRAP_ROOT=$PWD ./bin/panack compile ENTRY -o OUTPUT.bc`, checking
with `./panack-vm check OUTPUT.bc`, and running with `./bin/panack run OUTPUT.bc`.
Baseline copies use the eight HTML production modules at `d5ea6694`, with profile
imports redirected to those copies. Use the same compiler/VM and cohort order
without concurrent validation work.
