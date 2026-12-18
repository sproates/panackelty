# Bounded HTML text-run assembly

RM#191 / GI#789, 15 December 2026. This follow-up addresses the reference-dense
text copying identified during review of PR #827. It changes internal assembly,
not the supported HTML subset or public API.

Previously each character reference ended a token. Inserting the next text token
rebuilt the node arena and concatenated the complete accumulated text. Repeated
references therefore charged quadratic copying, even though the individual token
builder already used binary carry.

Normal body and title text now pass complete runs through that builder, decoding
references before storing one text node. Grouping is restricted to contexts where
text cannot change insertion phase or fail the existing parent-context check.
Before/after document phases and list parents keep their original token ordering.
With sufficient resource budgets, this preserves semantic diagnostic ordering,
whitespace insertion rules, original source offsets and text-node boundaries.
Resource-error precedence and offsets can differ: decoding a grouped run precedes
its allocation checks. For example, strict parsing of `<!doctype html><p>x&#0;`
reports the null-reference error at byte 22 before a node limit of 6, depth limit
of 3 or retained-output limit of 17 is checked. Permissive decoding recovers the
reference, then reports the respective resource failure at byte 18. Both modes
reject the input; grouping does not relax the limits. Work accounting also changes.
Title runs still stop only at an appropriate
title end tag; markup-like text remains RCDATA.

## Evidence

The 82 document checks include dense body/title extraction, one-node coalescing,
original offsets, exact work/output/node budgets, capped diagnostic counts and
strict error ordering. A deterministic scaling assertion compares work for 1,024
and 4,096 fragments; it rejects a return to repeated whole-prefix copying without
using wall-clock thresholds. Existing comment and reference corpora and complete
example outputs remain part of focused acceptance in source and saved v10.

All 82 document checks, 40 comment checks, 198 pinned comment cases and 4,462
reference-context assertions passed in both modes, including deliberately wrong
oracle checks and complete example/error paths. All 86 coverage-integrity tests
and documentation checks passed. The initial delivery was self-reviewed and
merged through PR #828 after exact-head hosted acceptance, using focused local
validation rather than a whole-project run.

The subsequent independent review of merged PR #828 found no blocking correctness
issue. Its 1,152 differential cases matched the previous implementation with
generous budgets. The review identified the unqualified error-ordering claim above;
the corrected wording and three strict/permissive resource-precedence regressions
address that finding. The document suite now has 85 checks. Parser behaviour is
unchanged by this follow-up; prior corpus and performance evidence remains valid.

`tests/html_document_profile.panack` constructs input before timing, measures only
parsing, then verifies complete extracted output outside the timed interval.
Three samples per workload ran sequentially in saved v10 on arm64 macOS 26.5.
The baseline is PR #827's merged tree, `13ddc454`; both bytecodes use the same VM.
No other task checks ran during the recorded profiles; other host activity was
uncontrolled. Raw [before](html-text-before.csv) and [after](html-text-after.csv)
samples include exact work and node counts.

| Context / references | Before median | After median | Work before → after |
| --- | ---: | ---: | ---: |
| Body / 512 | 103.77 ms | 81.36 ms | 760,087 → 261,421 |
| Body / 2,048 | 421.66 ms | 326.53 ms | 9,255,703 → 994,095 |
| Body / 8,192 | 1,752.34 ms | 1,331.33 ms | 137,610,007 → 3,998,513 |
| Title / 512 | 100.93 ms | 84.02 ms | 759,076 → 261,433 |
| Title / 2,048 | 434.68 ms | 337.35 ms | 9,251,620 → 994,107 |
| Title / 8,192 | 1,678.20 ms | 1,400.22 ms | 137,593,636 → 3,998,525 |

Every result retains seven nodes and exactly the expected text. Work units measure
the defined parser budget, not CPU instructions; their much larger reduction must
not be presented as an equivalent throughput improvement. Reference lookup and
VM execution still contribute substantially to elapsed time.

## Remaining limits

The fallback coalescer still handles text outside the grouped contexts, including
whitespace after a closing body across outer comments. It remains work-bounded,
with potentially quadratic copying. Comment suffix copying, diagnostic-position
scans and general document assembly also need broader scaling evidence. This is
not a claim of overall linear complexity or superiority to Beautiful Soup/Scrapy.
Conformance, public handles, selectors and crawling remain open under GI#789.

No compiler, VM, bootstrap, installed library or website change is needed. Use the
isolated HTML validation route. Delivery takes effect on integration into `next`;
the wider programme and comparative acceptance remain unfinished.
