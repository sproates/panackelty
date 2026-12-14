# Internal HTML tokenizer work

This component is under development for RM#191 / GI#789. It isn't an installed
`html` package, a general document parser or a stable public API. It has no crawler or
network dependency. The [implementation record](../../docs/roadmap/records/html-tokenizer-foundation.md)
tracks evidence and remaining scope.

`comment.panack` scans one comment beginning exactly with `<!--`. It returns
the comment token, original-input span, bounded diagnostics and work used. Its
end offset identifies the unconsumed suffix. Non-comment starts are rejected;
trailing input isn't tokenised or validated by this entry point. The document
subset below adds tags, text and extraction; general tokenisation and tree
construction remain unfinished.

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

## Small-document extraction

`document.panack` now joins tokenisation, an immutable indexed tree and bounded
extraction. Run the [saved-page example](../../examples/html/extract_saved_page/README.md)
or `sh tests/html_document.sh`. This is a development subset, not the general
HTML profile or the eventual public handle API. `Document`/`Node` are internal
value records; they do not solve the public representation/opacity design gate.

Accepted documents have an ASCII-case-insensitive `<!doctype html>` followed by
explicit `html`, `head`, `body` and matching end tags. The head supports `title`,
`meta` and `link`; body flow supports `div`, `p`, `h1`–`h6`, `ul`, `ol`, `li`, and
phrasing elements `span`, `a`, `em`, `strong`, `b`, `i`, `code`, `br` and `img`.
Parent contexts are checked; unsupported recovery never silently returns a
plausible tree. Quoted/unquoted/boolean attributes retain source order, with
ASCII-lowercase names. Duplicate attributes remain unsupported recovery.

Text and attributes decode `amp`, `lt`, `gt`, `quot`, `apos` with semicolons,
and valid decimal/hexadecimal scalar references. Other names, missing semicolons
and references requiring recovery are explicit unsupported errors. `title` uses
RCDATA, so markup-like text stays text until its matching end tag. CRLF and CR
normalise to LF. The existing comment scanner supplies permissive recovery,
strict failures and globally relocated byte/scalar diagnostics. Other unimplemented
input diagnostics are unsupported errors in both modes. Strict mode is not
an XML mode, and these development restrictions are not the eventual HTML rules.

Nodes record kind, ordered attributes, text, byte start, depth and parent index.
Indices are document-local and parent links define the tree. Arena order records
creation, which need not be tree order after trailing text is merged into the
body. Adjacent text is coalesced. There are no recursively copied subtrees.
Extraction returns the first title and `a[href]` values with descendant text;
it preserves whitespace, excludes comments and never resolves or fetches URLs.
It has a separate positive work limit and returns no successful partial result.

Parser options explicitly bound input bytes, total nodes (including the document
root), depth, total attributes, retained UTF-8 bytes, work and diagnostic detail.
Zero input/nodes/depth/work is invalid; zero attributes/output/diagnostic detail
is permitted. Output includes tag/attribute names, values, text and comment data.
Work counts initial input bytes, reads, name comparisons, string copies, builder
slots, tree visits and stack/arena rebuilding. Text and attribute values use
binary-carry assembly. The comment adapter currently copies the remaining suffix
and scans the prefix for positions; that cost is charged. Numeric reference
arithmetic and VM allocation are not promises of constant-time operations.
Input encoding and some temporary tokens precede final retention checks; these
bounds do not promise validation before every allocation or bound process RSS.

The 55 focused checks and functional example cover source and saved-v10 execution,
limits, diagnostics, Unicode, document structure, extraction and explicit failure.
They are not a general tree-construction conformance result. Full named references,
omitted structure, broad recovery, tables, scripts, templates, foreign content,
fragments, selectors, public handles and comparative acceptance remain outstanding.
