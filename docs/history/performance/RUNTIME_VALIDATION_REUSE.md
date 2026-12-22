# Runtime validation reuse and scheduling

22 December 2026. GI#106, under the standing performance work RM#123.
The owner requested measurement of the three largest groups in alpha.17 release
validation, followed by compilation reuse and parallel scheduling without losing
coverage. This is a validation-harness improvement; compiler, VM, parser and
crawler implementations are unchanged.

## Hosted baseline

[Run 50880533106](https://github.com/sproates/panackelty/actions/runs/50880533106)
passed on candidate `564bb5b7eae932053ae87109084b3c610f24bd06`, subsequently
promoted through PR #945. Its archived `validation-profile.tsv` files record:

| Phase | macOS arm64 seconds | Linux x86_64 seconds |
| --- | ---: | ---: |
| Complete restricted runtime suite | 8,843 | 7,391 |
| Functional phase | 7,954 | 6,769 |
| HTML document group | 2,734 | 2,394 |
| Worker/crawler group | 1,943 | 1,649 |
| End-tag/recovery group | 1,244 | 1,083 |

The three groups account for 5,921 seconds, or 74% of the macOS functional
phase. Parent and child profile rows overlap; nested crawl rows are not added
again. These figures are validation timings, not application benchmarks.

## First-batch measurement and changes

The local diagnosis retains the validated native toolchain and measures the
three original groups with per-invocation timing. Source calls include compilation
and execution. Explicit compile calls and saved-bytecode calls expose how much
work remains after compilation. Timing preserves program streams, input, arguments
and status; expected failures remain assertions in their owning suite. Long-lived
HTTP peers terminated by cleanup are excluded from completed-call totals.

Two existing behaviours prevent useful reuse. The whole-program cache has one
slot, so switching programs evicts the previous artifact. Several crawler and
public-HTML tests put caches inside `build/`, where the compiler correctly refuses
reuse because that directory is inside the source root. Child suites also create
new caches and discard opportunities to reuse common example/server entry points.

The new test launcher selects a separate cache directory for each source/project
entry under one private temporary directory outside the checkout. The existing
compiler still validates content, imports, project descriptors and toolchain
identity and verifies reused bytecode. It caches no program results and introduces
no persisted or downloaded CI cache. Concurrent writes use the existing atomic
compiler cache protocol; invalid or mismatched data falls back to compilation.

A Make pool schedules the same assertions in 34 independent units, with two
workers by default and an explicit limit of one to four. It waits for all scheduled
groups and fails if any fails. The recovery script's 16 independent assertion
blocks are selected
separately rather than leaving one long serial task. Existing source/saved
execution, pinned corpora, oracle mutations, negative cases and native ownership
checks remain. Other functional groups retain
their serial recipe. Existing focused parent commands remain available.

## Acceptance evidence

The local diagnostic pass used an Apple M5 Pro with 18 cores and 48 GiB RAM.
Completed original-path measurements include 141 seconds for crawl HTTP, 75 for
the frontier, 215 for concurrent crawl, 438 for catalogue acceptance and 125 for
lifetime acceptance. These are separate group observations, not one uninterrupted
baseline. Many catalogue source invocations took about 30 seconds, while many
saved invocations recorded zero or one second at the timer's one-second resolution.

The initial editable timing launcher was changed while running, invalidating
three diagnostic jobs. Successful observations were retained, unfinished portions
were resumed with a frozen launcher, and remaining repeated document measurements
were stopped once the cost was established. Invocation-level supervision also
changed the PID hierarchy expected by the lifetime test. Its successful replay
uses suite-level timing with the original process tree. None of those interrupted
or failed diagnostic runs is counted as a complete acceptance pass.

Project reuse has a remaining limit: a traced cold catalogue compilation reports
`miss` and `stored`, and the next project check reports `hit`, but project source
loading/parsing still runs before that lookup. Standalone programs have an earlier
validated-input path. This batch does not add a project fast path or replace source
invocations with saved-bytecode invocations to hide that cost. Further improvement
would require a separately reviewed compiler change preserving package confinement
and dependency invalidation.

Complete local execution on `f4a5fc0f` passed all 34 units with three workers in
1,066 seconds (17m46s), or 1,073 seconds including refreshed prerequisites and the
real-cache regression. The individual unit durations sum to 3,080 seconds; that
sum includes concurrent work and is not elapsed time. Catalogue acceptance took
437 seconds, compared with 438 seconds in its earlier local observation, so it
does not demonstrate a per-suite improvement. The local observations are not a
controlled before/after benchmark or a substitute for hosted evidence.

The [first hosted measurement](https://github.com/sproates/panackelty/actions/runs/50927069618)
uses the same executable head with the default two workers. Its Linux catalogue
case exposed a pre-existing wait that charged source compilation against the
partial-output wait: completed project calls took 72–75 seconds, longer than the
nominal 60-second wait. The catalogue suite passed on macOS in that run. The
superseded run was stopped after preserving its invocation evidence.

The fixture now signals receipt of the partial crawl request;
the test allows bounded source startup separately, then retains the original row
assertion and release handshake. The fixture's runtime response deadline is
unchanged. A failed run is not counted as complete acceptance or a speedup.
The corrected catalogue suite passed its complete local source/saved replay in
455 seconds; this is acceptance evidence, not a matched speed comparison.
The [corrected hosted measurement](https://github.com/sproates/panackelty/actions/runs/50931578459)
executed all affected groups on `183886eb` with two workers and the release jobs'
restricted native-tool PATH. Every unit and the parent target recorded status 0
on both platforms:

| Platform | Serial reference | Two-worker elapsed time | Reduction | Successful units |
| --- | ---: | ---: | ---: | ---: |
| Linux x86_64 | 5,126s (85m26s) | 2,653s (44m13s) | 48.2% | 34/34 |
| macOS arm64 | 5,921s (98m41s) | 3,529s (58m49s) | 40.4% | 34/34 |

These are elapsed times for the three groups, excluding native preparation and
the real-cache regression, which add 30 seconds on Linux and 38 on macOS. The
individual unit durations sum to 5,258 seconds and 6,997 seconds respectively.
The demonstrated gain comes from overlapping execution; neither platform shows
a reduction in summed unit duration. These single observations use different
hosted instances from the reference, not controlled repeated cohorts. No compiler
or whole-release-pipeline speedup is inferred.

The macOS job reached its original 60-minute backstop just after completing the
tests. Its log contains all 34 successful completion lines and the restricted
target's final success message at 01:05:56 UTC, followed by cancellation at the
job boundary. Both archived parent profile rows have status 0. The job itself is
therefore **cancelled**, not green; its complete test results are retained as
evidence rather than discarded or described as a successful workflow run.

The manual workflow now allows 150 minutes for a serial measurement and 90 for
two to four workers. The earlier 60-minute bound could not accommodate even the
known serial reference. Configuration contracts check the revised backstops;
they change no test assertion, runner command or measurement threshold. This
configuration correction and final documentation reuse the complete target
execution on `183886eb`, with normal exact-head integration checks still required.

Scheduling, real-compiler reuse/invalidation, routing/partition, workflow and
documentation contracts pass locally. The preliminary hosted run 50925615348
was cancelled when recovery scheduling changed; it is not acceptance evidence.
The historical whole-project budgets and wider GI#106 acceptance remain separate.

No installed API, release asset or website content changes are required.

## Prepared-program follow-up

The owner requested another reduction after PR #946: 44–59 minutes for these
three groups is still too long. The working target is under 15 minutes on hosted
runners. This is a target for investigation, not a new acceptance threshold or a
claim that the wider GI#106 work is finished.

The retained macOS invocation records explain the next change. Completed source
calls total 2,881 seconds, project `run` calls 2,311 seconds, explicit compilation
1,337 seconds and saved-bytecode execution 126 seconds. These are summed invocation
durations, not elapsed time; parallel work overlaps and terminated peers are
excluded. Catalogue project execution alone accounts for 1,154 seconds across
17 calls. Identifier extraction takes 485 seconds across seven project calls.

The follow-up shares one fresh compilation across 36 HTML assertion, corpus and
profile modules. Each selected suite still executes in its own process through
the source launcher and verified saved bytecode. Existing test functions and
oracle expectations remain authoritative. Corpus/profile runners receive explicit
arguments; their standalone main functions pass the original host arguments.
Reversing that mechanical wrapper change reproduces each original file exactly.
Direct leaf scripts retain standalone entry-point compilation; the group-level
`RUNTIME_VALIDATION_PREPARED=0` switch provides the same path for compiler/import
investigations. The shared artifact is private to one run, with no persisted
cache or assertion-result reuse. Mutated compiler fixtures are excluded.

Catalogue, product and identifier extraction retain explicit project-source
success and failure checks, while their complete behavioural matrices run from
freshly compiled bytecode. This follows the existing nested-section acceptance
pattern. Every distinct input, golden output, error and streaming/server-state
assertion remains. Repeating every matrix cell through project loading is no
longer part of the claimed coverage; source integration and behavioural coverage
are recorded separately in the testing guide.

Validation covers selector inventory, runtime argument forwarding, failure
propagation, preparation/verification failures before scheduling, cleanup,
standalone fallback, the complete existing workload and both hosted platforms.
The complete group timing includes shared preparation. The first two-worker
measurement keeps the previous scheduling unchanged, so it distinguishes less
repeated work from additional parallelism.
Compiler, VM, parser, crawler and application implementations are unchanged.

On executable head `eb164db7`, all 34 units passed locally with two workers in
657 seconds (10m57s), including shared preparation. Their summed duration was
1,220 seconds. Catalogue acceptance took 115 seconds; the earlier local observation
was 455 seconds. The previous complete local group run used three workers, so
it is not a matched before/after elapsed-time comparison. Hosted two-worker
measurement is [run 50948184794](https://github.com/sproates/panackelty/actions/runs/50948184794).

Both hosted jobs passed, with all 34 units and both parent targets returning zero:

| Platform | Previous two-worker groups | Prepared two-worker groups | Reduction |
| --- | ---: | ---: | ---: |
| Linux x86_64 | 2,653s (44m13s) | 1,534s (25m34s) | 42.2% |
| macOS arm64 | 3,529s (58m49s) | 1,409s (23m29s) | 60.1% |

These group times include shared compilation. Native prerequisites and the cache
regression add 42 seconds on Linux and 27 on macOS. Summed unit durations are
2,830 and 2,635 seconds respectively. The same two-worker setting demonstrates
a reduction in repeated work, independently of the subsequent scheduling change.

Both platforms retain 92 completed source-program calls and 166 saved-bytecode
calls. Explicit compile calls fall from 61 to 26 because 36 compatible programs
share one compilation. Project `run` calls fall from 38 to 19 through the deliberate
application coverage split described above. Counts exclude terminated peers and
per-invocation instrumentation of the lifetime suite, as in the reference.
These are single observations on separate hosted instances, not repeated controlled
cohorts; their runner images and compiler versions match the previous measurements.

### Four-worker experiment and final decision

[Run 50950030453](https://github.com/sproates/panackelty/actions/runs/50950030453)
tested executable head `3d2ec057`. It separated recovered preparation and
nested-section acceptance from the public-handle unit, producing 36 scheduling
units for the same assertions, started long applications first and used four
workers. macOS passed all 36 units in 1,263 seconds (21m03s), with 4,237 summed
unit-seconds. Its complete target took 1,306 seconds.

Linux failed the lifetime fixture before its first source-mode baseline checkpoint.
The source output was empty, and cleanup terminated the client. That wait includes
project loading/compilation before the application can print its first checkpoint;
the nominal 90-second polling allowance does not distinguish those phases.
Other completed project calls in the same run took 172–184 seconds. This supports
startup contention as a plausible cause, but the log does not establish the exact
state of the timed-out process. It is not evidence of a leak or a completed
lifetime test. The other 35 scheduling units passed.

The failed Linux group took 1,634 seconds (27m14s), and its complete target took
1,676 seconds. This is **failed experiment evidence**, not an accepted timing or
a speedup. The two-worker configuration passed both platforms and was faster on
Linux even before accounting for the interrupted lifetime assertions. The modest
macOS gain does not justify adopting a configuration that failed on Linux.

The scheduling experiment is reverted: the final default and 34-unit arrangement
match the fully validated `eb164db7` execution. Shared HTML compilation and the
prepared application matrices remain. No lifetime assertion or timeout is relaxed.
Scheduler contracts additionally exercise the existing explicit four-worker option
and enforce the retained two-worker default. Larger settings remain diagnostic
options; higher-concurrency hosted acceptance is not claimed.

A separate local cold catalogue compilation took 31.16 seconds and reported
335,970,304 bytes maximum resident size on the M5 Pro. This single-process result
does not establish resource use or the failure's cause on a hosted runner.

Final self-review checked the unchanged Panackelty assertion bodies, exact selector
inventory, source/saved argument and failure forwarding, preparation/verification
failures, and source coverage boundaries. The retained runtime scripts match the
successful two-worker head, apart from equivalent formatting of the invocation
helper and catalogue shell script. Later changes strengthen harness contracts and
update documentation; they do not invalidate the complete two-platform execution.
Focused orchestration, routing/partition, workflow and documentation checks pass.
Exact-head integration checks remain required before merging.

The under-15-minute target is **not met**. Repeated HTML compilation has been
removed, but project loading and the remaining real compilation/privacy checks
still dominate. GI#106 remains open; this batch does not claim whole-release
pipeline timing or change its acceptance criteria.

## Earlier resolved-project lookup

The next bounded batch moves the whole-artifact lookup ahead of application
source parsing. It retains package-tool manifest/lock resolution and compiler
validation of the current descriptor, physical roots and toolchain. A successful
compilation records its source paths; reuse rereads every source through the
existing confined package reader and reconstructs the content key with the exact
descriptor. Changed imports, dependencies, exports or root identities miss and
return to normal loading. Library-only checks and rich tooling are unchanged.

This is an extension of the existing private local compilation cache, not a
separate compiler or linker. It caches no test result and introduces no new
bytecode format. The same input-cache switch disables early lookup for matched
comparisons. The acceptance scope is warm-project timing, cache invalidation and
confinement, compiler fixed-point verification and the affected validation groups.

The local matched catalogue comparison uses the refreshed compiler on the same
M5 Pro, a disposable installed-layout prefix and one private cache. After one
cold build, three alternating `PANACKELTY_COMPILE_INPUT_CACHE=0` and `=1`
compilations produce byte-identical output. No compiler build or other validation
job runs alongside these samples:

| Operation | Elapsed seconds |
| --- | --- |
| Cold compilation | 33.07 |
| Parsed warm hit, early lookup disabled | 27.73, 33.31, 27.37 |
| Early warm hit | 0.27, 0.26, 0.26 |

The median warm comparison is 27.73s against 0.26s. It measures this project,
including launcher and package preparation, not total validation or cold-build
performance. The initial overlapping-build observation is not used for this
comparison. The standard-library artifact and three fresh compiler stages match
at the refreshed fixed point. All 41 compiler-driver assertions pass. Focused
cache regressions cover descriptor/lock changes, changed dependency contents
with restored timestamps, transitive imports and deletion, exact diagnostics,
private-cache placement, symlink substitution, physical-root replacement and
corrupt-ledger fallback. All 48 cache regression cases pass locally.

[Hosted run 51010578282](https://github.com/sproates/panackelty/actions/runs/51010578282)
passes both platforms on `d32f8a9431245e0dbaeda0dcdef2a8e3db419d65`. Every one of the
34 units and each parent target returns zero. The additional complete cache
regression suite passes on both platforms after the measurement:

| Platform | Previous two-worker groups | Earlier project lookup | Reduction |
| --- | ---: | ---: | ---: |
| Linux x86_64 | 1,534s (25m34s) | 614s (10m14s) | 60.0% |
| macOS arm64 | 1,409s (23m29s) | 849s (14m09s) | 39.7% |

These elapsed group times include shared preparation. Native prerequisites and
the validation-cache regression bring the restricted targets to 639s and 887s;
the subsequent cache-harness steps add 17s and 27s respectively. Summed unit
durations are 1,068s and 1,476s, not elapsed time. The invocation inventories
remain 92 source, 166 saved-bytecode, two check, 19 project-run and 26 explicit
compile calls on each platform. No assertions or scheduled units were removed.

Summed project-run time falls from 1,037s to 77s on Linux and 965s to 107s on
macOS. Other invocation timings also vary between hosted instances, including
unchanged saved-bytecode execution. The runner images and compiler versions match
the previous observations, but these remain single hosted observations, not
controlled repeated cohorts or a whole-release-pipeline benchmark. The matched
local toggle comparison separately establishes the early-lookup benefit.

The under-15-minute investigation target is met for these three groups on both
platforms. Wider GI#106 acceptance remains the owner's decision; this does not
declare all validation performance settled. The bounded implementation is
complete, with no separate-compilation redesign, additional worker scheduling,
relaxed timeout or bytecode-format change. Final documentation and changelog
updates reuse this exact executable evidence and require only focused checks
and normal integration gates. Delivery is through PR #948 into `next`; no release
or website is published.
