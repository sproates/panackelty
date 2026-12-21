# HTML performance feasibility after functional completion

Subsequent owner decision, 18 December 2026: [accept the first parser/crawler
version](html-functional-completion.md#first-version-acceptance) with the recorded
performance limits. Further optimisation is deferred; the target remains unmet.
The feasibility findings below are retained, but no longer leave first-version
implementation acceptance awaiting an architecture decision.

RM#191 / GI#789. Owner-authorised pass, 18 December 2026, started at
19:02 CET, capped at one active hour including findings, review and corrections.
The [functional checkpoint](html-functional-completion.md) is complete.
This pass decides whether a specific further intervention merits implementation;
it does not authorise production changes or accept the performance gap.

## Fixed experiment declared before execution

Reuse the archived frame observer from the [bounded diagnosis](html-performance-diagnosis-archive.md)
and the unchanged `tests/html_pipeline_profile.panack` at baseline
`f491389a3b65d4a24a0ef78b1c64494cc552b32d`. Compile once, then run the
1,024-card case in ordinary/observer/observer/ordinary order. Each process has
one checked warm-up and three checked measured samples. Run one ordinary
wrong-oracle control, which must exit 1 with `extraction oracle mismatch`.
Compilation has a 180-second deadline; each execution has a 60-second deadline.
No other workloads, external backend reruns, confirmation cohorts or optimisation
trials are included. If instrumentation obscures the ranking, record that limit.

The experiment checks whether token scanning remains the dominant region after
the first pipeline batch. Inclusive function times overlap and must not be added.
The observer includes warm-up, starts after initial frame registration, includes
local/argument setup, and stops before its own frame release; child release can
appear in its caller. It is a disposable serial
observer, not a production profiler. Ordinary runs provide uninstrumented context;
these results cannot independently refresh the external comparison.

## Findings

All 16 extraction invocations inside the four successful processes matched the
independent expected rows, including warm-ups. The wrong-oracle invocation exited
1 with the expected diagnostic. No confirmation or further experiment was run.
[Raw results and reproduction](html-performance-feasibility-evidence.md) preserve
all observations, executable identities and the unchanged observer recipe.

| Current 1,024-card complete extraction | Ordinary VM | Observer VM |
| --- | ---: | ---: |
| Public parse/preparation median | 1,333.314 ms | 1,307.124 ms |
| Query/extraction median | 207.279 ms | 204.974 ms |
| Complete median | 1,549.343 ms | 1,509.612 ms |
| Complete range, six samples | 1,501.350–1,619.823 ms | 1,489.632–1,631.783 ms |

Medians exclude warm-up; phase medians need not sum to the complete median.
Ordinary and instrumented ranges overlap. The observer median is 2.6% lower,
so build layout and noise preclude a precise instrumentation correction. Both
observer processes give the same leading-region ranking. Use this for a bounded
feasibility decision, not precise CPU attribution or a claimed speed improvement.

The two observer processes report these inclusive seconds across four parses each:

| Region | First observer | Second observer | Interpretation |
| --- | ---: | ---: | --- |
| Raw `parse_input` | 4.761 | 4.848 | Excludes public navigation preparation |
| `scan_token` | 3.046 | 3.094 | About 64% of raw parsing |
| `tag` | 1.125 | 1.151 | Short markup/attribute work persists |
| `text_part` | 0.971 | 0.982 | Run batching removed reconstruction, not scanning |
| Reference `scan` | 0.581 | 0.591 | Nested within decoding paths |
| `input_until` | 0.485 | 0.488 | Separate input-diagnostic traversal |
| Query `prepare` | 0.529 | 0.517 | Mostly `link_tree`: 0.459 / 0.445 seconds |

These rows overlap. In particular, references can be inside text and attribute
processing; tags, text and diagnostics sit inside token scanning. Public and query
`prepare` are wrappers around the same preparation, not two separate costs.
The old allocation counts were collected before run batching and are not renewed
by this timing-only experiment. No claim is made about current allocation counts,
retained memory or the CPU fraction attributable to allocation.

## Source-level assessment

The inspected files are unchanged at the recorded baseline:

- `packages/html/src/document.panack`: `text_part` already appends ordinary runs
  once. Its inner loop still checks character width, delimiters, output bounds
  and calls `charge` for each character. `scan_token` then calls `input_until`
  over newly consumed input, preserving input-diagnostic order and reconsumption.
  Combining these traversals could remove work, but diagnostics also cover tags
  and other token forms. Strict errors, earliest offsets, work limits and null/
  non-ASCII cases prevent simply deleting the second traversal.
- `name_part` already has an ASCII-run fast path. `distance` still uses
  `(end / 1 - start).nat()`. Removing that arithmetic detour is a plausible local
  saving, but this experiment does not isolate its cost. It is not a new dominant
  finding or a reason to promise a large gain.
- `packages/html/src/query.panack`: `link_tree` already finalises each Links
  record once. Its bounded paged construction still copies insertion paths.
  A bottom-up page builder could reduce that work, but even removing the entire
  measured preparation region buys only roughly 0.13 seconds per parse.
- `prepared_select` compiles the selector for each call. The fixed application
  makes 3,073 selector calls, including three per card. Reuse could help query
  cost, but neither selector compilation's individual cost nor a suitable public
  compiled-selector contract is established here.

## Feasibility decision

**No-go for another small HTML-library batch presented as a credible route to the
agreed complete-extraction target.** This is a decision about funding the next
batch, not proof that the target is impossible or that local improvements have
no value. No production intervention is selected by this pass.

The historical matched Beautiful Soup/lxml median is 34.919 ms, implying a
69.838 ms reference threshold at twice that time. The external baseline was not
rerun, so this is context rather than a new matched acceptance ratio. Current
query/extraction alone is about 207 ms. Even hypothetical zero-cost parsing and
preparation would still exceed that historical threshold. Conversely, free
querying leaves more than 1.3 seconds of public parsing/preparation.

Removing the whole measured `scan_token` region would optimistically save about
0.76–0.77 seconds per parse. That is an impossible best case for a scanner-only
change, and still leaves roughly half the complete cost. This is a thought
experiment combining instrumented region averages with ordinary totals, not a
prediction or additive decomposition. Eliminating `input_until` alone has a much
smaller ceiling, about 0.12 seconds; eliminating preparation about 0.13 seconds.
No observed region supports a small local intervention that closes the gap.

The recommendation is to make an explicit architecture/scope decision before
funding more implementation. Retain the current correct implementation and its
known limits meanwhile. Keeping the existing speed target would require a
separately designed change affecting several stages, potentially the execution
cost of fine-grained values and calls shared across them. The current evidence
does not establish a VM defect, prove unboxing/allocator changes would succeed,
or justify a compiler/runtime rewrite. A native HTML replacement would also need
an explicit decision about the self-hosted implementation goal. Neither is
silently added to this programme.

The alternative is an owner-approved release scope with the measured limitation
prominent. Performance acceptance, changing the target, release allocation and
publication remain owner decisions. This completed feasibility pass does not
start another investigation, prototype or implementation batch.

## Validation, review and effort

Production source, compiler, VM, public API and executable tests are unchanged.
Validation is the fixed diagnostic run, its wrong-oracle control, arithmetic and
source review, and documentation/local-link checks. No full project tests or
external comparison matrix are needed for an informational finding.
There is no website change; any released performance claim needs separate review.

Independent review checked the raw samples, medians/ranges, all five diagnostic
identities, observer equivalence and source claims. It corrected the timer-boundary
description: local/argument setup is included, while the function's own frame
release is excluded. The same explanatory correction is made in the earlier
diagnosis archive. Final review approved the findings with no remaining issues;
it does not refresh external, allocation or lifecycle evidence or accept performance.

Documentation/local links and whitespace pass. Product sources and executable
tests match the baseline. The conservative worktree selector also sees unrelated
untracked desktop metadata; that is not part of the PR or a reason to run product
tests. The committed informational diff receives its applicable integration gates.

Charge 15 active minutes conservatively for this pass, including the fixed run,
source inspection, report, review/correction and integration preparation. This is
within the one-hour cap. Hosted integration waiting is separate. One declared
experiment is consumed; no further experiment or production batch is started.
