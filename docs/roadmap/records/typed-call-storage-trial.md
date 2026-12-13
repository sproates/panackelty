# Reusing storage for typed calls

GI#789 and GI#263, 13 December 2026. The [compiler profile](compiler-profile-after-variant-matching.md)
estimated that five block sizes could serve 79.7% of fresh calls in a
typed compiler build. This trial measures the effect on execution time.

## What changed

The trial kept one empty allocation for each size from one to five
handle slots. Each schema budget could retain up to 320 bytes on this
Mac, plus five pointers and two counters in its header. A budget can
serve several owners. Clearing the whole block after releasing every
handle allowed reuse across those owners. Calls still resolved their
own signatures and validated their arguments. Existing sharing of live
calls was unchanged. A closure holding a reference prevented recycling.

Retained bytes counted against the limit. A request that would exceed
it discarded empty blocks and retried the quota check. The reported
live usage excluded those blocks. The first prototype retained storage
after the last call ended, which broke four fault tests. The measured
revision drained storage on final call release, failed resolution,
budget closure and teardown. This changes the availability of blocks
relative to the original simulation.

## Compiler builds

Six rounds alternated the order of baseline and trial for both compiler
encodings. Each fresh process ran at a fixed executable path and built
the same frozen compiler source into the v9 reference seed. Baseline
was the development VM at 18afb928. The table gives medians, followed
by the individual trial minus baseline differences. Wall and CPU times
are seconds, peak RSS is MiB and instruction and cycle counts are billions.
All runs were retained. No warmup or local compilation cache was used.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v9 | base | 13.825 | 13.535 | 563.906 | 318.221 | 58.683 | n/a | n/a |
| v9 | candidate | 13.800 | 13.455 | 561.594 | 318.329 | 58.451 | 0.01 / -0.03 / 0.00 / -0.05 / -0.05 / 0.61 | 0.09 / -0.05 / -0.01 / -0.11 / -0.10 / 0.33 |
| v10 | base | 14.895 | 14.560 | 554.906 | 350.358 | 63.611 | n/a | n/a |
| v10 | candidate | 14.935 | 14.635 | 548.211 | 346.634 | 63.567 | -0.02 / 0.29 / -0.06 / -0.03 / -0.45 / 0.14 | -0.05 / 0.27 / -0.01 / 0.09 / -0.46 / 0.22 |

The typed compiler retired fewer instructions in all six comparisons.
The paired median saving was 3.700 billion, about 1.1% of the baseline.
Wall time improved in four pairs by a median of 0.025 seconds across
all six. CPU time improved in three and its paired median rose by
0.040 seconds. The median paired change in peak RSS was -6.820 MiB.
The difference between the two wall medians was +0.040 seconds.
Pairing and taking medians in the opposite order give different signs.

V9 had a paired median wall change of -0.015 seconds. Its largest
increase was 0.61 seconds. The typed wall median was 7.74% above v9
on the baseline and 8.22% above v9 on the trial.

## Saved programs

These are median paired changes in four alternating comparisons per
workload and encoding. All 32 outputs matched the saved transcripts.

| Encoding | Workload | Wall | CPU | RSS | Instructions | Wall changes |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| v9 | retention | 0.040 | 0.015 | -0.023 | -0.153 | 0.10 / 0.02 / 0.06 / -0.14 |
| v9 | arrays | 0.000 | -0.005 | -0.016 | 0.000 | -0.01 / 0.01 / 0.14 / -0.12 |
| v10 | retention | -0.005 | 0.000 | -0.094 | -0.037 | 0.00 / -0.02 / 0.04 / -0.01 |
| v10 | arrays | -0.005 | 0.000 | -2.859 | 0.014 | -0.01 / 0.02 / 0.00 / -0.03 |

## Same executable

A separate diagnostic VM selected retention at budget creation. Both
modes included the new accounting and allocation code. Disabling
retention made every final release free the block. Six pairs alternated
which mode ran first. This isolates reuse within the modified VM.
The ordinary comparison above includes the cost of adding that machinery.

| Compiler | Mode | Wall | CPU | RSS | Instructions | Cycles | Paired wall changes | Paired CPU changes |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| v10 | base | 15.345 | 15.060 | 546.688 | 352.016 | 64.922 | n/a | n/a |
| v10 | candidate | 15.210 | 14.870 | 548.313 | 348.845 | 64.104 | -0.07 / -0.37 / -0.10 / 0.13 / -0.24 / -0.32 | -0.07 / -0.30 / -0.19 / 0.15 / -0.28 / -0.35 |

With reuse enabled, wall and CPU times both improved in five pairs.
The paired median savings were 0.170 seconds elapsed, 0.235 seconds
of CPU time and 1.002 billion cycles. Both modes ran at a different
time from the ordinary comparison. The difference between the two
experiments cannot be attributed to bookkeeping alone.

## Decision

Keep the current allocator. Reuse helps within the diagnostic executable,
but the complete change showed little elapsed benefit and mixed CPU
results. The [earlier fixed block trial](typed-call-cost.md#rebuilding-after-final-release)
also reduced instructions without a convincing timing benefit. The
extra quota checks across schema allocation paths need a stronger case.

Profile CPU cycles alongside instructions for calls, record construction
and returns before selecting another change. Compare those estimates
with whole-process cycle counts, and check sensitivity to measurement
overhead and scheduling. This should help distinguish frequent operations
from expensive ones. Performance and memory acceptance remain open.

The trial and its dedicated test were removed. Only the evidence and
progress records changed, so the full product suite was not run.
There is no website impact because runtime and language behaviour are
unchanged.

## Follow-up

The [cycle profile](typed-compiler-cycle-profile.md) measured a 7.04% typed wall
time gap. Arrays with a nominal leaf accounted for 2,273,615 of
3,391,470 dependency walks. Test direct ordering for that case next.
Performance acceptance remains open.

## Validation and local evidence

The revised prototype passed all 178 native VM contracts. A further
fault test checked that a nested call could use a released block with
the allocator set to fail, that failing result resolution rolled back
after reuse, and that a larger call could reclaim storage at its exact
limit and fail cleanly one byte below it. The native fault suite
reported 6,469 allocation failures checked. Both diagnostic modes
passed the native module checks. All 36 compiler outputs matched the
reference byte for byte.

SHA-256 digests identify the temporary files under /tmp/call-reuse.

~~~text
cdfa55a67379cd05aa7e78d964adc7b8d611a5d1919f017b7c54774d9bb312e0  base
03bc029d6748c0e3cb2e37504b753d77c183563e27e27b2e9bc3f97fb596a520  candidate
8618aba3554c80a27c18e1a89fe8687a3e2d0996b56bce441b606bc4b225edc9  toggle
310f4d42128b718efc2fde9cbfc8191081c8b015bacb482f43545c28fa71b1f7  trial.patch
1768645fe1a49f410d800d71751d6d2390418e5e5bee29005087c041916fa460  ordinary/report.json
231551c43ee7281856e8c9ed89c9fdee7853ab09a825cb0e28efc454b4a471be  saved-pairs/report.json
cd24de2db59b6f122589264b9395324c74db0fda8d7bc0e38d87a79f8f2e4bf7  controlled/report.json
~~~
