# Internal HTML tokenizer work

This component is under development for RM#191 / GI#789. It isn't an installed
`html` package, a document parser or a stable public API. It has no crawler or
network dependency. The [implementation record](../../docs/roadmap/records/html-tokenizer-foundation.md)
tracks evidence and remaining scope.

`comment.panack` scans one comment beginning exactly with `<!--`. It returns
the comment token, original-input span, bounded diagnostics and work used. Its
end offset identifies the unconsumed suffix. Non-comment starts are rejected;
trailing input isn't tokenised or validated. Tag, character-reference, doctype,
processing-instruction, text and tree-construction work remains outstanding.

The cursor reads valid UTF-8 from `Str`, normalises CRLF and lone CR to LF, and
keeps original byte offsets plus one-based scalar line/columns. Recovery follows
the pinned comment states. Strict mode returns the first diagnostic; permissive
mode counts every diagnostic while retaining only the configured detail.
Input-stream control/noncharacter errors precede comment-state diagnostics for
the same newly consumed character. Reconsumption doesn't duplicate input errors.

All limits are explicit internal configuration, not published defaults. Input
bytes bound the entire supplied string, including any suffix. Output bytes bound
normalised token data, including replacement characters. Zero output bytes and
zero retained diagnostics are valid; zero input/work limits are invalid.
Input encoding uses the existing `Str.encode_utf8` operation before checking the
byte limit; this is not an allocation-before-validation guarantee for that input
conversion. No wall-clock or whole-process memory bound is claimed.

Work units charge four opening bytes, each subsequently read original byte,
each state transition including reconsumption/EOF, each appended byte, each
builder-slot visit, and bytes copied by concatenation/final assembly. Charge
precedes each state step and output concatenation. The builder stores chunk
lengths and uses binary carry, avoiding repeated whole-comment concatenation.
Each call owns fresh counters. Exhaustion returns a structured error with no
partial successful token; diagnostics may be truncated only with a visible count.

Run `sh tests/html_tokenizer.sh` for source and saved-v10 checks, including the
pinned corpus and an intentionally incorrect oracle. The unit runner is
`tests/runner/html_tokenizer_unit.panack`; both paths are registered in `make check`.
