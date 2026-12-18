# Auditing the excluded document-tree cases

RM#191 / GI#789, 18 December 2026. Delivery takes effect on validated integration
into `next`. This batch accounts for all 22 exclusions in the pinned `tests1.dat`
corpus. It does not claim conformance beyond this file or completion of the wider
HTML/crawler programme.

## Baseline findings

An exploratory Panackelty adapter ran all 112 cases against `22db6bff` and compared
complete trees without changing the pinned inputs or expectations. Of the 22
previously excluded cases, 17 already matched, three used older processing-
instruction expectations, and two failed with `Unsupported` during stray-end
recovery. The [fixture inventory](../../../tests/fixtures/html_tree/README.md)
classifies each exclusion by case number.

Cases 110 and 111 contain long sequences of closing tags, once in the body and
once after a table-row start. The recognised-start-name partition kept `image`
and `plaintext` out of ordinary end recovery. Their starts are special, but their
stray end tags follow the [in-body generic end-tag rules](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inbody)
(checked 18 December 2026). They now use the existing bounded stack search and
normal unexpected-end diagnostic. No new recovery algorithm or limit is added.
The image start alias, plaintext tokenizer mode and foreign-content handling
remain unchanged.

The maintained adapter now selects 109 cases. Its three remaining exclusions,
40, 44 and 47, have historical comment expectations for `<?`, `<?COMMENT?>` and
`<?COM--MENT?>`. The adopted [processing-instruction states](https://html.spec.whatwg.org/multipage/parsing.html#processing-instruction-open-state)
discard the incomplete token and retain the latter two as inert instruction nodes.
All 124 trees in the separately pinned current instruction corpus remain selected.
We do not rewrite old expected trees or count those three as historical passes.

## Regression evidence and review

The focused end-tag matrix now includes both names in body recovery, before-html,
before-head, in-head and after-head contexts. Existing helpers check complete
trees, diagnostic counts/spans, retention caps 0/1/16 and strict-mode behaviour.
The two complete upstream sweeps cover the table interaction and combinations
with other closing tags. Source/saved corpus runs check the immutable fixture hash
and deliberately wrong expected trees; parse failures now identify their case.

Validation is limited to the affected end-tag groups, document-tree and processing-
instruction corpora in source and verified saved bytecode, plus documentation,
manifest and fixture-inventory checks. No compiler, VM, bootstrap or crawler code
changes, and no blanket parser or whole-project run is required for two names
entering an existing tested recovery path. Ordinary input takes the same recovery
algorithm with two extra name comparisons; no performance improvement is claimed.

Independent review found no blocking defect and confirmed the recovery partition
and historical exclusions. Its request to keep the case classification and
conformance claim explicit is reflected in this record and the fixture inventory. This is a concrete corpus milestone: all 109 applicable historical trees are
selected, with three explained version differences. Wider corpus coverage and
practical/comparative acceptance remain programme work.

## Publication

The unreleased HTML package gains more permissive recovery without changing its
public API. No published alpha.16 claim changes; reference publication remains
part of the existing HTML package/release follow-up. No website or article edit
is needed for this internal conformance correction.
