# Inert HTML script text

RM#191 / GI#789, 15 December 2026. Saved pages commonly contain scripts, including
embedded data and apparent HTML inside JavaScript strings. The internal parser
now retains that content as text, using HTML script-data rules. It never executes
JavaScript, loads a `src` URL or interprets the script's `type` attribute.

The scanner follows script data, escaped and double-escaped states from the
[pinned WHATWG source](https://github.com/whatwg/html/blob/f63f8faa86838bae5fc2cc168a12023c89733354/source).
Fixed-size lookahead combines transient name states; an explicit mode and dash
count preserve comment-like escape transitions. An appropriate end tag closes
the element except in double-escaped text, where it changes the escape state.
JavaScript quoting does not affect HTML end-tag recognition.

References stay literal. CRLF/CR normalise, NUL becomes U+FFFD with a diagnostic,
and escaped EOF reports `EofInScriptHtmlCommentLikeText` before the document's
`EofInTextElement`. Strict mode reports the first diagnostic even when retained
detail is disabled. Scripts work in supported head/body contexts, including list
parents; scripts between a closed head and body use the retained head pointer
and report the existing late-head diagnostic.

The scanner charges bounded work before each step and reuses bounded text
assembly and document allocation. Its boundary scan precedes text decoding;
resource exhaustion during that scan can precede an earlier text diagnostic.
The existing input/output/node/depth/attribute/diagnostic limits still apply.
This does not promise a wall-clock bound or validation before every allocation.

## Acceptance

The document suite has 131 checks. It covers escape boundaries, NUL/EOF states,
strict and capped diagnostics, original positions, supported tree parents,
unfinished end tags and exact work/node budgets. A complete saved-page fixture
contains an external script URL, apparent links, a double-escape sequence and
embedded JSON, followed by a real link. Extraction must return only the real link.

The [pinned script corpus](../../../tests/fixtures/html_script/README.md) records
19 accepted, three explicit unsupported and 18 inapplicable cases. Expected text
and diagnostics derive from the upstream fixture; a wrong expectation must fail.
Source and saved-v10 checks, retained text/comment/reference corpora, coverage
integrity and documentation checks use the isolated-component validation route.
No compiler, VM, bootstrap seed or installed-library change is involved.

Independent review approved the implementation after 28 additional source probes
covering delimiters, failed names, repeated less-than signs, EOF transitions,
strict diagnostics with retention caps 0/1/16 and exact/one-short work budgets.
A documentation omission was corrected: the supported-element list now includes
script in body and list contexts. Self-review also checked inert boundaries,
diagnostic ordering and corpus classifications against the pinned specification.
All 131 document checks, complete examples/error paths and script/text/comment/
reference corpora passed in source and verified saved v10, with oracle-sensitivity
checks. Coverage integrity and stdlib inventory passed 90 checks across their
two runs. Hosted exact-head integration evidence is recorded with the delivery PR.
The parsing profile includes ordinary and escape-heavy scripts alongside
unchanged body/title/text contexts; measured results are retained below.

## Programme scope

This is an intermediate parser slice. General tag/tree recovery, tables,
templates, foreign content and fragments remain unsupported. Public navigation,
selectors and handles, crawl orchestration, packaging and comparisons with
Beautiful Soup/Scrapy remain ahead. The agreed `html` and `crawl` separation is
unchanged. GI#789 stays open; no release allocation or website publication is
selected. There is no website change because this is an internal development API.

The [previous weighted estimate](html-text-elements.md#programme-position)
remains roughly 20% (18.5/100), with weights 10/25/20/25/10/10 for design,
parsing, queries, crawling, applications/docs and comparative acceptance.
This slice advances the parser within that provisional estimate; it does not
accept a whole area. Formal whole-area acceptance remains 0/100.

## Parsing measurements

[Retained samples](html-script-profile.csv) use the optional saved-v10 profile on
arm64 macOS 26.5, with three sequential samples at 512, 2,048 and 8,192 fragments.
Input construction and full-text verification are outside the parse timer.
Other task checks had finished; unrelated host activity was uncontrolled.

At 8,192 fragments, ordinary script text (49,152 content bytes) took a median
0.802 seconds and 2,925,398 work units. Repeated escaped/double-escaped transitions
(196,608 content bytes) took 3.323 seconds and 11,330,392 work units. Both retained
seven nodes and exactly the expected text. At 2,048 fragments those medians were
0.193 and 0.782 seconds respectively, consistent with the existing bounded
assembly behaviour on these workloads.

The five existing control contexts retain identical work counts and expected
outputs. Their elapsed times differ from the previous run, so this observation
is not a controlled before/after regression result or a competitive benchmark.
The whole profiling process took 39.53 seconds and peaked at 11,681,792 bytes RSS;
that includes construction and verification, not just an individual parse.
Broader performance and comparative acceptance remain open.
