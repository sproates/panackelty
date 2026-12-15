# HTML character references and omitted structure

RM#191 / GI#789, 15 December 2026. This intermediate batch extends the saved-page
extraction path to ordinary character references and omitted document structure.
It follows [the first document batch](html-document-extraction.md).

The parser now decodes the complete 2,231-entry WHATWG entity snapshot, including
two-scalar replacements and legacy names. Longest matching and the attribute
exception preserve ambiguous literal input. Numeric references recover invalid
scalars, Windows-1252 controls, noncharacters and missing semicolons with explicit
diagnostics. Strict mode stops on the first error, even with diagnostic retention
set to zero. Shared diagnostic records keep original byte/scalar coordinates.
The [data record](../../../tests/fixtures/html_references/README.md) pins provenance
and retains the upstream licence.

Document insertion phases create omitted `html`, `head` and `body` wrappers.
Nodes identify implied construction and record its triggering offset. A missing
doctype selects quirks mode and reports a diagnostic; the canonical doctype
selects no-quirks mode. Other doctype forms remain unsupported. Simple omitted
`p`/`li` endings work without silently approximating active-formatting recovery.
Implied nodes count towards the same depth, node and retained-byte limits.

The example can now read an ordinary fixture with omitted wrappers, list-item
endings, accented entities, typography and decoded link targets. It remains a
repository-only development API, with no public package or network fetching.
Tables, scripts, templates, foreign content, general tree repair, fragments,
selectors and public opaque handles remain outside this batch.

## Validation and performance

- 75 focused document tests pass, including original tests updated to assert newly
  supported recovery rather than obsolete rejection. Negative scope tests remain.
- All 2,231 names pass independently derived codepoint expectations in text and
  attribute contexts, in source and verified saved v10: 4,462 assertions per mode.
  A deliberately incorrect expected value fails exactly its two context checks.
- Both saved-page fixtures pass exact complete-output checks in both execution modes.
- The existing 40 comment tests and 198 pinned upstream cases pass unchanged.
- All 86 coverage-integrity checks pass. Applicable hosted checks passed at
  `b1f630df`; the product tree is identical to `a108ccbe`.
- Scoped local validation covers this isolated component and its mechanical
  registrations. A broad local run was stopped after bootstrap passed; no
  successful whole-project result is claimed. Final documentation checks and
  exact-head hosted checks remain required before merging PR #827.
- That initial checkpoint was self-reviewed. The combined HTML/JSON batch then
  received independent review before PR #827 merged; the
  [JSON delivery record](json-stdlib-parsing.md) records findings and corrections.

The parser builds its immutable entity table once per call and charges its 25,292
units before construction. Lookup uses bounded prefixes and binary search;
numeric accumulation saturates above Unicode range. The existing large-Unicode
assembly regression and exact-work-limit test still pass. Reference-heavy text
can incur repeated coalescing, which is charged against the work budget. The
[text-assembly follow-up](html-text-assembly.md) addresses normal body/title runs;
broader
throughput/default-limit acceptance remains open. No compiler, VM, seed, bytecode
or installed standard-library implementation changes, so the seed is retained.

This delivery does not accept a whole weighted programme area. The original
10/25/20/25/10/10 weights and 0/100 whole-area acceptance remain unchanged;
GI#789 stays open. No release allocation or website publication is selected.
No website change is needed for this internal development API.
