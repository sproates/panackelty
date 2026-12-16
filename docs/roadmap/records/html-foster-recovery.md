# Misplaced HTML table content

RM#191 / GI#789, 16 December 2026. Baseline: PR #852, `375c44af`.
Delivery takes effect on validated integration into `next`.

## Behaviour

Misplaced text and admitted body elements now use HTML foster parenting. When
the insertion target is a table, row or row group, content goes immediately
before the innermost table in its live parent. Ordinary descendants of a
fostered element keep receiving their own children. Nested tables select their
own parent; table closing and later reconstruction restore the outer context.

Ordered topology activates on the first required foster insertion. Text joins
the live text sibling immediately before the table, retaining its identity and
pending edits. It does not accidentally join the parent's last child beyond
the insertion location. Formatting reconstruction and adoption use the same
insertion rule; later reconstructed clones nest beneath the first clone. Final
canonical output retains sibling order and remaps parents/depths before pure
extraction. No script runs and no URL is fetched.

Table character runs are buffered until an emitted non-character token. A run
containing non-whitespace is fostered as a whole; whitespace-only runs stay at
their table target. Ignored malformed syntax does not split a run, while a real
token still ends it even if tree construction later ignores that token.
Column-group whitespace is inserted before the first nonwhite token exits the
group and begins table-text handling. An ignored empty token cannot supply a
later text node's source offset.

`UnexpectedTableContent` reports each grouped misplaced character run or
fallback token. This is a bounded diagnostic contract, not a promise to emit a
diagnostic per Unicode character. Earlier tokenizer issues win in strict mode;
lexical issues on the lookahead token precede the buffered-run diagnostic and
are consumed exactly once. Strict syntax wins before topology activation or
body recovery. A synthetic paragraph continuation stays within body processing
and does not diagnose table fallback twice.

