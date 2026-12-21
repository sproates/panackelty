# Indexed HTML attribute detection

RM#191 / GI#789, 15 December 2026. Early performance work continues after the
text-sibling scan correction in PR #838. Baseline: `f6d2b3ab`.

## Change and limits

The tokenizer retains attributes in source order and keeps the first value for
each normalised name. A private map now finds duplicates without interpreting a
comparison loop over every earlier attribute. Its value records the count and
cumulative UTF-8 name bytes through the first occurrence. This reproduces the
previous conservative scan work charge exactly, including its first-match rule.
All old comparison charges used the same offset, with no intervening diagnostic;
combining them preserves work-limit error precedence and location.

The index exists only while reading one tag. It adds storage proportional to the
retained names, bounded by the existing encountered-attribute and input limits.
Native map insertion still scans and copies; this is not a linear-time algorithm
or a whole-process memory bound. The work budget deliberately remains conservative.
No public API, compiler, VM or bootstrap change is needed.

A rejected trial cached name lengths while retaining the interpreter comparison
loop. It showed no clear benefit and is not included. Measurements also exercise
split list whitespace to keep text-merging costs visible. Text-copy rebuilding
remains an early investigation candidate rather than deferred acceptance work.

## Measurements

Saved-v10 baseline and candidate runs use six samples per case in ABBA order on
the same Mac/runtime. Input construction and complete attribute/text verification
are outside the parse timer. All logical work totals match the baseline.
The [raw samples](html-attribute-index-profile.csv) include existing attribute
and ordinary-page controls as well as the new scaling fixtures.

At 512 attributes, short unique names fall from 98.734 to 26.483 ms (73.2%);
long unique names fall from 123.392 to 47.957 ms (61.1%); a second pass of duplicate
long names falls from 329.703 to 178.933 ms (45.7%). Small cases are mixed, including
+0.035 ms for one long name and +0.064 ms for repeated short names at size 32.
Ordinary pages vary from improvements to a 5.5% increase in the first cohort.
A second six-sample ABBA cohort does not reproduce that article512 slowdown
(-2.4%); recovery512 is +0.1% and div512 -1.3%. Small repeated controls range
from -9.6% to +3.9% (the latter is +0.321 ms). Div128 is +0.474 ms (+1.5%).
Independent review supports integration of the substantial attribute gains while
keeping these mixed controls visible. The primary implementer owns continued
ordinary-page comparisons in subsequent parser slices; no uniform-gain or
zero-overhead claim is made.

## Acceptance

Independent review approved the prefix invariant, resource accounting and existing
regressions. An additional Unicode comparison-boundary test addresses its optional
coverage suggestion and received follow-up approval. All ten retained HTML suites
pass, including source/saved execution, corpora and wrong-oracle checks. All 240
native coverage assertions, 90 coverage-integrity tests and documentation checks
pass. The [focused native measurement](html-attribute-index-coverage.json) records
66/67 functions (one generated wrapper not emitted), 1,255/1,322 branch outcomes
and two unavailable lines. The complete session is retained locally at
`build/html-attribute-index-coverage`; published suite coverage is unchanged.
Exact-head hosted checks gate integration.

This is an intermediate parser optimisation. Programme weights remain
10/25/20/25/10/10; completion remains provisionally 70/40/10/0/10/10%, or 21 points
overall. General tree recovery, queries, crawling and comparative acceptance are
unfinished. No release or website publication is selected; GI#833 is separate.
