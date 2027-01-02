# Public-worker performance acceptance review

GI#1013, 2 January 2027. This is the requested bounded review of existing
measurements, not an optimisation batch or owner acceptance. The reviewed current
core baseline is `58832b03`, after the nightly contract correction. PW1–PW6
implementation and functional acceptance remain complete.

## Follow-up disposition

The [completed reproduction and correction](public-worker-subprocess-diagnosis.md)
addresses the concern below. Native host-completion notifications meet the
proposed practical-overhead and overlap budgets in focused Linux/macOS checks.
The owner accepted that scope on 2 January 2027 with the documented limits
and no further tuning. See the [owner acceptance](public-worker-pw6-acceptance.md#owner-acceptance-2-january-2027). The original review and samples
below are preserved as the basis for that bounded work.

## Original recommendation: fix before overall acceptance

Resolve the short-subprocess overhead observed in the hosted macOS developer-tool
comparison before accepting overall public-worker performance. Sixteen 4 KiB
`cat` transforms took 72.25 ms serially and 274.94 ms with one worker: an extra
202.69 ms, or 280.5%. All three repeated worker samples were slower than all
three serial samples. Four workers still took 102.19 ms, 41.4% longer than serial.

That is a practical application concern, beyond the expected cost of splitting
trivial arithmetic into messages. The measured pool has additional discovery,
channels, publication and reporting work, so the difference is whole-application
overhead, not a measured scheduler-only cost. It does not prove that process
launch, polling, snapshots or any other individual component is the cause.

Waiting work is already useful: four workers reduced the delayed-child workload
by about 3.5 times on both hosted platforms. Preserve that result and the completed
correctness, cancellation and installation evidence. The recommendation opens
one bounded performance follow-up, not another general compiler/VM investigation.
At this original review, GI#1013 stayed open; the later owner acceptance is
recorded above. No release, publication or stable installation change follows.

## Proposed budgets

These are engineering proposals informed by the existing baseline, not previously
agreed requirements or statistically established guarantees. Do not install them
as noisy CI timing assertions. Compare matched workloads on each platform; never
average a failing platform away.

| Case | Proposed criterion | Rationale and current evidence |
| --- | --- | --- |
| One-worker practical build | Added repeated-median elapsed time no greater than `max(25 ms, 20% of serial time)` for the fixed sixteen-file workloads. | Allows a bounded setup cost for short CLI jobs and at most one fifth extra time for substantial jobs. This is a first-version ceiling, not an optimisation goal. Hosted Linux `cat` narrowly fits; hosted macOS `cat` fails by a wide margin. Both delayed-child comparisons fit. |
| Useful overlap | Four workers take at most half the serial time **and** half the one-worker time on the fixed waiting workloads. | Requires a material gain without demanding ideal fourfold scaling. Existing native map waits and developer delayed-child results meet both comparisons. The one-worker comparison reduces reliance on macOS's unusually delayed serial timer path. |
| Tiny map convenience | At most 25 ms added median time for the complete 64-item map invocation, including VM startup, at W1 and W4. | A deliberately small CLI latency budget; no speedup is expected for tiny arithmetic. Existing local and hosted map observations fit. This is not a per-item, tail-latency or arbitrary-size-array promise. Use serial code for this workload. |
| Ownership and retained resources | No retained allocation/byte growth after teardown in the existing repeated instrumented cases; queues and live records remain within configured bounds. | Reuse PW1–PW5 correctness evidence. Runtime correctness is not traded for speed. Peak requested allocation is separate from RSS and application-retained output. |

The 25 ms allowance applies once to the entire measured command, not once per
file or message. For a 1 s serial build the first criterion permits 200 ms extra;
for a 72 ms build it permits 25 ms. The percentage and absolute allowance are
owner decisions. A stricter 10% ceiling would also flag hosted Linux `cat` and
hosted macOS delayed children. Even doubling the proposed allowance to 50 ms or
40% would not admit the observed macOS `cat` penalty. The principal recommendation
therefore does not depend on selecting a threshold just below its result.

Three repeated samples do not establish confidence bounds. Linux `cat` at 19.6%
is close to the proposed 20% limit and has little demonstrated headroom. Treat
that as a watch item in the same follow-up, not a robust universal pass.

## Practical application evidence

[PW5 hosted run 53264026205](https://github.com/sproates/panackelty/actions/runs/53264026205)
measured exact head `a7a45c9ec92c4a28b81802ea33f0b68305317965`, integrated by #1049.
The [local raw record](public-worker-developer-measurements.json) retains a separate
Apple M5 Pro pass and measured application hashes. Each run checks all sixteen
4096-byte outputs and final counts. Timings exclude compilation, fixture creation
and output verification; they include VM startup, filesystem/process work and
captured progress. One first observation precedes three rotated-order repeats.
It is not a controlled cold-cache experiment.

| Platform | Workload | Serial median ms | W1 median ms | Added W1 ms (%) | W4 median ms | Serial/W4 |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Local M5 Pro | cat | 77.88 | 82.32 | 4.44 (5.7%) | 54.64 | 1.43 |
| Hosted Linux | cat | 193.20 | 231.09 | 37.89 (19.6%) | 75.94 | 2.54 |
| Hosted macOS | cat | 72.25 | 274.94 | 202.69 (280.5%) | 102.19 | 0.71 |
| Local M5 Pro | 50 ms delayed child | 1349.71 | 1397.20 | 47.48 (3.5%) | 313.43 | 4.31 |
| Hosted Linux | 50 ms delayed child | 999.33 | 1047.98 | 48.65 (4.9%) | 279.69 | 3.57 |
| Hosted macOS | 50 ms delayed child | 1974.47 | 2194.80 | 220.33 (11.2%) | 565.71 | 3.49 |

The local result above fourfold is not a multicore efficiency claim. Host process
and filesystem scheduling differ between paths. Serial remains the default;
`--jobs 1` is the streaming pool, with different failure/reporting behaviour.
Silently substituting serial semantics for that mode would not be a valid fix.

PW5 predates the later higher-order capture/snapshot changes. Application sources
and its benchmark are unchanged, but compiler/runtime sources are not identical
to current `next`. These are historical observations, not a fresh measurement of
`58832b03`. They justify withholding acceptance and selecting a current-head
reproduction; they do not prove that the current head has the same penalty.

## Map, channels and resource costs

[PW6 run 53286089311](https://github.com/sproates/panackelty/actions/runs/53286089311)
measures head `c0680c19` with the later map/capture implementation. It warms each
saved program once and interleaves five timed executions, checking every checksum.
Compilation is excluded; VM startup is included. Core #1053 and #1054 did not
change the measured production compiler/runtime/stdlib code.

| Platform | 64 tiny items: serial / W1 / W4 ms | Added W4 ms | Eight 20 ms waits: serial / W1 / W4 ms |
| --- | --- | ---: | --- |
| Local M5 Pro | 3.72 / 11.88 / 13.07 | 9.35 | 213.46 / 175.38 / 51.41 |
| Hosted Linux | 5.33 / 22.00 / 26.07 | 20.74 | 166.16 / 170.78 / 48.37 |
| Hosted macOS | 4.54 / 15.51 / 21.00 | 16.46 | 449.83 / 201.55 / 51.53 |

Tiny map is roughly 3.5–4.9 times slower at W4 across these observations; the
absolute cost is 9–21 ms per measured invocation. That is acceptable under the
proposed CLI budget, but not evidence that workers suit fine-grained CPU work.
The hosted Mac's five W4 tiny samples include 39.70 ms; a median budget must not
be presented as a worst-case or real-time guarantee. Large serial wait delays
make the macOS serial speedup misleading; W1/W4 still demonstrates useful overlap.

Earlier execution-only baselines are diagnostic context, not directly comparable
to the process-inclusive map timings:

- [PW1](public-worker-pw1-acceptance.md): empty scope 12 microseconds and spawn/join
  25 microseconds warm median. Default empty scope peaked at about 1.14 MB of
  additional requested allocations, mostly fixed traversal workspace and previews.
- [PW2](public-worker-pool-acceptance.md): 256 tiny items took 0.487 ms serially,
  4.061/4.743/6.680 ms with 1/2/4 workers. The two-worker path adds about 4.26 ms
  and is 9.74 times slower. Its measured slope includes two channel transfers,
  scheduling, snapshots and application validation, not isolated message latency.
- [PW3](public-worker-nested-public.md): nested pipeline warm median 8.338 ms,
  about 1.47 MB peak extra requested bytes, and zero retained allocations/bytes.
  Its collector differs from the unnested comparator, so no nesting-overhead
  percentage can be inferred.

These older layouts are not current byte-accurate memory promises. The existing
reclamation tests support functional acceptance; a new RSS target, sustained-load
latency guarantee, browser timing acceptance or compiler regression claim would
need separate evidence. None is asserted here. Panackelty execution remains
cooperative within one VM; external processes and host I/O can overlap.

## Bounded follow-up and stop condition

Propose one short-subprocess diagnosis batch. First freeze the proposed budgets
or record the owner's replacements. Replay the unchanged sixteen-file `cat` and
50 ms delayed-child cases on current `next`, on hosted macOS and Linux, using
serial/W1/W4, rotated order, one warm-up and seven measured samples. Keep the
complete outputs and hashes, and report per-run spread. Reuse existing lifecycle
and failure checks; do not run full verification.

If the short-task penalty persists, permit one instrumented pass separating
child wall time, completion delivery, file I/O and pool coordination. Keep those
instrumented timings out of acceptance comparisons. Correct only an identified
cause, then compare the same workloads with the proposed budgets. Do not replace
semantics, add retries, or optimise unrelated compiler phases to improve a number.

The batch stops after the reproduction and at most one instrumented diagnosis
pass. If no small justified fix is found, return the evidence, identified cost and
an estimated follow-up rather than continuing to search. If current-head replay
meets the budgets on both platforms, recommend acceptance with the recorded
small-task and cooperative-execution limits; no optimisation is then required.
Only a demonstrated change needs new focused correctness checks. This review
itself authorises no implementation and does not close #1013.

## Review checks

No benchmark, compiler build or product verification was rerun for this review.
Raw hosted samples below were extracted from the retained logs and used to
recompute medians, differences and ratios. Existing local JSON is reused. Check
this informational change with documentation/link and whitespace checks only.

## Retained hosted samples

Milliseconds, rounded here to two decimals; original precision remains in the
linked logs. First observations are separate from the repeated samples.

| PW5 runner | Workload | Mode | First | Repeated samples |
| --- | --- | --- | ---: | --- |
| ubuntu-22.04 | cat | serial | 193.48 | 193.74, 193.20, 192.59 |
| ubuntu-22.04 | cat | 1 | 230.65 | 231.09, 231.97, 230.58 |
| ubuntu-22.04 | cat | 2 | 116.24 | 116.34, 116.79, 116.80 |
| ubuntu-22.04 | cat | 4 | 75.59 | 75.94, 76.85, 75.61 |
| ubuntu-22.04 | delay-50ms | serial | 1018.27 | 989.19, 1008.80, 999.33 |
| ubuntu-22.04 | delay-50ms | 1 | 1038.49 | 1047.34, 1047.98, 1049.66 |
| ubuntu-22.04 | delay-50ms | 2 | 526.02 | 526.71, 527.18, 527.59 |
| ubuntu-22.04 | delay-50ms | 4 | 279.69 | 279.86, 279.51, 279.69 |
| macos-15 | cat | serial | 199.84 | 94.44, 64.51, 72.25 |
| macos-15 | cat | 1 | 328.04 | 255.34, 308.97, 274.94 |
| macos-15 | cat | 2 | 148.88 | 145.22, 105.89, 120.47 |
| macos-15 | cat | 4 | 101.39 | 123.67, 82.54, 102.19 |
| macos-15 | delay-50ms | serial | 1814.98 | 1717.56, 1974.47, 2083.38 |
| macos-15 | delay-50ms | 1 | 1885.60 | 1986.83, 2194.80, 2199.26 |
| macos-15 | delay-50ms | 2 | 969.87 | 988.11, 1129.30, 936.22 |
| macos-15 | delay-50ms | 4 | 591.22 | 561.82, 589.12, 565.71 |

| PW6 runner | Workload/mode | Five samples |
| --- | --- | --- |
| macos-15 | tiny-serial | 8.03, 5.01, 4.54, 4.44, 4.07 |
| macos-15 | tiny-W1 | 15.29, 15.51, 15.91, 15.97, 13.80 |
| macos-15 | tiny-W4 | 18.83, 29.67, 39.70, 21.00, 17.31 |
| macos-15 | waiting-serial | 498.63, 592.54, 441.88, 449.83, 417.16 |
| macos-15 | waiting-W1 | 206.71, 193.20, 201.55, 213.49, 191.71 |
| macos-15 | waiting-W4 | 53.06, 51.53, 47.30, 53.58, 48.29 |
| ubuntu-22.04 | tiny-serial | 5.64, 5.23, 5.34, 5.33, 5.30 |
| ubuntu-22.04 | tiny-W1 | 22.10, 21.92, 22.00, 22.13, 21.93 |
| ubuntu-22.04 | tiny-W4 | 26.07, 25.98, 26.05, 26.10, 26.09 |
| ubuntu-22.04 | waiting-serial | 166.12, 166.52, 166.16, 166.57, 165.95 |
| ubuntu-22.04 | waiting-W1 | 171.15, 171.45, 170.78, 170.55, 170.42 |
| ubuntu-22.04 | waiting-W4 | 48.31, 48.39, 48.37, 48.24, 48.65 |
