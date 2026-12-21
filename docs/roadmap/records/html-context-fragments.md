# Context-aware HTML fragments

RM#191 / GI#789, 17 December 2026. Delivery takes effect on validated integration
into `next`; the wider parser/crawler programme remains open.

The internal parser now accepts snippets with explicit HTML, SVG or MathML
context. It returns a fragment root and ordered children without document
wrappers, while preserving context-sensitive text, table/template and foreign
integration rules. Context attributes, document mode, scripting policy and an
external form ancestor affect parsing without inserting the context element.
The complete `extract_fragment` example parses a table-row snippet and extracts
its links through the same bounded walker used for documents.

Independent review found two recovery defects: fostered content had no fallback
when the table existed only as context, and forms inside template table content
were ignored. Both are fixed with regressions. Re-review found no further
concrete correctness or resource-bound issue and requested combined context
attribute/output quota boundaries; those are included.

## Acceptance

The focused cycle covers 18 HTML suites and 492 native assertions, retained
corpora, verified saved-v10 parity, complete examples/error paths, profile parity,
oracle sensitivity and coverage integrity. The new adapter compares 148 pinned
fragment trees; 15 focused groups cover recovery, metadata and resource limits.
Final local and exact-head hosted acceptance are recorded with the integration PR.

The implementation reuses the tree builder rather than reparsing fabricated
wrappers. Metadata scanning and final linear projection are explicitly charged;
exact/one-short work boundaries are tested. No comparative speedup is claimed.
The existing large-foster work-budget issue and broader comparative performance
acceptance remain open.

## Remaining scope

Input-character recovery and broader conformance, public navigation/query and
packaging, crawler delivery and complete comparative applications remain open.
DOM patching and shadow-root instantiation are not introduced. The website needs
no change for this unreleased internal component; public documentation belongs
to later package/release acceptance. SPEC and bootstrap contracts are unchanged.
