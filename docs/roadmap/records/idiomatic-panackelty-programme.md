# Idiomatic Panackelty: examples and real applications

Delivery and [release-handover consolidation](idiomatic-release-handover.md) are complete.
The handover maps downloads to evidence and identifies checks tied to the selected
release. Park further programme work pending release selection; GI#310 remains
open for those release-dependent steps. No new implementation is required by this
consolidation, and no publication is authorised.

The [release handover](idiomatic-release-handover.md) is prepared in website PR #100: 15 unpublished pages with
installation/version guidance and retained execution evidence. The owner accepted the preview. The [distribution assessment](idiomatic-distribution-readiness.md)
checks all six application archives. The follow-up corrects native crawler inclusion
and archive documentation, with an immutable source-workspace download. Version/lock
alignment and selected-release package acceptance remain. No publication is authorised.

Programme GI#310. B1, B2, selected B3 curriculum and A1–A6 delivered on integration; B5 independent agent and representative installed-user replay delivered; all three selected human review journeys accepted; release-specific handover remains. Updated 2 January 2027.

The [B5 human review pack](../../guides/EXAMPLES_REVIEW.md) is prepared, with
developer tasks, site audit and ledger journeys linked to existing evidence.
The task catalogue now includes public worker patterns and concurrent builds.
The owner accepted the developer-tool journey, including real project packaging
and worker-ledger processing, on 2 January 2027 after an assisted walkthrough.
See the [acceptance record](../../guides/EXAMPLES_REVIEW.md#developer-tool-acceptance-2-january-2027).
The owner also accepted the revised site auditor after its report, partial-results and adaptation walkthrough. See the [site-auditor acceptance record](../../guides/EXAMPLES_REVIEW.md#site-auditor-acceptance-2-january-2027). The owner has also accepted the exact-ledger walkthrough; see its [acceptance record](../../guides/EXAMPLES_REVIEW.md#exact-ledger-acceptance-2-january-2027). All three selected human review journeys are accepted; release-specific handover remains. This acceptance update uses
documentation checks only; no fresh execution, release allocation or website
publication is implied. The website handover remains
release-specific; this repository review pack introduces no live-site change.

The owner selected a comprehensive body of idiomatic examples together with
substantial applications that do useful work. This is not a collection of syntax
snippets or a few showcase programs. It should teach people and coding agents
how to assemble correct, maintainable Panackelty programs using the language and
standard library as they exist today.

This document establishes the programme design. The [inventory](idiomatic-panackelty-inventory.md)
records the starting assets, teaching gaps and proposed application portfolio.
B1 delivers the [task catalogue](../../guides/EXAMPLES.md),
[coverage assessment and representative checks](idiomatic-b1-assessment.md).
B2 adds [24 language/data units](../../guides/LANGUAGE_DATA_EXAMPLES.md), with
[focused evidence and new gaps](idiomatic-b2-language-data.md). Later application and B3 deliveries below extend this initial assessment. Public website publication remains.
These are bounded deliveries, not acceptance of the whole programme.
A1 adds the [bounded site-audit application](idiomatic-a1-site-audit.md), including
its command/report contract, public-package implementation and focused
source/saved/installed acceptance. Later B3 delivery is recorded below; cross-suite acceptance continues.
The [first B3 batch](idiomatic-b3-practical-io.md) adds ten practical I/O/resource
learning units and migrates the three historical HTML examples to public packages.
[A3 configured developer tasks](idiomatic-a3-developer-tasks.md) extends the existing
application and adds six subprocess/composition lessons.
[A4 work queue](idiomatic-a4-work-queue.md) adds a bounded stateful HTTP service
and installed client, with five HTTP/State composition lessons (B3-17–B3-21).
[A5 exact ledger reconciliation](idiomatic-a5-ledger.md) adds a dependency-free
application and four language/data composition units (B2-25–B2-28).
[A6 file inventory](idiomatic-a6-inventory.md) adds deterministic content snapshots,
change reports and four filesystem/digest composition units (B3-22–B3-25).
[A2 catalogue collection](idiomatic-a2-catalogue.md) completes the six implemented
application slots and adds four extraction/concurrency/export units (B3-26–B3-29).
The [B3 completion batch](idiomatic-b3-completion.md) adds timing, stream/body folds,
gzip failures and testing/diagnosis lessons. The [current coverage ledger](idiomatic-coverage-current.md)
reconciles 67 distinct units across all 24 strands. B5 human usability replay,
cross-suite acceptance and release-specific handover continue. The
[B5 agent replay](idiomatic-b5-replay.md) records three independent adaptations
and the resulting documentation repairs. The [installed-user follow-up](idiomatic-b5-installed.md)\nadds archive installation, named use, update/rollback and a publisher-lock correction. Implemented sources
and teaching coverage do not establish whole-programme acceptance.
GAP-006 now has a [checked numeric API and stock replay](checked-numeric-conversion.md)
on next, removing the digit-text quantity workaround. Other API decisions remain
separate. No numbered alpha release is assigned.

The B2 guarded-port rejection has a [focused compiler correction and regression
record](guarded-interpolation.md). It does not change the programme's release
classification or close the remaining numeric/collection API proposals.

The site-audit review requested configurable response and timeout budgets; the
[follow-up](idiomatic-site-audit-budgets.md) records that change. Site-audit acceptance is now recorded in the review pack.

## Purpose: evidence for the first non-alpha release

Owner clarification, 31 December 2026: the curriculum and applications are also
a practical readiness assessment for the [first non-alpha milestone, GI#265](https://github.com/sproates/panackelty/issues/265).
The owner believes the language may be approaching that point, with gaps still
to discover and fill. That is the motivation, not an evidence-backed declaration
of proximity or a release commitment. Internal machinery and passing component
tests do not establish that ordinary users can build complete programs.

Use representative work to test whether someone can learn the language, compose
its supported APIs, handle errors and resource lifetimes, organise and test a
project, and install, run and maintain the resulting application. Include people
and coding agents, without assuming either can rely on private knowledge or
undocumented native glue. Record difficulty as evidence, even when a workaround
eventually produces a successful result.

Non-alpha means a coherent, usable and trustworthy supported experience, not
every imaginable feature. GI#310 contributes readiness evidence to GI#265; it
does not replace that milestone's other gates or silently require all 60–90
learning units and all six applications before release. The owner must select
the representative release scenarios and acceptance criteria explicitly. Do not
claim a readiness percentage from example counts, nor expand release scope each
time an interesting idea appears.

## Two connected deliverables

**The idiom library** is a searchable curriculum of complete, small programs.
Each learning unit answers a real programming question, explains the important
choice and includes the relevant failure or boundary case. A unit may cover a
family of closely related operations; a function call appearing somewhere is not
sufficient evidence that users can learn to use it. Examples must teach composition
as well as isolated APIs: decoding input, validating domain values, carrying typed
errors across boundaries, preserving resource lifetimes and testing the result.

**The application suite** contains maintainable, multi-module tools and services
with real users, realistic fixtures and a useful documented workflow. Each has
an explicit input/output contract, installation and usage instructions, operational
limits, failure behaviour and a walkthrough of its design. Existing applications
are starting assets, not automatic programme completions. A renamed toy or an
oversized example does not qualify.

Cross-links run both ways. An application points to the idioms used in its
implementation; an idiom shows where it is used in an application. Source remains
in one place. Guides and website pages link to or embed that canonical source
rather than maintaining slightly different copies.

## Coverage and initial delivery envelope

The initial planning envelope is **60–90 distinct learning units across the 24
strands in the inventory, plus six substantial applications**. These are planning
targets, not current completion counts or a mandate to create 90 new files.
Retained examples can earn credit after review; supporting modules cannot be
counted as separate lessons. The six application slots are specified in the
inventory. Confirm exact learning-unit boundaries during B1 and explain any
change to the envelope before widening the programme.

Completion requires all 24 strands to have assessed coverage and every supported
public API family to have a runnable teaching example or a documented reason for
exclusion. One example may satisfy several requirements, but the mapping must say
which behaviour it teaches. Catalogue public entry points and owned methods from
the maintained references and source; exclude implementation helpers, compatibility
aliases and compiler-only services explicitly. Record deliberate gaps as gaps,
not as coverage earned by a nearby example. Audit the public API mapping at the
start of each batch against the chosen toolchain revision.

For every strand, assess ordinary use, boundary/failure behaviour and composition.
Not every pure arithmetic operation needs an artificial failure example. A public
API with resource, effect, size or lifetime constraints does need those constraints
taught. Preserve the algorithms and Project Euler collection; it complements the
curriculum without substituting for systems and application programming.

## What makes an example idiomatic

- Use current supported syntax, canonical imports, owned methods and domain types.
  Explain when explicit matching is clearer than propagation or recovery syntax.
- Show normal success and meaningful failure, including missing versus invalid
  input, error conversion and recovery. Use explicit cleanup and ownership;
  do not invent exceptions or a `finally` block.
- Keep effects at clear boundaries. Show pure transformations, checked input,
  immutable data and deliberate mutation/State where each is appropriate.
- Make limits visible: bytes, items, deadlines, crawl scope, process output and
  cancellation. Explain whether an async call suspends and who owns concurrency.
- Avoid clever compression and unexplained infrastructure. Prefer cohesive names,
  small functions and useful domain modelling over arbitrary brevity.
- Teach exact numeric behaviour and Unicode distinctions accurately. Do not imply
  floating-point, grapheme, locale or normalisation semantics that are absent.
- Include trade-offs when two supported patterns are useful. Designate a default
  idiom so readers and agents do not have to guess which example to copy.

The internal native-owned worker endpoints are not a public task-spawning API.
Concurrency examples use supported service/crawler owners and their public
configuration. A general scheduler, arbitrary worker creation or multicore
language execution must not be implied by example names or prose.

## Catalogue and discovery contract

B1 defines a single catalogue under `examples/` and a human-readable index. Each
entry has a stable ID, question/task, concepts and public API families, source
entry/project, related application, supported release or development revision,
platform/effects, prerequisites, exact commands, expected behaviour, limits,
focused verification entry point and review state. The catalogue format should
be simple and machine-readable; choose it with the existing repository tooling
rather than introducing a catalogue framework in this design batch.

Readers should be able to navigate by task ("read a file safely"), concept
("Result recovery"), API module, and complete application. Canonical source,
fixtures and expected outputs must be discoverable without searching compiler
tests. Provide concise agent guidance explaining how to choose a matching-version
example, resolve imports, reuse a pattern and run its focused checks. Agent
examples receive the same correctness and readability standard as human examples.
No private workflow instructions belong in the public catalogue.

The library distinguishes runnable positive programs from intentional diagnostic
examples, with expected exit status and diagnostic meaning for the latter.
Negative cases must not appear as unexplained broken programs. Each programme
example has one canonical home in `examples/`; operational applications already
owned by `tools/` stay there and are linked, not copied.

## Application quality bar

Each selected application must support a complete task beyond a hard-coded fixture.
Users can supply inputs and configuration, understand the output, recover from
ordinary failures and obtain actionable errors. Include a realistic walkthrough,
sample data, architecture/module map, supported platforms and reproducible focused
acceptance. Installation through the existing Panackelty application workflow and
named dispatch is the preferred user journey. Repository paths are useful for
contributors, not the only installation instructions for end users.

For long-running/network applications, document startup/readiness, bounded work,
shutdown/cancellation, partial failures and resource limits. For filesystem tools,
make writes explicit, offer a preview where useful, and test cleanup and failed
publication. For applications involving external services, live network use is an
optional user workflow; deterministic local fixtures establish repeatable checks.
Do not make application success depend on a particular public website staying up.

Not every application has to exercise every feature. The portfolio collectively
covers text/bytes, exact numbers, domain types, collections, modules, typed errors,
filesystem, processes, HTTP, HTML/crawl, testing and supported concurrency.
Each application's coverage claim must correspond to actual code and an explained
user-facing task.

B1 records representative input sizes and resource limits for each application,
including at least one workload beyond a tiny correctness fixture. Depending on
the task, specify page/file/record counts, input bytes, configured concurrency,
output bounds, failure mix and relevant near-limit cases. Choose sizes from the intended user workflow;
record the host and observed behaviour rather than inventing a universal speed
target. Keep small deterministic correctness cases, with representative-workload
acceptance selected separately when the application changes.

## Delivery batches

| Batch | Outcome | Initial scope / likely PRs |
| --- | --- | --- |
| B1: baseline and navigation | Review retained assets; establish catalogue, supported-version facts and per-family coverage ledger; repair stale entry guidance | Small–medium, 1–2 |
| B2: language and data idioms | Numeric/text/collection/domain modelling, ergonomics, errors, modules and testing; deliver a coherent first 20–30 assessed units | Medium, 2–3 |
| B3: I/O and composition | Remaining CLI/filesystem/process/HTTP/HTML/concurrency/lifetime units; complete the 60–90-unit curriculum envelope with retained work | Large, 3–5 |
| B4: application suite | Deliver the six application slots in complete user workflows, beginning with improvements to existing applications | Large, provisionally 1–2 PRs per application |
| B5: cross-suite acceptance | Resolve coverage gaps, newcomer/agent task replay, installed usage and release-specific guide handover | Medium, 1–2 |

The PR ranges are provisional sizing, not a task-count completion rule. Interleave
B2/B3 and B4: a working application supplies the next teaching patterns, and the
patterns improve the application. Do not spend the entire programme designing a
catalogue before shipping runnable work. B1 should end with an agreed first
implementation batch and explicit application acceptance cases. Group related
changes substantially; avoid one PR or a complete validation run per tiny example.

Track named deliverables as inventoried, needs revision, implemented, verified
and accepted. Report what became usable, which coverage requirements it meets and
what remains. Do not report a percentage based on file counts or inflate progress
by counting modules as complete examples. The initial inventory is not an assertion
that every retained example has been re-executed or accepted.

## Verification and cost

This design/inventory change is informational and needs documentation/link and
whitespace checks only. No full verification, compilation or live crawling.

Implementation batches use the existing focused example route: check complete
outputs and meaningful failures from source and saved bytecode; verify discovery
and registration changes; retain assertions and existing successful evidence.
Exercise installation/packing/relocation only where that application contract
changes. Reuse compiler and library acceptance when their inputs are unchanged.
Separate fast deterministic example checks from slower application integration;
state what each covers. Do not run the whole project because a new example exists.

Record preparation versus assertion execution costs, share unchanged compilation
where valid, and set batch budgets from measured evidence. Do not add broad runtime
profiling to every example. An actual performance or resource problem gets a bounded
investigation with a decision point, not an endless prerequisite to functionality.
Changes required in the compiler or a shared library receive their own risk-based
checks; an example programme does not waive product correctness requirements.

B1/B2 include a small discovery-and-adaptation replay using the first catalogue
entries. Test whether a reader can find the right supported-version pattern and
handle a realistic failure before expanding the catalogue. Record human results
and, when separately authorised, agent results; do not label one as the other.
Fix recurring navigation or explanation problems in the next batch.

B5 broadens this into cross-suite human and agent task replay: locate a relevant pattern, adapt it to a
new input/domain, run it, handle a realistic failure and explain the result. Record
where discovery or documentation failed and repair it. Automated transcripts alone
do not establish teaching quality. Agent participation requires the owner's
applicable workflow authorisation; this design does not delegate work.

## Gaps, scope and maintenance

When work exposes a gap, record the concrete user task, toolchain revision,
reproduction, observed difficulty, current workaround and user consequence. Gaps
can be correctness defects, missing public capability, difficult composition,
poor diagnostics, documentation/discovery problems, installation friction or
performance/resource behaviour that makes the intended task impractical. A missing
feature is not automatically a release blocker; an apparently small documentation
or lifecycle defect can be one.

### Classification and release decisions

| Classification | Decision criterion | Required record and disposition |
| --- | --- | --- |
| Required before first non-alpha | An agreed supported release scenario is incorrect, unreliable, impractical or cannot reasonably be completed through documented public interfaces. Any workaround is unavailable, unsafe, disproportionately awkward or contradicts the promised experience. | Link the affected release scenario and supporting evidence, specify the smallest adequate fix and focused acceptance, assign an owner and linked work item. Release readiness cannot be accepted with this gap unresolved. |
| Improvement after release | The agreed experience already works dependably through a reasonable documented approach; the change adds convenience, optimisation or capability outside that baseline. | Record the accepted trade-off, usable approach and a revisit trigger. Do not describe the improvement as already delivered or keep the release blocked by it. |
| Intentional limitation | The restriction is a deliberate, coherent supported boundary, compatible with the selected use cases, and users can discover it before depending on unsupported behaviour. | Record the rationale, affected tasks, documentation and expected diagnostic/boundary checks. A limitation needs explicit acceptance; merely documenting an accidental defect does not legitimise it. |

New observations start **Unclassified**, with a proposed classification where
evidence permits. This is a triage state, not a fourth way to defer a problem.
The implementing agent recommends the classification; the owner accepts changes
to release scope and intentional limitations. Record that decision and its date.
Do not silently downgrade a blocker to meet a schedule, or automatically turn
every observation into required language work. Severity, estimated effort and
release classification are separate fields.

For an unresolved observation affecting a selected release scenario, obtain the
missing reproduction/evidence or an explicit scope decision before claiming that
scenario ready. Unclassified ideas outside the selected scope do not indefinitely
block release. Classification can change when evidence or agreed scope changes;
preserve the reason and earlier decision rather than rewriting history.

Each gap-ledger entry contains: stable ID; source example/application and user
task; tested revision/platform; reproduction or evidence link; expected versus
observed experience; workaround and its cost; proposed/agreed classification;
affected release criterion; decision owner/date; linked implementation or existing
issue; focused acceptance; current state and closure evidence. Reuse existing
issues rather than duplicating programmes. Absence of a test run must remain
explicit for source/API observations.

Classify at the end of each substantial batch and resolve urgent correctness
findings immediately. Continue unblocked curriculum/application work while a
separate capability is assessed. Fixes belong in their appropriate language,
library, tooling or documentation workstream; this programme does not silently
authorise a scheduler, codec or persistence redesign.

Closing a required gap means reproducing the previously obstructed workflow on
the intended supported toolchain, checking the relevant failure/boundary paths,
updating its guidance and recording accepted evidence. Reuse unchanged evidence
and run focused checks; do not require a whole-project run to close every gap.
At the release decision, GI#265 receives the selected scenario results, closed
required-gap evidence, accepted limitations and deferred improvements. Owner
acceptance remains distinct from passing individual PR checks.

### First concrete observation: public workers

The application discussion exposed that reusable native worker machinery did not
give ordinary source programs a general worker-creation/channel interface. The
earlier array-only proposal also failed the intended general-purpose use case.
[GI#1013](https://github.com/sproates/panackelty/issues/1013) and
[PR #1014](https://github.com/sproates/panackelty/pull/1014) own the separate revised
public-worker design. This is source/API and user-task evidence, not a new runtime
failure or an implemented feature. It demonstrates why real programming exercises
matter beyond internal test coverage.

Resolution, 2 January 2027: **GAP-001 is resolved on next** through GI#1013.
Public scope/task/channel/map operations, the streaming developer tool and
source/saved/installed workflows are implemented; the selected performance
scope is accepted. See the [owner acceptance](public-worker-pw6-acceptance.md#owner-acceptance-2-january-2027). Human examples acceptance and release
allocation are separate. The capability is not yet published.

The following initial classification is historical: **GAP-001** was Unclassified
for the non-alpha milestone,
with required-before-release proposed if general source-level concurrency is an
agreed release promise. At that checkpoint the owner had selected design work, not yet classified
its release necessity or accepted implementation. Its relevant scenario is a
streaming developer tool using public workers without native glue. Acceptance
would require the selected public contract and complete source/saved/installed
workflow with bounded failure handling and cleanup. The separate worker issue
owns implementation assessment; the current crawler remains credited, and other
GI#310 batches need not wait for this gap.

GI#310 owns this curriculum and six-application portfolio. GI#410 remains historical
candidate coordination; it is not a second checklist for the same applications.
Coordinate with documentation, API-reference, style and source-readability work
without making completion of those umbrella programmes a dependency. Existing
accepted work remains credited. This programme does not reopen alpha.17 acceptance.

Each public API/syntax change should identify catalogue entries it affects. At
release preparation, verify supported versions and installation commands, refresh
embedded outputs from canonical fixtures and retire obsolete variants explicitly.
The website will need a curriculum landing page, task/API indexes and application
walkthroughs once corresponding batches are ready. Record that handover here;
no website or article publication is authorised by this plan. Existing published
articles are not changed silently.

## Independent design review, 31 December 2026

Review of revision `40e579c7` found one required correction: JSON encoding is
already public and used by the typed HTTP contract. The inventory now credits
that implementation and calls for teaching its limits and explicit domain
conversion. It no longer treats an encoder as a missing capability. Two
recommendations are also incorporated: early discovery/adaptation replay in
B1/B2, and representative workload sizes and limits in application acceptance
records. No additional blocking design issue was identified. These are design
changes only; no application capability or execution result is claimed.

A2 records [GAP-009: per-origin pacing fairness](idiomatic-a2-catalogue.md#gap-009-per-origin-pacing-fairness).
A sustained same-origin concurrent fixture produced an explicit fetch deadline
while other requests progressed. The collector correctly retained partial results;
the owner subsequently selected a bounded library correction. The linked record
describes FIFO pacing, deadline/cancellation cleanup and four-worker capacity
acceptance. This does not accept other gaps or the whole examples programme.

1 January: GAP-007 adds [Map traversal and optional lookup](map-iteration-lookup.md)
and simplifies the grouped-order example without changing its report. This is
API follow-up, not an additional curriculum unit or human acceptance replay.
