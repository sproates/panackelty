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
  comments and markup-like strings are text. Existing restrictions on malformed
  end-tag syntax remain explicit Unsupported errors.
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
- A style after the head has closed reports `UnexpectedHeadElementAfterHead` and
  attaches to the retained head in permissive mode. Text mode restores the prior
  insertion phase, so repeated late styles and a following explicit body work.
  Strict mode rejects the late style before insertion.

The internal records are unchanged. No public handle API, network fetch, script
execution, compiler/VM change, bootstrap refresh or installed-library change is
included. No release allocation or website publication is selected.

## Acceptance evidence

The document suite now has 115 checks, including 30 new text-element contracts.
The new saved-page fixture contains CSS, a textarea with apparent links and one
real link; extraction must ignore the apparent markup and return the real link.
Source and verified saved-v10 execution cover complete outputs and error paths.

The [pinned upstream corpus](../../../tests/fixtures/html_text/README.md) accounts
for all 24 initial-state executions: nine accepted, three explicit unsupported,
and twelve inapplicable/unimplemented states. Expected text derives from original
upstream output tokens, with a wrong-expectation sensitivity check. This is subset
evidence, not full tokenizer or tree-construction conformance.

`tests/html_document_profile.panack` now measures body/title/textarea/style/xmp
with 512, 2,048 and 8,192 mixed text/reference fragments. It times parsing only,
then verifies complete text or extraction outside the timed interval. Retained
samples are retained in [html-text-elements-profile.csv](html-text-elements-profile.csv).
Three samples per case ran sequentially in saved v10 on arm64 macOS 26.5, without
other task checks running; other host activity was uncontrolled. At 8,192 fragments,
median parse times were 1.345 s (body), 1.357 s (title), 1.386 s (textarea),
0.711 s (style) and 0.713 s (xmp). Each retained seven nodes and the expected text.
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
