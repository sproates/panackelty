# Pinned tree-construction fixtures

The [supported-conformance register](../../../docs/roadmap/records/html-supported-conformance.md)
accounts for all 928 unique cases in these 16 files. Maintained adapters select
925; three historical instruction expectations remain excluded. These are local
pinned cases, not the complete upstream corpus.

`tests1.dat` is unmodified from html5lib-tests revision
[`9329e646`](https://github.com/html5lib/html5lib-tests/blob/9329e64694e7835d0dcff9811e22856ef6ad16f9/tree-construction/tests1.dat),
the parent of the commit moving tree-construction tests to WPT. SHA-256:
`8438d7948b366c77821cff1fc71826a8090759a78ac8a691a5c82a51fc7e5d57`.
The upstream MIT licence is retained in `LICENSE`.

The adapter selects 109 of the 112 complete document trees. Cases 40, 44 and 47
remain explicitly excluded because this historical corpus treats `<?`,
`<?COMMENT?>` and `<?COM--MENT?>` as comments. The adopted current processing-
instruction rules discard the incomplete first token and retain the latter two
as inert processing-instruction nodes. These are versioned expectation differences,
not unimplemented recovery. The separately pinned `processing-instructions.dat`
corpus checks all 124 current trees; the historical expectations are not rewritten.

The 18 December [conformance audit](../../../docs/roadmap/records/html-tree-conformance.md)
examined every formerly excluded case:

| Cases | Classification |
| --- | --- |
| 28 | Abrupt comment closing; already supported |
| 36–39 | Tag-open/end-tag-open recovery; already supported |
| 41–43, 45–46, 48–49 | Malformed instruction/comment fallback; already supported |
| 50–51 | Style/script termination and EOF; already supported |
| 62 | Empty document; already supported |
| 105, 112 | Frameset trees; already supported |
| 110–111 | Stray-end sweeps; fixed `image` and `plaintext` end recovery |
| 40, 44, 47 | Historical processing-instruction expectations; excluded as above |

The launcher verifies the pinned file hash before source and saved-bytecode runs.
Complete trees retain sibling order and text; parent links determine traversal,
not arena creation order. A deliberately added node must fail exactly one oracle
comparison. Historical diagnostic wording is not asserted: focused parser tests
check the current diagnostic contract separately. Selected attribute cases do not
establish general upstream attribute-serialization conformance.

`html_structure.panack` additionally checks all node fields in a hand-written
snapshot, mutation sensitivity, generated sibling trees with multibyte text,
independently calculated node/output/input/depth limits, and closing-tag prefixes
in text modes. These are bounded acceptance tests, not general HTML conformance.
The adapter preserves input line breaks, including multiline cases.

`noscript01.dat` is also unmodified from revision `9329e64694e7835d0dcff9811e22856ef6ad16f9`.
[Upstream source](https://github.com/html5lib/html5lib-tests/blob/9329e64694e7835d0dcff9811e22856ef6ad16f9/tree-construction/noscript01.dat).
SHA-256: `e82449304a6371c14ed490384b6d814b7b1eeb1022dbc5caa2045fc8400655d7`.
Its 18 complete document trees are all selected by `tests/html_noscript_corpus.panack`;
none are excluded. Every case explicitly marks scripting disabled. The adapter
requires that marker, preserves input and expected trees, and checks one deliberately
wrong tree as a failure. Historical diagnostic text is not asserted; focused tests
cover the current diagnostic contract and the scripting-enabled policy separately.
The licence already retained here applies to this additional fixture too.

`processing-instructions.dat` is unmodified from web-platform-tests revision
`37cfee8549b687f1cb0bc8cf772a81ab86de657d`.
[Upstream source](https://github.com/web-platform-tests/wpt/blob/37cfee8549b687f1cb0bc8cf772a81ab86de657d/html/syntax/parsing/resources/processing-instructions.dat).
SHA-256: `3d4c6e67b59fda8fa0eb798106a42d244c69a84d7e3a385f9845bfc40071b4f1`.
The upstream BSD licence is retained in `WPT-LICENSE.md`. The adapter selects
all 124 complete trees, including the two template cases. Input and expected tree bytes are preserved, including
literal CR, LF and form feed. The script-off case uses the existing disabled
default. Historical error lists are not asserted; focused tests check current
diagnostics. One deliberately wrong expected tree must fail in both execution
modes. This is document parsing, not browser DOM or fragment acceptance.

`tests10.dat`, `tests11.dat` and `namespace-sensitivity.dat` are unmodified from
html5lib-tests revision `9329e64694e7835d0dcff9811e22856ef6ad16f9`, under the retained
MIT licence. The foreign-content adapter selects all 68 complete document trees,
covering SVG/MathML adjustment, integration, foreign recovery and namespace-sensitive
table behaviour, including frameset cases 21 and 22 of `tests10.dat`. Historical
diagnostic lists are not asserted; focused cases assert current diagnostics.
The serializer sorts attributes for these upstream comparisons only; local
snapshots and production nodes retain source order. A deliberately wrong expected
tree must fail in both execution modes. The launcher verifies all three hashes.

`template.dat` is unmodified from html5lib-tests revision
`9329e64694e7835d0dcff9811e22856ef6ad16f9`, under the retained MIT licence.
[Upstream source](https://github.com/html5lib/html5lib-tests/blob/9329e64694e7835d0dcff9811e22856ef6ad16f9/tree-construction/template.dat).
SHA-256: `74bc8308e673589d81b63eb71411a6f8ecea6fd6af649b5802c22615b7102a03`.
The template adapter selects all 111 complete document trees, including frameset
case 40. Fragment case 109 belongs to the fragment adapter below. The `content` tree label
represents a template-owned fragment. Historical error lists are not asserted;
focused native tests check diagnostics and resource boundaries. The launcher
verifies the pinned hash and rejects a deliberately wrong tree in source and
saved-bytecode execution.

## Frameset selection

`html_frameset_corpus.panack` selects complete-document cases whose input contains
`<frameset` from these unmodified files at the same pinned html5lib revision.
It verifies each full-file case count and compares all 82 selected trees.
Other cases, including fragment cases and end-tag-only sweeps, are excluded,
not counted as passing conformance. Historical upstream diagnostics are not
asserted; focused tests assert current counts, offsets and strict precedence.

| File | Cases | Selected | SHA-256 |
| --- | ---: | ---: | --- |
| `tests1.dat` | 112 | 2 | `8438d7948b366c77821cff1fc71826a8090759a78ac8a691a5c82a51fc7e5d57` |
| `tests2.dat` | 63 | 4 | `9cf76b5f4890065c04fc82ae828379a55b85cbe76f584fb1ef23dcef0a77b86b` |
| `tests6.dat` | 52 | 13 | `be16c74d2a9862283262968439c95b9bfce6182ea61055a3c886c28d14f3e01a` |
| `tests9.dat` | 27 | 2 | `857820f088506a6d20ea6acefbf19c0a6c4de87a39b24988878066397516b36f` |
| `tests10.dat` | 54 | 2 | `2d2624a819c323661e396d864ac23440053127b5ea7adb44a5904f5ceee5fa64` |
| `tests15.dat` | 14 | 1 | `ef784ece74cbd760da3a6947aaf4478810246b73c753f25a04be4d11dd806b2d` |
| `tests18.dat` | 36 | 7 | `5d0019ae43bb4e0b0da9f2e1d57ac0618a607bd8a1324b163ec7a23a1dc120f3` |
| `tests19.dat` | 103 | 45 | `a9316b1eb4d2821a18e2c840394c6218bfcdb598857b92631490d9c3c1840ce4` |
| `template.dat` | 112 | 3 | `74bc8308e673589d81b63eb71411a6f8ecea6fd6af649b5802c22615b7102a03` |
| `webkit01.dat` | 52 | 3 | `063ca232535a792fa238ae769eeb0ddcc9bd2ee961d3da327ca134612d35d93c` |

Selections overlap the foreign, template, tests1 and extended adapters. Do not
add adapter counts to obtain a unique-case total. See the
[current inventory](../../../docs/roadmap/records/html-supported-conformance.md).

## Context-aware fragment corpus

`tests_innerHTML_1.dat` and `foreign-fragment.dat` are unmodified from the same
pinned revision `9329e64694e7835d0dcff9811e22856ef6ad16f9`. SHA-256:

- `tests_innerHTML_1.dat`: `acb9f835119e302d33204f437d54637a84ae26608ccb7bc961c6f7f44202a44c`
- `foreign-fragment.dat`: `73e1785753c66420c067e5b29f89b17e7ebe1079687a512040ef19c6d42ac2c2`

The fragment adapter selects all 81 and 66 cases respectively, plus fragment
case 109 from the existing 112-case `template.dat`. Its other 111 document cases
belong to the document template adapter. All 148 selected fragment trees are
compared in full; historical diagnostic vocabulary is not used as an oracle.
The launcher verifies hashes and source/saved-v10 equality. A deliberately
changed first expected tree must produce exactly one mismatch in each mode.

## Complete tests2/tests6 tree coverage

`html_extended_corpus.panack` selects all 63 cases in `tests2.dat` and all 52 in
`tests6.dat`, using the hashes above. Together these contain 102 document cases
and 13 fragments. Both scripting modes run, for 230 comparisons per execution;
there are no scripting directives in these pinned files. The 17 document cases
already selected by the frameset adapter overlap this coverage.

The adapter includes doctype public/system identifiers in complete-tree
comparisons and uses each fragment's supplied context. `html_tree.sh` verifies
hashes, source/saved-v10 equality and rejection of a deliberately wrong expected
tree. Historical diagnostic strings are not asserted. See the
[wider conformance record](../../../docs/roadmap/records/html-wider-conformance.md).

## Complete selection in the other pinned document files

`html_additional_corpus.panack` selects every non-frameset input in tests9 (25),
tests15 (13), tests18 (29), tests19 (58) and webkit01 (49). All 174 cases passed
without parser changes. Together with the frameset selection this accounts for
all cases in those five files. Both scripting modes run except the explicit
script-off case in tests18, giving 347 comparisons per execution.

`html_additional.sh` verifies the hashes above, full-file and selected counts,
comparison counts, complete trees including doctype identifiers, source/saved-v10
equality and rejection of one deliberately wrong expected tree in each mode.
It is owned by `html_tree.sh`; historical error lists remain outside the oracle.
