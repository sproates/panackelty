# PW2 streaming-pool acceptance and measurements

GI#1013. Public typed channel operations merged in #1038 as `e9c0ef7f`, using
focused Linux/macOS run 53188812723 on head
`04bd6bd9183326e943cdd6a3fb2c20d4213bf9fe`. This follow-up supplies the runnable
[streaming example](../../../examples/concurrency/streaming_pool/README.md) and
bounded native acceptance. The [PW2 acceptance ledger](public-worker-pw2-acceptance.md) now records matching
browser #25, now merged as `5d204aa7`; PW2 implementation gates are met.
PW3–PW6 remain separate work. Nothing is published or installed as stable.

## Behaviour checked

`sh tests/worker_pool.sh` reuses the accepted compiler seed and runs 22 fixtures:
20 source/source-free saved-bytecode cases and two instrumented cancellation and
deadline cases. The actual example prints `6 results; total 91`. Generated cases
check empty input, 1/2/4/16 transforms, capacities 1/2/8, exact item identities and
values, closure and drain, and 40 sequential pools within one scope. Those 40
pools create 80 channel records against a simultaneous limit of two.

A concurrent collector prevents the coordinator from joining producers against an
undrained result queue. Missing, duplicate and corrupted results are deliberately
injected and must be rejected. Admission refusal, worker error and trap exercise
scope teardown. Controlled cancellation and deadline occur only after observing
a blocked send; failure fixtures also demonstrate full queues and blocked sends.
The cancellation fixture uses `Isolate`, checking that explicit cancellation still
stops the scope independently of task-error policy. The normal example uses the
default fail-fast policy; isolated unexpected failures need additional supervision.

The instrumented VM samples real queue state between execution steps. Across seven
repetitions per observation, the 64-item capacity-one pool reaches two buffered
messages, three pending sends and three pending receives, with at most two live
channels. Normal drain explicitly releases channel records. Failure, trap,
admission refusal, cancellation and deadline return to the loaded-program
allocation baseline after teardown. Every observed run retains zero allocations
and zero requested bytes beyond that baseline; freeing the program leaves none.
This is allocator accounting, not a process RSS claim.

The normal 64-item pool peaks at 924,524 extra requested bytes; 256 items peak at
949,107. Charged snapshot bytes rise from 21,739 to 82,795 because the collector
intentionally retains an ID set for exact-once validation. The queues remain at
two buffered messages. Forty eight-item cycles peak at 918,583 extra bytes and
return to baseline. These observations distinguish bounded queue storage from
application-retained validation state and scope reclamation.

## Bounded performance baseline

Local Apple M5 Pro/macOS 26.5 measurements use the normal optimised native VM, separately from the
instrumented build. Each saved artifact is decoded and verified once per process,
then executed seven times in each of three fresh processes: three cold executions
and 18 warm executions. Timing includes execution, scope setup and teardown;
compilation, process startup and decode/verification are excluded and the latter
is printed separately. No other validation job ran during this final local pass.
These are observations, not newly invented pass/fail thresholds.

| Workload | Warm median ms | Warm range ms | Cold range ms | Items/s |
| --- | ---: | ---: | ---: | ---: |
| Serial, 256 items | 0.487 | 0.400–0.625 | 0.530–0.732 | 525,667 |
| 1 worker, capacity 1, 256 items | 4.061 | 3.838–5.302 | 3.934–5.479 | 63,039 |
| 2 workers, capacity 1, 256 items | 4.743 | 4.460–4.993 | 4.565–4.792 | 53,980 |
| 4 workers, capacity 1, 256 items | 6.680 | 6.379–7.181 | 6.400–6.894 | 38,323 |
| 2 workers, capacity 8, 256 items | 4.825 | 4.699–5.045 | 4.684–4.792 | 53,062 |
| 2 workers, capacity 1, no items | 0.090 | 0.084–0.104 | 0.133–0.138 | n/a |
| 2 workers, capacity 1, 64 items | 1.157 | 1.129–1.244 | 1.209–1.231 | 55,339 |

Each item crosses two typed channels. The two-worker capacity-one case achieves
about 108,000 successful messages/s, but is 9.74 times slower than the serial
baseline, which performs the same arithmetic and ID/value validation. The work
per item is deliberately tiny. This cooperative single-VM implementation offers
no multicore speedup, and these figures do not measure host-I/O overlap.

The one bounded follow-up at zero and 64 items shows that setup is a small part
of the 256-item cost. The 64-to-256 increment is about 18.7 microseconds per item,
including two messages, scheduling, snapshot work and application validation.
It is not an isolated channel-operation cost. Increasing capacity did not improve
this workload materially, and four workers cost more than one or two. Performance
is recorded, not declared optimised or accepted by the owner. Further optimisation
should start from a specific realistic workload or an agreed overhead target,
rather than expanding this matrix indefinitely.

## Validation boundary and next step

The focused route runs normal and instrumented native channel tests, all fixtures,
measurements and native header contracts. Workflow syntax, layout, routing
regressions, documentation and diff checks accompany the new `worker-pool` hosted
route on Linux and macOS. Compiler/PW1 evidence is reused from #1038: production
compiler, seed, bytecode and runtime behaviour are unchanged. Queue observation
and access to the scope owner exist only under `PANACK_TEST_INJECT`; the timed
normal binary has no sampling counters or new hot-path work.

The reviewed design's richer collector can publish progress inside a worker once
PW4 provides owner-aware host I/O. This runnable PW2 collector returns a summary
and the outer entry point prints it. Matching browser
source/saved streaming and failure acceptance is recorded in the PW2 ledger;
browser #25 is integrated as `5d204aa7`.
No full verification, release or website publication is included. Website examples
should follow the eventual public-worker release, not this unpublished acceptance.
