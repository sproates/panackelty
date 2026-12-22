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

## Measurement and changes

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
workers by default and an explicit limit of one to four. It waits for all scheduled groups and fails
if any fails. The recovery script's 16 independent assertion blocks are selected
separately rather than leaving one long serial task. Existing source/saved
execution, pinned corpora, oracle mutations, negative cases and native ownership
checks remain. Other functional groups retain
their serial recipe. Existing focused parent commands remain available.

## Acceptance evidence

The local diagnostic pass used an Apple M5 Pro with 18 cores and 48 GiB RAM.
Completed original-path measurements include 141 seconds for crawl HTTP, 75 for
the frontier, 215 for concurrent crawl, 438 for catalogue acceptance and 125 for
lifetime acceptance. These are separate group observations, not one uninterrupted
baseline. Many catalogue source invocations took about 30 seconds while saved
invocations took less than the whole-second timing resolution.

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

The [first complete hosted measurement](https://github.com/sproates/panackelty/actions/runs/50927069618)
uses the same executable head with the default two workers. Its Linux catalogue
case exposed a pre-existing wait that charged source compilation against the
partial-output wait. The fixture now signals receipt of the partial crawl request;
the test allows bounded source startup separately, then retains the original row
assertion and release handshake. The fixture's runtime response deadline is
unchanged. A failed run is not counted as complete acceptance or a speedup.
Hosted execution uses the same restricted native-tool
PATH as release validation. The preliminary hosted run 50925615348 was cancelled
when the long recovery script was split further; it is not final acceptance.
Scheduling, real-compiler reuse/invalidation, routing/partition and workflow
contracts pass locally. No hosted speedup is claimed until the final run completes.
The historical whole-project budgets and wider GI#106 acceptance remain separate.

No installed API, release asset or website content changes are required.
