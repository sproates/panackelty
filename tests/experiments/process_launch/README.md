# Process launch diagnosis

Build with `make native build/experiments/process-launch`. Run
`build/experiments/process-launch /usr/bin/true 10000`, or pass
`./bin/panack 2500` to exercise the development launcher. The probe calls the
actual host implementation. Its wrappers observe syscall errors without
retrying calls or changing their order. Each failed launch makes the probe fail.

The optional fourth argument injects an `EIO` failure at `setpgid`, `chdir`,
`stdin`, `stdout`, `stderr` or `execve`. It is for the diagnostic contract tests,
not stress measurements. `check.sh` covers all stages and verifies that trace
failures do not change the public launch error or captured stderr.

Additional deterministic modes exercise launch ordering: `group-race` forces
child EPERM before a delayed parent assignment (the old dual-writer launch
fails); `inherited-gate` retains another writer descriptor; `group-absent`
falsely acknowledges group creation; `group-error-after-assignment` preserves a
genuine error despite correct membership. `group-cancel` and `group-timeout`
stop admission before execution. These are fault/ordering tests, not natural
kernel-race reproductions. The probe records execution attempts so failure
checks can also prove the command never ran. `group-ready` is the diagnostic
stage for acknowledgement or child membership failures.

Focused process/descendant and fault checks are `build/vm/test_modules process-io`,
`build/fault/test_faults host-process` and `build/fault/test_faults process-io`.
Build their prerequisites with `make native-module-build native-fault-build`.
Both hosted process-launch modes run these checks before their selected trial.

The manual **Validation profile** workflow's `process_launch_trial` input runs
10,000 native launches and two concurrent batches of 2,500 launcher executions
on each supported hosted runner family. It uploads logs even after failure.
This is an explicit diagnostic job, not a scheduled stress workload.

Set `PANACK_PROCESS_LAUNCH_TRACE` to an absolute file path to collect failure-only
diagnostics from the production VM. Each line contains parent/child PIDs, the
failed setup stage and native errno. Paths, arguments and environment contents
are omitted. Logging is best effort, accepts regular files only and never
changes the structured error. Successful launches perform no trace-file I/O.

The isolated validation wrapper enables a temporary trace and prints it when
validation fails, before removing its temporary directory. Expected negative
tests can also appear. A successful run does not print those records.

See the [nightly investigation](../../../docs/roadmap/records/nightly-launch-resilience.md)
for the evidence and remaining uncertainty.

Failure traces also contain the child's process-group/session snapshots and the
parent's group-assignment errno. These are failure-time observations, not a
transactional view of kernel state. Original errno remains authoritative.

For the affected compiler-explanation fixture, select `process_launch_trial=true`
and `process_launch_mode=explanations`. This runs three complete selected fixture
trials (source, compilation and saved execution), preserving any failure across
the batch and uploading the trace and outputs. It does not retry until success.
