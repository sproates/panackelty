# Literal names in HTML selectors

17 December 2026. RM#191 / GI#789, proposed public API in
[PR #870](https://github.com/sproates/panackelty/pull/870). The subsequent
[implementation record](html-identifier-implementation.md) owns delivery and
acceptance. This design alone is not a change to the installed library.

Use one public search vocabulary: `select` returns all matches, and `select_first`
returns the first match. Both accept selectors. Remove `find` and `find_all` from
the public proposal; current internal functions are not a published contract.

## What the user writes

Agreed signature:

```text
html.identifier(value: Str, max_bytes: Nat = 4096): Result[Str, QueryError]
```

Encode a literal name as a CSS identifier. The agreed name is `html.identifier`:
shorter than `escape_identifier`, without suggesting HTML text escaping or
escaping a whole selector. It does not perform a search.
For an element with `id="order:1042"`:

```text
id <- html.identifier("order:1042")
order <- document.select_first("#${id}")
```

The resulting selector text is `#order\:1042`. The colon belongs to the ID; it
does not introduce a pseudo-class. These snippets assume an enclosing function
that can propagate QueryError. The checkout facade implements them through the
linked delivery batch; installed-package availability remains separate.

The same helper supports each identifier position:

```text
tag <- html.identifier(tag_name)
elements <- document.select(tag)

class_name <- html.identifier("w-1/2")
elements <- document.select("article .${class_name}")

attribute <- html.identifier(attribute_name)
elements <- document.select("a[${attribute}]")
```

Static selectors need no helper: `document.select("article a[href]")` remains the
ordinary usage. Interpolation inserts the helper's result unchanged; no language
change or implicit escaping is needed.

| Literal input | Escaped identifier text | Meaning |
| --- | --- | --- |
| `a` | `a` | Ordinary tag name |
| `order:1042` | `order\:1042` | One ID/name containing a colon |
| `w-1/2` | `w-1\/2` | One class/name containing a slash |
| `123` | `\31 23` | One name beginning with a digit |
| `café` | `café` | Unicode is preserved |
| `a,b` | `a\,b` | One name, not a selector group |

These are literal returned characters, not escaped Panackelty string literals.
The space in `\31 23` terminates the hexadecimal escape; it is not a descendant
combinator. Callers must not trim, unescape or escape the returned text again.
The helper accepts raw values, not already escaped selector fragments.

## Contract

On success, the result is a nonempty CSS identifier spelling that decodes to
exactly the supplied Unicode scalar sequence. No case folding, trimming,
Unicode normalisation or interpretation of the input as selector syntax occurs.
The selector's existing matching rules still apply: escaping does not change
HTML tag-name case handling, namespaces or class-token semantics. Escaping a
space-containing class value does not make it match two separate class tokens.

Use the result as a whole identifier token, or after `#`/`.` or inside an
attribute-name position. Escaping does not validate that the string is a valid
HTML authoring name or that such a name exists in the document. Surrounding
selector syntax is still the caller's responsibility.

The function is explicitly not an HTML escape, a URL escape, a whole-selector
escape or a quoted attribute-value serializer. Passing `"article a"` asks for
one literal identifier containing a space, not an article-descendant query.
Do not use this helper as the contract for inserting text inside quoted attribute
values; that is a different syntactic position and needs separate design/support.

### Empty input, NUL and errors

Return QueryError with an `InvalidIdentifier` category for empty input or a NUL
scalar. Distinguish the empty/NUL reason and report the original input's UTF-8
byte offset (zero for empty input). Empty text cannot name one identifier; CSS
identifier escapes cannot represent NUL without replacement. Never silently
replace NUL or return empty text that could broaden a surrounding query.

Return QueryError with the existing `SelectorLimit` category when the escaped
UTF-8 output would exceed `max_bytes`. Zero allows no successful output. Stop
at the first scalar whose encoding would not fit; report that scalar's original
input byte offset. Check an encountered NUL before encoding that scalar; do not
scan beyond an earlier exceeded limit merely to find a later NUL. Return no
partial successful string. Resource/domain failures are ordinary Result values,
not exceptions, sentinel strings or VM traps.

The extra extraction line is deliberate: a caller must handle the rare invalid
or oversized input before interpolating the result. It uses the same error type
as `select`, so a normal query helper can propagate both with `<-`.

### Encoding and bounds

Use [CSSOM identifier serialisation](https://drafts.csswg.org/cssom/#serialize-an-identifier)
for representable input, as reviewed on 17 December 2026. Escape punctuation and
whitespace, leading digits and a lone hyphen as that algorithm requires. Preserve
eligible non-ASCII characters. Hexadecimal escapes use lowercase digits and
include the terminating space. Panackelty Str already excludes lone surrogates.

Pin the non-ASCII identifier set to CSS Syntax's 29 November 2026 draft:
U+00B7, U+00C0–00D6, U+00D8–00F6, U+00F8–037D, U+037F–1FFF,
U+200C–200D, U+203F–2040, U+2070–218F, U+2C00–2FEF, U+3001–D7FF,
U+F900–FDCF, U+FDF0–FFFD and U+10000–10FFFF, with inclusive ranges.
Other non-ASCII scalars require escaping; do not use a blanket non-ASCII test.

Two deliberate differences from a browser-style total `CSS.escape` operation:
reject empty input and reject NUL rather than replacing it. Accordingly this is
not claimed to be an exact alias for CSS.escape for every input.

The default 4,096-byte output cap matches the current selector-byte default.
A longer caller-selected cap is allowed. The completed selector has its own
byte, complexity and work checks: prefixes, suffixes and several interpolated
values can exceed that limit even when each helper call succeeds. Nothing is
truncated, and helper success is not a claim that the whole query is valid.

Implementation review on 17 December corrected the original linear-time
assumption: exposed string/byte concatenation copies its inputs, and no bulk
flattening operation is available. Use balanced assembly with O(B log B) time
and O(B) live storage, where B is the bounded processed/output byte size. Count
UTF-8 output bytes before retaining each encoded scalar. Avoid
repeated whole-string concatenation, whole-input copying before a small limit
can reject it, and allocating a worst-case expansion before checking the cap.
Copy at most `max_bytes + 1` Unicode scalars of input once, using the original
cached scalar length for the lone-hyphen rule. Each accepted scalar produces at
least one byte, so the extra scalar establishes exhaustion without scanning the
remaining input. No compiler/runtime change is selected for this helper; a
general bulk-assembly primitive is separate potential work.

## Matching parser support must ship with it

Before the implementation batch, the internal selector parser rejected escapes
and restricted names to ASCII. Publishing this helper without extending that
parser would be a broken API. Both therefore ship as one slice before the public
package is accepted.

Use the [CSS Syntax identifier/escape rules](https://drafts.csswg.org/css-syntax-3/#consume-escaped-code-point)
for selector names: simple escapes, one-to-six-digit hexadecimal escapes and
their optional terminator whitespace, plus the required Unicode identifier
support. Support the helper's output in tag, ID, class and attribute-name
positions. Decode an escape before treating its value as identifier data;
escaped punctuation or whitespace cannot become a group, combinator, bracket or
pseudo-class delimiter. Keep full-selector parsing before the first result.

Preserve original selector byte offsets for syntax errors. Decoder work, decoded
name storage and all consumed escape bytes must count against existing query
budgets. Raw malformed escape syntax remains a positioned error; helper-generated
text must always parse in each supported identifier position. This does not add
pseudo-classes, namespace selector syntax, sibling combinators or every CSS
feature merely because an identifier may contain an escaped punctuation mark.

For raw numeric escapes, decode zero, surrogate values and values above U+10FFFF
as U+FFFD, following CSS Syntax. This differs from rejecting NUL in the helper's
literal input. A dangling backslash or backslash followed by a newline remains
a positioned Syntax error: the selector API rejects malformed input rather than
recovering like a stylesheet parser.

Treat CRLF as one optional hexadecimal-escape terminator, preserving original
byte offsets. Backslash followed by CR, LF or FF is invalid. Raw NUL selectors
are strict syntax errors; only numeric escapes use the CSS replacement rule.
Apply CSS identifier-start rules: bare `-` and `-1` are rejected, while escaped
spellings and `--` are accepted. This intentionally tightens the internal
parser's earlier unconditional acceptance of a leading hyphen.

## Acceptance

- Golden output for plain names, punctuation, both quote characters, backslash,
  whitespace/control scalars, leading digits, hyphen-digit, lone/double hyphens,
  Unicode and supplementary scalars. Empty/NUL errors are explicit deviations.
  Include non-ASCII boundaries U+0080, U+00A0, U+00B7, U+200B and U+200C,
  and raw numeric escapes for zero, surrogates and out-of-range values.
- Identifier decoding round-trips every successful helper result, with generated
  combinations and independent pinned CSSOM/CSS Syntax oracle cases. Pin source
  versions and record intentional deviations rather than silently excluding them.
- End-to-end tag, ID, class and attribute-name matching, including `order:1042`,
  `w-1/2`, leading digits, Unicode and parsed nonstandard names. Test hex escape
  terminators adjacent to following selector text and explicit combinators.
- Commas, brackets, quotes, backslashes and whitespace in a supplied literal name
  cannot introduce additional selector structure. Assert exact results, not only
  successful parsing. Double escaping must demonstrably target a different raw
  value rather than being presented as idempotent.
- Exact/one-short UTF-8 output caps, output expansion, zero, early limit versus
  later NUL, composed selector limits and original input/selector error offsets.
- Source and verified saved-bytecode parity, bounded large-input behaviour and
  complete dynamic-name extraction examples. Retain existing parser/query
  assertions; reuse unchanged validation where source/toolchain identity permits.

This is part of the public query design, not another search API or a prerequisite
language feature. The public representation proposal remains separate. No release
or website publication is selected by this design update.
