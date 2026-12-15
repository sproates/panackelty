# Paragraph and list recovery

RM#191 / GI#789, 15 December 2026. This slice resumes parser features after the
bounded early optimisation pass, using `c6a1d3eb` as its baseline.

## Behaviour

Paragraph end tags close through ordinary descendants in paragraph scope. Block
starts do the same before inserting the new element. Intervening ordinary nodes
produce UnexpectedEndTag or UnexpectedStartTag respectively. Closing a directly
open paragraph remains clean. A stray `</p>` diagnoses and inserts an empty
paragraph beneath the current parent, with no attributes, an implied flag and
the end tag's original byte offset.

List-item ends search list-item scope, stopping at ul/ol boundaries. An absent
target diagnoses without changing the stack. New item starts additionally stop
at special elements except address, div and p, so a nested list or section does
not accidentally close an outer item. A matching item generates supported implied
paragraph endings, diagnoses remaining intervening ordinary nodes and closes
through the item. Items outside lists are retained at their current parent.

The rules follow the [HTML in-body tree construction algorithms](https://html.spec.whatwg.org/multipage/parsing.html#parsing-main-inbody).
The admitted-element subset still rejects formatting reconstruction, pre-body
p/li end recovery, general body-end recovery and other unsupported contexts.
Strict mode reports the first diagnostic; permissive retention caps do not hide
total counts. Tokenizer errors precede tree errors. Synthetic nodes use normal
node, depth and retained-output limits; syntax diagnostics precede allocation.

## Early performance work

The first implementation added a scope search and an unnecessary insertion-loop
pass to ordinary block starts. Its paired large-page medians regressed 11.9–14.5%
on div/article fixtures. Before acceptance, it was changed to refresh the parent
and insert directly, skipping paragraph searches when the current admitted
children make an open paragraph impossible. Outside text mode, only span and
formatting elements can remain above an open paragraph. Void elements never enter
the stack and every supported block start closes the paragraph. Independent review
checked this invariant; expanding admitted child types must revisit it.

The final saved-v10 comparison uses six samples per workload in ABBA order on the
same runtime and host. Input construction and complete output verification stay
outside the parse timer. [Raw measurements](html-paragraph-list-profile.csv)
retain both iterations, work totals and new deep-scope workloads.

| Context | Sections | Baseline ms | Revised ms | Change |
| --- | ---: | ---: | ---: | ---: |
| div | 32 | 9.081 | 9.381 | +3.3% |
| article | 32 | 8.657 | 8.875 | +2.5% |
| recovery | 32 | 9.757 | 9.409 | -3.6% |
| div | 128 | 31.740 | 33.983 | +7.1% |
| article | 128 | 32.188 | 35.541 | +10.4% |
| recovery | 128 | 29.128 | 31.743 | +9.0% |
| div | 512 | 132.261 | 139.041 | +5.1% |
| article | 512 | 125.887 | 131.419 | +4.4% |
| recovery | 512 | 107.147 | 112.691 | +5.2% |

The remaining measured cost is explicit, not a claim of zero overhead or general
performance acceptance. The implementation owner proposes accepting it for this
bounded recovery capability, retaining these controls during the next feature
slice and comparative acceptance. The new `--scope` profile checks paragraph/item
closure and missing-item/paragraph searches at depths 8, 32 and 128, including
parentage, text and diagnostic counts. These cases have no successful old-parser
result, so their absolute measurements are not presented as before/after gains.
Deep stack rebuilding remains charged and can grow quadratically; no linear-time
whole-parser claim is made.

### Reproduction and measurement limits

Measured on an arm64 Mac running macOS 26.5, using the checkout's `bin/panack`
and `panack-vm` with unchanged `bootstrap/compiler-v10.bc`. The native coverage
identity record below binds compiler and VM hashes. Set
`PANACKELTY_BOOTSTRAP_ROOT` to the checkout before compiling. Compile
`tests/html_page_profile.panack`, verify the resulting bytecode with
`./panack-vm check FILE.bc`, then run it with `./bin/panack run FILE.bc`.
Run the same bytecode with `--scope` for the new depth controls. Source execution
of that mode supplies a separate correctness check.

For the baseline, copy the six HTML production modules from `c6a1d3eb` into an
ignored comparison directory in this checkout, point a temporary copy of the
profile's document import there, then compile and verify it through the same
toolchain. Ordinary comparisons use baseline/current/current/baseline order,
three samples per invocation. No source compilation is inside the parse timer.
The first cohort overlapped focused validation; the revised cohort preceded the
full focused suites. Desktop background activity and thermal state were not
controlled, so these local medians describe observed costs rather than causal
proof or an isolated benchmark. Comparison sources were removed after use.

## Validation and review


The end-tag suite expands to 23 groups. It covers all supported paragraph-closing
starts, full recovered trees, list scope and special-element boundaries, standalone
items, synthetic-node provenance, exact/one-short work and node limits, depth and
output limits, strict precedence, tokenizer/tree ordering and caps 0/1/16.
Retained upstream cases 29 and 104 add stray paragraph and nested-list expectations:
18 selected cases, 94 explicitly excluded. Wrong-oracle controls remain required.

Independent review found no implementation blocker and approved the paragraph
shortcut and the explicit remaining performance trade-off. Its requested depth/output/strict and tokenizer/start-error tests were
added and pass. All 261 native assertions and 90 coverage-integrity checks pass.
The [six-module native evidence](html-paragraph-list-coverage.json) records
68/69 functions (one generated wrapper not emitted), 1,319/1,388 branch outcomes
and 3,320/3,340 lines: 18 zero and two unavailable. The complete session is retained
locally in `build/html-recovery-final-coverage`. Published overall coverage is
unchanged. All ten HTML suites pass, including retained corpora, complete example
outputs/error paths, generator consistency and wrong-oracle checks. Source and
saved-v10 scope results agree on all 36 samples. Documentation, affected shell
syntax and diff checks pass. Self-review covered the complete diff, cleanup and
the changed parent/type invariants. Hosted checks on the final revision remain
the integration gate.
No full-project local acceptance is claimed under the isolated HTML route.

## Programme position

This is intermediate internal parser work. The coarse scope weights remain
10/25/20/25/10/10 and completion estimates 70/40/10/0/10/10%, contributing 21 points.
The new recovery behaviour strengthens that parser estimate; it does not complete
a weighted area. General tree repair, public representation, selectors, crawling
and integrated comparative acceptance remain. GI#833's global coverage work is
separate. There is no compiler/VM, bootstrap, stable installed API, release
allocation or website change. Next: body-end and generic ordinary end-tag recovery,
with the same performance controls and explicit formatting boundaries.
