# HTML adoption recovery

RM#191 / GI#789, 16 December 2026. Baseline: PR #849, `a7710caf`.
Delivery takes effect on validated integration into `next`.

## Behaviour

Formatting recovery now moves existing subtrees when a formatting end crosses a
supported block. For example, `<b>x<div>y</b>z</div>` produces a body-level b
containing x, followed by a div containing a new b/y and plain z. The unexpected
end is diagnosed; text and source provenance survive the move.

All fourteen HTML active-formatting names are admitted: a, b, big, code, em,
font, i, nobr, s, small, strike, strong, tt and u. Nested anchor starts search
the active list before reconstruction. Nobr reconstructs first, checks the open
stack for an in-scope nobr, then recovers before inserting the new element.
Blocks beneath formatting and ordinary inline elements now reach their body
rules instead of a parent-context rejection.

The implementation follows the [HTML adoption algorithm](https://html.spec.whatwg.org/multipage/parsing.html#adoption-agency-algorithm)
within the admitted subset: at most eight outer iterations, nearest special
block, common ancestor, inner-loop eviction after three intervening nodes,
replacement clones, list bookmark maintenance and stack replacement. Multiple
iterations preserve their individual diagnostic counts. Token diagnostics still
precede tree diagnostics; strict mode stops before repair at the first error.
This is not full HTML conformance. Tables/foster parenting, templates, foreign
content and marker-creating contexts remain explicit Unsupported gates. The
parser does not execute scripts, sanitise documents or support DOM mutation.

## Tree integration

The ordinary path retains its append-only arena. The first adoption move activates
ordered topology from existing parent links, including noncontiguous creation
order caused by trailing-body recovery. Stable IDs remain the references used by
open elements, formatting entries and pending text edits.

After activation, ordered links determine insertion, last-child text coalescing
and actual depth. Stored arena depth can prove a positive stack match, but cannot
prove absence. A charged stack search handles that case. Clones consume the
existing node/attribute/output budgets; moves do not refund allocations or merge
adjacent text themselves. Every ordered move checks complete subtree depth.

Finalisation first applies pending text edits by stable ID, then validates the
forest and projects reachable payloads into canonical preorder. Parents and
depths refer to output positions; offsets, attributes and implied flags retain
their original or explicitly generated provenance. Detached allocations remain
budgeted even when omitted from output.

## Acceptance evidence

Six adoption groups cover all formatting families, supported block families,
ordinary intervening nodes, distinct anchor/nobr ordering, inner-loop eviction,
bookmarks, repeated repair, eight-iteration limits, original and cloned attributes,
text edits across activation, late outer comments, extraction and resource limits.
The exact-eight case inserts text into an older text node whose parent is a newer
clone. The ten-block case proves the loop limit preserves deeper content. A
post-limit nobr start exercises stack scope independently of list lookup.

A depth regression succeeds at actual depth five despite stale arena metadata
suggesting six, then fails at the inserted text with depth four. Exact/one-short
node, attribute, output and work limits remain checked, along with sampled work
failures throughout repair and materialisation. Existing reconstruction matrices
now cover the broader name family. Former Unsupported tests have positive tree
or extraction expectations rather than simply being deleted.

The unchanged pinned upstream file now supplies 41 complete-tree expectations
of 112, up from 22. The other 71 are excluded, not passes. The saved-page adoption
fixture requires four exact links and two diagnostics in source and verified
saved v10. Wrong-tree and wrong-text profile controls remain mandatory.

Independent review requested the direct nobr scope search, positive replacements
for old boundary assertions, the post-adoption depth regression and exact-eight
text-merge coverage. Those changes are included. Focused final validation and
exact-head integration evidence are recorded below when complete.

## Performance and limits

The [raw controls](html-adoption-controls.csv) retain baseline/candidate cohorts
for 32/128/512 ordinary div, article, recovery and inline-link fragments. The
[new repair profile](html-adoption-profile.csv) verifies every output node outside
timing, including parent, depth, text, offset and implied state. It measures
paragraph reconstruction, crossed inline formatting and actual adoption.

Six samples per control/candidate use baseline/candidate/candidate/baseline
cohorts with three samples in each cohort, on the same compiler/VM. Values below
are medians, baseline to candidate. Construction and result checks are untimed.

| Control | 32 fragments, ms | 128 fragments, ms | 512 fragments, ms |
| --- | --- | --- | --- |
| div | 8.993 → 8.741 (-2.8%) | 33.075 → 34.496 (+4.3%) | 133.991 → 130.036 (-3.0%) |
| article | 8.715 → 9.213 (+5.7%) | 32.898 → 40.099 (+21.9%) | 141.300 → 133.274 (-5.7%) |
| recovery | 9.049 → 9.063 (+0.2%) | 29.460 → 31.548 (+7.1%) | 114.555 → 113.606 (-0.8%) |
| inline | 10.372 → 10.787 (+4.0%) | 41.036 → 42.888 (+4.5%) | 158.392 → 166.055 (+4.8%) |

The observations are mixed: article128 rises 21.9% (about 7.2 ms), recovery128
rises 7.1%, and inline links rise 4.0–4.8%. The 512-node div/article/recovery
controls fall 3.0/5.7/0.8%. These cohorts do not establish noise as the cause, nor
universal parity or a speedup. The bounded costs do not block this functional
slice; retain these controls for later comparative acceptance, without starting
another optional optimisation study. The later nobr scope correction affects
none of these measured inputs; test and comment corrections preserve their
executed paths, so those measurements are reused.

The first adoption profile records 32/128/512 repairs at about 41/191/960 ms
(medians of three samples), with 165/645/2,565 output nodes and
798,062/6,636,926/73,507,760 logical work units. There is no successful pre-feature
adoption result to compare. Final validation retains source/saved shape parity.
Ordered traversal and final position-map copying still have potentially quadratic
work charges. A 512-repair page therefore exceeds the saved-page example's
16,777,216-unit limit even though the profile deliberately allows a billion units.
These are explicit bounds, not public defaults, browser equivalence or completed
comparative acceptance. Functional delivery continues with regression controls;
this slice does not start another storage optimisation study.

## Programme and next work

On validated integration, actual subtree repair, special starts and the wider
formatting family move the provisional parser estimate from 50% to 55%. Weights
remain design 10, parser 25, queries 20, crawler 25, applications/docs 10 and
comparative acceptance 10. Completion is 70%, 55%, 10%, 0%, 10% and 10%, or
24.75 points, about 25% overall. No whole area is accepted.

The next parser work is the remaining insertion-mode and marker contexts, with
public document/query APIs, crawling and comparative acceptance still ahead.
GI#789 remains open; GI#833 is separate. No compiler, VM, installed API or release
allocation changes are included. Website impact: none for this internal,
unreleased slice; the site continues to describe released functionality.

## Focused validation

The reviewed native collection passes 333 assertions. Its separate
[eight-module report](html-adoption-coverage.json) records 104/105 functions
(one unavailable), 1,874/1,994 branches and 3,990/4,026 lines (28 zero, eight
unavailable). Published source-coverage scope, exclusions and policy are unchanged.
All 90 report-integrity tests, layout contracts, shell syntax and documentation
links pass. The retained parser/topology suites pass in source and verified saved
v10, including the expanded upstream corpus and negative oracle controls.

The initial native run found three obsolete Unsupported expectations for newly
admitted nesting; positive tree/extraction assertions replace them. A fresh
collection passed after review corrections. A later comment-only clarification
of authoritative topology preserved behaviour; coverage was recollected to bind
its inventory to the final source bytes. No full compiler/VM check was run for
this isolated HTML component slice.

The saved-page launcher repeatedly recompiles the same source entry for separate
fixtures. That compilation dominates its several-minute duration. A future
batched source driver could amortise it while preserving each full transcript
and CLI error assertion; changing harness behaviour is outside this slice.

The complete saved-page launcher also passes all existing and new fixture
transcripts in source and verified saved v10, plus unsupported input, invalid
UTF-8, missing-file and usage errors. Independent review has no remaining
production blocker; its scope and mixed-performance documentation corrections
are included. Exact-head hosted checks are required before integration.
