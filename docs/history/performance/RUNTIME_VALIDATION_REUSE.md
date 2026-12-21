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

The local comparison retains the validated native toolchain and executes all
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

A Make pool schedules the same assertions in 34 independent units, with two workers by default
and an explicit limit of one to four. It waits for all scheduled groups and fails
if any fails. The recovery script's 16 independent assertion blocks are selected
separately rather than leaving one long serial task. Existing source/saved execution, pinned corpora, oracle mutations,
negative cases and native ownership checks remain. Other functional groups retain
their serial recipe. Existing focused parent commands remain available.

## Acceptance evidence

Measurement and complete affected-group execution are in progress. Scheduling
contracts and real-compiler reuse/invalidation tests pass locally. No hosted
speedup is claimed until the changed runner executes on hosted runners. The
historical whole-project budgets and wider GI#106 acceptance remain separate.

No installed API, release asset or website content changes are required.
