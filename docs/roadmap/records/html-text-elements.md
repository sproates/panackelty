# HTML text elements

RM#191 / GI#789, 15 December 2026. This slice extends the bounded document parser
from title-only RCDATA to `textarea`, and adds RAWTEXT for `style` and `xmp`.
These modes let saved pages contain CSS and literal markup without interpreting
that content as document elements or links. Scripts still need their distinct
tokenizer states and remain explicitly unsupported.

The implementation follows the existing pinned WHATWG source
[`f63f8faa`](https://github.com/whatwg/html/blob/f63f8faa86838bae5fc2cc168a12023c89733354/source),
covering RCDATA/RAWTEXT, the text insertion mode and textarea's leading-LF rule.
It reuses bounded text assembly, reference decoding and original-byte diagnostics.

- Title and textarea decode references; style and xmp retain them literally.
- Only an appropriate, case-insensitive end tag exits the mode. Other tags,
  comments and markup-like strings are text. Unfinished tags recover as described
  below; other malformed end-tag syntax remains explicitly unsupported.
- CRLF and CR normalise to LF. Textarea discards exactly its first LF token,
  including a reference that produces LF. Remaining text retains its original
  source offset. Title/style/xmp do not discard their initial newline.
- NUL becomes U+FFFD with `UnexpectedNullCharacter`; EOF pops an unclosed text
  element with `EofInTextElement`, then resumes the enclosing insertion phase.
  Strict mode fails at the first such diagnostic. Counts remain visible even
  when diagnostic detail retention is zero.
- Style works in the supported head/body contexts; xmp closes a directly open
  paragraph. General active-formatting reconstruction and unsupported parent
  contexts remain outside this slice.
- A style between the closed head and the body reports `UnexpectedHeadElementAfterHead` and
  attaches to the retained head in permissive mode. Text mode restores the prior
  insertion phase, so repeated late styles and a following explicit body work.
  Strict mode rejects the late style before insertion.

The document/node representation is unchanged. No public handle API, network fetch, script
execution, compiler/VM change, bootstrap refresh or installed-library change is
included. No release allocation or website publication is selected.

## Acceptance evidence

The first slice brought the document suite to 115 checks, including 30 new text-element contracts.
The new saved-page fixture contains CSS, a textarea with apparent links and one
real link; extraction must ignore the apparent markup and return the real link.
Source and verified saved-v10 execution cover complete outputs and error paths.

The [pinned upstream corpus](../../../tests/fixtures/html_text/README.md) accounts
for all 24 initial-state executions: eleven accepted, one explicit unsupported,
and twelve inapplicable/unimplemented states. Expected text derives from original
upstream output tokens, with a wrong-expectation sensitivity check. This is subset
evidence, not full tokenizer or tree-construction conformance.

`tests/html_document_profile.panack` now measures body/title/textarea/style/xmp
with 512, 2,048 and 8,192 mixed text/reference fragments. It times parsing only,
then verifies complete text or extraction outside the timed interval. Samples are retained in [html-text-elements-profile.csv](html-text-elements-profile.csv).
Three samples per case ran sequentially in saved v10 on arm64 macOS 26.5, without
other task checks running; other host activity was uncontrolled. At 8,192 fragments,
median parse times were 1.386 s (body), 1.376 s (title), 1.398 s (textarea),
0.734 s (style) and 0.742 s (xmp). Each retained seven nodes and the expected text.
These are limited workload observations, not an allocation or comparative benchmark.
Broader performance and
Beautiful Soup/Scrapy comparative acceptance remain open.

The original programme weights remain 10/25/20/25/10/10. This advances parsing
within the 25-point area; it does not accept a whole area or implement crawling.
GI#789 remains open. Focused component validation and exact-head hosted checks
apply; implementation, review and integration are separate checkpoints.

Independent review found one tree-placement defect in the initial implementation:
late style had incorrectly implied a body. The retained-head correction and
parent/strict/repeated-style/EOF regressions address that finding. Follow-up review
approved the correction, including seven independent parent/phase/budget probes.
All 115 document checks, the text corpus, 40 comment checks, 198 pinned comment
cases, 4,462 reference-context assertions, examples/error paths and 86 coverage
integrity checks passed through the focused route. Integration still requires
current-head hosted acceptance.

## Second slice: unfinished tags at EOF

Recognised tag-name, attribute and self-closing states now diagnose `EofInTag`
and discard the unfinished tag. EOF then reaches tree construction; an open text
element adds `EofInTextElement` and is popped in permissive mode. Both diagnostics
point to the original UTF-8 input end. Strict mode reports the first diagnostic,
including an earlier reference error inside an unfinished attribute. An end-name
prefix without a delimiter, such as `</xmp` at EOF, remains literal raw text.

The suite grows from 115 to 125 document checks. Regressions cover start-tag and
attribute states, four text-element end-tag contexts, diagnostic retention and
error ordering. Two previously explicit-unsupported upstream cases now match their
original character output and EOF-in-tag diagnostics. No fixture expectation was
rewritten; the wrapper's additional tree EOF diagnostic is checked separately.
The unmatched `baz` end tag and general malformed-tag recovery remain outside
this slice. It received its own review before the combined integration run.

Review identified a boundary error: the generic name scanner also accepts digits,
hyphens and underscores for attribute names, but those bytes cannot start an HTML
tag name. The EOF discard path now requires an initial ASCII letter in `tag()`;
invalid starts retain explicit Unsupported behaviour until tag-open/bogus-comment
recovery is implemented. Separate regressions preserve valid numeric attribute
names and reject invalid tag prefixes in both modes.
Follow-up review approved the correction after twelve EOF/resource probes and
21 guard probes, with no further material findings. Final focused validation passed
all 125 document checks, both complete examples and error paths, the text/comment/
reference corpora in source and saved v10, and wrong-expectation controls. The
unaffected 86 coverage checks were reused. Hosted integration is recorded in the PR.

## Programme position

The original scope weights remain unchanged. The following provisional estimates
describe delivered sub-outcomes once this batch merges; they are not whole-area
acceptance or a release commitment. The previous status estimate was about 17%;
the new text modes and EOF recovery advance the parser estimate from 25% to 30%.

| Area | Weight | Estimated completion | Estimated contribution |
| --- | ---: | ---: | ---: |
| Design and capability probes | 10 | 70% | 7 |
| Parsing, document model and diagnostics | 25 | 30% | 7.5 |
| Navigation, selectors and extraction | 20 | 10% | 2 |
| Crawl orchestration and item delivery | 25 | 0% | 0 |
| Applications, packaging and documentation | 10 | 10% | 1 |
| Comparative and integrated acceptance | 10 | 10% | 1 |
| **Total** | **100** | **Roughly 20% overall** | **18.5** |

Parsing has working bounded document/text subsets, references and diagnostics;
scripts, general tree repair, tables, foreign content and fragments remain.
Navigation still consists of title/link extraction, not public selectors. The
saved-page example and subset corpora support small partial contributions;
installed packages and comparisons with Beautiful Soup/Scrapy are not accepted.
The crawler has design and reusable concurrency prerequisites but no crawler
implementation. No whole weighted area is accepted, so formal whole-area
acceptance remains 0/100. Do not confuse that accounting with no implementation.
