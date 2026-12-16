# Pinned tree-construction fixtures

`tests1.dat` is unmodified from html5lib-tests revision
[`9329e646`](https://github.com/html5lib/html5lib-tests/blob/9329e64694e7835d0dcff9811e22856ef6ad16f9/tree-construction/tests1.dat),
the parent of the commit moving tree-construction tests to WPT. SHA-256:
`8438d7948b366c77821cff1fc71826a8090759a78ac8a691a5c82a51fc7e5d57`.
The upstream MIT licence is retained in `LICENSE`.

The adapter selects the first ten cases, cases 22–26, 29, 32, 52–55, 57–61,
63–76, 81, 82, 95–98 and 104, plus table cases 20, 21, 87, 94 and 106–109 of 112, covering
implied document structure, omitted paragraph ends, void-element siblings and
EOF with ordinary/formatting elements still open, stray paragraph ends and nested
list-item scope, consecutive heading recovery and formatting-end recovery.
Cases 53 and 58 add removal of a pending formatting entry after paragraph closure
and an absent formatting end preserving live text. Adoption adds nineteen cases
for moved blocks, nested anchors, ordinary intervening nodes, repeated repair
and the expanded formatting family. Six more cases add button adoption, ordinary
end barriers and marquee/anchor isolation. Eight table cases add omitted rows,
cells and column groups, repeated groups, formatting isolation and heading scope.
Foster recovery adds cases 31, 33, 56, 78–80, 91 and 102 for misplaced text,
formatting, nested anchors and adoption through table contexts. Select recovery
adds cases 30, 35 and 100, covering nested select starts, pending formatting and
options outside selects. Their complete trees agree with the current body-based
select rules despite the historical diagnostic wording. The remaining 46
cases are excluded, not conformance passes. These selected tree expectations do
not involve processing instructions or other subsequently changed semantics.
The historical upstream diagnostic vocabulary is not asserted by this adapter;
focused document tests assert the current diagnostic contract separately.

The adapter compares complete trees by traversing parent links, retaining sibling
order and text. It does not assume arena creation order equals document order.
The selected attribute case has one attribute per element; ordering in this helper is not a
claim about the upstream serializer's sorting convention. The launcher verifies
the pinned file hash before source and saved-bytecode runs. Its negative control
adds a node to one expected tree and must fail exactly one comparison.

`html_structure.panack` additionally checks all node fields in a hand-written
snapshot, mutation sensitivity, generated sibling trees with multibyte text,
independently calculated node/output/input/depth limits, and every closing-tag
prefix in title, textarea, style, xmp and script contexts. These are bounded
acceptance tests for the implemented subset, not full HTML conformance.

Additional local matrices cover list/attribute and late-head/trailing-body tree
interactions; numeric Unicode and legacy-reference contextual boundaries; NUL
recovery, exact diagnostic spans and unsupported input locations under both
policies/caps; generated nested trees; and numeric scanner work limits derived
from its documented entry/digit/output charges. The adapter preserves input line
breaks when reading fixtures, including future multiline selections.

Body-element recovery additionally selects cases 34 and 103 for list-parent text
and nested body elements: 68 selected, 44 excluded. The pinned bytes are unchanged.

Generic-element recovery adds cases 77 and 83 for an unknown name with a long
attribute and the ordinary obsolete spacer name: 70 selected, 42 excluded.

Head/document recovery adds cases 11–19, 27, 84–86, 89, 90, 92, 93, 99 and 101
for early ends, head metadata and image recovery: 89 selected, 23 excluded. The
fixture bytes and historical diagnostic exclusions remain unchanged.

Wrapper-attribute recovery adds case 88 for repeated body starts and body metadata:
90 selected, 22 excluded. No pinned fixture bytes or tree expectations change.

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
MIT licence. The foreign-content adapter selects 66 complete document trees,
covering SVG/MathML adjustment, integration, foreign recovery and namespace-sensitive
table behaviour. Cases 21 and 22 of `tests10.dat` require frameset parsing and
are explicitly checked as unsupported, not counted as passing trees. Historical
diagnostic lists are not asserted; focused cases assert current diagnostics.
The serializer sorts attributes for these upstream comparisons only; local
snapshots and production nodes retain source order. A deliberately wrong expected
tree must fail in both execution modes. The launcher verifies all three hashes.

`template.dat` is unmodified from html5lib-tests revision
`9329e64694e7835d0dcff9811e22856ef6ad16f9`, under the retained MIT licence.
[Upstream source](https://github.com/html5lib/html5lib-tests/blob/9329e64694e7835d0dcff9811e22856ef6ad16f9/tree-construction/template.dat).
SHA-256: `74bc8308e673589d81b63eb71411a6f8ecea6fd6af649b5802c22615b7102a03`.
The adapter selects 110 complete document trees. Case 40 requires frameset
parsing and is checked as unsupported; case 109 requires the unfinished fragment
API and is excluded. Neither counts as a passing tree. The `content` tree label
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

The foreign corpus now includes its two formerly excluded frameset cases (68
trees total). The template corpus includes its former frameset exclusion (111
trees), retaining only the fragment exclusion. Earlier counts above describe
the original delivery slices.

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
