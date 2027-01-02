# Panackelty virtual machine

The Panackelty VM is a stack machine. Every call frame owns a program counter, local
variables, and an operand stack. Its instruction set covers constants, local
access, arithmetic, collection and algebraic-data construction, iteration,
control flow, calls, and returns.

Start with the [VM execution guide](../../docs/guides/VM_GUIDE.md) for instruction
listings and worked programs showing the operand stack, locals, call frames,
and output at each step.

The portable C11 VM is the execution target. Tests check its behavior against
independent fixed expectations. Seed regeneration
uses verified self-hosted stages on this VM.

The VM trusts neither source compilation nor bytecode files. Serialized
artifacts are verified before execution, and safety checks such as bounds
checking and `Nat` underflow remain enforced at runtime.

The frozen version-9 execution semantics and instruction stack effects live in
[`../bytecode/FORMAT.md`](../bytecode/FORMAT.md). The VM converts invalid dynamic
bytecode state into a Panackelty trap so host-language indexing, lookup, type,
and arithmetic exceptions do not cross the runtime boundary. A shared forged
runtime corpus exercises indirect-call validation, `Nat` underflow, zero
division, invalid byte and UTF-8 values, missing map keys, and single- and
multi-value stack underflow against both VM implementations.

The in-progress typed transport implementation includes an internal bounded
schema-section reader, `decode_schema`. It produces copied, budgeted metadata;
it is not an executable artifact entry point. The launcher defaults to v10.
The native VM and bootstrap use v10 exclusively. A historical reference
decoder remains isolated in the tests. See the [development section contract](../../docs/roadmap/records/typed-artifact-execution-contract.md#development-schema-section-reader)
for its provisional encoding, limits and ownership rules.

`panack-vm disasm ARTIFACT.bc` decodes and verifies a complete v10 artifact before
printing anything. `panack-vm disasm -` accepts the same bytes from stdin,
rejecting input beyond 16 MiB. Typed source-map replay uses this route with a
30-second process deadline and a 16 MiB output limit. It does not create an
execution environment or invoke main.
The development launcher exposes this for saved bytecode and temporary source
compilation. The direct compiler uses the same native disassembler.
The native listing is diagnostic, not lossless
assembly: it includes declaration identities, type expressions, binders, function
contracts, fields, variants and every instruction operand. `tN` identifies an
owner-local schema expression; instruction PCs are local to each function.
Schema kind, effect and package numbers follow the development schema encoding.
Guard rows identify the base and node range but explicitly mark predicates as
not expanded. Strings quote and escape controls, including embedded NUL bytes.
String constants retain their explicit byte lengths; v10 interpolation fragments
reject embedded NUL bytes during decoding. No decoder or instruction layout
change is required.

The opt-in profile uses `typed_native.c` to reconstruct results from six approved
Path/Duration helpers. Full canonical schema checks precede checked construction;
it does not provide general adoption of untyped values. Verification-derived
result indexes are not serialized. Native result allocation and schema ownership
are covered by the typed execution allocation-failure tests.

Within a typed call, resolving its exact result expression reuses the already
resolved result handle when the schema budget is open. The caller receives its
own retained reference. Empty construction slots, other expressions and failed
retains use the general resolver; a closed budget preserves its existing error
behaviour. Call-result reuse needs no separate storage. Value and guard checks still
run, although successful reuse can avoid allocation and identity-comparison work.

The general resolver also weakly shares fully closed compound roots by expression
index within one schema owner. Generic-dependent expressions and graph children
use the original resolution path. Owner, binder, argument and budget checks still
precede lookup, and failed retains fall back to construction. The cache owns no
handle references; final release clears its matching slot before using the same
handle storage for the destruction worklist. Handle size is unchanged. The owner
is charged for one pointer per type expression and one closedness bit per
expression, rounded to 64-bit words, plus header and alignment costs. Runtime
value, collection and guard checks remain active.

Snapshot eligibility computes a bounded fixed point of generic parameters that
reach stored fields or variant payloads. Phantom resource arguments are allowed
without erasing their nominal identity; stored resources still reject, including
empty containers and unused variants. Recursive applications use the finite
declaration graph rather than expanding handles. The existing schema workspace
and eligibility work limit bound the analysis, with no persistent cache.

The native representation, ownership, allocation, and reclamation rules are
specified in [`VALUE_MODEL.md`](VALUE_MODEL.md).

## Internal resumable execution

`vm.h` exposes an experimental C execution handle, not a stable embedding ABI or
source-language concurrency feature. `vm_execution_create` retains arguments
and borrows the VM, verified program, snapshots and host context until destruction.
One handle owns that VM context until `vm_execution_destroy`; independent VM
contexts can be interleaved on the same thread. Neither context nor values may
be shared concurrently across threads.

`vm_execution_advance(handle, budget)` dispatches at most that many instructions,
including calls and returns. Zero does no work. It returns `VM_YIELDED`,
`VM_COMPLETED`, `VM_TRAPPED` or `VM_EXITED`; terminal states are sticky. A
re-entrant advance returns `VM_BUSY`, a second create fails without changing the
first invocation, and destruction refuses while the handle is running.
`vm_execution_result` borrows the completed result until destruction; retain it
to keep it longer. `vm_execution_exit_status` is meaningful only after `VM_EXITED`.
Destroying a yielded execution releases all frames, locals, iterators and stack
references. Destruction invalidates the handle and allows reuse of its VM.

This mode intercepts `process_exit` as an outcome, rejects both nested-bytecode
services, and rejects other effectful services unless a trusted immediate host
adapter supplies them. The adapter borrows arguments, returns an owned result
(or a static error), and must remain bounded and nonblocking. It is not a
security boundary: native adapter code must not bypass these rules. There are
no pending host requests in this immediate-adapter API. The separate fixed-service
experiment below adds waiting and internal task lifetimes. Native TCP is a
separate explicit opt-in described below; fake task sessions do not enable it.
Source async awaits use the typed service below.
An instruction budget does not bound a long numeric operation, destructor or
native callback in wall-clock time.

The synchronous `execute` adapter runs the same dispatcher to completion with
legacy host behavior, including CLI process exit and synchronous nested bytecode.
It rejects re-entry on an occupied VM without modifying that invocation's error.
The source async slice uses bytecode version 9 and a refreshed compiler seed.
See the [design proposal](../../docs/design/EXECUTION_CONCURRENCY_DESIGN.md) for later
stages and [measured overhead](../../tests/VALIDATION_PROFILE.md) for this step.

`main.c` is the entry point for the portable C11 seed executable. Its `check` command performs
bounded version-9 decoding and independent semantic verification; `run`
executes verified artifacts with the reference-counted value model, exact
numerics, persistent collections, UTF-8 operations, and stable host ABI. It
accepts and runs the complete compiler and standard-library artifacts and
consumes the same malformed vectors as the self-hosted decoder. Build it with
`make native`. The build defaults to `CFLAGS=-O2`, retaining strict C11 and
warning checks. `CC`, `CPPFLAGS`, `CFLAGS`, `LDFLAGS`, and `LDLIBS` are
configurable. Run `make clean` before changing flags, for example before
`make native CFLAGS="-O0 -g"` for debugging. Optimisation does not change the
bytecode contract or disable runtime verification.

String construction records code-point count and whether every byte is ASCII.
Length is constant time, and ASCII indexing, slicing, and prefix-offset lookup
avoid rescanning the string. Non-ASCII offsets retain UTF-8 traversal. Constructors
calculate metadata for raw-byte producers such as interpolation, slicing,
reversal, decoding and host inputs. String addition combines the existing
character counts and ASCII flags instead of scanning the concatenated result.
Both paths share allocation and copying; bounds and UTF-8 validation remain in place.

String addition, byte append/concatenation and array concatenation construct the
result directly in its final allocation, avoiding a temporary combined buffer.
Byte storage retains its trailing NUL; concatenated arrays retain each element
independently. Input storage is never modified. Constructors reject size overflow
before allocating or reading inputs.

Array append uses bounded sharing between an immutable prefix and its next
version, amortizing eligible repeated growth while preserving retained snapshots.
A bounded ownership check sends possible cycles and large object graphs to the
independent-copy path.
The [value model](VALUE_MODEL.md#persistent-array-append-storage) defines ownership,
release order and allocation-failure behavior.

Repeated Map get/has and Set has operations can memoize an index into the
unchanged ordered entries. The current threshold is 32 entries and eight
lookups. Supported scalar keys use hash lookup with equality-checked collisions;
decimal, rational, compound and opaque keys retain the existing scan. Index
allocation failure also falls back to scanning. Updates create an unindexed
value; aliases and older snapshots keep their own index until final release.
The index does not change ordering, equality, bytecode or per-Value allocation
size. See the [collection-index record](../../docs/history/performance/VM_COLLECTION_INDEX_TRIAL.md)
for supported domains, measured workloads and memory costs.

Rational arithmetic uses normalized arbitrary-precision numerator/denominator
pairs. `Unit` has its own runtime tag; `.nat()` and `.dec()` perform exact checked
conversions and trap rather than discard precision.

Opaque paths and time values are implemented in `host_types.c`. Lexical paths
preserve native bytes; durations and instants use exact integer storage. Typed filesystem, process, and sleep operations are implemented separately
in `host_capabilities.c`, including descriptor ownership, concurrent stream
collection, resource limits, and structured host failures. See `VALUE_MODEL.md` and
`../../docs/reference/SPEC.md` for ownership, signatures, error behavior, and clock scope.

## Internal task lifecycle experiment

`tasks.h` / `tasks.c` build a bounded session around the same dispatcher. Each
task owns a VM context and execution. The session borrows a verified program and
argument/environment snapshots; these must outlive it. All session APIs, including
creation/destruction across sessions, run on one thread. This is experimental
internal C infrastructure, with no public ABI or language task syntax.

A host creates roots and children explicitly. Children can be added while a
parent is ready or waiting, never after its body finishes. Successful bodies join
all children before exposing their result. A child trap, exit or independent
cancellation fails its parent and cancels siblings, propagating through ancestors.
Parent cancellation cancels unfinished descendants. Completed children and their
results remain inspectable. Task records retain static errors and exit outcomes
in creation order; cancellation cannot overwrite a completed terminal outcome.
There is no detached work or user finalizer execution.

`vm_execution_create_pending` uses a deliberately narrow fake service: `print`
registers a borrowed input and suspends with `VM_WAITING`; the session retains the
input until acknowledgement or cancellation. Direct and indirect calls share this
path. Completion produces only `Void` or a static error, so arbitrary values cannot
violate the service's return type. `vm_execution_complete_print` changes readiness
without running bytecode inline. Other host effects remain unavailable, with
`process_exit` intercepted and nested bytecode rejected. Ordinary CLI printing
and the immediate host API retain their existing behavior.

Operations carry a session-qualified task id and per-task generation. Duplicate,
late, forged and cross-session completions are rejected. A full FIFO queue rejects
enqueue without consuming the wait; the host can pump and retry. Cancellation
before delivery invalidates even an already queued completion. Cancellation after
delivery can still cancel the unfinished task, but releases no request twice.

Pumping drains queued events, expires deadlines, then dispatches ready tasks in
round-robin order, one instruction per turn, within the supplied total budget.
Zero budget processes events/timeouts only. The host supplies virtual monotonic
ticks; backwards time is rejected. Children inherit the earlier ancestor deadline;
`UINT64_MAX` means no deadline. Deadlines include joining scopes: a queued result
delivered at the deadline does not make an unfinished task immune to cancellation.
The next task deadline is exposed for a host adapter. These cancellation deadlines
use virtual ticks; real timer waits use the OS monotonic clock and are polled
without blocking before budgeted dispatch. They do not reinterpret virtual ticks.

Limits bound total admitted tasks and queued completions, with one pending request
per task. Task slots/results remain reserved until session destruction; this
prototype is unsuitable for an indefinitely running service. Task/ancestor scans
and joins are linear or quadratic in the configured task bound, and a pump's
instruction budget excludes event delivery/cleanup. Numeric operations, allocation
and reference destruction also have unbounded wall-clock cost. No latency claim,
production default limits, general resource registry or task trace is supplied.

Destroying a session releases frames, results, queued metadata and retained fake
requests. The fake service has no external producer. A real backend must prove
producer quiescence before freeing its session; identity validation does not make
calls through a freed session pointer safe. The experiment proves synchronous
runtime-owned cleanup, not cancellation of native OS operations.

## Finding the implementation

Read `main.c` for the complete load → decode → verify → execute path. Each C file
is a separate translation unit; headers declare shared types and contracts, and
private helpers remain static. `Reader` belongs to `decode.c`; `Frame` and `Local`
belong to `execute.c`. No implementation is included through a header.

| Component | Files | Responsibility |
| --- | --- | --- |
| Program model | `program.h`, `program.c` | Decoded constants, named functions, instructions, cleanup |
| Schema ownership | `schema.h`, `schema.c` | Bounded v10 declaration/type/function/variant metadata, closed generic environments, checked values and independently retained budgets |
| Loader | `decode.h`, `decode.c` | Bounded v10 decoding; integrates the declaration, function and variant schema sections |
| Verifier | `verify.h`, `verify.c` | Canonical order, jumps, call arity and purity; v10 schema, binder and typed-instruction checks before checked execution |
| Values | `value.h`, `value.c` | Tagged values, constructors, equality, reference counting |
| Numerics | `numeric.h`, `numeric.c`, `bigint.h`, `bigint.c` | Exact arithmetic and checked conversions |
| Text support | `buffer.*`, `render.*`, `utf8.*` | Byte buffers, value formatting, UTF-8 traversal |
| Execution | `vm.h`, `execute.c` | Invocation context, frames, stack, locals, opcode dispatch |
| Native TCP | `tcp.h`, `tcp.c` | Owned nonblocking request/response, bounded buffers, monotonic timeout |
| Task experiment | `tasks.h`, `tasks.c` | Scoped task ownership, fake waits, virtual deadlines, bounded host pumping |
| Public scoped owners | `worker_scope.*`, `scoped_run.*` | Typed tasks/channels, nested continuations, ancestor admission, root scheduling and borrowed endpoints |
| Owned service workers | `worker_group.h`, `worker_group.c` | Fixed independent roots, explicit expected completion, supervised failure and bounded outcome records |
| Native message transport | `worker_queue.h`, `worker_queue.c` | Copied byte messages, cancellable waiter tickets, retained-byte bounds and reconciled abort dispositions |
| Native queue wake bridge | `worker_wait.h`, `worker_wait.c` | Bounded Void and typed byte-result waits, retained completions and owner-visible transfer outcomes |
| Owned native byte service | `worker_service.h`, `worker_service.c` | Queue ownership, cancellation barriers, invocation permissions and native-minted source endpoints; byte payloads only |
| Builtins | `builtins.h`, `builtins.c`, `builtins_internal.h` | Shared arity/purity/handler registry |
| Builtin domains | `builtins_text.c`, `builtins_collections.c`, `builtins_numeric.c`, `builtins_vm.c` | Operations and nested bytecode execution |
| Host boundary | `host.*`, `host_types.*`, `host_capabilities.*` | Invocation snapshots, legacy I/O, paths, clocks and typed services |

`vm_tasks_spawn_callable` and `vm_worker_group_add_callable` admit existing named
or captured async callable values. Explicit arity excludes captures. Admission
retains captured values and arguments in the execution frame, so the caller may
release the callable on success. The program must outlive the worker group.
Existing capture rules, deadlines and cancellation apply. The worker service can
prepare authority, mint opaque endpoint arguments and bind once to the admitted
task before execution. `vm_worker_service_source_poll` registers source byte-queue
operations and retains preallocated rejection results under event-ring pressure.
Transfer and rejection delivery share a rotating task order within each group. Destruction refuses pending source
requests, including unpolled requests and queued wakes. Send-copy allocation
failure traps the worker while preserving its owner-visible transfer outcome.
The owner must also drain outcomes and release received leases while workers are
live. Endpoints are not capturable or State-storable; source sends return typed
queue commitment, not sink acknowledgement. Composite transport remains separate.

`program.h` names every opcode with an explicit version-9 wire value. The decoder
and executor share those names. Numeric operations report through an error pointer
and do not depend on VM state. The verifier and executor use one builtin registry,
so effects, arities and implementation routing are kept together.

The builtin registry also stores an internal execution classification. The
dispatcher uses it for special host/async handling without comparing names on
every invocation. Names, capability checks and host-callback contracts remain
unchanged; the classification is not serialized.

Verification also resolves direct CALL/AWAIT_CALL targets to borrowed builtin or
function pointers in the decoded instructions. These links are never serialized;
version-9 bytes and names are unchanged. They become usable only when verification
succeeds. A loaded program must stay immutable during execution; native callers
that replace instructions must re-verify before starting another execution.
Re-verification disables old links until successful. Runtime effect/arity checks
remain, and indirect callable values still resolve their actual runtime targets.

Verification assigns each distinct local name a slot, with parameters first in
argument order. LOAD, STORE and iterator instructions use those indexes instead
of searching names. A frame allocates zeroed value slots, retains parameters and
releases replaced or unwound values; an unassigned slot still traps on read.
Slots remain valid across suspension. Preparation's sorted name table is temporary;
only slot counts and instruction indexes remain. Indexes reuse the call-link
storage for local-access opcodes and do not alter bytecode. Failed verification
invalidates both caches. Unverified native test programs retain name-based access.

Direct and indirect calls use a temporary eight-pointer stack buffer for up to
eight arguments; larger calls use a heap array. Values needed beyond invocation
are retained by the callee or host before that array is released. Awaited calls
follow the same ownership contract. This changes allocation only, not bytecode
or argument order.

Verified Nat/Int/Decimal/string constant instructions also receive cache slots.
Each execution lazily constructs and retains its own literal Values, releasing
them at completion/destruction. The pointer table covers all eligible program
constants; only used literals are constructed. Slots share existing derived
instruction storage, and neither slots nor Values are serialized. Unverified
native programs retain uncached construction. See the
[literal reuse trial](../../docs/history/performance/VM_LITERAL_REUSE_TRIAL.md) for memory trade-offs.

## Ownership and editing conventions

Boolean, Unit and Void construction shares immutable immortal values; retain/release remain
valid but do not modify their reference counts. Other constructors normally
return one owned reference. Collection constructors retain
children; stack pop transfers a reference; local lookup borrows one. Header
comments identify exceptions such as the moving decimal constructor and consuming
host-result wrapper. See `VALUE_MODEL.md` for the full contract.

Use four spaces, braces for control statements, descriptive names, and blank lines
between validation, work, and cleanup. Comments should explain ownership or an
invariant rather than narrate obvious assignments. `src/vm/.clang-format` records
these conventions; run `clang-format -i src/vm/*.c src/vm/*.h` when editing C.
The formatter is a development convenience, not a build dependency.

`make native` compiles components separately and tracks header dependencies.
`make check-vm` includes direct C module contracts, independent header compilation,
registry parity with fixed independent signatures, and the existing native and public CLI corpus.
`make native-unit` runs only the C contracts. `make native-sanitize` builds isolated
AddressSanitizer/UndefinedBehaviorSanitizer binaries, runs those contracts, and
runs the native loader and execution suites against the instrumented runner.
It requires a compiler/runtime supporting those sanitizers and does not replace
`panack-vm`. Leak detection depends on host sanitizer support; reference-count
assertions check the tested ownership paths on every host.

`make native-fault` sweeps allocation failures and selected host syscall failures
in a separate test-only build. The normal VM suite additionally sweeps richer
compiled programs, including nested execution and traps with live caller values.
`make native-coverage` requires Clang and matching `llvm-cov`/`llvm-profdata`
(on macOS, Xcode command-line tools work) and writes `build/coverage/summary.txt`
and `build/coverage/html/`. CI runs sanitizers and uploads the coverage report.
These targets include seeded arithmetic properties, persistent-value lifetimes,
and deterministic mutation of every operand and constant form. They supplement,
but do not prove, memory safety; exhaustive host failures and coverage-guided
fuzzing remain follow-up work.


Direct VM execution and loader contracts run in `tests/runner/vm_unit.panack`
against the portable corpus in `tests/fixtures/vm_contracts`. Its 177 assertions
include native module, bigint and allocation-failure wrappers; header isolation
runs in `tests/native_headers.sh`. `make native-vm-contracts` runs this group,
and `make unit`, `make check-vm`, sanitizer and coverage gates include it.
The VM corpus checks 61 fixed execution contracts, including 21
per-artifact C return-kind assertions. Fixed independent arithmetic expectations
and builtin signatures run in `make native-oracle-contracts`.

Direct host, runtime and standard-library assertions run in
`tests/runner/host_runtime_unit.panack` with reviewed source and malformed
bytecode fixtures in `tests/fixtures/host_runtime`. The probe asserts native
process, file, path, environment and timing contracts and exact testing-library
reports. Direct C host checks and forced failures run under instrumentation.
The [migration inventory](../../tests/fixtures/host_runtime/README.md) maps all 37
former methods: 31 migrated to direct native evidence and the final six replaced
by fixed oracle fixtures and native/bootstrap cross-checks. Functional source and bytecode cases still verify
public behaviour on both supported platforms.

## Typed async fake read

The v9 async flag and AWAIT_CALL/AWAIT_VALUE distinguish activation from ordinary
calls. Verification and dispatch share the effect-edge rule, and indirect calls
check it against the resolved target. Async code cannot enter ordinary impure
helpers or blocking builtins. Async main's final value is checked as Unit.

`vm_execution_create_async` registers the fixed pending Bool read input;
`vm_execution_complete_read` accepts only Ok(Bytes) or Error(Str). It borrows the
completion and retains an accepted result. Print acknowledgements cannot complete
a read, or vice versa. The CLI supplies deterministic fake completions outside
advance. Task sessions retain queued values, discard stale/cancelled delivery,
and release values even when destroyed with completions queued. Cancellation and
operation identities retain the task experiment's bounds and ownership rules.
These APIs remain internal and single-threaded; no external producer exists.

## Bounded native TCP

`tcp.h`/`tcp.c` own the connection state for `tcp_exchange`; limits and source
semantics are in [SPEC.md](../../docs/reference/SPEC.md#native-tcp-exchange-development-toolchain).
The implementation uses POSIX [nonblocking connect](https://pubs.opengroup.org/onlinepubs/009695399/functions/connect.html)
and [poll readiness](https://pubs.opengroup.org/onlinepubs/9799919799/functions/poll.html),
with per-socket/per-send SIGPIPE suppression on macOS/Linux. No external runtime
library, background thread or callback queue is required.

`vm_execution_enable_tcp` grants an embedded execution the native service while
it is yielded. Existing executions deny it by default. On `VM_WAITING`, call
`vm_execution_poll_tcp(handle, max_wait_ms)` on the owning thread; zero performs
bounded nonblocking work, allowing another execution to progress. A poll performs
at most one 16 KiB send and receive, checks the total monotonic deadline, and may
install a typed completion; it never executes source instructions inline. Call
`vm_execution_advance` to resume. A false poll result means no TCP operation is
waiting or the execution is busy. Read/print completion APIs cannot inject a
result into a TCP wait. `vm_execution_destroy` cancels the operation and closes
its descriptor before invalidating the execution, including before first poll.
The synchronous CLI drives this same state machine, waiting only in its adapter.

The host owns the number of simultaneously enabled executions; the per-operation
memory limit does not impose a process-wide connection limit. This internal API
is not a security sandbox or a stable embedding ABI. Native tests interleave a
fast and stalled connection, exercise fragmented binary completion and repeat
cancel/destruction; the source harness runs against a separate loopback peer.


## Finite TCP server owner

`tcp_server.h` exposes the internal owner over a borrowed verified program and
snapshots. `tcp_server_start` owns a listener and bounded clients;
`tcp_server_poll` performs socket work, and `tcp_server_advance` dispatches a
bounded number of child instructions. Stop closes admission and drains;
destroy cancels synchronously. A terminal owner returns either its borrowed
result or a static trap diagnostic. Every child and socket is released before
normal completion or failure.

At the execution boundary, `vm_execution_enable_server` is separate from
outbound `vm_execution_enable_tcp`. `vm_execution_pump_server` combines polling
and bounded child execution; `vm_execution_stop_server` requests graceful stop.
External fake read/print completions cannot complete a server wait. Handler
children inherit outbound opt-in but cannot listen recursively. The CLI uses
this same pump. See the [architecture](../../docs/internals/ARCHITECTURE.md#bounded-tcp-server-contract--proposed-implementation)
and [source contract](../../docs/reference/SPEC.md#native-tcp-server-development-toolchain).

`tcp_serve_stream` starts its worker with the retained caller-supplied context
after acceptance rather than waiting for peer EOF. `tcp_server_read_chunk` is
available only to that owner-created child. Its registration changes only that
client's poll state; one readiness event completes a `Result[Bytes,Str]` capped
at 16 KiB, with empty bytes for EOF. The owner counts bytes cumulatively against
the existing request limit and keeps deadline, cancellation, scheduling and
response-write ownership. `vm_execution_enable_server_reads` is the internal
capability gate; fake task sessions and ordinary embedded executions cannot
request socket reads.

## Continuous service ownership

Continuous transport shares the finite server pump but keeps bounded summary
counters instead of report history. Readiness runs before admission. The CLI
installs stop-only signal handlers for the service lifetime; embedded callers use
explicit stop. Filesystem and console grants propagate independently to request
children; outbound permission does not grant either.

`console_write.c` owns copied messages and duplicate descriptors in at most four
retained workers. Cancellation abandons delivery without waiting for host output.
Workers retain no VM/program pointers and suppress SIGPIPE without changing the
process-wide signal disposition. See the
[async host contract](../../docs/reference/SPEC.md#asynchronous-command-line-host-operations).

## Request-fault classification foundation

The internal VM context carries `fault_kind` separately from diagnostic text.
Unknown faults, invalid operand types and allocation failures default to
`VM_FAULT_FATAL`. Explicit checked numeric-domain failures, collection lookup
failures and valid-type indexing/slicing failures set `VM_FAULT_REQUEST` at the
failure site. Creating a new execution resets the category. Numeric classified
entry points also reset it before work, so allocation failures cannot inherit an
older recoverable category. The diagnostic-only numeric API remains available
for existing consumers.

This metadata does not catch traps or change standalone/TCP service behaviour.
GI#518 will consume it only at an owned request boundary after cleanup and
response-lifetime rules are implemented. No bytecode format or seed change is
required for the metadata itself.

## Routed HTTP resource ownership

The HTTP package's internal routed implementation uses `http_state.c` for retained
server, response and connection identities, and `http_runtime.c` for listeners
whose lifetime outlasts `main`. The package owns HTTP parsing, routing and response
policy; native code owns admission, sockets, execution cancellation and identity.

A server retains its typed context and named callbacks. A connection token is fresh
for each request and binds to its execution; borrowed pointers are invalidated
before a client slot is reused. The writer retains the first committed response,
which can flush while its handler continues. Later mutation and recoverable request
faults preserve that response. Fatal faults never enter the request recovery path.

The routed mode of the existing TCP owner has sixteen connection slots, four
admitted requests, a ten-second deadline from accept and a one-second close drain.
The legacy low-level TCP modes retain their own contracts. Listener removal is
performed by the outer runtime after child execution yields, avoiding destruction
of an active execution stack. Diagnostic output uses the bounded asynchronous
console worker pool and cannot block listener scheduling.

Ordinary HTTP mutation wrappers have a derived local-resource permission. Both the
source checker and bytecode verifier compute it from direct calls to the closed
native operation set. It permits direct calls from async handlers, while preserving
pure-function restrictions and rejecting blocking/indirect ordinary wrappers.

## Generic package-tool capabilities

`filesystem_stage.c` owns directory handles, confined writes, atomic file
replacement and atomic directory publication. `gzip_stream.c` owns bounded zlib
decoders; `digest.c` owns OpenSSL EVP SHA-256 contexts. None accepts package names,
manifest or lock records, URLs, or archive headers. Panack modules decide policy.
Handles are invocation scoped and non-reused. Normal completion and traps destroy
them; synchronous `process_exit` also releases the active VM and its nested
execution parents before exiting. Browser builds expose unsupported results.

Async `time.sleep` retains only a monotonic deadline in `VMExecution`. Polling
returns a typed result when due, or a clock error; destroying the execution drops
the timer without worker or descriptor cleanup. TCP handlers and task sessions
poll without blocking. A standalone CLI may wait until the deadline in bounded
one-second intervals when no server runtime is active. Timer expiry permits
resumption; it does not guarantee exact scheduling latency.

Canonical console wrappers select raw/line output and stdout/stderr through the
same bounded `console_write.c` backend. Ordinary calls wait for a checked result;
async dispatch stores the operation on the execution and polls without blocking.
Raw empty writes still validate the descriptor. Legacy print flushes before return
so sequential calls do not reorder buffered legacy output around checked writes.
The legacy newline entry point remains compatible. Partial writes are possible on
failure; cancellation does not retract emitted bytes or release a blocked worker.

Async subprocesses use `process_async.c` and the shared cancellable host process
collector. Four retained operations are allowed process-wide; each copies at
most 32 MiB of input payload, with the existing 16 MiB stdin/output bounds.
Workers own operand values and environment strings. Coverage tickets are prepared
on the owner thread; exact-environment execution records an unobserved-child gap.
Cancellation requests group/direct-child termination and reaping, and releases
the slot only after cleanup. It does not roll back side effects. CLI shutdown
drains cleanup; embedded execution destruction remains nonblocking. Embedders use
`vm_execution_enable_process`; HTTP/TCP request children inherit that grant.
Hosts must keep the runtime loaded until `process_async_drain` completes.

Internal owned admission can retain a `VMProcessOwner` ledger through producer,
result and process-group cleanup. Its nonblocking count lets a task owner
observe its own cleanup without draining unrelated processes. The caller and
admitted producers hold separate references; completed retained handles remain
charged. Existing callers use the allocation-free unowned path. Public native workers lazily attach this ledger on their first async process
call. Cancellation keeps the task joining until its producer count is zero;
retirement releases the task reference. Scope trees inherit the root invocation
grant. Browser execution and callbacks without a worker bridge cannot acquire
native subprocess access. Process/timer waits use nonblocking polls; the CLI
pauses briefly when the scope tree has no ready tasks.

## State execution

`state.c` owns cells and reservation tokens. `execute.c` runs State transforms
on the ordinary budgeted frame stack, retaining waiters without retrying callbacks.
Returning from the transform commits its value; unwinding aborts the reservation.
Async operations yield while another execution owns the cell, and ordinary calls
inside a host scheduler allow that scheduler to progress. No OS lock or extra
thread is introduced.

Runtime checks reject forged handles, invalid callback arity/effects and restricted
payload capabilities, including nested values. As elsewhere in v9, source generic
parameters are erased: the source checker enforces `PureFn[T,T]`, while the VM
checks dynamic value kinds and capabilities rather than reconstructing source
record/refinement or generic type proofs from bytecode. Tagged function references
prevent new callable values from masquerading as text; legacy v9 string-target
calls remain executable.

### Deep value cleanup and rendering

Last-owner cleanup uses an allocation-free worklist. A dead value's reference
count storage becomes its worklist link; live values and the Value allocation
size are unchanged. Calls from native resource destructors join the current
thread's drain. Each child's reference is still released once, including shared
array backing stores, retained captures and State payloads. This does not add
cycle collection or permit sharing mutable VM values between threads.

Rendering keeps ancestors in an explicit stack, with 32 frames inline and checked
heap growth for deeper values. Allocation failure returns false, retaining the
existing partial-output contract. Scalar output, container punctuation and opaque
closure/State output are unchanged. Neither operation imposes a new language
nesting limit; available memory and output size still constrain execution.

`build/vm/test_modules value-depth` tests verified bytecode constructing 30,000
nested arrays, records and variants on a 512 KiB native thread stack. It checks
complete output and cleanup on completion, traps and cancellation, including a
verified closure retaining the deep result. Each case has a subprocess deadline.
`build/fault/test_faults value-depth` checks allocation failure at every rendering
growth site and allocation-free cleanup. These are bounded regression workloads,
not a claim that every value operation is stack-safe or that memory safety has
been proved exhaustively.

### Generated native registrations

The HTTP-streaming, directory-staging and digest/gzip resource entries in
`builtins.c` come from `native_registry.inc`, emitted
from the compiler's shared native declarations by `make native-registry-write`.
Keep the include checked in so the initial VM can build without first running a
Panackelty tool. `make native-registry-check` compares fresh output and rejects
hand-maintained copies in the migrated compiler/VM tables.

Generation changes registration ownership only. Dispatch handlers, typed/numeric
handle checks, embedded networking permissions, cancellation and teardown remain
explicit runtime code. The [extension proof](../../tests/native_contract_extension.sh)
adds ordinary and pure operations to a temporary toolchain. It checks that
registration alone cannot authorise v10 execution. The fixture enables the
HTTP read contract and the pure scalar operation in the copied backends, then
checks the same artifacts and runs the combined program without its sources.
The production registry is unchanged. Directory staging keeps
its existing confinement, publication, alias invalidation and deferred cleanup
checks. Typed and legacy staging callbacks remain distinct. Digest/gzip preserves
CPU-resource scheduling, typed versus numeric handles, update/output limits,
finish/close invalidation and error codes. Pure `sha256_hash` remains handwritten.

Local-effect inference checks canonical function order before using indexed
lookup through a private program view. It builds reverse call dependencies and
queues each eligible function once, replacing repeated whole-program scans.
Duplicate calls contribute separate dependencies; cycles remain unresolved,
as under the previous conservative fixed-point rule. Unknown, blocking,
indirect and asynchronous dependencies do not become local effects. Temporary
storage is proportional to functions and direct calls and is freed on success
or allocation failure. Public verification flags remain disabled until all
checks succeed.

Verified typed direct calls retain their function-table index in the instruction's
existing target field, alongside the resolved function pointer. The four user-call
opcodes do not serialize that field; builtin result-schema caching remains
separate. Verification refreshes the index and publishes resolved_calls only
after all checks succeed. Dispatch checks the index bounds and exact pointer
identity before reading the callee signature or effects, then passes the index
to typed frame admission. The frame still checks its owner, contract, arguments
and result. General external entry retains pointer-membership scanning, and
unresolved direct calls retain the existing lookup path. No instruction field,
allocation or bytecode version is added.

Public worker I/O uses `io_owner.h`: a lazy task-local ledger retained by admitted
filesystem/console producers and deferred staged cleanup. Results, descriptors and
unaccepted temporary objects must be released before the task becomes terminal.
A staged table discharges its charge only after its final lease is released.
Cleanup failures remain backend faults through nested cancellation. Owner polling
never drains unrelated operations. Input arbitration and the existing adapter
bounds remain process-wide. Cancellation may wait for a blocked syscall; it never
makes a live producer's state reclaimable. Native scopes inherit explicit I/O
grants, while the playground grants only bounded console output.
