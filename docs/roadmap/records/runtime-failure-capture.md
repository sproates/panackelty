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