The implementation follows the [HTML insertion-location and table-text rules](https://html.spec.whatwg.org/multipage/parsing.html#appropriate-place-for-inserting-a-node)
for the admitted subset. Special table form/input/template/select handling,
foreign content, fragments, script mutation, broader doctypes and remaining
body families stay explicit gates. Templates or detached tables cannot enter
this insertion helper through the supported document parser.

## Review and validation

Independent review identified colgroup buffering, earliest lexical-error ordering,
ignored-token provenance and duplicate fallback diagnostics. The corrections and
their complete-tree regressions received follow-up approval. Six new groups
cover text coalescing, element barriers, reconstruction/adoption, nested tables,
token boundaries, source offsets, diagnostic caps, strict results and extraction.

Resource checks include exact/one-short work after activation and live lookup,
merged-text capacity without another node allocation, retained-output limits,
actual fostered depth and strict syntax before topology copying. A mutant that
allows an empty ignored token to start buffering must fail the token-boundary
group; the isolated mutation failed exactly that group (six groups, one failure).
The complete saved-page example extracts four ordered links through
fostered/reconstructed anchors and a nested cell anchor.

The unchanged pinned corpus selects 63 of 112 trees, adding cases 31, 33, 56,
78–80, 91 and 102. The other 49 remain exclusions. All retained HTML component
suites pass in source and verified saved v10, including complete extraction/error
paths, corpora and wrong-oracle controls. All 354 native assertions, 90
coverage-integrity tests, layout/shell and documentation checks pass. Whole-project
local acceptance is not claimed; exact-head hosted checks remain the merge gate.

The [focused native report](html-foster-coverage.json) binds eight production
modules and compiler/VM hashes to the retained collection. It records 117/121
functions (four unavailable), 2,303/2,447 branch outcomes and 4,235/4,282 lines
(30 zero, 17 unavailable). Complete evidence remains locally in
`build/html-foster-final-coverage`. Published coverage policy and exclusions are
unchanged. Reproduce with `sh tests/html_source_coverage.sh NEW_OUTPUT_DIRECTORY`;
component launchers include `tests/html_end_tags.sh`, `tests/html_tree.sh` and
`tests/html_document.sh`, plus retained tokenizer/reference/text/script/opening,
attribute/page-structure and topology checks.

## Performance

The [ordinary-page and valid-table controls](html-foster-controls.csv) use the
same Mac/compiler/VM in baseline/candidate/candidate/baseline order, three samples
per cohort and six per case. Construction and complete result checks are outside
timing. Medians are milliseconds; all results are retained.

| Context | Count | Baseline | Candidate | Change |
| --- | ---: | ---: | ---: | ---: |
| div | 32 | 9.400 | 10.032 | +6.7% |
| div | 128 | 36.073 | 37.357 | +3.6% |
| div | 512 | 145.696 | 143.501 | -1.5% |
| article | 32 | 9.530 | 9.651 | +1.3% |
| article | 128 | 36.212 | 36.505 | +0.8% |
| article | 512 | 141.658 | 142.329 | +0.5% |
| recovery | 32 | 10.069 | 10.357 | +2.9% |
| recovery | 128 | 35.783 | 33.505 | -6.4% |
| recovery | 512 | 121.222 | 120.465 | -0.6% |
| inline | 32 | 12.180 | 11.896 | -2.3% |
| inline | 128 | 46.827 | 46.876 | +0.1% |
| inline | 512 | 183.532 | 182.519 | -0.6% |
| explicit table | 32 | 16.784 | 15.590 | -7.1% |
| explicit table | 128 | 57.457 | 61.345 | +6.8% |
| explicit table | 512 | 222.216 | 238.019 | +7.1% |
| omitted table | 32 | 12.347 | 12.244 | -0.8% |
| omitted table | 128 | 43.390 | 45.443 | +4.7% |
| omitted table | 512 | 171.432 | 186.584 | +8.8% |

Ordinary results are mixed. The large valid-table cases cost about 15–16 ms more;
this is an explicit intermediate feature cost, not a noise explanation or a
universal parity claim. The parser maintainer retains these controls in the next
functional slice and owns follow-up if the cost compounds or threatens usability.
No optional storage experiment is selected; comparative acceptance remains open.

The new [fostered-row profile](html-foster-profile.csv) has no successful baseline.
At 32/128/512 rows, three-sample medians are 22.974/93.243/478.613 ms, with
356,097/2,556,261/27,811,095 logical work units and 104/392/1,544 nodes. All row
fields, the coalesced text before the table and wrapper fields are verified
outside timing. Source/saved execution must agree on results and work; changing
the expected text must fail both modes.

The 512-row case exceeds the saved-page example's 16,777,216-work allowance and
needs a larger explicit bound. It is not claimed to fit that example budget.
Topology traversal/materialisation and deep-cell scans retain potentially
quadratic work. These remain visible for comparative acceptance; the limits are
not weakened to hide the cost.

Reproduce profiles from the repository root:

```sh
PANACKELTY_BOOTSTRAP_ROOT=$PWD ./bin/panack compile tests/html_page_profile.panack -o /tmp/html-pages.bc
PANACKELTY_BOOTSTRAP_ROOT=$PWD ./bin/panack compile tests/html_table_profile.panack -o /tmp/html-tables.bc
PANACKELTY_BOOTSTRAP_ROOT=$PWD ./bin/panack compile tests/html_foster_profile.panack -o /tmp/html-foster.bc
./panack-vm check /tmp/html-foster.bc
PANACKELTY_BOOTSTRAP_ROOT=$PWD ./bin/panack run /tmp/html-foster.bc
```

For paired controls, compile the same ordinary-page/table profiles against the
eight HTML modules from `375c44af`, using the same compiler/VM, then run the
recorded cohort order without concurrent validation work.

## Programme and publication

This is an intermediate internal parser delivery. The provisional weights and
coarse completion estimates remain 10/25/20/25/10/10 and 70/55/10/0/10/10%, giving
24.75 earned programme points. No whole area is accepted. Next: remaining special
table/body contexts, followed by public document/query APIs and crawling. GI#789
stays open and GI#833 remains separate.

No compiler/VM/bootstrap, installed toolchain, release allocation or website
change is selected. The root README has no public HTML-support claim and remains
accurate. Website impact is none for this internal subset; public documentation
belongs to later package/release acceptance.
