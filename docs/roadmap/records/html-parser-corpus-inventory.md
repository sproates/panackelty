# Pinned HTML parser corpus inventory

<!-- reconciliation-note:start -->
> **Historical design/evidence, preserved 20 December 2026 from PR #790 at
> `7daba5eef0f976699e53cdc9c4b6c23929de0c11`.** The original checkpoint below is retained, including
> proposed APIs, old measurements and unfinished-work statements. It is not the
> current public contract, a new execution result or an active implementation plan.
> See the [reconciliation and decision map](alpha17-planning-reconciliation.md),
> [accepted first version](html-functional-completion.md#first-version-acceptance),
> [HTML reference](../../reference/html.md), [crawl reference](../../reference/crawl.md)
> and [current conformance evidence](html-supported-conformance.md).
<!-- reconciliation-note:end -->


14 December 2026, RM#191 / GI#789. Mechanical inventory supporting the
[parser profile](html-parser-profile.md) and [representation probe](html-representation-probe.md).
This is a case inventory, not parser execution or conformance evidence.

## Sources and accounting

- Tokenizer: [html5lib-tests c5495c53](https://github.com/html5lib/html5lib-tests/tree/c5495c539ca8a79c3c5107f5f14010bcff9a35d5/tokenizer), all 14 regular files ending in `.test`.
- Trees: [WPT 914ed2a2](https://github.com/web-platform-tests/wpt/tree/914ed2a2d461c65f1639db5cee112107ba6fffb3/html/syntax/parsing/resources), all 62 regular files ending in `.dat`.

The tokenizer files contain **6,824 cases / 7,050 initial-state executions**.
Of the cases, 6,816 are candidates, four require a Unicode/Str-boundary decision,
and four target excluded XML-infoset coercion. Ten cases use the fixture format's
double escaping; decode that layer before checking whether input is representable.

The tree files contain **1,973 cases**, including **206 fragment cases**.
There are 1,853 candidates for disabled-scripting execution, 14 cases explicitly
requiring scripting enabled, and 106 requiring inspection of pending-spec or
unsafe-input fixtures. Unflagged cases normally run in both scripting modes in
the upstream harness; this profile selects their disabled mode. These totals
count fixture cases once, not both upstream modes.

Candidate means inventoried and eligible for further profile checking, not passed
or fully reconciled with the pinned standard. All 110 review cases remain visible
acceptance work. The 14 script-on and four XML-infoset cases are excluded by the
current profile; the case identities below make those exclusions auditable.
No other upstream directories are claimed as part of this inventory.

Explicit pending-spec disposition: `tokenizer/pendingSpecChanges.test#1` is
**applicable, not executed**. Its input `<!---- >` reaches the comment-end state;
the space causes the two pending hyphens to be appended and is reconsumed as
comment data. The following `>` remains data, and EOF produces `eof-in-comment`
at line 1, column 9. The resulting comment data is `-- >`, matching the
[pinned fixture](https://github.com/html5lib/html5lib-tests/blob/c5495c539ca8a79c3c5107f5f14010bcff9a35d5/tokenizer/pendingSpecChanges.test)
and the comment states in the
[pinned standard](https://github.com/whatwg/html/blob/f63f8faa86838bae5fc2cc168a12023c89733354/source).
The filename alone does not make its expectation pending against this revision.
This resolves the review clarification without adding a review case or changing
the mechanical totals. The four Unicode and 106 tree classifications remain open.

## Method and integrity

Enumerate regular files in the pinned directories; sort by source/path. For JSON,
count `tests` (or `xmlViolationTests`) and sum the length of `initialStates`,
defaulting to one. For tree fixtures, enumerate lines exactly equal to `#data`
and verify each case has exactly one `#errors` and `#document` section.
The case ID is its filename plus its one-based position; description text is
not a stable identifier. Fragment and script flags come from the case's sections.
Before implementing a harness, use the upstream README's full parsing rules,
including descriptions, new-errors and unmodified input line endings.

All 76 files were retrieved as base64 Git blobs and matched their pinned Git blob
hashes. SHA-256 below covers the exact original bytes. An initial text-mode fetch
failed the byte/hash check; those bytes were discarded and
are not the basis for this inventory. All final files round-trip as UTF-8.
This does not imply every decoded JSON test string is a valid Panackelty Str.

Four tokenizer inputs contain lone UTF-16 surrogates after fixture decoding.
They need an explicit tokenizer-internal test path or a documented Str-boundary
disposition; replacing them silently with U+FFFD would test different input.
The 106 tree review cases were selected conservatively by the filenames below.
Their status is pending inspection, not permission to skip them. Scripted files
with explicit script-on flags are already classified under the profile exclusion.

No third-party fixture contents are vendored by this change. Preserve licence
notices when bringing corpus data into the implementation harness. The two
corpora and the pinned standard may disagree; record and resolve those cases
without quietly rewriting expected trees.

## Case exceptions

All cases not listed here are candidates. Each row lists one-based case positions
within the named file; the file totals below bound the complete identity set.

| Source/file | Disposition | Case positions |
| --- | --- | --- |
| tokenizer/unicodeCharsProblematic.test | review-Str-boundary | 1–4 |
| tokenizer/xmlViolation.test | excluded-xml-infoset | 1–4 |
| tree/domjs-unsafe.dat | review | 1–49 |
| tree/pending-spec-changes-plain-text-unsafe.dat | review | 1 |
| tree/pending-spec-changes.dat | review | 1–3 |
| tree/plain-text-unsafe.dat | review | 1–53 |
| tree/scripted_adoption01.dat | excluded-script-on | 1 |
| tree/scripted_ark.dat | excluded-script-on | 1 |
| tree/scripted_foster01.dat | excluded-script-on | 1–2 |
| tree/scripted_webkit01.dat | excluded-script-on | 1–2 |
| tree/tests16.dat | excluded-script-on | 84, 86, 88, 181, 183, 185 |
| tree/tests5.dat | excluded-script-on | 16 |
| tree/webkit02.dat | excluded-script-on | 2 |

## File manifest

Runs expands tokenizer initial states and counts one disabled-mode candidate per tree case before exclusions.

| Source/file | Cases | Runs | Fragments | SHA-256 of original bytes |
| --- | ---: | ---: | ---: | --- |
| tokenizer/contentModelFlags.test | 14 | 24 | 0 | `77784a505a528950761cfb3c76617afade28b27c3be2a8c37dce3c3d8988391d` |
| tokenizer/domjs.test | 40 | 56 | 0 | `b8c18aed0ca2e9eb089c3f1b17edf0143f5379622d19b27500649c528723a48e` |
| tokenizer/entities.test | 80 | 80 | 0 | `fe17483810a00247579f5f129ca9c007fbab6755ba839523e29aa9f8875f4085` |
| tokenizer/escapeFlag.test | 5 | 9 | 0 | `edbd2e070a14fc67f6bbc104e50207f0fe206a21891c260deea3d227b32c93c9` |
| tokenizer/namedEntities.test | 4210 | 4210 | 0 | `a7f0e59ff7653820330548776cb3031c18e45f5fd1481a9813d9c7acee89bd6e` |
| tokenizer/numericEntities.test | 336 | 336 | 0 | `679296c976252322ece27e2b113a5358a0aa3b0b8ecd2d6d9b365f9d1b0f9632` |
| tokenizer/pendingSpecChanges.test | 1 | 1 | 0 | `6b56d81ca09afa47d8cb0f33e3fb7169010c3a64493e608ebec921ac098ff8e9` |
| tokenizer/test1.test | 69 | 69 | 0 | `524fcfa4d561a14f0c4e72e0573549abe6341fd4dfb8e16bc2dcf59a608a7219` |
| tokenizer/test2.test | 46 | 46 | 0 | `f0e2bf7d21de13a8e930d350d0a5ad364e2546ce9ca8e938ab8cb63a5bbe417d` |
| tokenizer/test3.test | 1606 | 1802 | 0 | `8353ddf5dcdf41586af14863904ff6c11082e63ff5c6d71e890deb6fdf795605` |
| tokenizer/test4.test | 85 | 85 | 0 | `c4967118aecbf8eb2ca34d5c5306f536614acca03e58610f75fbd9efa89fbb42` |
| tokenizer/unicodeChars.test | 323 | 323 | 0 | `22b7263a840da38179b13693bbfe72f0507dcd41951622456a0d3f5300ba42bd` |
| tokenizer/unicodeCharsProblematic.test | 5 | 5 | 0 | `3c166d5cfa24ee60fd7310ff0f5057e4ae0c649842ec446b5949215759e19a68` |
| tokenizer/xmlViolation.test | 4 | 4 | 0 | `193a2f52d81adb4df4e056e3489f3bae79b3fc65253ccf31423a0e2f9c128d5c` |
| tree/adoption01.dat | 18 | 18 | 1 | `b2aba05bd1d832f73a0c6103b3c8b151b283bab7c56887274d81f3a062c4963e` |
| tree/adoption02.dat | 4 | 4 | 0 | `e091e6976f861ae616fe56c527a78e7247ee7562bcafec996d4e4bda657bd9b7` |
| tree/blocks.dat | 48 | 48 | 0 | `e3b7da1b57a4ec6991443dfc7ab3270f41d0f5959092a49be3e0edca0dae2104` |
| tree/comments01.dat | 16 | 16 | 0 | `c2f3a5ab4baf24f360ee14272aad18c33deffb9a56c2d5964777b1b6e0b8e3c1` |
| tree/doctype01.dat | 37 | 37 | 0 | `f3a286c09d729eeed9aa63e0aec13ab12336af04590c169543e6d1e1ef4723b2` |
| tree/domjs-unsafe.dat | 49 | 49 | 0 | `eef4fb719e027ffaadfb854787d172893850fc561c29efe72d90c5bfa3c8b7ac` |
| tree/entities01.dat | 75 | 75 | 0 | `b73605caac5aed5656184ab8db3f08edff5457ac3186cb04afa28384bca955e3` |
| tree/entities02.dat | 26 | 26 | 0 | `f4e0cd461204b0184709be040c00811b776fbde1a6d002bb1c75d02056d9e54a` |
| tree/foreign-fragment.dat | 66 | 66 | 66 | `73e1785753c66420c067e5b29f89b17e7ebe1079687a512040ef19c6d42ac2c2` |
| tree/html5test-com.dat | 30 | 30 | 0 | `bc8b465fe4a3ef199142d7f7e8bc6bf7ba10327d3dd795d7abef993bcfb352d0` |
| tree/inbody01.dat | 4 | 4 | 0 | `cb722f2853ec9613b71ea68e8bb26f474cc450b64612930591ab2656406222fe` |
| tree/isindex.dat | 4 | 4 | 0 | `d152de773e276a07a1cfc91e93f01f3ce52c447c110192f2828dab51be2721b6` |
| tree/main-element.dat | 3 | 3 | 0 | `d56e382994e1a5228ddb2ea49a5ff51ab68487f9a8f79ad34bcad05d40dc1e8f` |
| tree/math.dat | 8 | 8 | 8 | `3c2ecc07272c175676ecfafa0cf6e18e74c3293075703702a4b7929fcb0d07bd` |
| tree/menuitem-element.dat | 20 | 20 | 0 | `08e5e25f38bbc181c840ce5c5203b2566dc03129aeaf105ca2311645d40aae4d` |
| tree/namespace-sensitivity.dat | 1 | 1 | 0 | `318fbc9926eddf5863524f1503c711ddaea93b55bcbd1eaab71b7e354ddfeb09` |
| tree/noscript01.dat | 18 | 18 | 0 | `e82449304a6371c14ed490384b6d814b7b1eeb1022dbc5caa2045fc8400655d7` |
| tree/pending-spec-changes-plain-text-unsafe.dat | 1 | 1 | 0 | `f45151f8dc7a4fe1a4b36710cf33606ff43cc98a42f1d2f085a77680683b0c99` |
| tree/pending-spec-changes.dat | 3 | 3 | 0 | `a6b7c4ecccabe70de2f24184245e4a73a8d12ed44ee658c3d5d25cce04c9d27f` |
| tree/plain-text-unsafe.dat | 53 | 53 | 11 | `016ec8acc054e4e8d7f5c156687b0ed563f271b3ac928dad9a9f1566f6c5f8f5` |
| tree/processing-instructions.dat | 124 | 124 | 0 | `3d4c6e67b59fda8fa0eb798106a42d244c69a84d7e3a385f9845bfc40071b4f1` |
| tree/quirks01.dat | 4 | 4 | 0 | `b6717cc15d4ed573ccf6755bc9d52073e675b4d09f23bde07961e27592b9717c` |
| tree/ruby.dat | 21 | 21 | 0 | `5ae76ac4570d40e6648066798dd3ff729231bec98d3e010fdd67e0257f23a742` |
| tree/scriptdata01.dat | 26 | 26 | 0 | `e32ea3adc3d68c90e62ea50b3a41bf80369d1491958532bf00787b3509667322` |
| tree/scripted_adoption01.dat | 1 | 1 | 0 | `1203be63238a6effc9cc47e3c9b1fa9a0c7e0126a2f78916514afed2d46f42d8` |
| tree/scripted_ark.dat | 1 | 1 | 0 | `93365261fd9ea7dd9242613b57c23dba94e66bfd837a5d928f725bed81012dd0` |
| tree/scripted_foster01.dat | 2 | 2 | 0 | `4bc2c004bfd5efe3ca1b49f3b03de0b31d69347440c97ee1ed83b34ee16ad158` |
| tree/scripted_webkit01.dat | 2 | 2 | 0 | `9d84f68ffd6e8b7b3924c9211280a70a888576b49074654cc9708236834afc58` |
| tree/search-element.dat | 8 | 8 | 0 | `625ba3dcc1b8cf8688c0ee4ebd22308554a134b916f692bf64cbb54b8b705cae` |
| tree/svg.dat | 8 | 8 | 8 | `4c819b8dbdfbd98cfbce9a535a304b0a16597eb29ccc04077131a62810f309cd` |
| tree/tables01.dat | 19 | 19 | 0 | `bfd4a53246e3acc527c8bb214cc743082e19260e72365001aad3f1d8f4bd08dc` |
| tree/template.dat | 127 | 127 | 4 | `72667fae7be5d2020b679409e45fed7b6923a3e9394da11a02c5bd9650323264` |
| tree/tests_innerHTML_1.dat | 81 | 81 | 81 | `acb9f835119e302d33204f437d54637a84ae26608ccb7bc961c6f7f44202a44c` |
| tree/tests1.dat | 112 | 112 | 0 | `aada6e3d12d624051bc978694475bd6a12bcedd7758781ba62425314684d23f3` |
| tree/tests10.dat | 54 | 54 | 0 | `2d2624a819c323661e396d864ac23440053127b5ea7adb44a5904f5ceee5fa64` |
| tree/tests11.dat | 13 | 13 | 0 | `276190e2a7b97e8fcf3bd863a4b4b5346b555a8336c00143cb1d0e8956b94a07` |
| tree/tests12.dat | 2 | 2 | 0 | `e6c506cea74979a0d6ca47f6b175c7b6177d6e57db708920a89694e31dfd8a42` |
| tree/tests14.dat | 7 | 7 | 0 | `d151b2426f38de40a5d4ae726e2a56dbc7742a9b1c95299d60c1e2e0fdad1f98` |
| tree/tests15.dat | 14 | 14 | 0 | `ef784ece74cbd760da3a6947aaf4478810246b73c753f25a04be4d11dd806b2d` |
| tree/tests16.dat | 197 | 197 | 0 | `3350be682713afc1f6dad37059f2551709497a3643c38c26e1fe36fd07d23745` |
| tree/tests17.dat | 13 | 13 | 0 | `0567680775f58a5b2ad24e234f41d53f68fb2fc3ef7809bebaec0920e2f13c89` |
| tree/tests18.dat | 36 | 36 | 0 | `5d0019ae43bb4e0b0da9f2e1d57ac0618a607bd8a1324b163ec7a23a1dc120f3` |
| tree/tests19.dat | 107 | 107 | 0 | `cb2f0875d14da9d96f939b7d549953f8f26e70ea14861935d07d828ab04e0e1d` |
| tree/tests2.dat | 63 | 63 | 0 | `9cf76b5f4890065c04fc82ae828379a55b85cbe76f584fb1ef23dcef0a77b86b` |
| tree/tests20.dat | 64 | 64 | 0 | `07f7661690c4cd7cc0bbb0f1b9c1e1d65135e07c4dde8bbf106692f687e7d33d` |
| tree/tests21.dat | 23 | 23 | 0 | `b1a67420c79a5131002fefc987084ffb6b6094a3a74b272c6f545a47df06452c` |
| tree/tests22.dat | 5 | 5 | 0 | `78488328181d0f82f34b1a5e9e456ff7c713b3ff86dab6ace1530f6f07d5370d` |
| tree/tests23.dat | 5 | 5 | 0 | `2e4752ff4ef898e4a0cf9a450e481440095163d45075a662846a062552afe148` |
| tree/tests24.dat | 8 | 8 | 0 | `fdd5c21f60f42235ded224a03e7182d289088328f460525adaf3c14e772a24ac` |
| tree/tests25.dat | 26 | 26 | 0 | `f2e08fda6d15a08faf9ff0001ec38560d942069cee6b4e264aeedbbacde7da8d` |
| tree/tests26.dat | 20 | 20 | 0 | `d55d24dfca2444fba759d59346cbab21f7e70340dbb14e2c7af8da3d44abd4ab` |
| tree/tests3.dat | 24 | 24 | 0 | `c4b4d8e0ea3d978c49d1e6a985d427164858b71ec980153c4526ed0c398f43b9` |
| tree/tests4.dat | 9 | 9 | 9 | `792f9bb43b2b233a43b126d456550d17beb533ce0af4a4d24e34f09a68fd44e5` |
| tree/tests5.dat | 17 | 17 | 0 | `bf80b927082290541781844906abdcb72f091488f7a11e8b7d9ac00076dd4fce` |
| tree/tests6.dat | 52 | 52 | 13 | `be16c74d2a9862283262968439c95b9bfce6182ea61055a3c886c28d14f3e01a` |
| tree/tests7.dat | 34 | 34 | 1 | `aeb9569589c809b1a563c0b163173e8cf980a6a4028cb7c210f19c181b56999a` |
| tree/tests8.dat | 10 | 10 | 0 | `f3c8b1baece162e7e8c394540cdf9057266bb738bb0ad539a9d9b2f9d365f162` |
| tree/tests9.dat | 27 | 27 | 0 | `857820f088506a6d20ea6acefbf19c0a6c4de87a39b24988878066397516b36f` |
| tree/tricky01.dat | 9 | 9 | 0 | `3fb6d24c5e371860d096ef07f5fff38be3ceaa85f1239bee35cce548b596198a` |
| tree/void-in-phrasing.dat | 13 | 13 | 0 | `c8855173aca8ecbd218abc26db34a631393ce0285fffebffdaf69b8bdd6224e9` |
| tree/webkit01.dat | 52 | 52 | 0 | `063ca232535a792fa238ae769eeb0ddcc9bd2ee961d3da327ca134612d35d93c` |
| tree/webkit02.dat | 49 | 49 | 4 | `03b215350d352faf110df2cc6eac23a44a7f70945b4ea962f0b17bed103459f7` |
