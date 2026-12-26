# Validation cost diagnosis, 26 December 2026

GI#106 remains open. The owner selected a bounded investigation after merging
the HTTP startup improvement in PR #977, with no full verification. The target
remains complete release validation below 30 minutes without losing coverage.
This record separates existing hosted evidence, a focused local experiment and
the proposed next implementation. It does not claim that target is achieved.

## Existing hosted evidence

[Nightly run 51931557330](https://github.com/sproates/panackelty/actions/runs/51931557330)
tested source `54ff91612c6d39945d9ef6d22febb9fad4a593a5`. Its Ubuntu 24.04
full-Linux runtime job and macOS arm64 runtime job passed. Their archived profile
rows give these inclusive elapsed times, in seconds:

| Scope | Linux x86-64 | macOS arm64 |
| --- | ---: | ---: |
| Complete runtime validation | 2,585 | 3,699 |
| Functional phase | 1,862 | 2,813 |
| Existing parallel group, including preparation | 540 | 842 |
| Remaining serial HTML groups combined | 685 | 1,075 |
| Other functional work, by subtraction | 637 | 896 |
| Outside the functional phase, by subtraction | 723 | 886 |

The successful job durations including setup/upload were 2,620 and 3,717 seconds.
Runtime is the longest successful validation job in this run; the longest
successful compiler job is 1,147 seconds. Job durations are not summed as if
concurrently running jobs were serial release time.

The Ubuntu 22.04 package-runtime job failed at the crawler assertion investigated
in PR #976. Its incomplete timing is excluded from this successful baseline.
That failure remains unresolved pending a run with the new diagnostics.
No new hosted run was launched for this investigation.

Serial HTML rows, all direct children of the functional phase:

| Group | Linux seconds | macOS seconds |
| --- | ---: | ---: |
| Tree, including real-site and additional corpus children | 288 | 456 |
| Text | 81 | 146 |
| Attributes | 92 | 141 |
| Topology | 47 | 71 |
| Page structure | 42 | 65 |
| Script | 40 | 64 |
| Open tags | 38 | 64 |
| References | 52 | 60 |
| Tokenizer | 5 | 8 |

Parent and child rows overlap. The parallel group's `html-handles` and
`crawl-worker-http` children are substantial (237/401 and 138/239 seconds), but
they are already included in its 540/842-second elapsed time. Likewise, the
263/273-second nested runner observation is included in native-oracle and
native-contracts parents. Adding these rows would exaggerate potential savings.

## Dependency and reuse boundary

`functional-impl` runs the existing shared HTML/worker pool, then resumes serial
HTML scripts. Those serial scripts do not import the shared HTML test driver.
Their private compiler caches reuse an immediately repeated entry, but the
single cache slot can be displaced by another test before a source-mode negative
case returns to the first entry. Child suites also create their own cache scope.

`tests/validation_panack.sh` already provides independent disposable cache slots
per entry. `tests/run_validation_groups.sh` uses it inside the existing pool, but
the remaining serial HTML recipes invoke their scripts directly. This makes an
extension of the proven mechanism a narrower candidate than another compiler
change or increasing worker count. The earlier four-worker scheduling regression
remains relevant; this investigation does not repeat it.

The observed hosted source predates #976 and #977, but the selected HTML scripts,
compiler, parser and cache launcher match the investigation baseline
`2e526f33bde2917ed7957e872143ba3cfec6edc8`. Their focused comparison therefore
does not mix a compiler or parser implementation change into cache behaviour.

## Goal and limits

Even eliminating all serial HTML time, an impossible upper bound rather than a
forecast, leaves 1,900 seconds on Linux and 2,624 seconds on macOS. This work alone
cannot establish the under-30-minute goal. After the bounded HTML batch, the
remaining functional work and native/oracle path need reassessment from fresh
profiles. Archive reuse can shorten release retries separately; it does not
reduce a required fresh validation run.

No assertion result is cached. Source/verified-bytecode execution, pinned corpora,
negative oracle checks, diagnostics, failure propagation and content-based
invalidation remain acceptance requirements. Linux/macOS measurements are single
hosted observations, not controlled repeated performance cohorts.

## Focused local experiment

The experiment runs `tests/html_tree.sh` twice, including its real-site snapshots
and additional corpus child scripts. The baseline uses the scripts' existing
single-slot caches. The candidate only sets `PANACK_VALIDATION_CACHE_ROOT` for
the existing launcher, which overrides those per-script slots with per-entry
slots outside the checkout. No script body, assertion, compiler, VM or parser
changes. Both runs start with fresh temporary caches, execute serially on the same
host and use the same optional invocation timing. The two-run ceiling is 15
minutes; no aggregate suite or new hosted validation is started.

Host: Apple M5 Pro, macOS 26.5 (25F71), arm64. Source baseline is `2e526f33`.
The source CLI reports alpha.19 / bytecode 10. VM SHA-256 is
`3d80a8dc6b195270d645e7087f68decbe0c223da6c036ddb8c507c83b0f68aac`;
compiler seed SHA-256 is
`00cd3672d9121125858b35e27aad29c8dc6e68effff2d6d3d5521e4aba4c04df`.
These identify the local tools, not a claim about an unmodified signed archive.

From the repository root, create separate fresh external directories for each
run's `calls` and for the candidate's `cache`. The matched commands are:

```sh
env PANACK_BIN="$PWD/tests/validation_panack.sh" \
    PANACK_VALIDATION_COMMAND="$PWD/bin/panack" \
    PANACK_VALIDATION_CALLS=/absolute/baseline/calls \
    /usr/bin/time -p sh tests/html_tree.sh

env PANACK_BIN="$PWD/tests/validation_panack.sh" \
    PANACK_VALIDATION_COMMAND="$PWD/bin/panack" \
    PANACK_VALIDATION_CALLS=/absolute/candidate/calls \
    PANACK_VALIDATION_CACHE_ROOT=/absolute/candidate/cache \
    /usr/bin/time -p sh tests/html_tree.sh
```

`PANACK_VALIDATION_CACHE_ROOT` was unset in the baseline's inherited environment.
The suite itself still selects its original fresh caches. Invocation records
have one-second resolution, whereas `/usr/bin/time -p` records the enclosing
elapsed duration to hundredths. Expected nonzero oracle outcomes are asserted
by the suite; they are not failed acceptance runs. Native bytecode verification
and shell checks also execute, although they are outside the launcher's call
records. This one local pair is a feasibility observation, not a distribution,
hosted speedup or prediction of whole-validation duration.

Both complete runs passed. Elapsed time fell from **236.91 to 182.72 seconds**,
a 54.19-second (22.9%) reduction. Each made 25 timed launcher calls, with the
same entry/operation/status inventory after normalising temporary artifact paths.
The complete suite output matched byte for byte. The invocation records show:

| Invocation kind | Calls in each run | Baseline summed seconds | Per-entry cache summed seconds |
| --- | ---: | ---: | ---: |
| Standalone source | 8 | 200 | 136 |
| Project source run | 2 | 33 | 44 |
| Explicit compile | 5 | 2 | 0 |
| Saved bytecode | 10 | 2 | 2 |
| Total | 25 | 237 | 182 |

These serial call sums differ slightly from enclosing elapsed time because of
one-second rounding and uninstrumented shell/verification work. A zero means
less than the timer's useful resolution, not zero CPU work.

The source-mode wrong-oracle return to `html_tree_corpus` fell from 29 to 0
seconds. The corresponding displaced `html_extended_corpus` call fell from 38
to 1 second. Other first-compilation timings varied: the real-site project's
initial source invocation rose from 32 to 43 seconds. Those slower observations
are retained; the result is not a claim that every call became faster.

After the candidate completed, a separate trace on the retained tree-corpus cache
reported `compile cache: source inputs hit` and still returned the expected
`Tree oracle mismatches: 1` failure. The existing real-compiler
`tests/validation_cache_test.sh` also passed alternating-entry reuse, dependency
invalidation and invalid-source refusal. No assertion-result reuse is involved.

The candidate's five initial source/project invocations sum to 178 seconds out
of 182 recorded seconds. Per-entry caching removes repeat work, but it cannot
avoid compiling each distinct entry once. This is the evidence for extending
the existing shared preparation mechanism in the proposed batch. The experiment
itself changes no production or validation code and does not apply the candidate
environment to ordinary CI.

## Proposed implementation boundary

The next candidate is one substantial harness-only batch covering the eight
remaining costly serial HTML groups: references, text, script, open tags, tree,
topology, attributes and page structure. The cheap tokenizer group need not
change merely for uniformity.

1. Give these scripts the existing per-entry disposable cache, including their
   nested scripts and project consumers. Preserve direct standalone invocation.
2. Extend the existing shared HTML validation program to compatible assertion
   and corpus modules, using mechanical entry wrappers with unchanged arguments
   and output. Project examples retain their project boundary and explicit source
   success/failure checks; do not force them into an incompatible shared import.
3. Schedule independent leaves through the established two-worker pool. Keep
   corpus/oracle inventories, source and verified saved-bytecode observations,
   error-stream checks and the standalone/preparation-disabled route. Record
   every changed execution mapping; sharing code preparation is not permission
   to replace source integration with saved-only checks.
4. Run the affected cache invalidation, shared-driver and scheduling contracts,
   then the complete affected HTML workload locally and on Linux/macOS. Include
   preparation in elapsed time and report summed work separately from wall time.
   No full verification is required solely to evaluate this bounded batch.

The acceptance decision is whether this retains the covered behaviour and gives
a useful measured reduction. Do not expand into compiler optimisation, persisted
CI caches, extra workers or reduced assertions if the batch disappoints. Record
the result and reassess. The remaining whole-validation goal needs a subsequent
ordinary complete profile; it is not a reason to run the full suite now.

The strongest alternative is the nested native-oracle runner, which costs
263/273 seconds inside an already larger parent. It remains worth reviewing,
but the unshared HTML preparation has a larger identified cost and an existing
tested reuse mechanism. Application-launch improvements are useful for users,
but their scale is too small to explain the tens of minutes still at issue here.
