# Native runtime failure capture

28 December 2026. Intermediate implementation for
[GI#136](https://github.com/sproates/panackelty/issues/136), following the
[bounded assessment in PR #991](https://github.com/sproates/panackelty/pull/991).

The native VM can retain instruction coordinates before a trap clears its
frames. An internal caller attaches a `VMFailure` buffer through `VM.failure`;
ordinary invocations leave it NULL. This does not yet print source locations or
introduce a public command. Source-map replay and the private reporting channel
remain the next integration batch. The bytecode format is unchanged.

## Contract

The caller owns the fixed-size buffer and keeps it alive for the invocation.
Capture allocates no memory, retains no Values and stores no borrowed pointers.
It records up to 32 innermost-first function/instruction pairs, with explicit
capture, truncation and unavailable-origin flags. Coordinates refer to the
invocation's Program. An unavailable origin means any retained coordinates are
callers, not a substitute location for the failing operation.

Dispatch records the actual instruction before execution. The origin survives a
popped return frame or a partially installed callee; caller frames retain their
call instruction while the callee runs. The same cleanup capture applies to
pending native completions, including retained await frames. The first captured
failure survives subsequent cleanup. The existing static error message, fault
classification, runtime status and Result behaviour are unchanged.

Fresh accepted invocations reset the buffer. Busy re-entry leaves it untouched.
An allocation failure before an execution exists records a failure without an
instruction. Successful completion and ordinary cancellation do not manufacture
a failure. Caller-owned storage must not be shared by simultaneously active VMs.

Nested bytecode uses separate stack-owned capture storage and copies its result
before freeing the nested Program. `nested_depth` marks a different artifact;
these coordinates must never be looked up against the parent's map. It is a
boundary marker, not a persistent artifact identity or a cross-artifact stack.
The reporting integration must supply artifact identity or leave that nested
location unavailable. Parent frames are not appended to a child's coordinates.

Task and TCP-handler templates explicitly clear borrowed capture storage.
Crawler callback templates already construct separate VMs without inheriting
it. Automatic task/handler report ownership and cross-worker causal history are
not delivered here. Native embedders can attach separate buffers to separately
owned executions; this change does not alter task or worker Result contracts.

## Validation and cost

Focused assertions cover deep-stack truncation, sticky capture, busy re-entry,
reset after failure, successful completion, missing entry, call-setup failure,
unavailable origins, pending completion failure and a trap after resumption.
An actual two-frame await fixture verifies both retained PCs. A task lifecycle
fixture checks that a parent buffer is not overwritten by a copied VM.
Allocation-fault sweeps cover frame growth, completion, suspended destruction,
traps, nested typed bytecode and invalid nested artifacts. Nested capture is
checked after the child Program has been freed.

Run the focused assertions with:

```sh
make -j4 native-module-build native-fault-build
build/vm/test_modules failure-capture
build/fault/test_faults failure-capture
```

The capture assertions also run through the existing complete native suites.
The manual Validation profile's `native_failure_capture=true` selection runs
these focused tests, surrounding lifecycle checks and instrumented capture on
Linux and macOS, excluding the broader profiles. The first Linux sanitizer build
exposed a GCC `-O1` format-truncation warning in the existing argument-order test;
its name buffer now accommodates the full printed integer range. The argument
tests run in both normal and instrumented profiles, without suppressing warnings.
The subsequent macOS run passed capture but exposed a zero-time poll assumption
in the existing zero-grace TCP fixture. Its test-only observer now waits for the
listener and writer to be ready before the scenario's single combined poll;
it consumes neither event. Production builds omit the observer. The original
immediate-completion and two-cancelled-client assertions remain, with a focused
20-case normal/instrumented selection. No server shutdown logic changes.
Use the same two focused commands against an address/undefined-sanitized build
for lifetime validation. No compiler rebuild, full verification or source-map
rerun is required to establish these native contracts. Existing source-map
acceptance remains evidence for the unchanged mapping foundation, not proof of
source integration.

Disabled capture adds a conditional dispatch check and internal structure fields;
it is not claimed to be zero-overhead. Enabled capture updates coordinates per
instruction and scans Program function identities only on failure. Snapshot
storage belongs to the opting-in caller, and frame traversal is capped at 32.
This slice makes no numerical performance claim. Compare successful disabled
and enabled execution before deciding on default diagnostic behaviour.

There is no website change: no new user-facing command or diagnostic is shipped.
The following batch must still establish the private record format, source/saved
artifact association, bounded rendering, project-aware replay, process lifecycle
and debugging-guide examples before GI#136 can be completed.

## Integration proof, 28 December 2026

The bounded follow-up used native capture from `e819db34` and the existing local
v10 compiler/source-map commands. A temporary C probe linked the production VM
objects, attached `VMFailure`, executed saved artifacts once and wrote captured
coordinates to a separate owner-only, close-on-exec file. It did not replace the
interpreter, step instructions, rerun the application to recover a stack or
change the source-map implementation. This is investigation evidence, not a
shipped coordinator or a new permanent acceptance suite.

| Existing fixture | Captured instruction | Validated location |
| --- | --- | --- |
| `tests/experiments/source_mapping/fixtures/nested.panack` | `nested:4`; caller `main:5` | `2:3`, `items[indices[index]]`; caller `4:29`, `nested([7], [2], 0)` |
| `tests/experiments/source_mapping/fixtures/imported.panack` | `$module1_imported_pick:2`; caller `main:3` | `project/lib/pick.panack:2:3`, `items[index]`; caller `2:29`, `imported_pick([7], 2)` |
| `tests/experiments/source_mapping/fixtures/generic.panack` | `pick_generic:2`; caller `main:8` | `3:3`, `items[index]`, retaining code-point offsets after the Unicode comment |

Each fixture exited 1 and produced identical stdout/stderr through ordinary
source execution, native saved-bytecode execution and capture-enabled execution.
`examples/async_console_input.panack` retained stdin and output: input `abc`
produced `Received 3 characters.` and no failure record. Terminating that
capture-enabled invocation while it awaited stdin retained SIGTERM status 143.
This establishes the direct native runner's behaviour. It does not establish
signal forwarding, cleanup or stderr ordering in the proposed coordinator.

Existing `locate` validated each artifact/map pair before returning the expected
expression. The proof invoked individual lookups; production must refactor that
operation to validate once and resolve every recorded frame from the same view.
The emitted imported name differs from the source selector
`project/lib/pick.panack:imported_pick`. Resolve numeric function indices through
the validated emitted artifact and `SourceMapView`; never derive a source path or
declaration name by manipulating the runtime symbol.

One concrete integration gap remains before public command work: the resolved
project route accepts ordinary compile/run options, whereas mapped compilation
uses the standalone source loader and a binding graph without resolved package
dependencies. Reusing `load_project_for_source_map(entry)` for a manifest project
would lose its package-resolution context. The existing
`load_project_package_sources` already enables bounded loading and retains that
context. Wire it into mapped emission and replay through the resolved descriptor,
and verify artifact equality
against ordinary project compilation. Include a locked local dependency and its
source changes in that acceptance. Do not silently fall back to standalone
compilation or fetch dependencies during diagnostic rendering.

Recommended order: project-aware mapped compile/replay and one validated
multi-frame lookup, then the private trace channel and run coordinator. The
coordinator still needs explicit tests for streaming stdout/stderr, argument
boundaries, stdin, forwarded signals, descriptor inheritance, private temporary
files and cleanup. The proof supports reusing v10 maps and capture without a
bytecode migration; it does not close batch 2 or GI#136.

## Project replay and batched frame lookup, 29 December 2026

The next implementation adds project-aware mapped compilation and lookup through
`--project`, using the normal resolved descriptor and package preparation context.
Repeated `--frame FUNCTION_INDEX PC` arguments resolve up to 32 captured
coordinates from one replay. Exact artifact, source closure and normalized
resolved-graph identity must match before any frame is rendered. Invalid later
frames produce no partial trace. The [source-map guide](../../guides/SOURCE_MAPS.md#projects-and-captured-frames)
describes the commands, bounds and relocation contract.

Focused acceptance covers mapped/ordinary byte equality, imported declarations,
whole-stack order, one native inspection for 2 and 32 frames, invalid coordinates,
oversized output, relocation, changed source, changed unused exports, corrupt
artifacts/maps and missing locks without automatic preparation. Existing named
and reverse lookup checks remain in the selected suite. The native capture from
PR #992 is unchanged; its Linux/macOS normal and instrumented evidence is reused.
No full verification is required for this compiler/launcher boundary.

Ordinary execution does not enter this path. A batched lookup still pays for one
local compilation; it removes repeated compilation per frame rather than claiming
a generally faster compiler. This is not runtime performance acceptance.

The private capture transport, artifact ownership across nested invocations,
source/saved run coordination, process lifecycle and automatic diagnostic examples
remain open. This delivery does not complete GI#136 or allocate a release.

Local acceptance passes: 82 source-map unit assertions, 57 existing CLI cases,
eight project-launcher scenarios, typed-origin contracts and launcher stdin
controls. Workflow/layout and documentation checks also pass. The dedicated
`source_map_replay` profile selects only these checks on Linux and macOS; all
other profile jobs are excluded. Hosted results are recorded in the delivery PR.

## Private reporting and automatic diagnostics, 29 December 2026

`run --source-errors` now connects the native snapshot to automatic diagnostics
for standalone source, saved bytecode and resolved projects. The
[runtime-error guide](../../guides/RUNTIME_ERRORS.md) documents the explicit mode,
complete examples, fallback behaviour and current boundaries. Ordinary runs stay
on their existing path; making this the default is not part of this delivery.

The existing native application runner owns compilation, one execution and
failure-only replay. Its extracted child helper retains stdio and signal
forwarding. The diagnostic coordinator cleans up before re-raising a child's
termination signal, preserving native signal identity as well as shell status.
Replay has a 60-second deadline; a timed-out lookup cannot replace the original
runtime failure. Source project preparation uses the ordinary locked preparation
adapter. Saved-program metadata and post-failure replay do not fetch dependencies.

An owner-only, close-on-exec descriptor carries a versioned record of at most
298 bytes. It binds the decoded artifact bytes through SHA-256, then records
flags and up to 32 numeric frames. It contains no path, local or argument values.
The compiler validates its exact length, version, flags, count and identity,
then uses the existing full artifact/map replay. Nested-artifact coordinates are
explicitly unavailable rather than looked up in the parent map. Invalid later
frames cannot publish partial context. Rendered diagnostics are capped at 32 KiB.

Focused evidence includes native record encoding/ownership/descriptor contracts,
12 self-hosted record-parser assertions, the existing 82 source-map unit and 57
CLI checks, and 18 coordinator scenarios. These cover imported/generic/source/
saved parity, one execution and one replay, malformed identity/coordinates,
missing metadata, optional-map fallback, arguments and deliberate exit, stdin,
streaming output, traps after await, descriptor inheritance, project preparation,
changed dependencies, nested artifacts, truncation, native signal termination,
private permissions/cleanup, a closed diagnostic reader and bounded replay. The new C writer and coordinator
also run under address/undefined sanitizers. Existing protected-entry and project
stdin checks cover consumers of the shared process helper. Capture internals and
typed-origin validation reuse #992/#993 evidence; no full verification is needed.

A small local timing control used 500,000 calls to `add` and five interleaved
observations per mode. Saved execution medians were 0.08s ordinary and 0.09s with
diagnostics; the first diagnostic observation was 0.29s, with subsequent values
0.08–0.09s. Source medians were 0.16s ordinary and 0.22s with diagnostics. Saved
user CPU was 0.08s in both modes; source mapping adds compilation and inspection.
These are coarse, warm-development-machine observations, not a general benchmark
or default-on acceptance. Success does no failure replay. Existing one-inspection
2/32-frame evidence remains applicable to the unchanged batched lookup.

The first explicit runtime diagnostic path is implemented. Default-on cost/cache
acceptance, cross-worker causal history, separate handler reports and attribution
inside unregistered nested bytecode remain outside this delivered path. No new
bytecode version, release allocation or website publication is introduced. The
runtime guide should accompany the release that includes this feature.
