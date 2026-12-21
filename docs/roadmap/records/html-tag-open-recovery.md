# HTML tag-opening recovery

RM#191 / GI#789, 15 December 2026. The internal document parser now recovers
malformed tag openings instead of rejecting every non-letter after `<` or `</`.
This follows the tag-open, end-tag-open, markup-declaration-open and bogus-comment
states in the [pinned WHATWG source](https://github.com/whatwg/html/blob/f63f8faa86838bae5fc2cc168a12023c89733354/source).

Invalid opening characters preserve the literal `<` and reconsume the next
character as data. A stray `<` or `</` at EOF is retained with `EofBeforeTagName`.
An empty end tag `</>` reports `MissingEndTagName` and emits nothing, including
no empty text node or implied-tree transition.

Malformed end-tag openings and unrecognised declarations
become comment nodes. Their data ends at the first `>` or EOF, retains references
literally and normalises CRLF/CR. NUL becomes U+FFFD with a diagnostic. EOF in this
recovery state does not add an ordinary-comment EOF error. HTML CDATA openings
are case-sensitive and report `CdataInHtmlContent`; lowercase spellings are
unrecognised declarations. Existing comment-node insertion rules determine the
parent before, within and after document wrappers.

Strict mode reports the initial opening diagnostic before scanning comment data,
even with diagnostic retention zero. Permissive mode counts every diagnostic
while respecting the retained-detail cap. Coordinates refer to original UTF-8
input. Resource exhaustion can still precede a diagnostic when its required work
cannot be charged. Bogus comments reuse bounded text assembly and final document
allocation; no successful partial document is returned on a limit error.

RCDATA, RAWTEXT and script text bypass this recovery path. Processing instructions
(`<?...>`) remain explicitly unsupported: the pinned specification assigns them
their own tokenizer states, not the older blanket bogus-comment rule. Unsupported
input-stream controls/noncharacters are rejected before a tag-opening diagnostic
in both modes. Other doctype forms
still require their own tokenisation and quirks rules. Valid tag names with
malformed attributes, unmatched end tags, general tree repair, tables, templates,
foreign content and fragments remain outside this slice.

## Acceptance and review

The document suite grows from 131 to 148 checks. They cover the recovery matrix,
strict/capped diagnostics, original positions, comment placement, exact work/node
budgets and a complete extraction example containing malformed openings. The
[pinned upstream selection](../../../tests/fixtures/html_open/README.md) checks
four original tag-opening cases and explicitly classifies the other 65 cases as
outside this adapter. A deliberate wrong oracle must fail once.

Source and verified saved-v10 tests cover complete outputs and error paths. All
retained text/script/comment/reference corpora, coverage/inventory checks and
documentation checks use the isolated HTML validation route. No compiler, VM,
bootstrap or installed-library change is included. Review, corrections and hosted
integration evidence are recorded with the delivery PR.

Independent review found three issues in the initial implementation: an obsolete
question-mark/bogus-comment rule conflicted with the pinned specification; strict
mode could mask an earlier input-stream error; and the sensitivity control forced
failure instead of corrupting expected data. The corrections keep processing
instructions unsupported, preserve input-error precedence and change an expected
comment token through the normal oracle comparison. Follow-up review approved all
three corrections. Thirteen independent boundary/insertion/text-mode probes passed
during the initial review. Self-review checked the corrected scope, diagnostic
ordering, resource accounting and selected corpus classifications.
Final focused validation passed all 148 document assertions and complete examples/
error paths in source and verified saved v10. The opening selection and retained
text/script/comment/reference corpora passed with their oracle-sensitivity controls;
all 90 coverage/inventory checks passed. Documentation checks passed. Hosted
acceptance remains a separate exact-head integration gate.

## Performance and remaining scope

The bogus-comment path uses the existing binary-carry text builder, with a bounded
opening charge, byte/copy charges and charged diagnostic location scans. Repeated
malformed openings that become separate data tokens still use the existing
fallback text coalescing, which can copy the accumulated prefix. Work limits bound
that cost; this slice does not claim the broader coalescing optimisation complete.
The optional parsing profile adds long bogus comments to the existing controls.
The [retained samples](html-tag-open-profile.csv) run saved v10 on arm64 macOS
26.5, with three sequential samples per size and no other task checks running.
Input construction and full-content verification are outside the parse timer;
other host activity was uncontrolled. At 8,192 six-byte fragments (49,152 content
bytes), a bogus comment took a median 0.699 seconds, charged 2,433,824 work units
and retained six nodes. All seven existing control contexts retain their expected
outputs and previous work counts. The whole profile took 40.51 seconds and peaked
at 12,500,992 bytes RSS, including construction/verification. These observations
are not competitive or whole-process memory acceptance.

This is an intermediate parser delivery. The programme's provisional weights from
the [previous estimate](html-text-elements.md#programme-position) are unchanged:
10/25/20/25/10/10 for design, parsing, queries, crawling, applications/docs and
comparative acceptance. Script data and tag-opening recovery together advance the
parser estimate from 30% to 35%; the other estimates remain 70/10/0/10/10%.
Contributions are now 7/8.75/2/0/1/1, totalling 19.75 points, still roughly 20%
overall. These are coarse estimates of sub-outcomes, not test-count progress or
formal acceptance; the scope denominator is unchanged. No whole area has final
acceptance. Public queries, crawler implementation and comparative acceptance
remain ahead; GI#789 stays open. No release allocation is selected and no website
change is needed for this internal development API.
