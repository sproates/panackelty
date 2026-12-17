# Small HTML document extraction

RM#191 / GI#789, 15 December 2026. Following the comment-scanner foundation,
this batch provides a complete local-file-to-title-and-links path. The owner's
feedback was that a comment-only batch was an odd starting point; subsequent
batches should expose useful behaviour while preserving explicit scope boundaries.

## Implemented outcome

The [example](../../../examples/html/extract_saved_page/README.md) reads UTF-8,
parses a small document, and extracts its first title and ordered links with
nested text. A Jerez/Cádiz fixture exercises quoted/unquoted attributes, accented
text, numeric/named references, comments, lists and absent/empty link targets.
It neither fetches pages nor resolves relative links.

The [component contract](../../../packages/html/src/README.md#small-document-extraction)
defines the accepted grammar and limits. Internal indexed nodes connect
normalised text, attributes, comments and explicit document structure. Title
RCDATA, void elements and trailing body text have dedicated handling. Unsupported
constructions return errors; this is not an XML parser masquerading as general
HTML, and rejected valid HTML remains unfinished work rather than invalid HTML.
The code has no networking dependency or new language feature.

Text assembly uses binary carry. Node parent links avoid recursive subtree copies.
All parser and extraction limits are explicit. The 6,144-byte Unicode text case
checks correct assembly within 250,000 parser work units. This is an algorithmic
regression bound, not a throughput benchmark or public-default measurement.
The charged comment-suffix adapter and text-node arena rebuilding remain targets
for broader scaling measurements. No compiler/VM workload changes.

## Validation checkpoint

- 55 focused checks pass, including strict/permissive agreement on clean input,
  global diagnostic positions, exact budgets, independent calls, node relationships,
  coalesced trailing text and unsupported tree-repair cases.
- Source and saved-v10 tests agree; both saved artifacts pass verification.
- The example's complete output matches the checked fixture. Both execution modes
  reject unsupported HTML, invalid UTF-8 and missing files without partial output.
- New unit/functional runners are included in canonical `make check`.
- The source-coverage manifest records the two new sources as unmeasured; existing
  measured scope remains unchanged. Assertions are not coverage percentages.
- Full local `make check` passed in 1,137 seconds: unit 700s, functional 302s,
  bootstrap 116s (partly parallel), plus release-smoke and quick-start acceptance.
  The validated implementation tree is `5b4fc884` (identical to `ae666872`).
- All applicable hosted checks passed at `5b4fc884`. The final evidence-only
  update changes informational Markdown; current-head checks are required before
  merging [PR #826](https://github.com/sproates/panackelty/pull/826).
- The existing bootstrap seed is retained: no compiler, VM or standard-library
  implementation changed. Self-review does not claim independent review.

The pinned HTML design/profile and 198 upstream comment cases remain unchanged.
The new tree/extraction cases are project regressions, not a claim that the
upstream tree-construction corpus has passed. Document boundary whitespace was
also checked against the [HTML parsing insertion-mode rules](https://html.spec.whatwg.org/multipage/parsing.html#the-after-body-insertion-mode).

## Remaining programme

This is an intermediate implementation delivery, not completion of GI#789.
It does not accept any whole weighted area of the original HTML/crawl programme;
the 10/25/20/25/10/10 baseline is unchanged. The useful extraction milestone is
implemented for the declared subset, while the general offline toolkit remains
unfinished. Next expand the tokenizer and document construction towards ordinary
pages, including complete character references and omitted structure, retaining
explicit rejection until each additional construction is implemented and tested.
Public representation, fragments, selectors and crawler integration retain their
existing design/acceptance gates. No release allocation is selected. No website
content changes are needed for this repository-only development example.
