# PW6: public worker acceptance

GI#1013. Implementation and functional acceptance are integrated through
[core #1052](https://github.com/sproates/panackelty/pull/1052), merge `308a29b8`,
and [browser #28](https://github.com/sproates/panackelty-browser/pull/28),
merge `cc22aaef`. Public map is integrated through #1051 (`1e317912`);
#1050 supplied higher-order capture forwarding. The demonstrations, reference/guide,
relocated installed replay and matching browser acceptance are complete.
Implementation, functional acceptance and the selected performance scope are
complete. The owner accepted performance on 2 January 2027 after the native
[completion-wakeup correction](public-worker-subprocess-diagnosis.md), merged
in [#1056](https://github.com/sproates/panackelty/pull/1056) at `536dfa56`.
GI#1013 is complete; release allocation and publication remain separate.

## Owner acceptance, 2 January 2027

The owner explicitly accepted the performance scope and requested closure of
GI#1013. Retain PW1–PW6 functional, source/saved, installed and browser evidence.
The accepted native correction passed focused Linux/macOS checks at `69ae3a9e`
in [run 53303636272](https://github.com/sproates/panackelty/actions/runs/53303636272);
the final informational commit passed documentation checks in
[run 53304169365](https://github.com/sproates/panackelty/actions/runs/53304169365).

The accepted practical W1 budget is the larger of 25 ms or 20% added elapsed
time for the fixed sixteen-file comparisons. Delayed W4 work takes less than
half both serial and W1 time. Linux short-task overhead is about 3 ms; macOS
serial/W1 ranges overlap. Existing tiny-map, channel and resource evidence and
its limits remain recorded. This accepts the selected first-version scope,
not a universal throughput, tail-latency, RSS or multicore guarantee.

No further tuning is selected. GAP-001 public worker creation is resolved on
next; it is not yet a published capability. The 67-unit examples curriculum
and six application slots retain their own human acceptance and release handover.
This completion update uses documentation checks only. No full verification,
release, website publication or stable installation change.

## Hosted integration evidence

- Core #1052 head `c0680c19`: [focused Linux/macOS acceptance](https://github.com/sproates/panackelty/actions/runs/53286089311) passed, including relocated source/saved consumers, failure shutdown, bounded measurements and documentation/workflow checks. Runtime/compiler evidence from #1051 is reused.
- Browser #28: [candidate acceptance](https://github.com/sproates/panackelty-browser/actions/runs/53285852150) passed 40 contracts and 48 real-browser tests, with deterministic builds and source-free WASI replay. Publication was skipped.
- Browser branch protection required a PR-triggered check despite the exact-head dispatched result. An empty commit `1698e4a` preserved the validated tree byte for byte; [the required PR run](https://github.com/sproates/panackelty-browser/actions/runs/53287138094) then passed before merge. No protection was bypassed. For future browser integration, run authorised acceptance through the required PR check when the candidate is ready; a standalone dispatch does not replace that protected-branch gate.
- This reconciliation changes informational records only. Product/build/test files are unchanged from the accepted merged revisions; use documentation/link checks, not another product validation cycle.

## Generality assessment

| Reviewed scenario | Evidence and disposition |
| --- | --- |
| Streaming producer/consumer | PW2's streaming pool and PW5 developer-tool discovery produce while consumers run. Capacity-one and saturated tests check backpressure; no precomputed complete task array is required. Retain the integrated PW2/PW5 evidence. |
| Multi-stage pipeline | New `examples/concurrency/two_stage` has two distinct transformations, three capacity-one channels and an incremental collector. Source/saved success and injected stage failure prove close/drain and fail-fast shutdown. This closes a demonstration gap: the older nested pipeline had two workers at one stage. |
| Dynamic tasks and request/reply | New `examples/concurrency/request_reply` dynamically spawns and joins a child from the running server. Forty reply channels are created/drained/released sequentially under a two-channel limit; the expected third-channel refusal is handled. |
| Nested streaming scope | Integrated PW3 examples/tests cover live borrowed ancestor endpoints, three levels, capacity errors, rejected escapes/sibling use and cancellation cleanup. #1051 adds borrowed endpoint capture through map; browser #28 repeats it. |
| Long-lived worker | The same request/reply server survives 40 cycles with no deadline, then exits on explicit request-channel closure. Its task records and reply slots are recycled; source/saved runs check the final result. |
| Array convenience | #1051's 16 source/saved cases cover ordered typed outcomes, captures, stop/collect, claims, report limits, infrastructure errors, traps and cancellation. Browser #28 covers map and higher-order capture boundaries in WASI and three engines. |
| Developer tool | Integrated PW5 runs real bounded subprocesses with incremental publication, controlled overlap, failures/output limits, cancellation and owner cleanup. The isolated installation also replays the public process-worker example. |

These use the same public primitives, without crawler machinery or a C extension
from the source caller. The additional examples make the generality claim concrete:
tasks can admit new tasks, streams need not be precomputed, and worker lifetime is
not tied to one array operation. CPU multicore execution remains outside this API.
This is a primary implementation/acceptance assessment, not a fresh independent review.

## Installed and documentation acceptance

`tests/worker_acceptance.sh` uses the ordinary `make install` target into a temporary
candidate directory. The acceptance harness moves that entire tree to a path
containing spaces, removes checkout stdlib/compiler overrides, supplies isolated
HOME/managed paths and runs from outside the repository. Scope, process, map,
request/reply and two-stage examples pass through `bin/panack`, both as source and
saved bytecode after source removal. This does not install a development build as
stable or test a new signed installer. Stable alpha.20 was compared with published
releases and is current; it remains unchanged.

The [worker guide](../../guides/WORKERS.md), [API reference](../../reference/workers.md)
and [map reference](../../reference/worker-map.md) explain selection, typed recovery,
cooperative execution, ownership, host support and budgets. The released concurrency
guide now points to this separate development API without retroactively claiming
it was in alpha.17. The two new examples have linked explanations and exact outputs.
Website documentation remains release work; nothing is published here.

## Bounded performance evidence

`tests/public_worker_map_measure.cjs` compiles once, verifies each saved program,
removes source, warms each case once and interleaves five timed executions. Every
execution checks the checksum. Timings include VM process startup; compilation
is outside them. Compare serial, one worker and four workers for 64 trivial
arithmetic items and eight 20 ms asynchronous waits. These are diagnostic workloads,
not broad performance targets or a claim of multicore speedup.

Local and hosted sample values are recorded below or in the linked PR checks.
PW5's real subprocess comparison remains the practical application evidence.
Tiny CPU work should normally stay serial; map pays for admission, snapshots,
channels and report retention. Waiting workloads can overlap. No new performance
threshold was invented in that batch; subsequent owner acceptance is recorded above.

## Completion boundary

PW1–PW6 implementation and functional acceptance are integrated. The seven-scenario
matrix, failure shutdown, installed replay and matching browser checks have passed.
The later bounded review and correction supplied the accepted performance scope
recorded above. These baseline observations retain their original context.
Release allocation, stable installation and publication have not been authorised
by this completion reconciliation; no such actions are performed.

### Local map measurement, macOS arm64

| Workload | Serial median (range), ms | W1 median (range), ms | W4 median (range), ms |
| --- | --- | --- | --- |
| 64 tiny arithmetic items | 3.72 (3.18–4.32) | 11.88 (10.32–15.69) | 13.07 (12.15–25.47) |
| Eight 20 ms waits | 213.46 (195.52–224.64) | 175.38 (170.73–178.59) | 51.41 (45.56–52.69) |

This is one bounded local pass of the unchanged #1051 implementation. Tiny map
work costs roughly 8–9 ms more here, including snapshot/channel/report machinery;
it is not an optimisation for trivial arithmetic. Four workers overlap the waits.
The serial and scoped wait paths have different scheduling delays, so W1's lower
observed wait time is not evidence of faster computation. Browser/native contracts
and host permissions do not change these performance observations. Hosted runs
retain their own samples; platform results are not acceptance thresholds.

### Hosted map measurement

Five-sample medians from the accepted #1052 focused run; complete samples remain
in the run log and PR. Units are milliseconds, including VM process startup.

| Platform and workload | Serial | W1 | W4 |
| --- | --- | --- | --- |
| Linux, 64 tiny items | 5.33 | 22.00 | 26.07 |
| Linux, eight 20 ms waits | 166.16 | 170.78 | 48.37 |
| macOS, 64 tiny items | 4.54 | 15.51 | 21.00 |
| macOS, eight 20 ms waits | 449.83 | 201.55 | 51.53 |

The macOS serial wait path had substantial scheduling delay. Its W1 comparison
is not a CPU speedup claim. These observations support useful wait overlap and
show the cost for tiny computation; they did not alone settle performance acceptance. See the later owner decision above.
