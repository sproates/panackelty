# Nightly reliability investigation

## 20 December: project fixture lifecycle

[Run 50607200578](https://github.com/sproates/panackelty/actions/runs/50607200578)
tested `next` source `01b2f262e0e42bb3ba52939b2e1b53abd1429c9f`.
The workflow's `main` revision is not the tested source. The runtime log reports
two failures in the shared CLI fixture: the package-root race rejected
`PKG_TRANSACTION: Project directory changed during preparation; nothing published`,
and the workspace could not be removed because it was not empty. Both reproduced
locally before correction (62 reported assertions, two failures).

Automatic project preparation changed the lifecycle exercised by `panack run`.
The source-loader race was now racing lock publication first, and the transaction
correctly refused a changed root. The fixture now uses read-only package
resolution followed by the supplied compiler's `--resolved-project` command.
This also fixes the fixture's previously unused compiler argument. It retains
40 attempts, coherent-output checks, narrow failure classifications and the
requirement to observe an actual root-identity rejection. It does not accept
transaction errors as evidence that the source loader was exercised.

The CLI fixture also left three persistent `.panack-project.lock` files and a
library's generated `panack.lock.json` behind. Cleanup removes these named files
after all project commands finish. The production coordinator still preserves
its lock inode, and unexpected workspace contents still fail the final removal.
Successful cleanup does not append a failure assertion, so the unchanged expected
transcript contains 61 passing assertions.

The isolated compiler lane failed earlier, in the compilation-cache fixture:
its temporary installed toolchain omitted `application-runner`, which dependency
commands now need for project coordination. The cache and typed-writer fixtures
now copy that executable alongside their VM and package tool. Both exercise
installed project commands; changing the source-loader race alone would not fix
the compiler lane.
The cache test separately verifies the read-only `check` stale-lock diagnostic
and the preparation refusal from `run`, including unchanged lock bytes and no
cache hit. Previously it expected `run` to report the read-only diagnostic.

The corrected CLI fixture matches that transcript locally. The existing public
dependency suite also passes, including automatic preparation, interrupted
transactions and exclusive project locking. Five race-oracle controls verify
coherent reads with identity rejections, mixed output, unexpected compiler errors,
unexpected preparation errors and failure to exercise an identity change.
The controls run with the existing runner harness. The CLI transcript, all five
controls, compilation-cache suite and typed-writer suite also pass in an Ubuntu
22.04 container with a freshly built VM and Node 24. Both compiler fixture suites
pass on macOS. The final hosted integration outcome is recorded in
[PR #937](https://github.com/sproates/panackelty/pull/937); a green full nightly
remains separate confirmation.

Website impact: none. These corrections restore test intent and fixture cleanup;
they change no public commands or runtime behaviour.

## 19 December: comparison policy and missing fixture tools

[Run 50469479040](https://github.com/sproates/panackelty/actions/runs/50469479040)
tested `next` commit `5d82962adc148881367fad5a4d02b1a160eef418`. The workflow
revision shown by the run API is a different commit on `main`; it is not the
tested source. Comparison with
[18 December's run](https://github.com/sproates/panackelty/actions/runs/50267915026)
shows repeated source/test integration failures, not the earlier artifact outage.

All three compiler lanes rejected optional Beautiful Soup/Scrapy comparison
sources under `tests/no_python.sh`. Those comparisons were explicitly added for
cross-library acceptance, but the blanket source policy was not reconciled.
The correction permits only the eight named regular comparison scripts. Other
sources, unlisted scripts, bytecode caches and symlinks remain rejected. Neither
normal CI nor product code gains an interpreter dependency.

The isolated runtime logs explicitly report `curl: not found` in
`crawl_worker_http.sh`. The restricted native-tool PATH contained `curl-config`
but omitted `curl`; the newer lifetime harness also requires `ps` and `pgrep`.
These utilities are now included and checked by the isolated dispatch regression.
Missing utilities fail before cleanup or build work; negative controls prove that
each missing tool stops the runtime lane at that preflight.
Worker/crawl acceptance checks prerequisites before compiling fixtures.

The separate full-Linux runtime lane passed catalogue acceptance, then failed
inside the aggregate worker/crawl phase without an assertion diagnostic. A local
source/saved lifetime reproduction passed, including exact request counts and
both wrong-record controls. A subsequent Linux container reproduction failed at
the first source checkpoint with `checkpoint acknowledgement missing`. The
launcher backgrounds the project compiler using `<&0`; `dash` replaces stdin
with `/dev/null` before that self-duplication, whereas Bash preserves the input.
A minimal shell reproduction confirms the difference. The launcher now saves
stdin on a separate descriptor before starting either child, restores it as
child stdin and closes the extra descriptor. Closed stdin stays closed.
No timeout, retry or expected-result assertion has been relaxed to make it pass.

Catalogue and lifetime exit traps now report phase, mode, original exit status
and bounded captured output. Nested crawl scripts also receive distinct profile
labels, so the next failure will not appear only as `functional/worker-dispatch`.
Injected fixture failures verify evidence reporting and exit-status preservation.
The first hosted candidate also exposed a clean-checkout assumption in the new
diagnostic regression: it required an existing build directory. That test now
creates its own isolated temporary checkout and build directory.

The source-policy and isolated dispatch regressions pass locally, as does the
full policy target. Documentation/link checks cover the records. Hosted
confirmation is pending. `tests/project_stdin.sh` exercises the actual launcher
with a controlled VM under available `sh`, Bash and `dash` shells: file/pipe
bytes, EOF, closed input, cached/uncached dispatch and preparation/compiler
failure status. It passes on macOS and Linux. The owner authorised hosted
validation and merge after the checks pass; candidate run
[50492366273](https://github.com/sproates/panackelty/actions/runs/50492366273)
tests immutable source `948c7570cebd76e73d89bde9d5709e9f7277bdc4`, before the
stdin and clean-checkout corrections. Its successful lanes are not acceptance
of those later changes.

The corrected launcher passes the complete lifetime fixture in a local Linux
container, source and saved v10, including both deliberate wrong-record controls.
The uncorrected launcher failed at the initial source checkpoint in the same
container image. This establishes a before/after reproduction of the Linux stdin
defect; the hosted matrix must still confirm its own result.

The broad runtime lane in the original 19 December run spent 4,319 seconds
before failing. After the direct Linux reproduction, the two manual full-nightly
runs were stopped, not passed: the initial diagnostic run above and
[50493296103](https://github.com/sproates/panackelty/actions/runs/50493296103).
Acceptance for this correction uses the regular PR checks plus a new manual
`crawl_regression_trial` in the Validation profile workflow. It runs policy and
clean-checkout controls, native prerequisite builds, and the complete source/saved
lifetime test on Ubuntu 22.04, Ubuntu 24.04 and macOS 15. Outputs, errors, request
counts and memory observations are archived. Existing scheduled nightly coverage
is unchanged; focused acceptance is not a claim that a full nightly passed.
The final exact-source hosted outcome and integration are recorded in
[PR #922](https://github.com/sproates/panackelty/pull/922).

Website impact: no new documentation or publication is needed. The launcher
correction restores the existing stdin contract; commands and APIs are unchanged.

## Earlier investigation

14 December 2026. The scheduled workflow lives on `main`, resolves `next` once,
then checks out that immutable source SHA in every validation lane. These are
failures while validating development source, not failures publishing a release.

## Evidence

Five of the thirteen scheduled runs from 30 November through 13 December failed
on their first attempt. This is an observed window, not a projected failure rate.
Manual runs are excluded. GitHub's latest run conclusion can conceal an earlier
failed attempt, so the comparison uses original-attempt logs.

| Date | Run | First failure |
| --- | --- | --- |
| 30 November | [46430984979](https://github.com/sproates/panackelty/actions/runs/46430984979) | macOS runtime: `launch_failed` in a nested CLI test; errno was not yet printed |
| 1 December | [46744939357](https://github.com/sproates/panackelty/actions/runs/46744939357) | macOS installer rollback download: curl 56, HTTP 500 |
| 3 December | [47018612825](https://github.com/sproates/panackelty/actions/runs/47018612825) | macOS source conformance: `launch_failed`, errno 1 |
| 7 December | [47830719450](https://github.com/sproates/panackelty/actions/runs/47830719450) | macOS runtime malformed-artifact test: `launch_failed`, errno 1 |
| 13 December | [49142371819](https://github.com/sproates/panackelty/actions/runs/49142371819/attempts/1) | macOS source conformance, Euler example compilation: `launch_failed`, errno 1 |

The 13 December run tested `4f46d0f7dafe71ed51d30f337bb3b11326f0636e`.
Its failed-job rerun passed on the same source. That proves intermittency; it
does not identify the failed syscall or establish that the runner was at fault.
The older Ruby isolation failure and manual timeout are separate incidents.

## What is known

The installer made a single HTTPS request for each archive and checksum. A
transient HTTP 500 therefore failed a complete validation lane even after its
language tests and earlier installations had passed. Downloads now use curl's
transient-error retry policy: at most three retries, one-second delays and a
60-second retry-start budget. Each attempt retains its 300-second timeout;
the retry budget is **not** a 60-second total wall-clock deadline. Permanent
responses and checksum failures still fail. Nothing retries the entire installer
or activates an unverified download.

There is a second transport detail: the original curl error was **56**, rather
than the usual HTTP-error code 22. A local HTTP/2 TLS fixture reproduced that
exact response on macOS curl 8.7.1. Adding `--retry 3` to `--fail` still made only
one request and failed with 56. `--fail-with-body` kept the response in curl's
HTTP-error classification and successfully retried: two requests, exit zero,
and only the successful payload in the staged output. However, the hosted
Ubuntu 22.04 regression then showed that its older curl does not retry that
`--fail-with-body` response. The final implementation lets curl classify and
retry HTTP statuses without either failure flag, then explicitly rejects any
final status other than 200. Transport errors retain their nonzero exit status.
Error bodies remain in temporary staging and cannot bypass checksum verification
or activation checks.
This reproduces a transport mechanism matching the old log; the original
server-side reason for its HTTP 500 is not available.

The [curl manual](https://curl.se/docs/manpage.html#--retry) describes the
transient-status policy and the separate per-transfer and retry timers.

The dominant launch failure comes from the child's setup/error pipe. The old
message retained errno but discarded which syscall failed: process-group setup,
working-directory change, stream redirection or execution. `EPERM` alone cannot
distinguish them. The previous Darwin process-group postcondition guard was
already present in the failed source. Reapplying it is not a fix.

A parent/child `setpgid` race remains a candidate, not a demonstrated cause of
these runs. Local trials of 30,000 dual-sided and 30,000 child-only assignments
did not reproduce it. A further 10,000 launches through the actual host
implementation also passed locally.

[Hosted diagnosis 49360611149](https://github.com/sproates/panackelty/actions/runs/49360611149)
at `9add89b1be5514494bc58def06754ee28b3f0c38` ran 15,000 launches per platform:
10,000 native commands and two concurrent batches of 2,500 launcher commands.
All 30,000 launches passed without retries. macOS recorded eight parent-side
process-group errors, but no child-side errors or failed launches. Parent errors
alone are not evidence of this fault: the child also establishes its group.
These short launches do not reproduce the full compiler/conformance workload.

## Changes and remaining investigation

Published-release acceptance also exposed a new deterministic mismatch after
the v10 development transition: the shared quick-start transcript displayed
bytecode 10, while the published alpha.16 archive correctly reports bytecode 9.
The installation guide now shows the published output and separately notes the
development format. Candidate archive checks substitute their explicit version
and v10 banner; published-release checks retain the original transcript exactly.
This does not restore production v9 support or change release allocation.

The first full-matrix diagnostic run, [49364247409](https://github.com/sproates/panackelty/actions/runs/49364247409),
then caught a Linux-only test-build defect: `typed_execution.c` used POSIX APIs
without including `platform.h` before system headers. Strict C11 compilation
therefore rejected declarations such as `mkdtemp`, `strdup` and `setenv`.
The test now follows the other host translation units' include convention.
The bounded Linux integration gate also builds this test binary and runs the
launch diagnostic contracts, catching these failures before the nightly matrix.
This adds focused compile/test coverage, not a repeat of the full runtime suite.
After the completed lanes exposed this defect, the remaining old-revision macOS
runtime job was stopped to let the corrected
[nightly run](https://github.com/sproates/panackelty/actions/runs/49365539473) proceed.
Its final disposition is recorded in the integration PR below.

The child now retains both errno and the failed setup stage in its existing
error pipe. An opt-in parent-side trace records those fields and PIDs without
paths, arguments or environment contents. It does not alter `HostError`, captured
streams or process execution. The isolated validation wrapper enables this trace
and prints it on failure, including failures inside nested runners. This wrapper
comes from the tested `next` source, so the existing scheduled workflow picks it
up without a separate `main` workflow promotion.

The stage is still **unconfirmed** for the historical macOS failures. At the next
occurrence, use the preserved stage to choose a reproduction: group establishment
and cancellation ordering for `setpgid`; executable/OS policy evidence for
`execve`; descriptor or directory setup for the other stages. Keep the original
run and exact source/image alongside any rerun. Do not retry arbitrary commands,
ignore `EPERM`, weaken descendant cleanup or mark this launch defect resolved
because a later run passes.

The diagnostic probe and its manual hosted job remain available for that work.
No whole-job retries, lower coverage or reduced validation parallelism were added.

## Validation and performance

During integration, the pinned-action smoke check also exposed an artifact
lookup failure in [49368581887](https://github.com/sproates/panackelty/actions/runs/49368581887).
Upload finalized successfully, but the immediate download reported the named
artifact absent. The API subsequently listed both artifacts as present and
unexpired. The smoke check now retries each artifact read once after three
seconds. A second failure still fails the job, and exact restored bytes are
still compared. This is a bounded read retry, not a workflow rerun policy or
permission to accept missing evidence. Static contracts preserve that boundary.

Focused checks cover injected failures at all six setup stages, missing
executables, trace privacy, unusable trace destinations and preserved public
errors. Existing installer tests check the bounded retry arguments and retain
network, integrity, activation and rollback rejection coverage. Workflow syntax,
action pins and nightly source-pinning contracts are checked separately.

`tests/installer_retry.test.cjs` runs the actual installer download function
against a local TLS peer using real curl. It verifies a 500 followed by success,
one request for a permanent 404, four requests before exhausting repeated 500s,
and replacement of an error body by the successful payload. It runs locally,
in the manual hosted diagnostic job and before published-installer acceptance.

Successful launches add no syscalls or logging: the existing child error pipe
only carries a larger record on failure. Failure tracing is opt-in. Installer
success adds no requests; only a transient failure can add bounded attempts.
The stress job is manual and has a 15-minute timeout. Full local `make check`
passed in 1,184 seconds for the runtime batch, with focused checks for subsequent
installer, transcript and test-header changes. Published installation, rollback
and README release acceptance also passed locally. Exact-head integration and
final nightly results are tracked in
[PR #824](https://github.com/sproates/panackelty/pull/824). Those checks gate
integration of the mitigation and diagnostics; they do not close the unresolved
macOS launch investigation.

## 27 December: TLS expectations and confirmed launch stage

[Nightly 52093696073](https://github.com/sproates/panackelty/actions/runs/52093696073)
tested `371bae8321fb971b8109099c7723e9454e40f017`. All three runtime lanes
failed before the functional HTML groups, so their partial durations cannot
measure the savings from PRs #979 and #980.

The HTTP-stream error contract still expected the old TLS explanations and raw
native details after PR #982 deliberately changed default rendering. Both TLS
expectations are corrected against the implementation. The existing complete
358-assertion stdlib error-contract probe joins `http_tls_reporting.sh`; omitting
that consumer from focused acceptance allowed the mismatch to reach nightly.
The correction changes test expectations, not production TLS behaviour.

The macOS nested runner separately failed the saved `cli_explanations_proofs`
case with `launch_failed` / errno 1. Its failure trace contains two `setpgid`
EPERM records, compared with one in the Linux trace where the nested runner
passed. Expected negative tests also emit records, so the trace is not an
assertion-failure count. It establishes process-group setup as the relevant
stage, but does not prove the cause of the denial. The existing postcondition
guard was present in this revision; reapplying it would not fix the failure.

Failure records now include the child's process-group and session snapshots and
the parent's process-group assignment errno. Snapshots are collected only after
failure using async-signal-safe calls; original errno, error handling, execution
ordering, successful-launch work and descendant cleanup are preserved. The trace
still excludes executable paths, arguments and environment contents. Injection
contracts cover all six launch stages, trace fields, privacy and unusable trace
destinations.

The manual Validation profile workflow accepts `process_launch_trial=true` with
`process_launch_mode=explanations`. It runs three complete source/compile/saved
trials of the affected fixture on Linux/macOS with the prepared stage-two
compiler. Every failed trial keeps the job failed, even if later trials pass.
The default stress mode is retained. Neither mode runs full verification.

A passing bounded reproduction does not close this intermittent macOS issue.
Use the richer record at its next occurrence to distinguish group/session state
from parent assignment failure before changing process semantics. No arbitrary
command retries, ignored EPERM errors or weakened cleanup are introduced.

## 28 December: crawler pacing observation failure

[Nightly 52285848277](https://github.com/sproates/panackelty/actions/runs/52285848277)
actually tested `34d87a3d71346b74ce7660f1a1d05c96dbe0b982`, as recorded by its
source-resolution job and evidence summary. The workflow revision reported by
the run API is not that tested revision. The macOS runtime lane failed in
`crawl-batch`, phase `saved-contracts`, with
`retry_checks: retry bypassed shared site pacing`. The source case passed.
This is distinct from the 27 December TLS expectation and nested-launch failures.
The previous launch investigation remains open; this change does not claim to
resolve it or establish whole-nightly acceptance.

The failing assertion combined completion, request count and a server-observed
45 ms minimum gap for a 50 ms client admission interval. The archived message
did not retain those values, so it cannot establish which subcondition failed.
Inspection found that server observation latency can compress the measured gap:
the first request can consume its admission interval before the server records
it, leaving the following retry legitimately close to that observation.

A local controlled reproduction delayed only the first server observation by
100 ms. The unchanged pacing implementation completed all three requests, while
the old assertion failed with `complete=true requests=3 minimum_gap_ns=37685000`.
The ordinary local source/saved/native suite passed before this perturbation.
This establishes a false-failure mechanism, not proof of the unrecorded timing
values in the hosted failure.

Retry, concurrent-site and cross-origin pacing assertions now measure elapsed
time around the client sequence: three 50 ms admissions require at least 100 ms,
three 100 ms admissions at least 200 ms, and two 80 ms admissions at least 80 ms.
Completion, exact request counts, robots decisions and sink accounting remain
checked. Server gaps remain diagnostic values. Both ordinary and delayed-server
retry cases run in source and saved bytecode.

Separate native controlled-clock assertions check every admission boundary,
including one nanosecond early, millisecond rounding, two callers sharing a gate,
non-reserving repeated waits and late starts. They exercise the production gate
through the existing test-only syscall wrapper. Production code, timeout limits
and retry policy are unchanged. Failure messages now retain completion, counts,
client elapsed time and server gaps instead of conflating them.

The opt-in crawler profile runs the complete focused batch suite on Linux and
macOS, including the clock tests; existing Linux contention trials remain.
Acceptance is recorded in the delivery PR. Existing successful nightly lanes are
reused; no full verification or whole-nightly rerun is required for this change.

## 28 December: single-owner process-group setup

The remaining launch investigation starts from the 27 December child-side
`setpgid` EPERM above, not the unrelated crawler timing assertion. The richer
28 December trace contains only the expected injected group failures; it does
not supply new observations of the intermittent launch failure. Earlier large
stress probes are reused rather than repeated as a substitute for a diagnosis.

The launcher had two competing group assignments, one in each process. Its
child-side EPERM guard checked membership immediately. If the parent had not
finished assignment, that check could not establish the postcondition and the
child exited before the parent completed. The independent
[Darwin overlap report](https://www.mail-archive.com/bug-bash%40gnu.org/msg36424.html)
supports testing this ordering, but does not establish the kernel cause of the
Panackelty run. The historical log lacks the later group/session fields.

The controlled `group-race` probe returns child EPERM and delays the parent's
assignment by 30 ms. Against `49c315df`, all three launches fail with child
EPERM and parent ESRCH: the child has already exited. The ordered implementation
passes all three. This is a deterministic fault-and-ordering reproduction, not
a natural reproduction or proof of the underlying Darwin kernel defect.

The parent now exclusively establishes the child's group. The child waits on a
private pipe for an explicit byte, verifies that it leads the requested group,
then performs the existing directory/stream setup and execution. Parent-side
EPERM is accepted only if membership is already correct; other errors fail with
their original errno. Cancellation and the original deadline are checked before
acknowledgement. Failure cleanup kills the child/group and reaps the child before
closing the gate, so failure cannot grant execution accidentally.

Using a byte matters: concurrent forked children may inherit another launch's
writer descriptor. Waiting for EOF could deadlock those launches. An extra-writer
regression verifies progress without EOF, and the process-service contract starts
all four workers before awaiting any. Missing membership, genuine setup errors,
cancellation and deadline expiry have zero execution attempts. Existing descendant
cleanup tests cover cancellation, timeout and output limits. The test-only
`host-process` selector covers all five pipe acquisitions, group postconditions,
allocation/syscall failure cleanup and clocks without running the whole fault suite.

The existing error pipe and public `HostError` are unchanged. The opt-in trace adds
`group-ready` for acknowledgement/membership failures; successful launches still
write no diagnostic file. The existing thread-local SIGPIPE handling is shared
by stdin writes and the acknowledgement. No command retry, arbitrary production
sleep, new session, permission bypass or relaxed timeout is introduced.

Local acceptance passes the diagnostic/ordering regressions, process I/O and
descendant contracts, process fault checks, and three complete selected
`cli_explanations_proofs` source/compile/saved trials. A 1,000-launch native probe
has no failures. In three interleaved 200-launch comparisons on this Mac, elapsed
seconds are 0.55/0.26/0.28 before and 0.38/0.24/0.24 after. This small check shows
no visible regression; it is not a throughput improvement claim or whole-project
performance measurement. The handshake adds a pipe and acknowledgement operations.

The existing opt-in `process_launch_trial`, mode `explanations`, runs the ordering,
process cleanup and selected compiler-fixture checks on Linux/macOS. Final hosted
evidence is recorded in the delivery PR. No full verification is required. The
competing child assignment is removed, but attribution of the historical kernel
denial remains limited by the original logs; a future failure must be classified
by its new stage rather than assumed to be the same defect. Website impact: none;
this restores existing launch/isolation behaviour on `next`, with no new public API.
