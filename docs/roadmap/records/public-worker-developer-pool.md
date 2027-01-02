# PW5: a streaming developer-tool build

GI#1013. PW4 is integrated through core #1047 (`183c7c15`) and browser #27.
The accepted native/browser checks are linked from the PW4 record. This batch
uses that implementation without changing the VM, compiler or worker API.

## Command and failure contract

`dev-tools build --jobs N ROOT OUTPUT INCLUDE EXCLUDE EXECUTABLE [ARG ...]`
accepts N from 1 to 4, matching the native process adapter's existing admission
limit. The invocation without `--jobs` retains its sorted serial build and
stop-on-first-failure behaviour. Configured task sequences stay serial.

Discovery feeds a bounded queue incrementally. One producer creates output parents
and sends paths, not file contents. N workers each read at most 64 KiB, run the
explicit command with the existing five-second/64 KiB process limits, and publish
a successful result atomically. A separate collector drains bounded completion
messages and reports progress in completion order. Both channels have capacity N.
The coordinator joins the producer, closes input, joins all workers, closes output
and joins the collector. It verifies that the result count matches admitted files.
There is no file-count-sized array of task handles or retained output payloads.

A per-file read, process or write failure produces one failure report and permits
other files to finish. The final summary counts successful and failed files;
exit status is 1 if any failed. A failed transform preserves an existing output.
Discovery, queue, worker-runtime or console failure cancels the pipeline after
owned cleanup. Previously published outputs and progress remain. Such failures
have no successful final summary. No rollback or deterministic completion order
is promised. Existing discovery bounds, symlink rejection, input/output overlap
checks and literal argument/environment handling remain in force.

Only the producer prepares output parents, avoiding competing directory creation.
This remains the example's existing filesystem policy, not protection against an
external actor changing the directory tree during execution.

## Acceptance and remaining work

`tests/developer_workers.sh` exercises source and verified saved bytecode with
1/2/4 workers. Child-process barriers establish actual overlap and check the active
bound without a speed threshold. It also covers empty input, partial failure and
preserved output, missing executables, invalid job counts, producer failure and
incremental discovery reaching its limit after bounded partial publication.
Existing developer-tool and configured-task checks retain serial and relocated
application behaviour. The focused developer-tasks workflow runs these checks on
Linux and macOS; no full verification is required.

The original runnable slice is now followed by the lifecycle and measurement
completion candidate below. PW6 covers convenience APIs, broader guides and
installed acceptance. Neither performance acceptance nor publication follows from
this batch. This code needs the matching development VM, compiler and standard
library; the published alpha.20 installation cannot run the new worker mode.

## PW5 completion candidate: lifecycle and measurements

The runnable application is merged in #1048 (`f67e5153`). This follow-up completes
the selected application gates, subject to focused hosted acceptance and merge.
It does not change the worker runtime or compiler.

`tests/developer_worker_lifecycle.cjs` imports the actual application module.
Source and saved-bytecode cases cancel an enclosing task only after both child
processes have started, and exercise an inherited scope deadline. Both verify
child reaping before return and absence of cancelled output. The cancellation
case then runs another build in the still-live enclosing invocation. Additional
saved cases cover per-file five-second timeouts, preserved outputs, 64 KiB file
payloads, near-limit result messages and collector failure while another child
is running. Collector failure leaves an already committed output intact and
cancels/reaps the other transform. No CLI signal-handling guarantee is inferred
from these scoped-cancellation cases.

The near-limit test exposed one application bug: 64 KiB subprocess stderr exceeds
the console's 16 KiB message limit. The collector now writes diagnostics in at
most 4096 Unicode scalars per chunk. Tests preserve 64,000 UTF-8 bytes of four-byte
characters, for both successful warnings and failed commands, without converting
a valid message into a pipeline failure. Other commands' console policy is unchanged.

### Bounded measurements

Run `node tests/developer_worker_benchmark.cjs` from the checkout. It compiles the
application once, verifies the saved artifact, then compares serial and 1/2/4
workers on sixteen 4096-byte files. Every output and final count is checked after
each execution. Compilation, fixture creation and output verification are excluded
from timings; VM process startup, file/process work and captured progress are
included. One first observation is followed by three repetitions, with execution
order rotated. The workloads are `/bin/cat` and a shell child that sleeps 50 ms
then execs `/bin/cat`. This demonstrates subprocess overlap, not multicore
Panackelty computation.

The table is the second and final local pass, on an Apple M5 Pro, macOS arm64.
The first pass already showed substantial variation for tiny commands; the one
bounded repeat ran without overlapping acceptance tests. No cache eviction or
thermal controls were imposed. “First” is not a controlled cold-cache result.
Raw samples and application hashes are in the [measurement record](public-worker-developer-measurements.json).

| Workload | Mode | First, ms | Repeated median, ms | Repeated range, ms |
| --- | --- | ---: | ---: | ---: |
| cat | Serial | 208.9 | 77.9 | 33.7–112.7 |
| cat | 1 worker | 271.6 | 82.3 | 81.2–203.1 |
| cat | 2 workers | 115.9 | 57.9 | 54.9–71.7 |
| cat | 4 workers | 62.7 | 54.6 | 39.6–64.6 |
| 50 ms child delay | Serial | 1333.2 | 1349.7 | 1321.0–1393.3 |
| 50 ms child delay | 1 worker | 1398.7 | 1397.2 | 1383.8–1415.3 |
| 50 ms child delay | 2 workers | 572.8 | 618.8 | 592.2–621.8 |
| 50 ms child delay | 4 workers | 325.4 | 313.4 | 303.1–316.2 |

On the delayed workload, one worker costs about 3.5% over serial; two and four
workers reduce the observed median to 0.62 and 0.31 seconds. This is evidence that
the application benefits from overlapping real child processes. The short cat
workload is too variable to establish a stable overhead percentage or universal
speedup. Hosted runs repeat the same bounded measurement and retain their samples
in the workflow log; local numbers are not portability thresholds.

PW5 functional acceptance and the bounded measurement pass are covered by this
candidate. PW6 still owns convenience APIs, the remaining generality/reference
matrix and installed acceptance. Overall performance acceptance stays open for
the owner; no new numerical target, release or publication is implied.
