# Literal selector identifiers

17 December 2026. RM#191 / GI#789. This implements the
[accepted identifier design](html-selector-identifier-helper.md) on validated
integration into `next`. Packaging and release publication remain separate work.

`html.identifier(value, max_bytes)` serializes one literal name for interpolation
in tag, ID, class or attribute-name positions. The selector parser decodes simple
and hexadecimal escapes, including terminator whitespace, before interpreting
selector structure. Unicode ranges follow the pinned CSS Syntax draft. Empty
input/NUL and oversized output return explicit errors. Original byte offsets,
full-selector validation and existing matching semantics are preserved.

The parser now rejects bare `-` and `-1`, previously accepted by its internal
ASCII grammar. Their escaped spellings work. CRLF is one hex-escape terminator;
backslash-newline and raw NUL remain strict errors. Numeric zero, surrogate and
out-of-range escapes decode to U+FFFD. This adds no pseudo-classes, namespace
selector syntax or quoted-value serializer.

## Review and bounded assembly

Implementation review corrected the design's assumption that linear text
assembly was already available. Current concatenation copies its inputs.
The implemented bound is O(B log B) time and O(B) live storage. A serializer
copies at most `max_bytes + 1` input scalars; it need not copy or scan the suffix
when a small cap fails. Original scalar length preserves the lone-hyphen rule.

An initial flat array of byte fragments showed excessive growth in the runtime
profile. Binary-carry pieces replace it, retaining a logarithmic spine instead
of repeatedly admitting a growing typed collection. Decoder work is reserved
before assembly; decoded-name bytes count alongside plan entries in storage.
These units bound the algorithm, not exact process peak memory or elapsed time.
No compiler, VM or bootstrap changes are included.

Review also tightened error-category assertions, an independently calculated
decoder-work boundary, selector composition and bounded-prefix edge cases.

## Performance evidence

Three saved-bytecode samples in the [profile data](html-identifiers-profile.csv)
exclude compilation and input creation. Each encode row measures 16 successful
calls; rejection rows measure 128 calls. The corresponding median encode time
per call is 0.77 ms at 256 input bytes, 3.07 ms at 1,024 bytes, 12.20 ms at
4,096 bytes and 47.97 ms at 16,384 bytes. The largest case had taken about
450 ms per call with the discarded flat fragment array. The caller-selected
output cap accommodates expansion in these scaling samples.

A one-byte cap rejects Unicode input at roughly 0.011 ms per call at all three
input sizes, from 1 KiB through 1 MiB. The combined process peak footprint was
5,079,424 bytes; this includes the profiler and constructed inputs, not just the
helper's output. These are local observations, not a platform-independent latency
guarantee or final comparison against another parser library.

## Acceptance

Seventeen groups cover 44 ported cases from a pinned WPT source, independent
Unicode/numeric golden outputs, 784 generated round trips, all supported name
positions, punctuation isolation, case/class semantics and exact/one-short caps.
The [fixture record](../../../tests/fixtures/html_identifiers/README.md) identifies
upstream differences and inapplicable JavaScript/surrogate cases. A deliberately
wrong oracle must fail.

The [dynamic-ID example](../../../examples/html/extract_by_id/README.md) extracts
order text from a saved page. A comma in the ID selects that literal name, not an
extra selector group. Acceptance includes complete output, missing ID, empty ID,
invalid UTF-8, missing file and usage errors in source and verified saved bytecode.

Final validation passed on 17 December: query, opaque-handle and identifier suites
in source and verified saved bytecode, complete examples/error paths, native
ownership, 556 focused coverage assertions, 81 report-integrity checks, fixture
inventory/mutation checks and documentation links. Final independent review found
no remaining blocker after the assembly and test refinements. Unchanged
parser-corpus evidence is reused from validated head `5446dd7d` (PR #872), after
checking compiler, VM, bootstrap and parser identity. Query, opaque-handle and
identifier suites plus the complete focused coverage collection were rerun.
The programme remains open for packaging, broader conformance, larger recovered
pages, crawling and comparative acceptance against Beautiful Soup/Scrapy.
