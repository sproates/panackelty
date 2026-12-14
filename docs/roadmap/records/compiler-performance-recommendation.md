# Compiler performance recommendation for PR #808

GI#789 and GI#263. Stop the current optimisation trials. I recommend
taking the validated compiler and VM in [PR #808](https://github.com/sproates/panackelty/pull/808)
to the development integration decision. Leave the additional function
cache out of this PR. The owner still decides whether to proceed with
hosted checks and integration into `next`. Release and final performance
acceptance remain separate.

## What the branch delivers

* **Typed output.** [Sorting by precomputed function names](typed-function-ordering.md)
  reduced median uncached compilation from 31.395 to 16.980 s and
  edited compilation from 31.070 to 16.635 s. Edited peak RSS rose
  21.92 MiB between medians. Whole hits stayed at 0.04 s.
* **Default output.** In the [earlier cumulative comparison](cumulative-v10-performance.md),
  the v10 compiler and VM emitted default-format artifacts 11.03%
  faster uncached and 15.39% faster after an edit than the earlier
  v10 pair. Median edited peak RSS fell 9.95 MiB. These are different
  output workloads. The percentages cannot be added.
* **Workers.** [Cooperative workers](concurrency-retained-vm-assessment.md)
  took 1.66–1.84 times the serial interval on the fixed workload.
  The compiler gains do not remove that cost. Keep the single-thread
  limitation explicit. The separate multi-process measurement does
  not establish multicore execution inside one VM.

The product files match b075494f, which passed the [full local checks](typed-function-ordering.md#validation).
All subsequent changes through 2e6b224e were Markdown. The bootstrap
seed checksum still matches. Default compilation and the seed remain
v9. Typed v10 output requires `PANACKELTY_EXPERIMENTAL_TYPED=1`.

## Last cache comparison

The [ordered prototype](typed-function-matching.md) saved 3.11–3.67 s
on a local edit, helper insertion and removal, reusing 1,231 functions.
Cold builds cost 0.09–0.93 s more. Those additional gains and costs
apply only to the prototype.

For the final comparison each compiler started with a copy of its own
cache after the helper was removed in the corresponding round. The only
further edit was a newline in the shared parser. This tests dependency
invalidation while keeping the expected bytecode fixed. The same VM,
compiler artifacts, 247 source files and timing method were used. Each
row is one process in run order. RSS is process peak memory. Wall time
includes verification. CPU adds user and system time.

| Round | Compiler | Wall s | CPU s | RSS MiB | Instructions bn |
| --- | --- | ---: | ---: | ---: | ---: |
| 1 | Prototype | 16.83 | 16.71 | 609.30 | 402.48 |
| 1 | Branch | 16.26 | 16.21 | 619.69 | 397.46 |
| 2 | Branch | 16.53 | 16.46 | 612.55 | 397.26 |
| 2 | Prototype | 17.06 | 16.90 | 604.86 | 402.96 |

The prototype reused 152 of 1,283 functions in both rounds. It took
0.57 and 0.53 s longer and retired 5.02 and 5.70 billion additional
instructions, despite lower peak RSS. All four outputs matched the
[pinned edited digest](cumulative-v10-performance.md#v10-output) and
passed the VM check. The archived results were verified again against
the raw logs, cache traces and compiler hashes.

## Why stop here

The compiler already removes the largest measured cost. The additional
cache helps some edits and adds work to others. Two pairs on one shared
file do not establish a reliable cutoff for skipping cache work. A new
heuristic would also leave the prototype's verification process and
[publication checks](verified-typed-reuse.md#decision) to resolve.
Keep the experiment for a separate incremental compilation decision if
real edit patterns justify it. No further tuning is proposed as a
condition of this development checkpoint.

The [integration record](concurrency-integration-disposition.md#integration-evidence-and-sequence)
covers the remaining owner decision and hosted checks. This closes
the investigation only. GI#789 remains open.

## Local evidence

SHA-256 digests identify the final harness, verification script and
report alongside the [ordered trial artifacts](typed-function-matching.md#local-evidence).

~~~
7a739ae8a8aa1f322b02d3bcf5f3c39bdc352f82c6630e8f0431fd1a8ea7587a  close.cjs
becb303789e3b3113d8662869e707d3b5b733abf6875fde6451f0146792b5681  verify-shared.cjs
d05b92a375f4e58c76a8115f47019f2bce6838b84a5fc60e34d97a097d79c0df  shared.json
~~~
