# Supported HTML conformance and evidence

RM#191 / GI#789, 18 December 2026. This register consolidates the supported
parser profile, pinned selections and exclusions. It does not claim complete
HTML5/WPT conformance or acceptance against Beautiful Soup/Scrapy.

## Supported profile

The development package parses documents and context-aware fragments with bounded
permissive recovery or strict diagnostic failure. It supports implied document
structure, formatting/adoption, tables and fostering, forms, selects, ruby,
framesets, SVG/MathML integration, inert templates and processing instructions.
The public facade provides immutable opaque handles, navigation, explicit template
views and bounded extraction. It neither executes scripts nor fetches resources.
Scripting configuration changes parsing rules; it does not enable execution.

Template DOM patching (`<template for=...>`) returns `Unsupported`. Browser DOM
mutation and shadow-root instantiation are outside this profile. Other explicit
`Unsupported` paths include defensive invariant checks and recovery fallbacks;
a successful parse is not a certificate of arbitrary browser equivalence.
Resource exhaustion returns an error rather than a partial successful document.

Selectors have their own deliberately limited grammar: tags, universal selectors,
IDs/classes, attribute presence and quoted equality, child/descendant combinators
and groups, with supported Unicode/escaped identifiers. Unsupported syntax is an
error. These are query guarantees, not HTML tokenizer conformance. See the
[public API](../../reference/html.md) for options, ownership and error contracts.

## Pinned tree inventory

Case identity is the fixture filename plus its one-based `#data` position.
The table accounts for every case in all 16 locally pinned tree files. Hashes,
upstream revisions and licences are retained in the
[fixture register](../../../tests/fixtures/html_tree/README.md) and verified by
the owning shell launchers. This is a local inventory, not all upstream files.

Adapter names below abbreviate `tests/html_NAME_corpus.panack`. Frameset means
complete-document inputs containing the exact substring `<frameset`; additional
selects its complement in the five specified document-only files. That predicate
and each selected count are asserted. All other selections are complete-file,
explicit case IDs or document/fragment partitions as shown.

| Fixture | Cases | Primary ownership | Scripting executions per case |
| --- | ---: | --- | --- |
| tests1 | 112 | tree: all except 40, 44, 47 | off |
| tests2 | 63 | extended: all documents | off and on |
| tests6 | 52 | extended: 39 documents, 13 context fragments | off and on |
| tests9 | 27 | frameset: 2; additional: other 25 | frameset off; additional off and on |
| tests10 | 54 | foreign: all documents | off |
| tests11 | 13 | foreign: all documents | off |
| tests15 | 14 | frameset: 1; additional: other 13 | frameset off; additional off and on |
| tests18 | 36 | frameset: 7; additional: other 29 | frameset off; additional off and on except explicit script-off case |
| tests19 | 103 | frameset: 45; additional: other 58 | frameset off; additional off and on |
| webkit01 | 52 | frameset: 3; additional: other 49 | frameset off; additional off and on |
| template | 112 | template: 111 documents; fragment: case 109 | off |
| namespace-sensitivity | 1 | foreign: document | off |
| noscript01 | 18 | noscript: all documents | explicitly off |
| processing-instructions | 124 | instruction: all documents | off |
| tests_innerHTML_1 | 81 | fragment: all context fragments | off |
| foreign-fragment | 66 | fragment: all context fragments | off |

There are **928 unique pinned cases, 925 selected and three versioned exclusions**.
The three historical tests1 expectations treat processing instructions as comments;
the adopted newer rules are checked by all 124 processing-instruction trees. The
historical fixtures remain unchanged. These exclusions are not missing recovery.

The frameset adapter additionally overlaps tests1 (2), tests2 (4), tests6 (13),
tests10 (2) and template (3). Its 82 cases therefore must not be added to the
other adapter totals. Scripting modes and source/saved runs are executions of a
case, not additional independent cases.

The audit found 174 cases outside existing selections. All passed without parser
changes. `html_additional_corpus.panack` now maintains them with 347 comparisons:
both scripting settings except the explicitly script-off case in tests18.
It preserves input line breaks and compares complete trees, including doctype
identifiers, namespaces, text and ordering. Attribute sorting is confined to the
upstream oracle serializer; production preserves source order.

## Tokenizer and component evidence

Tree comparisons do not assert historical upstream diagnostic lists. Current
error codes, counts, original byte/scalar positions, strict precedence and resource
limits are covered by focused component tests. They must not be inferred from a
matching final tree.

| Corpus | Selection and boundary |
| --- | --- |
| comments | 198 derived cases from 14 inventoried upstream files; 183 have asserted error lists. This is a scanner selection, not a whole-tokenizer pass count. |
| WHATWG entities | All 2,231 entries in text and attribute contexts, 4,462 assertions; this proves table coverage, not every tokenizer state. |
| contentModelFlags | 14 accepted initial-state executions of 24 across 14 inputs; 10 RCDATA/xmp combinations are inapplicable to the document profile. |
| domjs | 22 Script-data cases of 40; five script/xmp combinations are inapplicable and 13 do not request Script data. |
| test1 | Four selected tag-open cases of 69; 65 outside this adapter. |
| test3 | 290 attribute cases and 824 doctype cases of 1,606; the two selections are disjoint, leaving 492 outside these adapters. |

Comment extracts can overlap the upstream files used by other adapters. The last
three rows' exclusions describe those adapters, not a claim that every excluded
input is unsupported or absent from every focused test. No unique whole-tokenizer
total is asserted. The fixture READMEs retain selection rules and source hashes.
The old foundation's 110 pending classifications were a historical design gate,
not a current parser-failure count.

Focused document, input, template, foreign, fragment, handle and query tests cover
contracts that these corpora do not: resource boundaries, strictness, immutable
ownership, inert traversal, selector syntax and positioned errors. The complete
product and nested-section applications check exact records and failure output.
Four pinned real-site responses are useful application evidence, not a general
web compatibility sample.

## Reproduce and maintain

Run `sh tests/html_additional.sh` for this audit's newly selected cases. It checks
all five fixture hashes, exact selected/comparison counts, source and verified
saved-v10 output, and rejection of a deliberately changed expected tree in both
execution modes. `tests/html_tree.sh` owns this launcher in the existing HTML
cycle. The other file owners are `html_foreign.sh`, `html_templates.sh`,
`html_fragments.sh`, `html_framesets.sh`, `html_noscript.sh` and
`html_instructions.sh`; their fixtures and assertions are unchanged by this audit.

Use the focused owner for changed behaviour. A full HTML cycle is available via
`tests/html_check.mk` when its additional coverage is useful; this audit does not
require unrelated compiler/runtime suites or rerunning unchanged parser evidence.

The supported-conformance completion milestone is this explicit scope, complete
local tree accounting and maintained checks for the newly selected cases. Wider
upstream tokenizer/tree coverage remains outside this bounded milestone. Sustained
crawl/lifetime acceptance and comparative correctness/usability are the next
functional gates. Dedicated performance work remains paused and unaccepted.

## Validation and review

The focused launcher passed all 347 comparisons in source and verified saved v10,
with identical output and exactly one mismatch for each deliberately wrong oracle.
All five hashes passed. Informational documentation/local-link checks, shell
syntax checks and 15 coverage manifest/policy integrity tests passed.

Independent review confirmed the unique-case accounting, scripting counts,
fixture hashes, selection guards, negative controls and test registration. Its
remaining wording correction about implemented input-stream diagnostics is
addressed. No blocking finding remains. Parser/compiler/runtime sources are
unchanged, so existing component evidence is retained; no performance comparison
or whole-project run was needed. Delivery takes effect on validated integration.
