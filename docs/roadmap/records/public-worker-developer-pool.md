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

This is the runnable PW5 application slice. Bounded serial/1/2/4 measurements and
remaining end-to-end cancellation/deadline acceptance are still to be reconciled
before declaring PW5 complete. PW6 covers convenience APIs, broader guides and
installed acceptance. Neither performance acceptance nor publication follows from
this batch. This code needs the matching development VM, compiler and standard
library; the published alpha.20 installation cannot run the new worker mode.
