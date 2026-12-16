# HTML template contents

RM#191 / GI#789, 16 December 2026. HTML templates now retain separately owned
content fragments, including nested templates and table contexts. Ordinary page
extraction excludes their titles, links and descendant text. This removes another
restriction on parsing real pages without instantiating their templates. Delivery
takes effect on validated integration into `next`.

`Kind.TemplateContent` is a no-namespace arena node immediately following its
HTML template owner. Its parent edge records ownership, not ordinary DOM child
membership. Fragments consume node/depth budgets and participate in ordered
topology repair. HTML template elements remain on the open stack; insertion,
formatting reconstruction and adoption redirect into their content fragment.

Template frames retain independent initial/body/table/column/section/row modes,
the enclosing document phase and table count. Closing and EOF recovery restore
the enclosing context. Scope and formatting markers isolate content; forms do not
change the outside form pointer. Wrapper starts inside templates cannot merge
attributes into the outer document. Foreign elements merely named template retain
their SVG/MathML namespace and have no HTML content fragment.

Scripts and processing instructions remain inert. `shadowrootmode` is retained
without creating a shadow root. The newer `template for` DOM patching feature is
explicitly unsupported. Fragment parsing and frameset documents remain separate
unfinished capabilities. The implementation follows the
[current HTML parsing rules](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-intemplate).

## Review and validation

Independent review found a strict diagnostic-order defect: a late template with
the unsupported `for` attribute returned Unsupported before the AfterHead syntax
error. The phase diagnostic now takes precedence. Review also prompted exact
output/attribute-limit tests and extraction checks combining templates with
foster/adoption reordering. The follow-up review found no remaining concrete
issue.

Thirteen focused native groups exercise contents, ownership, extraction, nested
forms, wrapper isolation, formatting/adoption, column whitespace, inertness,
namespaces, EOF diagnostics and resource limits. The complete native HTML
collection registers 465 assertions. The pinned template corpus selects 110
complete trees; one frameset case is checked as unsupported and one fragment case
is excluded. The processing-instruction corpus now includes all 124 trees,
removing its former template exclusions. Historical upstream diagnostics are not
used as a current oracle. Each corpus rejects a deliberately wrong expected tree.

The complete saved-page `templates.html` example contains nested templates, a
template inside a visible link and template rows inside a table. Its expected
output contains only the visible title and links, with no hidden descendant text.

Integration requires all retained HTML source and verified saved-v10 suites,
complete example/error outputs, profile parity, native coverage and its integrity
checks, layout/docs checks and the exact-head hosted Check. No local whole-project
validation or complete HTML conformance is claimed. [PR #864](https://github.com/sproates/panackelty/pull/864) records the remaining
results; delivery is conditional on those gates and merge.

All 465 native assertions pass. The [coverage collection](html-template-coverage.json)
records 153/156 functions (three unavailable), 3,431/3,743 branches and
4,966/5,020 lines (34 unobserved, 20 unavailable), with source/compiler/VM hashes.
The 13-group template suite and all 110 selected template trees pass source and
verified saved-v10 execution, including wrong-oracle controls. Coverage-integrity,
layout and documentation checks pass.

## Programme position

The [milestone register](html-crawl-milestones.md) reports concrete capabilities.
Fragments, framesets, remaining character recovery and broader conformance are
still unfinished, as are public queries, crawling, complete applications and
comparative acceptance. This is internal component work. It changes no compiler,
VM, bytecode, published API, stable installation, release allocation or website
claim. No website change is needed before public packaging/release.

## Performance disposition

The [fixed controls](html-template-controls.csv) retain 252 samples across 21
page/table/foster workloads against baseline
`84f3a53ccdc9c3a0e7caf487a51b25a3e9979f64`, using the same compiler and VM.
Owned validation processes were paused during measurement and resumed afterwards.
Cohort order is baseline/candidate/candidate/baseline, with six samples per variant.
All work and node counts match.

At size 512, page medians change by +4.08% (div), +8.94% (article), +7.78%
(recovered endings) and +1.19% (inline formatting). Explicit tables change
241.994 to 265.281 ms (+9.62%); omitted tables change 187.430 to 203.715 ms
(+8.69%). Fostered tables change 460.680 to 471.784 ms (+2.41%). The largest
smaller relative increase is omitted128 at +11.48%, or 5.416 ms. These are
measured costs of this functional addition, not performance gains.

The disposition, accepted by independent review, is to retain these observed
costs and continue functional completion, with comparative acceptance still open.
These controls do not establish a tight latency bound: div512 candidate samples
range from 157.179 to 246.255 ms, versus 150.626–156.214 ms baseline. Its median
increase is 4.08%, while its mean increase is 16.76%. The spread remains in the CSV. The existing large-foster
work-budget breach is unchanged: 27,811,095 against the example allowance of
16,777,216. No resource limit is raised. The maintainer owns the later comparative
acceptance review, including these retained controls.

The next performance acceptance action is comparison on complete practical
parser/scraper applications, including the established Beautiful Soup/Scrapy
comparison. The maintainer will revisit these costs if that acceptance shows
practical usability deterioration or later slices materially increase them.
