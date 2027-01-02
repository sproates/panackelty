# PW6: public worker acceptance

GI#1013. Core #1051 is merged as `1e317912`, using its exact-head focused
[Linux/macOS results](https://github.com/sproates/panackelty/actions/runs/53278199077).
That implements map on the public scope/channel foundation; #1050 supplied
higher-order capture forwarding. This completion candidate adds the remaining
complete demonstrations, reference/guide and relocated installed acceptance.
Matching [browser #28](https://github.com/sproates/panackelty-browser/pull/28)
pins that core revision and remains unpublished.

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
threshold is invented and overall owner performance acceptance remains open.

## Completion boundary

Local functional examples, failure shutdown, isolated installation and browser
fixtures pass. Exact-head hosted acceptance is the merge gate for the core and
browser candidates. After both merge, PW1–PW6 implementation and functional
acceptance can be described as integrated. Overall performance acceptance,
release allocation and publication remain owner decisions; keep GI#1013 open
while that acceptance remains outstanding. Do not mark the programme released.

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
