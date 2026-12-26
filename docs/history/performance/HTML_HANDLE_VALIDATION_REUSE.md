# Bounded HTML handle-suite optimisation

26 December 2026. This follows the merged eight-suite reuse batch in PR #979.
The owner requested a bounded optimisation with focused checks and no full
verification. Parser, compiler, VM and installed-tool behaviour are outside scope.

## Evidence and boundary

The retained focused run, [51970687755](https://github.com/sproates/panackelty/actions/runs/51970687755),
records HTML handles at 434 seconds on Linux and 420 seconds on macOS. On Linux,
five independent initial compilations account for 395 seconds: ownership (77),
product extraction (80), section extraction (80), and two expected privacy
failures (79 each). This identifies preparation and serial scheduling, rather
than assertion execution, as the first bounded target.

The selected implementation has two parts:

- Include the unchanged ownership evidence body in the existing shared HTML
  program. The native harness consumes its original typed result through a named
  function; standalone compilation keeps the original `main` entry point.
- Schedule values/ownership, privacy, product extraction, recovered preparation
  and nested-section extraction as five independent leaves in the existing
  two-worker pool. Keep a standalone aggregate for the same complete workload.

The two privacy failures remain together, including their rewrite of the same
fixture and refusal to emit bytecode. Product and section examples retain real
project loading, imports, source success/failure checks, verified saved bytecode
and their complete output/error matrices. No project boundary is replaced by a
shared test import. No production cache, compiler change, extra worker or removed
assertion is part of this batch.

If sharing ownership and exposing independent scheduling do not produce a useful
reduction, record that outcome and stop this batch. The remaining distinct
project/privacy compilations are not permission to expand into compiler caching
or production API restructuring.

## Acceptance

Compare the complete old aggregate with the five-leaf candidate on the same Mac,
including fresh shared preparation and disposable per-entry caches. The baseline
executes the original serial aggregate; the candidate uses the already accepted
two-worker limit. Report elapsed time and CPU time separately, since scheduling
can reduce elapsed time without reducing total compilation work.

Check the standalone ownership path, all five real leaves, exact scheduling and
aggregate inventories, failure propagation, shared-driver dispatch, workflow
routing, and documentation. The focused hosted `handles` selection must pass
on Linux and macOS. Reuse the preceding full HTML selection for unchanged leaves;
this batch does not require another complete HTML or whole-project run merely
to refresh those results. Record actual results and limitations below.

GI#106 and whole-validation performance acceptance remain open.

## Local results

The complete baseline at `4d152ef146f7a04ce2d1dfbc712af84ea3a9da9f` passed. The
five-leaf candidate also passed, with fresh shared preparation included in both:

| Complete local workload | Wall | User CPU | System CPU |
| --- | ---: | ---: | ---: |
| Original serial aggregate, shared preparation and per-entry cache | 241.95 s | 238.23 s | 1.98 s |
| Five independent leaves, shared ownership, two-worker pool | 133.18 s | 197.48 s | 2.25 s |

This single development-Mac pair saves 108.77 seconds (45.0%) elapsed and 40.48
seconds (16.9%) combined CPU. Preparation itself varied from 53 to 44 seconds;
the pair is evidence of a useful reduction, not a stable percentage guarantee.
Scheduling and sharing are measured together. The old separate ownership compile
cost 31 seconds locally and is absent from the candidate invocation inventory.
Privacy remains two real failed compilations; both examples still compile through
their real project descriptors. No negative outcome or assertion result is cached.

The candidate's five leaf times were values/ownership 10s, privacy 68s, products
33s, recovered preparation 10s and sections 36s. These overlap and must not be
summed as elapsed time. The privacy compilations remain the largest leaf; further
compiler work is outside this batch.

The first exported ownership wrapper failed compilation because its HTML import
was private. The fixture now re-exports that import and the shared driver's
native-only entry remains private. Standalone compilation, bytecode verification
and all native ownership assertions passed after correction. The candidate then
passed the same native assertions through the shared entry, including the same
9839-byte snapshot observation. Failed attempts are not timing acceptance.

Reversing the import/record/function visibility and entry wrapper reproduces the
original ownership program byte for byte. Product and privacy assertion blocks
are byte-identical to the old aggregate; recovered-preparation and section files
are unchanged. The values source/saved comparisons and all native assertions are
retained. The C harness changes only entry selection, keeping standalone `main`
as its default and requiring the selected function to exist.

Scheduling contracts passed with the hosted group/worker environment reproduced:
46 complete leaves, 40 HTML leaves, five handle leaves, exact-once execution,
worker limits, failure propagation, cache cleanup and standalone aggregate
inventory/failure checks. Shared CLI dispatch and workflow YAML contracts passed.
The shared program has 54 imported test modules: 53 CLI selectors plus one native
ownership entry. No source-coverage percentage or parser acceptance claim changes.

## Hosted acceptance and delivery

[Run 51976911944](https://github.com/sproates/panackelty/actions/runs/51976911944)
passed on code revision `ef1bb5db4dd0c75bd253bebcda02d951b216f565`. Both
artifacts record `group=handles`, `workers=2`, `reuse=1`, and exactly five
successful leaf rows. Native ownership, project output/error matrices, both
privacy failures, recovered preparation, sections and cache invalidation passed.

| Hosted observation | Linux x86-64 | macOS ARM64 |
| --- | ---: | ---: |
| Five-leaf pool including fresh shared preparation | 332 s | 332 s |
| Clean selected target including native/tool prerequisites | 373 s | 374 s |
| Values/ownership leaf | 26 s | 38 s |
| Privacy leaf | 167 s | 168 s |
| Products leaf | 83 s | 81 s |
| Recovered preparation leaf | 18 s | 21 s |
| Sections leaf | 90 s | 78 s |

The selected target excludes workflow setup, scheduling contracts and the later
cache-invalidation check. Leaf timings overlap; they are not additive wall time.
These are current selected-workload observations, not a matched hosted comparison
with the earlier complete HTML run. They do not establish whole-validation timing
acceptance. Unchanged HTML evidence from PR #979 is reused.

PR #980 contains this bounded batch. The completion follow-up changes only
informational Markdown; documentation/link checks pass and code validation is
reused from the revision above. No full verification ran. GI#106 remains open.

PR #980 merged into `next` at `791ea55bec79b3a1eae9cb57e441336692ff5c8d`.
The integration tree exactly matches the reviewed PR head; focused validation
was reused without a full run.
