# Source-aware runtime errors: bounded implementation assessment

28 December 2026. [GI#136](https://github.com/sproates/panackelty/issues/136).
Assessment against `ade061fec6ad663831bfa8d64f432e4ae681157f` on `next`.

The first delivery should identify the expression that trapped and the calls
which led to it, for source execution and saved bytecode. The existing source-map
foundation can provide the locations. The missing work is retaining trustworthy
runtime coordinates through failure and joining them to those maps.

This is a proposed implementation design, not a delivered feature or a release
allocation. The assessment is complete; implementation remains open. The issue's
original description predates production instruction mappings and needs to be
read alongside this record.

## What exists

| Evidence | Consequence for this work |
| --- | --- |
| [Source-map contract](../../guides/SOURCE_MAPS.md), `src/compiler/source_maps.panack`, `typed_source_maps.panack` | Explicit v10 mapping and local replay already exist. Reuse their source identity, Unicode coordinates, bounds, lowering reasons and exact-pair validation. |
| `src/compiler/driver.panack`, `driver_use_artifact` | Source runs call `std_host.run`; ordinary and cached compilation need not generate maps. |
| `src/vm/builtins_vm.c` | Nested execution forwards `child.error`, then frees the child's Program. A borrowed Function pointer cannot survive that boundary. |
| `src/vm/execute.c`, `Frame`, `vm_execution_advance`, completion functions | The PC advances before dispatch. Terminal paths clear frames, including asynchronous completion failures. Capturing a stack afterwards is too late; blindly subtracting one from every PC is insufficient for entry/return failures. |
| `src/vm/main.c` and `vm.h` | The public failure is currently a static error message. Preserve that message, failure classification and exit behaviour. |
| `src/compiler/coverage.panack` and VM coverage fields | Coverage shares instruction/source identities but collects execution events and pending completion. It is optional and must not be required for diagnostics. |
| [Native mapping observer](../../../tests/experiments/source_mapping/README.md) | Existing fixtures independently locate actual traps in local/imported/generic/nested/callback code. The observer is test-only and records coordinates before advancing; it is not a production stack API. |

The [validation profile](../../../tests/VALIDATION_PROFILE.md) records typed map
replay, exact mapped/ordinary artifact equality and negative lookup cases. These
are reusable acceptance evidence for unchanged mapping behaviour, not evidence
that runtime integration or async capture already works. No new runtime tests or
performance measurements were run for this documentation assessment.

## Proposed user experience

Keep the original error first, then add a bounded location and call context:

```text
error: VM trap: index out of bounds
  at project/lib/items.panack:12:7 in lookup
  called from project/main.panack:8:3 in main
```

This illustrates the shape, not a promised literal trap string. Preserve the
actual existing message verbatim. Label lowered instructions and unavailable
locations honestly. Multiple origins remain multiple origins; do not select an
arbitrary one. Use the existing diagnostic escaping and code-point coordinates.
Portable `project/` identifiers are not necessarily editor-resolvable paths;
clickable local paths require an explicit validated project-root translation.
No VS Code extension or debugger change is required in this slice.

Proposed first commands:

```sh
panack run --source-errors program.panack -- application-arguments
panack compile program.panack -o program.bc --source-map program.pmap
panack run --source-errors program.bc --source program.panack --source-map program.pmap -- application-arguments
```

Use an explicit diagnostic mode initially because validated mapping has
compilation-scale cost. Ordinary runs retain their current execution route.
This is a proposed rollout choice, not a permanent requirement to opt in. Making
source diagnostics the default should follow measured successful-run costs and
cache integration, rather than silently adding replay to every invocation.

The same mode should support `run --project panack.json`; its map preparation
must use the resolved dependency identities used to produce that artifact.
Existing standalone `locate` support does not establish this project-descriptor
integration. Include a locked dependency project in acceptance.

## Capture before cleanup

Introduce a bounded, allocation-independent failure snapshot owned by the VM,
with at most 32 frame coordinates and an explicit truncation flag. Coordinates
identify the artifact, function index and actual executing instruction index;
include a validity flag and a boundary kind. Retain no Values, arguments, locals
or pointers into freed execution frames. Cap rendering to 32 KiB and indicate
truncation. These are proposed limits to test, not measured memory costs.

Keep a diagnostic current-instruction coordinate on the frame when enabled.
Record caller call sites explicitly before pushing a callee, and preserve an
await site's coordinate while suspended. Capture before every trapping cleanup
path, including asynchronous completion and synchronous `execute` teardown.
A failure before the first instruction has no instruction location. A failure
while installing a callee belongs to the caller's call instruction. Do not
attribute allocation or verification failure to an unrelated last instruction.

The innermost failure wins. Nested bytecode execution must transfer owned bounded
coordinates before freeing its Program, with a distinct artifact boundary.
Coordinates for a child artifact must never be looked up in the compiler's map.
Raw numeric coordinates can survive teardown; function names must be resolved
against the correct verified artifact or copied with an explicit size bound.
Initialisation and `VM child = *vm` copies must reset diagnostic ownership and
avoid shared mutable storage between invocations.

A trapped suspended invocation can show its retained frames and await site.
Separate worker/HTTP-handler executions get their own failure record. Their
launching task is not a synchronous caller; stop at a labelled execution boundary
unless a real retained parent relationship exists. Do not change worker Result
contracts, convert ordinary domain errors into traps, or make handled failures
fatal to obtain a trace. A cross-worker causal history is outside this delivery.

## Connect the record to source

Use a private, versioned diagnostic channel between the native VM and a run
coordinator. Keep program stdout/stderr streaming unchanged; never parse program
stderr for machine records. The coordinator owns the artifact and a private
record destination, starts one VM execution, and renders source context after a
trap. Reuse the launcher's native process-management machinery where its I/O and
signal contracts fit; do not add a second general subprocess framework.

For source mode, prepare the artifact and map together using the existing mapped
compiler, then execute those exact bytes. For saved mode, retain the explicitly
supplied artifact/map/source inputs. After a failure, validate the complete pair
once using existing local replay, then resolve all recorded coordinates in that
single view. Do not invoke `locate` and recompile separately for every frame.
Never rerun the application to reconstruct the failure.

This chooses a separate execution/reporting boundary over making fatal VM traps
catchable by ordinary Panackelty code. The current `std_host.run` cannot return a
structured failure to the compiler: it propagates the trap. Adding a public
catch operation would change language behaviour and is outside this work.

Before implementation expands beyond the native snapshot, prove the coordinator
preserves stdin, interleaved stdout/stderr, arguments, exit/signal status and
cleanup. Its private channel must not leak to application subprocesses. Validate
record version, byte limit, frame count, artifact selection, function and PC
bounds, duplicate terminal records and truncation before lookup. Use a private
invocation directory or descriptor; never discover a neighbouring trace or map.
Do not take source paths or read instructions from the record.

Source attribution continues to require the exact artifact, canonical map,
compiler and captured source closure. Existing map bounds are 1 MiB per source,
8 MiB/256 files per closure and 16 MiB per map. Preserve full-pair local replay;
a checksum alone does not establish attribution. Reuse the existing source
reread check and explain its non-atomic snapshot limit. A private temporary map
contains full source text, so use restrictive permissions and remove it on
normal exit and handled interruption.

Missing, stripped, stale, malformed or oversized diagnostic metadata leaves the
original runtime failure and status intact, with one bounded explanation that
source context is unavailable. A lookup/compiler failure must not replace the
application's error or status. A successful program must not become a failure
because optional diagnostic output failed. Invalid executable bytecode still
fails its existing decoder/verifier checks before execution.

No executable-bytecode format change is needed: instruction identities already
exist and metadata remains separate. Keep v10 bytes and verification unchanged.
The private failure-record format needs its own version and rejection tests.
Changes to mapped emission or deterministic identities discovered during
implementation would require a fresh compatibility assessment.

## Delivery and effort boundary

| Batch | Deliverable and focused evidence | Provisional effort |
| --- | --- | --- |
| 1 | Native bounded snapshot and private record writer; direct/nested/callback/imported/generic traps, pre-entry failure, unwind, OOM, truncation, async completion and lifetime tests | 1 PR, 1–2 engineering days |
| 2 | Source/saved/project coordination, one replay per failure, fallback and process lifecycle; complete source/saved examples and debugging guide | 1 PR, 2–3 engineering days |

Allow a third PR, up to one further engineering day, only if project dependency
mapping or the coordinator needs a distinct reviewed integration. Total estimate
is 3–6 engineering days including focused tests and documentation, not elapsed CI
time or an unattended commitment. Confidence is medium: capture points are
visible, but project-aware replay and coordinator lifecycle need a small proof.
Do not treat the older 1–2 PR estimate as a reason to hide those dependencies.

Time-box that proof to two hours at the start of batch 2: one source trap, one
saved trap, a project import, and stdin/signal preservation. Stop and revise the
design if these require a new general execution API, foreign-map decoder or
bytecode migration. Do not enter an open-ended architecture or optimisation pass.

## Acceptance and performance

| Risk | Required evidence |
| --- | --- |
| Wrong expression or call site | Literal independent expected spans for nested/imported/generic/closure calls, a branch and Unicode; compare source and saved executions of identical artifact bytes. |
| Frames lost at suspension or cleanup | Native tests for a trap after await, an asynchronous completion failure, teardown/OOM and separate handler/worker boundaries; targeted memory instrumentation. |
| Wrong artifact or source | Reuse map mutation fixtures; add trace-to-wrong-artifact, stale source/core/import, absent map, stripped map, relocation, malformed trace and locked-project dependency cases. |
| Changed program behaviour | Preserve original error text, status, stdout/stderr, stdin and signals; ordinary Result errors remain values; successful execution and disabled diagnostics remain unchanged. |
| Metadata hazards | Bound frame/output sizes, reject invalid coordinates, escape control characters, never read metadata-supplied paths, verify temporary/channel cleanup and descriptor inheritance. |
| Repeated compilation or runtime overhead | Compare disabled/enabled success on a call-heavy fixture, failure with one versus 32 frames, cold/warm source runs and saved runs. Report mapping, execution and replay separately; successful disabled runs must do no mapping, tracing allocation or replay. |

Reuse existing compiler/source-map results where code is unchanged. Run the
changed native tests and affected self-hosted map/driver suites, the source-map
observer when attribution changes, and focused Linux/macOS hosted checks. Add
launcher/project fixtures and a relocated installed-layout smoke test for batch
2. Do not run full verification by default or weaken assertions to reduce cost.
There is no claimed numeric performance acceptance threshold yet; present
comparable timings before deciding whether to enable diagnostics by default.

Update the debugging guide and command documentation with implementation, then
record the website follow-up before release. This assessment changes no shipped
command or website claim. Debuggers, breakpoints, variable inspection, full async
history, remote symbol services and a new coverage-report format remain outside
GI#136's first delivery.
