# HTML performance recovery plan

**Current owner decision, 18 December 2026:** dedicated optimisation is paused
in favour of [functional completion](html-functional-completion.md). Retain the
reviewed gains and baseline. Only blocking performance or new regressions interrupt
completion work. Revisit a bounded performance proposal at that plan's completion
checkpoint; the Beautiful Soup goal remains unmet. This overrides the sequencing
below where it would block functional crawl/lifecycle acceptance on a speed target.

RM#191 / GI#789, 18 December 2026. Status: [bounded diagnosis complete](html-performance-diagnosis.md); numerical acceptance criteria remain
unagreed. This plan replaces the open-ended sequence of individual optimisation
attempts. Do not start another production optimisation until the diagnosis and
scope decision below are complete. This is an acceptance work package within
RM#191, not a new language or runtime programme.

## Problem and baseline

The [larger extraction comparison](html-extraction-scale.md) exposed a material
throughput gap, not a minor regression. On the selected 1,024-card fixture,
Beautiful Soup backends measured about 33–81 ms and Parsel about 14 ms, while
Panackelty took over 2 seconds. Different parsing contracts and cleanup boundaries
limit direct ratios; they do not make a gap of this size unimportant.

[PR #901](https://github.com/sproates/panackelty/pull/901) removed redundant
navigation writes. The paired complete-extraction median fell from 2.364 s to 2.225 s,
with similar peak process memory. A diagnostic split placed roughly 1.5 s in raw
parsing and 0.37 s in preparation. Those phase probes are separate observations,
not an additive decomposition of the final paired median. The rejected ASCII
fast path showed no clear gain. We need cost attribution and an agreed destination,
not another list of plausible local changes.

Freeze the starting product revision at
`247bd77aea2e45dcefb66b2db2d2d017c5c75378`. Keep the native VM identity, compiler,
bytecode version, options, source hashes and workload oracles in the evidence.
No v9 comparison is required. A historical baseline is a measurement control,
not a compatibility obligation.

## Acceptance decision

Owner decision, 18 December 2026: aim for comparability with Beautiful Soup on
matched workloads, reporting each backend separately and preserving Panackelty's
correctness, error, budget and isolation guarantees. This qualitative goal is
agreed; the numerical threshold and memory envelope remain to be chosen from the
bounded diagnosis before implementation. Do not substitute a convenient
percentage improvement, accept performance automatically or quietly relax the
comparison after seeing candidate results.

Before implementation, propose an explicit latency/throughput target and memory
envelope from the diagnosis, and obtain the owner's choice. Present the estimated
cost of reaching it and alternatives if a library-only change cannot do so.
Report html.parser, lxml, html5lib and Parsel separately. HTML5 recovery makes
html5lib an important comparator, but it is not grounds to hide the faster backends
or claim complete semantic equivalence. Scrapy belongs in the crawler comparison,
not the standalone parse leaderboard.

Non-negotiable acceptance checks are fixed now:

- Exact expected records and the affected tree/diagnostic contracts still pass.
- Default safety/resource limits, cancellation and template isolation remain;
  reduced charged work must reflect removed operations, never omitted accounting.
- Complete public extraction meets the agreed target across the agreed workload
  set, not just an isolated helper or one favourable synthetic size.
- Memory is assessed through repeated parse/release and retained-result lifetimes,
  not inferred from one process RSS high-water mark.
- An independent review approves the code and the interpretation of the evidence;
  the owner decides whether the delivered performance is acceptable.

## Phase 1: one bounded diagnosis batch

**Deliverable:** one cost report and a ranked implementation recommendation. No
production fixes in this phase. At most three diagnostic experiments after the
existing phase split; stop and report inconclusive evidence if that allowance
cannot identify a dominant cost. Cap diagnosis at two hours of active work across
turns, including instrumentation and local checks; record time used in the ledger.
Unattended integration waits are reported separately. Stop when either the time or
experiment allowance is exhausted. Do not restart either allowance in a new chat.

1. Attribute raw parsing to tokenisation/reference decoding, input diagnostics,
   tree construction and final assembly. Use temporary source instrumentation or
   a diagnostic VM build where needed. Calibrate instrumentation overhead against
   the uninstrumented public workload; do not treat instrumented wall time as an
   acceptance result. Avoid repeated full compiler builds or new permanent
   profiling infrastructure unless the report demonstrates that it is necessary.
2. Test the leading explanation with one controlled contrast, such as identical
   structure with/without entity decoding, or varying node count at similar byte
   count. Change one factor, retain exact independent oracles, and predict the
   result before running. Distinguish useful parser work from repeated scans,
   persistent data copying, allocation, arithmetic and dispatch overhead.
3. Cross-check the dominant explanation against a second workload and estimate
   the best possible end-to-end benefit. Report the maximum removable fraction
   and resulting latency against provisional target options. Apply the definitive
   target only after the Phase 2 decision; diagnosis must support a diagnose-first
   choice without inventing an agreed goal.
   Record whether the cost is local to this parser or shared compiler/VM behaviour.

Before each experiment, record its hypothesis, fixed variants, finite inputs,
maximum executions, process timeout and share of the two-hour effort allowance.
Instrumentation development and abandoned experiments count against the allowance;
an abandoned experiment also consumes one of the three experiment slots.
Each experiment has one predeclared comparison. The measurement protocol allows
at most one confirmatory repeat if the
decision is unclear. These are three questions, not permission to explore every
possible combination.
Reuse the existing phase split, samples and conformance evidence. For each
experiment record its question, change, predicted observation, actual result,
confidence and decision. No code is retained merely because it sounds faster.
Charged work units are resource accounting, not CPU attribution. A runtime
recommendation needs measured allocation/dispatch/arithmetic evidence or a
controlled contrast, not an inference from those counters alone.

## Phase 2: choose the architecture and target

The [pipeline improvement proposal](html-pipeline-design.md) now supplies the
architecture, numerical target options, lifecycle/crawl contracts and effort caps.
The owner authorised a two-hour first implementation batch on 18 December 2026,
superseding the proposed six-hour cap and four-hour reserve. The
[batch record](html-pipeline-batch.md) tracks implementation, evidence and review.
No second batch is automatically authorised.

**Deliverable:** a short owner decision with evidence and a concrete proposed
batch, reviewed independently before implementation.

| Finding | Proposed route | Boundary |
| --- | --- | --- |
| Repeated scans, copying or avoidable parser work dominates | Batch the related library changes | Preserve public behaviour and prove the attributed cost falls |
| Shared value allocation, arithmetic or execution overhead dominates | Propose a separately scoped compiler/VM investigation with cross-consumer evidence | No automatic runtime rewrite, new bytecode version or native HTML implementation |
| Required parsing work dominates, or attainable speed misses the target | Present the trade-off explicitly | Owner chooses a different architecture, narrower release goal, revised target or deferral |
| Attribution is inconclusive | Report what is unknown and the single next discriminating experiment | Further investigation needs a deliberate scope decision, not automatic continuation |

Set the numerical performance target before candidate implementation and freeze
its workload/measurement protocol, including the statistic and numerical pass/fail
decision rule. Phase 2 must also freeze the final crawl workload, page counts,
concurrency, pacing, lifecycle/retained-output policy, throughput target and memory
criteria, plus the implementation effort budget. These are exit requirements;
do not invent them after the implementation result is known.
Estimates are hypotheses, not promises. Explain
which part of the measured gap each proposed change could remove and what remains.
A faster helper is insufficient justification for a production batch.

## Phase 3: at most two implementation batches

Before each batch, freeze its hypothesis, planned changes and share of the agreed
implementation effort budget. The first batch implements the selected high-impact
changes together. During
implementation use focused correctness checks and the diagnostic workload.
Run the full agreed comparison once when the batch is ready, then obtain independent
review, address findings and integrate under the normal exact-head gates.

A first-batch target miss produces an owner decision checkpoint. A second batch
requires an explicit decision to proceed within the existing allowance, supported
by a specific remaining cost that can plausibly close the agreed gap. It is not an automatic opportunity
to try another handful of small fixes. After two batches, or earlier if the target
is clearly unattainable within scope, stop at an owner decision. Do not silently
extend the programme or treat a stream of small gains as acceptance.

A failed experiment may be recorded and discarded without a production PR. Group
related improvements and their evidence into a coherent delivery. Review corrections
do not consume an extra optimisation batch, but their effort counts against its
budget. A new optimisation hypothesis is not a review correction and cannot be
added to evade the batch limit.

## Phase 4: one acceptance and crawl-scale batch

Only after the standalone target is reached or the owner explicitly accepts its
trade-off, run the agreed larger crawler acceptance. Use bounded local Panackelty
fixtures, fixed page counts, explicit concurrency and pacing, and exact delivered
record/failure counts. Separate network delay from CPU work. Measure repeated
page lifetimes and peak/steady memory, including retained outputs and their release.
Use Scrapy for matched crawl behaviour, recording scheduling and recovery differences.
Do not make production sites absorb benchmark traffic. Reuse valid final standalone
results from Phase 3; this phase adds the agreed crawl/lifecycle measurements and
does not automatically repeat the external parser matrix.

The final report combines correctness, complete extraction, sustained crawl
throughput, memory and ergonomics. A standalone speed target does not close the
crawler or the entire HTML programme. Public release/reference publication and
wider conformance keep their own acceptance records.

## Measurement and validation discipline

Use the existing 128/512/1,024-card fixture and four pinned real pages as the initial
workload set. Add at most one contrasting recovery-heavy case for diagnosis, with
an independently specified result. Freeze the acceptance subset with the target.
Use the same input bytes and equivalent output work for external comparisons.
Separate parsing/extraction timings from sustained lifecycle timings: Python GC,
Panackelty release and retained results must be included or excluded consistently
and disclosed. Do not compare a cleanup-excluding microbenchmark to service throughput.

Compile before timing, run serially on an otherwise idle machine, alternate
baseline/candidate order, retain warm-up and raw samples, and report variability.
Use the existing six measured samples per cohort as a starting protocol. Repeat
once only when variability makes the go/no-go decision unclear; otherwise stop.
If that repeat remains inconclusive, report uncertainty rather than keep sampling
until a preferred result appears. Memory high-water and steady-state measurements
must remain distinct. No invented universal speedup or conformance claim.

Validation follows the changed behaviour and affected consumers. Library-only work
uses affected HTML/query/extraction and budget controls; a shared runtime change
requires its own justified scope. Reuse unchanged passing evidence. Do not run a
whole-project suite, the full external matrix or hosted CI after every experiment.
Keep normal integration gates and meaningful negative controls.

## Reporting and stop conditions

Each checkpoint reports: question answered, measured result, remaining uncertainty,
next decision and remaining experiment/batch allowance. Keep the experiment ledger
in this record; progress is completion of these decisions, not a percentage or a
count of attempted fixes.

| Allowance | Used under this plan | Remaining |
| --- | ---: | ---: |
| Active diagnosis time | 20 minutes through report/review | 100 minutes, but no experiment slots remain |
| Diagnostic experiments | 3; see the diagnosis record | 0 |
| Implementation batches | 1 completed; 30 active minutes charged within the two-hour cap | No automatic second batch |
| Final acceptance batch | 0 | 1 |

PR #900/#901 are baseline evidence and are not counted as new experiments under
this plan. A changed hypothesis does not reset the ledger. A first-batch target
miss uses the explicit Phase 3 checkpoint; it does not start the second batch
automatically. Correctness regressions block acceptance and must be fixed within
the batch's effort allowance; routine review/test corrections do not need another
owner decision. If a proposed route requires weakening a contract, cannot preserve
it within that allowance, or points outside the agreed scope, stop and present the
decision rather than carrying on unattended.
This plan changes no released API or website claim. Performance remains unaccepted.
