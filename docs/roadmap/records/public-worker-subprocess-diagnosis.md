# Public-worker short-subprocess reproduction and diagnosis

GI#1013, 2 January 2027. This follows the
[bounded performance review](public-worker-performance-review.md). The owner
selected its recommended replay and, if necessary, one instrumented diagnosis.
The comparison uses production baseline `18d56b06`; this batch initially changes
only measurement tools and focused workflow routing.

## Current-head reproduction

[Run 53302368985](https://github.com/sproates/panackelty/actions/runs/53302368985)
passed output validation on Linux and macOS at head `9e355231`. A passing workflow
means the measured commands and their output checks succeeded; performance
acceptance is assessed separately below.

The original sixteen 4096-byte inputs, child commands, application and serial/pool
semantics are unchanged. Acceptance mode uses serial/W1/W4, one initial warm-up
and seven rotated measured samples. Compilation and output verification remain
outside timings. Every sample checks sixteen exact files and final summary counts.
VM, compiler and application hashes are printed with the retained raw samples.
The older default benchmark still measures serial/W1/W2/W4 with three repeats.

| Platform | Workload | Serial median ms | W1 median ms | W4 median ms | Added W1 ms | W1 budget ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Local M5 Pro | cat | 48.21 | 121.21 | 47.43 | 73.00 | 25.00 |
| Hosted Linux | cat | 201.66 | 238.91 | 80.36 | 37.25 | 40.33 |
| Hosted macOS | cat | 44.64 | 279.07 | 95.57 | 234.43 | 25.00 |
| Local M5 Pro | delayed child | 1365.29 | 1374.82 | 327.95 | 9.53 | 273.06 |
| Hosted Linux | delayed child | 1026.90 | 1057.82 | 285.71 | 30.92 | 205.38 |
| Hosted macOS | delayed child | 1879.58 | 1860.89 | 545.75 | -18.69 | 375.92 |

The short-task penalty persists. Hosted Mac serial samples range from 39.56 to
70.16 ms; W1 ranges from 219.61 to 369.91 ms. All seven worker samples exceed all
seven serial samples. Local timing is more variable, but also exceeds the budget.
Linux's W1 short-task median is about 18.5% above serial and fits the proposed
20% allowance. All delayed-child cases fit the W1 budget, and W4 takes less than
half both serial and W1 elapsed time. This supports useful overlap without
settling the short-task cost.

## One diagnostic pass

`sh tests/worker_diagnosis.sh` exports the committed source into a disposable
directory, adds observers there, and builds an independent VM. It does not edit
production sources or replace the checkout VM. Compilation still uses the normal
compiler/VM. Diagnostic runs verify the same outputs and report the observer VM
hash. They use one initial sample and one repeated sample per workload/mode,
not a further acceptance timing sweep.

The observers record:

- Adapter execution time inside process, filesystem and console worker threads.
  Process time includes launch, pipe handling, child execution and reaping; it
  is not the child's CPU time alone. Thread-start delay before entering the
  adapter is not measured here.
- Time from publishing each completed host result to its first successful VM
  poll, under the existing operation mutex. Destruction reads are excluded.
- Time in the outer scoped scheduler's one-millisecond idle sleeps.
- Time inside scope pumping, including task execution and completion handling.

Statistics are aggregated and printed on process exit. Diagnostic builds add
clock reads, counters and locking, so their elapsed times are never used to claim
an accepted improvement. Summed concurrent adapter times, completion gaps and
idle time overlap; they must not be added to construct a wall-time partition.

## Finding and targeted correction

[Diagnostic run 53302826366](https://github.com/sproates/panackelty/actions/runs/53302826366)
passed both platforms on observer head `cb1989f1`. The hosted Mac's repeated
W1 cat observation spent 293.81 ms in 51 requested one-millisecond idle sleeps,
about 5.76 ms each. Completed filesystem operations accumulated 130.89 ms before
the VM observed them, and completed process operations accumulated 57.55 ms.
Their serial counterparts accumulated 1.60 ms and 0.54 ms respectively. These
overlapping totals identify avoidable completion-delivery delay; they are not
an additive explanation of every millisecond.

The root scoped loop was periodically polling instead of being notified when
host work finished. Timer scheduling overshoot on the hosted Mac magnified the
cost. Process-adapter execution also varied between modes; the observer does not
identify a separate child-launch defect. No speculative process-launch change
is selected.

The correction uses a shared native completion epoch and condition variable.
The outer scoped loop snapshots the epoch before polling, then waits only if
still idle and the epoch has not changed. Process, filesystem and console-output
adapters notify after publishing completion under their operation lock. This
covers completion before polling, during polling and between polling and wait.
Notifications carry no results or authority, and wake all observing invocations;
each invocation still checks its own operations. Spurious wakes are harmless.

The wait retains a requested one-millisecond timeout for timer/deadline/cancellation
rechecks, using a relative Darwin timeout or a monotonic Linux condition clock.
OS scheduling can still delay timeout return; this is not a hard latency guarantee.\nInitialisation failure retains the previous bounded sleep fallback. No busy-spin
shortcut, scheduling-priority change, retries or serial-mode substitution is
introduced. The standalone serial path and WASI's existing pause remain unchanged.
No public API, compiler seed or bytecode-version change is required.

Local normal-build confirmation gives cat medians of 35.05 / 35.81 / 27.87 ms
for serial/W1/W4, reducing W1 overhead to 0.76 ms in this pass. Delayed-child
medians are 1342.71 / 1322.36 / 308.38 ms. These are a fresh normal-build pass,
not observer timings or a claim that host variability disappeared. Hosted
confirmation is recorded after the focused wakeup and lifecycle checks.

The new native test exercises no-event timeout, completion before wait and
multiple observers across 64 notification rounds. Existing scoped ownership,
process/filesystem/console, public host-worker and developer cancellation,
deadline and cleanup cases provide the relevant correctness checks. Browser
bundle/header checks retain the non-native boundary; a browser release is not
part of this native-only performance correction.

### Repeated diagnostic observations

Milliseconds except counts. Host columns are summed adapter body times. Ready
columns are completed-result delivery gaps. Idle and pump are outer scoped-loop
observations. These overlap across threads and must not be summed.

| Platform | Workload/mode | Process host / ready | Filesystem host / ready | Console ready | Idle count / total | Pump total |
| --- | --- | --- | --- | ---: | --- | ---: |
| Local M5 Pro | cat/serial | 37.67 / 0.27 | 4.09 / 0.54 | 0.12 | 0 / 0.00 | 0.00 |
| Local M5 Pro | cat/1 | 115.60 / 13.23 | 16.00 / 28.32 | 1.59 | 105 / 146.55 | 26.26 |
| Local M5 Pro | cat/4 | 82.80 / 1.15 | 5.60 / 9.86 | 1.57 | 11 / 15.84 | 35.64 |
| Local M5 Pro | delay-50ms/serial | 1243.69 / 0.72 | 7.56 / 0.62 | 0.19 | 0 / 0.00 | 0.00 |
| Local M5 Pro | delay-50ms/1 | 1196.83 / 10.92 | 10.78 / 31.32 | 1.75 | 821 / 1221.81 | 29.36 |
| Local M5 Pro | delay-50ms/4 | 1187.03 / 1.64 | 7.85 / 10.44 | 1.67 | 15 / 22.58 | 304.03 |
| ubuntu-22.04 | cat/serial | 166.98 / 0.17 | 0.58 / 0.47 | 0.12 | 0 / 0.00 | 0.00 |
| ubuntu-22.04 | cat/1 | 167.41 / 9.39 | 0.83 / 22.63 | 1.12 | 182 / 192.08 | 14.11 |
| ubuntu-22.04 | cat/4 | 167.39 / 0.02 | 0.81 / 7.41 | 2.08 | 10 / 10.55 | 48.34 |
| ubuntu-22.04 | delay-50ms/serial | 981.33 / 0.27 | 1.55 / 0.46 | 0.12 | 0 / 0.00 | 0.00 |
| ubuntu-22.04 | delay-50ms/1 | 978.76 / 11.45 | 1.05 / 22.52 | 1.15 | 946 / 1004.60 | 15.79 |
| ubuntu-22.04 | delay-50ms/4 | 975.86 / 0.06 | 1.12 / 7.40 | 1.07 | 9 / 9.48 | 250.50 |
| macos-15 | cat/serial | 55.45 / 0.54 | 5.99 / 1.60 | 0.32 | 0 / 0.00 | 0.00 |
| macos-15 | cat/1 | 114.97 / 57.55 | 13.99 / 130.89 | 6.26 | 51 / 293.81 | 41.92 |
| macos-15 | cat/4 | 67.83 / 5.36 | 13.62 / 47.29 | 12.75 | 10 / 65.18 | 61.49 |
| macos-15 | delay-50ms/serial | 2015.06 / 0.88 | 12.29 / 2.06 | 0.62 | 0 / 0.00 | 0.00 |
| macos-15 | delay-50ms/1 | 1945.98 / 51.08 | 14.57 / 108.03 | 8.18 | 391 / 2084.11 | 57.03 |
| macos-15 | delay-50ms/4 | 1904.47 / 0.36 | 10.87 / 33.49 | 13.40 | 9 / 46.14 | 511.38 |

## Corrected normal-build acceptance: recommend accept

[Run 53303636272](https://github.com/sproates/panackelty/actions/runs/53303636272)
passed the focused native wakeup, host I/O, public source/saved worker, developer
cancellation/deadline/cleanup, header, browser-bundle, workflow and documentation
checks on Linux and macOS at exact head `69ae3a9e`. It then ran the same normal
seven-sample comparison. Both platforms meet the proposed practical W1 overhead
budget and the delayed-work W4 overlap requirement.

| Platform | Workload | Serial median ms | W1 median ms | Added W1 ms | W4 median ms | Serial/W4 |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Local M5 Pro | cat | 35.05 | 35.81 | 0.76 | 27.87 | 1.26 |
| Local M5 Pro | delay-50ms | 1342.71 | 1322.36 | -20.35 | 308.38 | 4.35 |
| ubuntu-22.04 | cat | 194.22 | 197.21 | 2.99 | 65.29 | 2.97 |
| ubuntu-22.04 | delay-50ms | 1016.97 | 1019.64 | 2.67 | 269.97 | 3.77 |
| macos-15 | cat | 83.32 | 75.05 | -8.27 | 53.93 | 1.55 |
| macos-15 | delay-50ms | 1919.54 | 1854.16 | -65.38 | 527.96 | 3.64 |

The hosted Linux short-task overhead is now 2.99 ms (about 1.5%), versus
37.25 ms in the current-head baseline. Hosted Mac W1 is 75.05 ms versus 83.32 ms
serial; their ranges overlap substantially. This removes the demonstrated
penalty, not a claim that W1 inherently accelerates serial work. The different
absolute serial medians between runs reinforce the need for within-run comparisons.

Recommendation: accept the first-version native public-worker performance scope
with the previously documented tiny-CPU, cooperative-execution and memory limits.
Stop this optimisation batch. Do not add another measurement matrix or chase a
smaller number after meeting the selected budgets. Earlier CPU/map and resource
evidence is reused; this batch does not claim fresh browser timings, a latency
guarantee, general compiler regression acceptance or multicore Panackelty execution.
The change removes idle host-result delay, not channel/snapshot costs.

The owner accepted this performance scope on 2 January 2027 and requested
closure of GI#1013; see the [owner acceptance](public-worker-pw6-acceptance.md#owner-acceptance-2-january-2027). No release, publication or stable
installation change follows from acceptance. The final
record update changes informational Markdown only; reuse the product checks above
and run documentation/link checks, not another product validation cycle.

### Corrected normal-build samples

| Platform | Workload | Mode | First | Seven measured samples, ms |
| --- | --- | --- | ---: | --- |
| Local M5 Pro | cat | serial | 35.16 | 51.46, 33.42, 44.79, 34.05, 35.05, 34.01, 37.99 |
| Local M5 Pro | cat | 1 | 36.07 | 36.06, 34.31, 50.78, 36.09, 35.81, 34.72, 35.02 |
| Local M5 Pro | cat | 4 | 27.25 | 39.05, 26.69, 34.46, 27.05, 27.87, 27.65, 35.17 |
| Local M5 Pro | delay-50ms | serial | 1324.92 | 1359.25, 1342.71, 1403.18, 1288.07, 1298.45, 1356.42, 1323.47 |
| Local M5 Pro | delay-50ms | 1 | 1387.33 | 1286.48, 1387.29, 1323.14, 1322.36, 1365.62, 1208.59, 1274.04 |
| Local M5 Pro | delay-50ms | 4 | 318.66 | 292.62, 317.23, 317.96, 315.72, 308.38, 293.00, 306.00 |
| ubuntu-22.04 | cat | serial | 193.90 | 194.29, 194.11, 194.79, 193.95, 194.03, 194.22, 194.23 |
| ubuntu-22.04 | cat | 1 | 197.15 | 197.82, 197.42, 197.21, 196.82, 187.31, 197.30, 196.82 |
| ubuntu-22.04 | cat | 4 | 65.47 | 64.93, 64.58, 57.67, 65.29, 67.22, 65.43, 65.58 |
| ubuntu-22.04 | delay-50ms | serial | 1016.61 | 1017.28, 1016.89, 1017.11, 1016.68, 1017.05, 1016.97, 1016.93 |
| ubuntu-22.04 | delay-50ms | 1 | 1019.88 | 1019.29, 1019.93, 1019.73, 1019.47, 1020.54, 1019.49, 1019.64 |
| ubuntu-22.04 | delay-50ms | 4 | 270.08 | 270.07, 269.84, 270.01, 269.97, 270.03, 267.89, 269.91 |
| macos-15 | cat | serial | 91.94 | 123.69, 71.75, 98.27, 83.32, 87.08, 66.47, 55.44 |
| macos-15 | cat | 1 | 63.64 | 64.15, 116.25, 100.06, 67.10, 68.67, 75.05, 76.97 |
| macos-15 | cat | 4 | 54.63 | 53.16, 55.55, 66.89, 53.93, 51.82, 55.47, 47.83 |
| macos-15 | delay-50ms | serial | 1809.97 | 1803.85, 1904.24, 1919.54, 2032.48, 1836.67, 1965.35, 2077.02 |
| macos-15 | delay-50ms | 1 | 1840.81 | 1854.16, 1797.63, 1747.08, 1753.69, 1966.08, 1873.33, 1881.41 |
| macos-15 | delay-50ms | 4 | 543.29 | 551.04, 527.96, 546.02, 521.59, 502.36, 472.21, 576.90 |

## Retained normal-build baseline samples

Milliseconds, rounded to two decimals. The first invocation is a warm-up, not
a controlled cold-cache measurement. Hosted logs retain original precision.

| Platform | Workload | Mode | First | Seven measured samples |
| --- | --- | --- | ---: | --- |
| Local M5 Pro | cat | serial | 51.51 | 34.41, 49.20, 36.33, 114.64, 48.21, 67.11, 41.83 |
| Local M5 Pro | cat | 1 | 174.86 | 121.21, 109.88, 186.08, 226.37, 134.10, 81.68, 97.52 |
| Local M5 Pro | cat | 4 | 44.81 | 40.31, 51.47, 53.98, 45.78, 47.43, 42.82, 47.71 |
| Local M5 Pro | delay-50ms | serial | 1282.26 | 1354.03, 1350.39, 1393.74, 1328.58, 1365.29, 1394.23, 1366.53 |
| Local M5 Pro | delay-50ms | 1 | 1398.14 | 1374.82, 1428.43, 1382.60, 1340.01, 1423.39, 1329.64, 1289.60 |
| Local M5 Pro | delay-50ms | 4 | 319.97 | 314.64, 340.47, 308.57, 327.95, 337.22, 344.34, 309.31 |
| ubuntu-22.04 | cat | serial | 202.48 | 201.31, 201.25, 201.66, 201.76, 201.35, 203.68, 202.28 |
| ubuntu-22.04 | cat | 1 | 240.40 | 240.61, 216.38, 238.28, 238.10, 238.91, 238.96, 239.26 |
| ubuntu-22.04 | cat | 4 | 72.35 | 79.44, 80.06, 80.77, 78.70, 80.36, 81.11, 81.87 |
| ubuntu-22.04 | delay-50ms | serial | 1027.07 | 1026.90, 1026.61, 1026.53, 1026.72, 1028.12, 1027.54, 1027.84 |
| ubuntu-22.04 | delay-50ms | 1 | 1057.96 | 1057.59, 1056.59, 1060.14, 1057.76, 1058.49, 1060.32, 1057.82 |
| ubuntu-22.04 | delay-50ms | 4 | 284.86 | 286.06, 287.24, 285.06, 286.26, 285.07, 285.71, 285.34 |
| macos-15 | cat | serial | 54.29 | 39.56, 41.79, 70.16, 44.64, 41.47, 62.91, 55.44 |
| macos-15 | cat | 1 | 214.24 | 219.61, 278.49, 327.88, 279.07, 255.95, 294.07, 369.91 |
| macos-15 | cat | 4 | 117.17 | 95.57, 91.45, 136.42, 99.03, 90.33, 127.55, 95.54 |
| macos-15 | delay-50ms | serial | 1865.65 | 1979.50, 1916.53, 1908.03, 1674.09, 1820.49, 1644.93, 1879.58 |
| macos-15 | delay-50ms | 1 | 2025.00 | 1950.91, 2212.59, 2180.16, 1860.89, 1832.51, 1830.80, 1683.07 |
| macos-15 | delay-50ms | 4 | 594.90 | 550.38, 533.55, 502.80, 545.76, 545.75, 478.01, 572.20 |
