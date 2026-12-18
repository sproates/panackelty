# Nested-section extraction

RM#191 / GI#789, 18 December 2026. Implements the next application in the
[functional-completion plan](html-functional-completion.md). Dedicated performance
tuning remains paused; this batch does not change parser, selector, compiler or
runtime behaviour, claim Beautiful Soup parity or allocate a release.

## Complete application

[extract_sections](../../../examples/html/extract_sections/README.md) turns a saved
HTML handbook into JSON Lines using `html/document` and `stdlib/json`. It selects
one active HTML `main#handbook` container, then emits sections in preorder with
an optional ID, the path of ancestor titles and the section's own paragraphs.
Nested sections remain separate, including those behind wrappers and those with
paragraphs following them. Repeated labels and missing/empty IDs stay distinct.
Heading ranks do not define hierarchy.

Each section owns exactly one nonblank heading. Comments, processing instructions,
inert content and foreign subtrees are omitted under the application's explicit
policy; it makes no rendered-visibility claim. Text retains whitespace and inline
text order. All extraction and encoding finish before the first write, so invalid
later sections cannot leave earlier records on stdout. Console write failures
are not transactional.

The input is bounded to 64 KiB, 4,096 nodes and DOM depth 64. There are at most
64 sections and 16 section levels. Fields are bounded to 4 KiB UTF-8, JSON records
to 16 KiB and total newline-delimited output to 64 KiB. Existing parse/query budgets
remain enabled. Explicit stacks avoid recursion proportional to tree depth.
Returned application records hold no HTML handles.

## Review and evidence

Independent review identified two ownership edge cases. Root candidates now obey
the same ignored-ancestor policy as content, so noscript/foreign decoys cannot
supply or duplicate the root. Nested headings or paragraphs within a field are
explicit errors; they cannot be flattened into a misleading single title.

The focused harness uses handwritten expected records for a three-level handbook
and a recovered document. A Panackelty fixture generator supplies independent
expected rows for exact/over-limit section counts, hierarchy depth, UTF-8 field
sizes, JSON record size and aggregate output. It also exercises input/parser
limits, root selection, missing/ambiguous/blank headings, nested fields and an
invalid later section. The source command checks the complete positive and later-
failure paths; the saved artifact runs the full fixture matrix without repeatedly
compiling the same application. The harness is included by the existing public-
handles test path; no additional Makefile probe or unrelated validation is needed.

The complete focused harness passed: 11 saved positive fixtures with exact output,
23 saved negative cases and the usage error, plus source-mode handbook and
late-invalid-section checks. The saved artifact passed bytecode verification.
Independent re-review approved both fixes and the coverage; its final wording
clarification about supported fields inside lists/tables is incorporated.
Documentation/local-link checks and 15 source-scope integrity checks also pass.

## Ergonomics and remaining work

No new language or HTML API was required. Selectors choose the root; public child,
parent, namespace and text-node access express the ownership policy. The example
also makes the cost of explicit traversal visible: stack management and content
filtering take application code. This is evidence for the later comparative
usability review, not a claim that authoring is already better than Beautiful Soup
or permission to add another API without a concrete proposal.

After validated integration, remaining functional acceptance is the consolidated
supported-conformance audit, sustained bounded crawl/lifetime acceptance and
comparative correctness/usability evidence. Performance and release/publication
remain separate decisions under the completion plan.
