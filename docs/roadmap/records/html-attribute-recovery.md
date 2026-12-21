# HTML tag and attribute recovery

RM#191 / GI#789, 15 December 2026. Following review of the current code and plan,
the next parser slice completes ordinary tag/attribute tokenisation for supported
elements. The pure HTML/crawl separation and offline-toolkit sequence remain
unchanged. GI#833's isolated-inspection coverage gap remains separate because
focused HTML collection works independently; it does not justify delaying useful
parser behaviour or weakening the global coverage gate.

## Scope and behaviour

Use the tag-name, before/after attribute-name, before/quoted/unquoted/after value
and self-closing states in the pinned WHATWG source
[`f63f8faa`](https://github.com/whatwg/html/blob/f63f8faa86838bae5fc2cc168a12023c89733354/source).
ASCII names are folded to lowercase; punctuation and non-ASCII scalars are
retained according to their state. NUL becomes U+FFFD with a diagnostic. Missing
values become empty values; unexpected unquoted characters remain in the value;
missing whitespace and unexpected solidus characters diagnose and reconsume.

Duplicate names preserve the first attribute in original order. Subsequent names
and values are still scanned and charged, including their diagnostic events.
End-tag attributes and trailing self-closing flags diagnose at emission and are
ignored by the supported tree-closing rules. Recognising a self-closing start-tag
flag does not add non-void tree recovery: that construction stays explicitly
unsupported. Processing instructions, doctype mode rules, general tree repair,
tables/templates/foreign content and fragments remain outside this slice.

Strict mode returns the first diagnostic in tokenizer execution order. Permissive
mode retains details up to its cap while counting every error. Coordinates refer
to original UTF-8 input with scalar columns and CRLF normalisation. Unsupported
input-stream controls are rejected before state-specific recovery errors.

The per-tag attribute limit counts encountered attributes, including duplicates
that are subsequently discarded. The document-wide attribute count still covers
retained attributes. The temporary tag budget includes retained names/values plus
the current attribute being scanned, including discarded duplicates; each builder
receives the remaining byte allowance. Final document allocation separately checks
retained bytes. Work charges cover scanning, name comparisons, text assembly,
whitespace and diagnostic handling. These logical limits do not claim an exact
whole-process allocation or memory bound.

## Acceptance evidence

Twenty focused groups cover complete ordered attributes/trees, error ordering,
Unicode positions, fourteen unfinished-tag EOF forms, void flags, end-tag recovery
and duplicate temporary/work/count limits. The updated existing document assertion
requires first-value preservation instead of the former unsupported result.
The [pinned upstream matrix](../../../tests/fixtures/html_attributes/README.md)
checks 266 accepted cases, 24 explicit unsupported cases and 1,316 exclusions in
source and saved v10, with deliberately corrupted expected data. A saved-page
example must keep the intended link target when a duplicate href appears.

All eight retained HTML launchers pass: document, tokenizer, references, text,
script, opening, tree and attributes. These include source/verified-bytecode
examples and error paths, generator consistency and wrong-oracle controls.
The twenty new groups include a mixed ASCII/Unicode/NUL name and an exact ASCII
temporary-name limit, added following review. Fresh native coverage passes all 220 assertions. The five production modules
measure 61/62 functions, 1,110/1,184 branch outcomes and 3,185/3,204 lines:
17 lines are uncovered and two unavailable. The unavailable function is the
un-emitted compiler-generated `$default$text_part$8` wrapper. This is not a
claim of complete function coverage. [Measurement identities and per-file
metrics](html-attribute-coverage.json) bind the source, compiler, VM and session
artifacts; full session evidence is retained locally. All 90 coverage-integrity
tests and documentation checks pass. Hosted checks remain required
on the exact integration head. No whole-project local validation is claimed.

## Remaining programme scope

Public document handles still depend on the representation/encapsulation decision.
The next work remains progressive tree construction followed by navigation/query
functionality and offline-toolkit acceptance. Crawler authoring and transport gates
are separate. No general HTML conformance, comparative superiority or public API
acceptance is claimed by this internal slice. No website change is needed because
this development API is not published; release allocation remains unagreed.

## Performance and review

The saved-v10 profile compares baseline `56b76784bca3be0dd5776d195b89a1910c1d548d`
with this implementation on the same Mac and runtime. Two ABBA-ordered executions
provide six samples per case (name sizes exclude the fixed `data-` prefix); source construction and complete result verification
are outside the parse timer. [Raw samples](html-attribute-profile.csv) retain work
counts and wall time. Medians are milliseconds:

| Input | Count | Previous | Current |
| --- | ---: | ---: | ---: |
| Name suffix bytes | 32 | 0.483 | 0.383 |
| Name suffix bytes | 128 | 0.661 | 0.415 |
| Name suffix bytes | 512 | 1.111 | 0.560 |
| Value bytes | 32 | 0.713 | 0.649 |
| Value bytes | 128 | 1.931 | 1.698 |
| Value bytes | 512 | 6.644 | 6.007 |
| Unique attributes | 32 | 1.738 | 2.131 |
| Unique attributes | 128 | 10.114 | 10.952 |
| Unique attributes | 512 | 116.728 | 101.279 |
| Duplicate attributes | 32 | unsupported | 2.432 |
| Duplicate attributes | 128 | unsupported | 6.727 |
| Duplicate attributes | 512 | unsupported | 24.687 |

The first implementation regressed long-name assembly; copying unchanged runs
and a bounded ASCII path removed that regression. Attribute byte lengths are
computed once per incoming name. The 32-attribute case still costs 0.393 ms more
(22.6%), and 128 attributes cost 0.839 ms more (8.3%). The 512-attribute case
improves 13.2%. These are focused observations, not general performance guarantees;
the cause of the remaining small-list overhead has not been isolated by profiling.

The proposed integration disposition is to accept that measured overhead for this
bounded recovery slice. The parser implementation owner retains the quadratic
unique-name comparison as an open performance item: measure realistic attribute
distributions and evaluate indexed lookup before offline-toolkit comparative
acceptance. Neither this slice nor the measurements settle programme performance.

Independent review approved the code, plan, mixed Unicode/NUL regression, ASCII
temporary-limit boundary and this performance disposition. Review corrections
removed stale duplicate-rejection documentation. Final local checks passed; exact-head hosted checks remain integration gates.
GI#833 stays separate.

Programme estimates remain provisional at weights 10/25/20/25/10/10 and completion
70/35/10/0/10/10% for design, parsing, queries, crawling, applications/docs and
comparative acceptance. The current 19.75-point estimate is unchanged by this intermediate slice. These are scope estimates, not test-count progress.
