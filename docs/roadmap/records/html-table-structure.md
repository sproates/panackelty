# Structured HTML tables

RM#191 / GI#789, 16 December 2026. Baseline: PR #851, `4e60c5ba`.
Delivery takes effect on validated integration into `next`.

## Behaviour and boundary

The internal document parser accepts table, caption, colgroup, col, tbody,
thead, tfoot, tr, td and th. Omitted column groups, row groups and rows are
inserted with the triggering token's byte offset and `implied` provenance.
Consecutive cells, rows and sections close their predecessors; explicit endings
use table scope. Nested tables in cells and captions restore the outer context
when they close. Table starts close paragraphs in no-quirks mode but preserve
them in quirks mode. Stray table-part tags in the body diagnose and are ignored.

Cells and captions create formatting markers and clear through the last marker
when closed. They and tables also bound general scope; table-scope searches
deliberately pass through cells and object-like elements. Adoption checks the
whole general-scope path before repairing a live formatting entry. Table
whitespace, comments, scripts and styles insert without reconstructing pending
body formatting. Scripts remain inert.

Routing follows the [HTML table insertion modes](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-intable).
The nearest open table context determines the applicable mode, including after
reprocessing and nested-table closure. A count of open tables keeps the context
scan off ordinary-page token paths. This equivalence depends on the current
boundary: foster parenting, forms, hidden inputs, templates and other special
table fallback remain explicit `Unsupported` results. Non-whitespace misplaced
table text is not silently attached to an incorrect parent. Foreign content,
select handling, fragments and broader doctype recovery also remain open.

## Validation

Eight table groups compare complete trees, strict/permissive results and
diagnostic caps. They cover all three row groups and both cell names, omitted
wrappers and endings, nested tables, column-group replacement, cell/caption
formatting isolation, adoption within cells, scope barriers and ignored endings.
Decoded whitespace and style/script parentage are checked in table, section and
row contexts. Deep cell content is checked at 8/32/128 nested spans.

Node, depth and work exhaustion are tested separately at each implied tbody/tr
allocation, preserving the triggering byte offset. Misnested cell and caption
closures have a strict-versus-permissive work-budget regression: strict syntax
wins before the retained formatting-prefix copy; permissive recovery exhausts
work at that same closing token. Removing the guard in an isolated source copy
fails exactly the limit group. Extraction retains five ordered links through a
caption, omitted cells, nested tables and later body text.

The unmodified pinned corpus now selects 55 of 112 trees, adding cases 20, 21,
87, 94 and 106–109. The other 57 remain exclusions. Historical upstream error
vocabulary is not asserted; local groups check the current diagnostics.
All retained HTML component suites pass in source and verified saved v10,
including complete extraction outputs/error paths, corpora and wrong-oracle
controls. The final native runner passes 348 assertions; all 90 source-coverage
integrity tests, harness layout, shell syntax and documentation checks pass.
Independent review supports the bounded slice after the added resource,
strict-error and parentage regressions.

The [focused native report](html-table-coverage.json) binds the eight production
modules and compiler/VM hashes to the retained collection. It measures 114/115
functions (one unavailable generated wrapper), 2,223/2,361 branch outcomes and
4,157/4,198 lines (28 zero, 13 unavailable). The complete local collection remains
in `build/html-tables-final-coverage`; this does not change published coverage
policy or exclusions. Whole-project local validation is not claimed. Hosted
exact-head checks remain the integration gate.

Reproduce the focused checks from the repository root:

```sh
sh tests/html_end_tags.sh
sh tests/html_tree.sh
sh tests/html_document.sh
sh tests/html_source_coverage.sh NEW_OUTPUT_DIRECTORY
node --test tests/source_coverage/*.test.cjs
sh tests/unit/harness/layout.sh
make docs
```

The retained tokenizer, reference, text, script, opening, attribute, page-structure
and topology launchers are also required for the complete component check.

## Performance controls

Ordinary-page controls compare baseline and candidate on the same Mac/VM in
baseline/candidate/candidate/baseline order, three samples per cohort and six per
case. Construction and result validation are outside the parse timer. All
[raw controls](html-table-controls.csv) are retained; medians are milliseconds.

| Context | Count | Baseline | Candidate | Change |
| --- | ---: | ---: | ---: | ---: |
| div | 32 | 9.207 | 8.972 | -2.6% |
| div | 128 | 34.573 | 34.937 | +1.1% |
| div | 512 | 133.885 | 138.383 | +3.4% |
| article | 32 | 8.988 | 9.429 | +4.9% |
| article | 128 | 35.354 | 34.908 | -1.3% |
| article | 512 | 135.558 | 137.767 | +1.6% |
| recovery | 32 | 9.469 | 9.521 | +0.5% |
| recovery | 128 | 31.475 | 31.308 | -0.5% |
| recovery | 512 | 113.342 | 117.200 | +3.4% |
| inline | 32 | 11.131 | 11.561 | +3.9% |
| inline | 128 | 43.876 | 43.266 | -1.4% |
| inline | 512 | 187.289 | 178.579 | -4.7% |

These are mixed observations, not a universal parity claim or a noise explanation.
The bounded changes do not warrant another optimisation study before functional
delivery. The new [table profile](html-table-profile.csv) has no successful
baseline: at 32/128/512 rows, explicit-ending medians are 13.750/54.127/211.674 ms;
omitted-ending medians are 10.527/41.049/170.872 ms. All node fields for each row
are checked outside timing; a changed expected text must fail in both source and
saved execution. At 512 rows both produce 2,567 nodes, using 97,145/76,108 logical
work units. These are bounded workload observations, not a total-complexity claim.

The per-token context scan still costs proportionally to cell-content depth.
Repeated nested content can therefore accumulate quadratic scan work; work/depth
limits remain enforced. Further insertion modes must preserve this boundary or
replace the routing representation explicitly. Comparative performance acceptance
remains open.

The parser maintainer owns this performance follow-up. The next table-recovery
slice must retain ordinary-page controls, the explicit/omitted-row profile and
deep-cell regression cases. Reproduce the profiles with the repository compiler
and VM identified in the native report:

```sh
PANACKELTY_BOOTSTRAP_ROOT=$PWD ./bin/panack compile tests/html_page_profile.panack -o /tmp/html-page.bc
PANACKELTY_BOOTSTRAP_ROOT=$PWD ./bin/panack compile tests/html_table_profile.panack -o /tmp/html-table.bc
./panack-vm check /tmp/html-page.bc
./panack-vm check /tmp/html-table.bc
PANACKELTY_BOOTSTRAP_ROOT=$PWD ./bin/panack run /tmp/html-page.bc
PANACKELTY_BOOTSTRAP_ROOT=$PWD ./bin/panack run /tmp/html-table.bc
```

For paired controls, compile the same ordinary-page profile against the eight
HTML modules from baseline `4e60c5ba`, using the same compiler/VM, and execute in
the recorded cohort order without concurrent validation work.

## Programme and publication

This is an intermediate parser delivery, not a public HTML API or crawler.
Weights remain 10/25/20/25/10/10, with provisional completion
70/55/10/0/10/10% and 24.75 earned points. No whole area is accepted. Next is
misplaced table content recovery, followed by remaining contexts, queries and
crawling. GI#789 stays open; GI#833 remains separate.

No compiler, VM, bootstrap, installed toolchain, release allocation or website
change is selected. The root README makes no public HTML support claim and
remains accurate. Website impact is none for this internal development subset;
public documentation remains part of later package/release acceptance.
