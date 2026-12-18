# HTML input-character recovery

RM#191 / GI#789, 17 December 2026. Delivery takes effect on validated integration
into `next`; the wider parser/crawler programme remains open.

Control characters and Unicode noncharacters now produce input-stream diagnostics
and retain their scalars, rather than stopping with `Unsupported`. This applies
across text, element/attribute names, values, doctypes, foreign content and
processing instructions, including tokens discarded at EOF. The public entry
remains UTF-8 `Str`, so unpaired surrogates are not representable input.

A bounded cursor scans original UTF-8 through each tokenizer read, including table
lookahead. It merges input diagnostics before tokenizer diagnostics at the same
location, counts errors beyond the retention cap and avoids recounting reconsumed
input. Standard comments retain their scanner's diagnostic ownership and strict
`CommentError` contract. Character-reference output is not reclassified as raw
input. No input rewriting changes source offsets or CRLF/scalar coordinates.

NUL remains state-specific: data tokens reach tree construction before being
ignored; text modes replace NUL; valid processing-instruction data retains it.
Tokenizer and tree diagnostics are distinct. Review caught premature data-state
NUL removal that bypassed head/frameset/after-body transitions; complete-tree and
initial-newline regressions cover the correction.

## Acceptance

Eleven new focused groups cover all control/noncharacter ranges, context matrices,
lookahead/error ordering, strict mode, zero/one diagnostic caps, discarded tokens,
NUL placement, original positions and exact/one-short work limits. Existing
attribute and doctype corpora now accept 290 and 824 cases respectively, adding
72 formerly unsupported cases without changing pinned expectations.

The complete saved-page example adds literal input recovery and exact output.
Final validation uses the 19-suite HTML cycle and 503 native assertions, retained
source/saved-v10 corpora, examples/error paths, profile/oracle checks, coverage
integrity, layout and documentation. Actual local and exact-head hosted results
are recorded with the integration PR.

The cursor adds one bounded scalar scan per consumed input region. It neither
rescans the whole document per token nor builds an unbounded diagnostic list.
Work charges include scanning and retained diagnostic positions. No speedup is
claimed; broader comparative acceptance and the large-foster budget issue remain
open.

## Remaining scope

Public navigation/query and packaging, broader HTML conformance, crawler delivery
and complete comparative applications remain open. DOM patching and shadow-root
instantiation remain explicit exclusions. No website publication is required for
this unreleased internal component; SPEC and bootstrap contracts are unchanged.
