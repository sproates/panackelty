# Performance with v10 as the development default

[PR #810](https://github.com/sproates/panackelty/pull/810) merged into
`next` at `78d54922`. This assessment covers the development launcher,
two saved v10 programs and the existing single-thread worker benchmark.
It informs [GI#789](https://github.com/sproates/panackelty/issues/789)
and [GI#263](https://github.com/sproates/panackelty/issues/263).

## Rebuilding the compiler

The checkout's `bin/panack` ran the checked-in v9 seed with the format
selector unset. Each invocation wrote v10. The [earlier comparison](typed-module-cache.md#comparison)
used two v10 compilers on frozen inputs. Use the timings below for the
current developer experience. The two experiments differ in both compiler
and source revision.

On an M5 Pro, three private caches started empty outside a clean source
copy. Each saw the same sequence of `compile --incremental` invocations
on `src/compiler/main.panack`. An immediate repeat used unchanged inputs.
The local edit changed PANACK-MODULE-2 to PANACK-MODULE-3 in module_cache.panack.
The shared edit retained that change and uppercased the final word in the
parser's multiline opening delimiter diagnostic. Each phase ran across all
three caches before the next edit. Every result passed VM verification
and matched an uncached build of the same sources byte for byte.

Medians use macOS /usr/bin/time -l. CPU adds user and system time. Peak
RSS measures the process peak. It cannot establish the combined peak
of a compiler and its child verifier. The separate VM check and file
comparison ran outside the timed interval.

| Build | Wall s | Range s | CPU s | Peak MiB |
| --- | ---: | ---: | ---: | ---: |
| Empty cache | 17.85 | 17.48–18.23 | 17.51 | 604.30 |
| Unchanged | 0.05 | 0.05–0.05 | 0.04 | 60.70 |
| Local edit | 6.74 | 6.70–6.78 | 6.63 | 284.19 |
| Shared edit | 16.89 | 16.65–16.95 | 16.69 | 573.91 |

The single uncached reference builds took 17.03 s initially, 16.97 s
after the local edit and 16.73 s after both edits. All three local
rebuilds reused 67 modules and 1,259 functions. The shared edit reused
30 modules and 153 functions. Local reuse cut the observed build time
by about 60%. Creating a cache still costs time and memory, and a
widely shared edit can still take as long as a fresh build. The single
reference timings give context only.

## Running saved programs

Four pairs ran the same [saved v10 inputs](merged-concurrency-performance.md)
on the VM from 6979e8a5 and the merged VM, alternating which ran first.
The first four array pairs showed a 20 ms difference between medians.
Eight more array pairs checked that result. Every process returned the
expected output. Wall time includes startup and verification.

| Program | Pairs | Earlier median s | Merged median s | Earlier peak MiB | Merged peak MiB |
| --- | ---: | ---: | ---: | ---: | ---: |
| Tree | 4 | 1.585 | 1.565 | 58.70 | 58.66 |
| Arrays | 12 | 0.605 | 0.620 | 22.84 | 22.86 |

Arrays took longer in eight pairs, the same time in two and less in
two at 10 ms timer resolution. The difference between medians is 2.5%.
These short runs do not identify a cause. Neither workload shows a
material change in median peak RSS.

## Cooperative workers

The [fixed batch](merged-concurrency-performance.md#cooperative-workers)
contains 256 records of 16 lines each. The native harness linked against
the merged VM objects. Normal and ASan/UBSan preflights passed. Four
warm-ups preceded four rounds with rotated order and fresh processes.
The timed interval includes setup, isolation, queueing and teardown.
Input preparation and output verification contribute to RSS only.

| Mode | Median wall ms | Median CPU ms | Median peak MiB | Wall / serial |
| --- | ---: | ---: | ---: | ---: |
| Direct | 10.815 | 10.785 | 10.35 | 1.00× |
| One handler | 19.626 | 19.586 | 10.86 | 1.81× |
| Two handlers | 19.290 | 19.267 | 10.89 | 1.78× |
| Four handlers | 20.781 | 20.745 | 10.91 | 1.92× |

All 20 runs preserved their input and matched the independent expected
bytes. Each worker run reconciled 1,024 operations and outcomes, released
all 512 leases and destroyed the service. All handlers shared one thread.

## Recommendation

Keep v10 as the development default and accept the cooperative runtime
for work that needs isolated handlers, bounded queues and cancellation.
Use a direct call for CPU-only work like this batch. These measurements
cannot predict multicore scaling or crawler throughput.

Under GI#263 the compiler maintainer should measure invalidation on a
representative project before changing the cache policy. The VM maintainer
should repeat the array comparison with longer runs before release and
profile it if the difference persists. Revisit worker copy costs when a
representative application supplies the workload. Keep these follow-ups
separate from the decision on cooperative concurrency.

The owner accepted this recommendation on 14 December 2026. The
[decision record](../../NEXT_RELEASE_STATUS.md#current-concurrency-decision-record)
closes the cooperative concurrency work. Retirement of v9 and release
allocation remain separate decisions.

## Reproduction fingerprints

SHA-256 digests for the merged VM, compiler outputs and worker measurements
follow in that order.

~~~
2b5b9a9644e8e9ac42d432b8ba68095b7a375fe1ec084c097dc118ce84dbd1bf  panack-vm
6cd1e814bc55d76f5c0eed72928774f56315160138bbf82834e0683353d368a6  cold.bc
a20810244cf3fb34586145df09d404b9264fef84b1fe283d85cb8d7353760a7f  local.bc
5a5384437182c433685b1b0b3fe5a1461cf086d367336a50cc637828e0250cd3  shared.bc
6a73a5fb1c0d6c9c05365e164744a3eb4278f03e191b9b379a6a0988123caa52  series.json
~~~
