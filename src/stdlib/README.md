# Panackelty standard library

`stdlib/json` provides pure JSON parsing with exact rational numbers, ordered
object members, Unicode handling, structured errors and explicit limits. See
the [development JSON reference](../../docs/reference/json.md). JSON encoding and
typed record decoding remain separate work; no published release is implied.

The development-only `internal/worker/async` module exposes byte send/receive
operations for native-owned workers. `WorkerEndpoint` values can only be supplied
by the native owner; ordinary source programs cannot construct an owner or start
workers. Queue commitment is not sink acknowledgement. See the
[implementation record](../../docs/roadmap/records/source-worker-endpoints.md)
for lifecycle, resource restrictions and acceptance limits.

Every source program receives the core `Option[T]` and `Result[T,E]` types,
their constructors, and standard text and collection methods. Other library
APIs are explicit modules. Import a module with a short alias and call a concise
name within that domain:

```panackelty
import stdlib/path as path

main(): Void {
  location: Result[Path,path.PathError] = path.from_text("notes.txt")
  encoded: Bytes = "hello".encode_utf8()
  print(encoded.length())
}
```

For complete runnable examples, see the [API recipes guide](../../docs/guides/API_RECIPES.md).

`stdlib/validation` owns the public error types for the built-in
`validate[Type](input)`. Inspect `ValidationError.failures` for structured
data, or use `error.render()` for plain text. See the
[language specification](../../docs/reference/SPEC.md#runtime-validation).

## Decimal formatting

The development module `stdlib/format` formats `Nat`, `Int`, `Dec` and `Rat`
with explicit precision and exact rounding. See the
[decimal formatting reference](../../docs/reference/decimal-formatting.md).
The pure API works in ordinary and async functions.

## Choosing an async API

Import the asynchronous module under the same alias when calling from an async
function:

```panack
import stdlib/time/async as time

async reading(): Result[Instant,time.ClockError] {
  await time.now()
}
```

The ordinary module remains `stdlib/time`. Both modules expose the same pure
helpers, such as `time.seconds(5)`, and the same clock/error types. Only the
clock read is asynchronous. `stdlib/environment/async` similarly provides
`await environment.get(name): Option[Str]`; missing values return `None()`
and present empty values return `Some("")`.

Clock and environment reads complete immediately in the current task turn;
async describes their effect contract and does not promise suspension or a
worker thread. Neither operation is pure. Environment reads retain the VM's
invocation snapshot semantics.

`stdlib/host/async` re-exports `arguments`, `stdout`, `stderr`, `exit`, and
`HostError`. `stdlib/filesystem/async` re-exports `read_beneath`,
`root_identity`, and their shared types. These paths retain existing bounds,
cancellation behaviour and capability grants. The old `stdlib/async_host`
and `stdlib/async_filesystem` paths remain compatible; there is one
implementation of each operation. The first batch did not add all filesystem/host operations. The broader
development APIs and their remaining acceptance are described below; sleep and
process execution still await their async implementations.

See the [uptime service](../../examples/network/http_uptime/README.md) for a
complete HTTP handler using the clock and immutable start context.

## Curated prelude

`stdlib/prelude` re-exports a curated set of modules while preserving each
module boundary:

| Prelude module | Source module |
| --- | --- |
| `prelude.byte_buffer` | `stdlib/bytes` |
| `prelude.path` | `stdlib/path` |
| `prelude.environment` | `stdlib/environment` |
| `prelude.time` | `stdlib/time` |
| `prelude.filesystem` | `stdlib/filesystem` |
| `prelude.process` | `stdlib/process` |

The byte module is called `byte_buffer` in the prelude so that it does not
shadow the core `bytes()` constructor. Host, package-filesystem,
testing, and TCP modules remain separate imports.

## Module API

| Module | Public surface |
| --- | --- |
| `bytes` | `empty`; receiver operations belong to Bytes |
| `path` | `PathError`, `from_text`, `from_native`, `current`; receiver operations belong to Path |
| `environment` | `get` |
| `time` | `Duration`, `Instant`, checked construction and monotonic clock reads; arithmetic and ratios are owned methods |
| `filesystem` | `FileKind`, `FileMetadata`, `metadata`, `read`, `write`, `list_directory`, `remove_file`, `remove_directory`, `create_directory`, `temp_directory`, `temp_file` |
| `async_host` | async invocation arguments, bounded stdout/stderr, and exit |
| `tcp_service` | continuous native service limits, readiness, summary and configured serving |
| `async_filesystem` | async `root_identity` and `read_beneath`; shared root identity/read and host error types |
| `process` | `ProcessOutput`, bounded `run` |
| `host` | `HostError`, nested bytecode `run`, `arguments`, `exit`, `stderr`, `stdout`, `sleep`, checked `decode_utf8` |
| `package_filesystem` | `FilesystemRootIdentity`, `FilesystemRootRead`, `directories_overlap`, `read_beneath` |
| `testing` | `TestOutcome`, `TestResult`, `expect`, `equal_str`, `equal_nat`, `report` |
| `testing_files` | `TestWorkspace`, `workspace_create`, `discover_fixtures`; TestWorkspace owns `remove_empty` |
| `testing_commands` | `TestCommand`, `command_output`, `command_result`, `harness_command`, `capture_report`, `run_command`, `expect_command_error` |
| `http_transport` | async raw `exchange` |
| `testing_async` | deterministic async `read` |
| `compiler_files` / `compiler_paths` | compiler file and lexical-path services |
| `tcp` | `TcpServerLimits`, EOF-delimited and bounded streaming native TCP servers |

The function signatures and checked error behavior are documented in the
[language specification](../../docs/reference/SPEC.md). `HostError` is defined by
`stdlib/host`; `filesystem` and `process` re-export the same type identity.
`FileKind` and `FileMetadata` belong to `filesystem`, while
`ProcessOutput` belongs to `process`.

P12 removes the temporary receiver-function exports listed in the
[P10 migration report](../../docs/design/type-owned-dispatch/p10-stdlib-callers.md).
The wrapper-only text, numeric, option and result modules are removed.
New code uses owned methods for receiver operations; constructors and services
remain module functions. Older
`path_string_*` and trapping `filesystem_*` wrappers are not exported by the
stdlib modules or the prelude. Compiler Str path and file adapters use the explicit
`stdlib/compiler_paths` and `stdlib/compiler_files` services while the compiler's source paths remain strings.

## Core operations and generic helpers

Persistent array, map, and set operations and compiler-known conversions keep
their VM lowering. Use owned calls such as `values.map(@transform)` and
`answer.value_or(0)`. If a generic owner cannot be inferred, give the receiver
a type, for example `answer: Result[Nat,Str] = Ok(42)`, then call its method.
The method itself does not take the owner's type arguments.

The concise collection operations are method-only and type-directed, so they
do not reserve `put`, `has`, `get`, or `add` as global source functions.
Text and array methods are available without the prelude.

The conformance program is compiled and executed by the audited seed and fresh
self-hosted compiler stages. Byte-identical artifacts and frozen reference
outputs check the module graph at each stage.

## Sorting and suffix matching

Use `values.sort_by(@less)` without imports, where
`less: PureFn[T,T,Bool]` and `values: [T]`. It returns a stable sorted array
without changing its input. The comparator must define a consistent strict weak
ordering and be pure. Equivalent elements retain input order; comparator traps
propagate. Merge sort uses O(n log n) comparisons and O(log n) recursive depth,
building temporary immutable arrays.

Use `value.ends_with(suffix): Bool` without imports. It matches a literal,
case-sensitive suffix at Unicode code-point boundaries. An empty suffix matches
every value; a longer suffix never matches. There is no normalization, locale
collation, or wildcard interpretation.

See the executable [collections example](../../examples/collections_and_bytes.panack).

## Typed paths and time

Import `stdlib/path` and `stdlib/time`, or use the prelude modules.
Path constructors return `Result`; operations preserve lexical spelling and
do not access the filesystem. A `Path` does not imply existence, canonical
identity, permissions, or containment.

`time.seconds(5)` creates an exact duration.
`start.add(time.seconds(5))` creates a deadline, and
`end.difference(start)` measures elapsed time. Only `time.now()` reads
the monotonic clock. See the executable
[host types case](../../tests/functional/cases/host_types/main.panack) and the
[path and timing contract](../../docs/reference/SPEC.md#paths-and-monotonic-time).

## Filesystem, process, and host operations

Import `stdlib/filesystem` for typed byte I/O, metadata, sorted directory
enumeration, and explicitly owned temporary resources. Import
`stdlib/process` for bounded subprocess execution. These APIs use `Path`,
`Duration`, and structured `Result` errors. They do not provide recursive
deletion, implicit PATH search, or a shell. For atomic file replacement use
`filesystem.write_atomic`; ordinary `write` is not atomic.

Import `stdlib/host` for process arguments, exit, terminal output, nested
bytecode execution, checked UTF-8 decoding, and sleep. The pure portable
`buffer.decode_utf8()` operation traps on invalid input; `host.decode_utf8`
returns a checked result.

See the [host capability case](../../tests/functional/cases/host_capabilities/main.panack)
and the [complete API contract](../../docs/reference/SPEC.md#typed-filesystem-process-and-sleep-apis).

## Testing modules

Import `stdlib/testing` for pure assertions. `testing.expect`,
`testing.equal_str`, and `testing.equal_nat` return a `TestResult` containing
a `TestPassed` or `TestFailed(reason)` outcome. Assertions do not terminate a
program. `testing.report` prints results in caller order and returns the
failure count; a caller chooses the exit policy.

Import `stdlib/testing_files` to discover immediate directory children in
unsigned native-byte order or to create and explicitly remove an owned empty
temporary workspace. Call `workspace.remove_empty()` to remove it; a nonempty
workspace returns the existing host error. Import `stdlib/testing_commands` for structured,
byte-exact subprocess assertions. No testing helper provides process
containment or automatic fixture cleanup.

See the [assertion case](../../tests/functional/cases/testing_library/main.panack),
[fixture case](../../tests/functional/cases/testing_fixtures/main.panack), and
[command case](../../tests/functional/cases/testing_commands/main.panack).

`stdlib/tcp` remains a separate native module. See the
[TCP server contract](../../docs/reference/SPEC.md#native-tcp-server-development-toolchain);
raw TCP is unavailable in the browser.

## Owned source methods on next

Core now owns Str.ends_with, Array.first/sort_by, Option.value_or and
Result.value_or, Path's existing receiver operations, and Duration's existing
receiver arithmetic/comparisons. P14 uses owned dots,
such as `items.first().value_or(fallback)` and `base.join(child)`. Library bodies and their callers use dots.
PathError and DurationError are defined once in core and re-exported from path
and time, including their variants. Receiver wrapper functions are removed. Path/time factories and clock
services remain module functions; ClockError stays in time.

P10 migrates library bodies and conformance callers to owned dispatch.
`TestWorkspace.remove_empty` is defined in its owning testing_files module.
Its old module function is removed. Compiler and remaining callers use owned
methods after P11; P12 removes their compatibility implementation.

## Native streaming and confined filesystem adapters on next

`stdlib/digest` provides invocation-owned OpenSSL SHA-256 contexts. Open a handle,
feed chunks of at most 64 KiB, then finish for 32 digest bytes or close it. Finish
and close consume the handle; stale handles fail. It does not implement package
identity or lock policy.

`stdlib/http_stream` offers blocking raw HTTP/TLS reads for command-line consumers.
`open(host, port, tls, request, response_limit, timeout_ms)` returns a handle;
`read(handle)` returns at most 16 KiB, and empty bytes indicate EOF. Always call
`close(handle)` after completion or failure. A total byte limit up to 256 MiB
and an absolute deadline up to 60 seconds include time between reads. Requests
are limited to 64 KiB. HTTP framing belongs to the caller's Panack HTTP package.
This is a transport capability, not a URL downloader; it performs no redirects.

`stdlib/gzip` provides a zlib decoder with an output budget up to 256 MiB.
Each step accepts at most 64 KiB and returns consumed input, at most 64 KiB output,
and a finished flag. Continue with unconsumed input; mark the final input and
continue until finished. Concatenated members share the budget. Invalid trailers,
truncation and trailing non-gzip data fail. Close the handle after completion.

`stdlib/bounded_filesystem` reads regular files in chunks of at most 64 KiB and
atomically replaces a regular file with at most 32 MiB. `stdlib/filesystem_stage`
creates a private directory below a verified parent. Its opaque handle supports
relative directory creation and exclusive file creation followed by sequential
chunk writes. Publishing consumes the handle and atomically installs or exchanges
one immediate child directory; close discards an unpublished stage. Symlinked
ancestors and parent traversal are rejected. `symlink(handle, relative, target)`
exclusively creates a link, storing the target's native bytes without opening it.
The caller owns target containment policy; the generic operation permits dangling
and absolute targets. Targets are nonempty, NUL-free and at most 4096 bytes,
subject to the host filesystem's smaller limit. Existing writes never follow links.
`bounded_filesystem.read_link(root, relative)` reads the final link's raw target
bytes, at most 4096, without following it or any symlinked ancestor. Root paths
use the same no-follow walk as staging, including the documented macOS system
directory aliases. Regular files, missing links and unsafe paths return errors.
These operations provide visibility atomicity,
not a multi-file transaction or a promise of crash durability.

`stdlib/process.run_isolated` uses the existing bounded process implementation
with an exact explicit environment; it adds no inherited variables or coverage
ticket; an active coverage session is marked incomplete. `run` continues to merge explicit entries with the invocation environment.
Both use explicit executable paths and argv, with the same timeout, output limits
and cleanup. Neither operation provides a process sandbox.

Live handles are released on VM completion, failure and synchronous process exit.
The native adapters are unavailable in the browser and report `unsupported`.

## Canonical names in alpha.16

The development branch adds `time.nanoseconds` and
`time.from_fractional_seconds`; the latter returns an error for fractional
nanoseconds. Both are pure and are re-exported by `time/async`. Existing
`from_nanoseconds` and `from_seconds` remain compatible.

The ordinary filesystem module also exposes `create_temp_file`,
`create_temp_directory`, `read_chunk`, `write_atomic`, and `directories_overlap`.
These delegate to existing implementations and preserve their limits and path
safety rules. The development async module now includes general metadata, read,
write, listing, creation, removal and overlap operations. This broader batch is
not a released capability. Cancelling temporary creation before delivery removes
the new file or empty directory on its worker. If removal fails, Panack reports
the path and native error on stderr; it does not recursively delete contents.
After successful delivery, the caller owns the path and its cleanup. Process
termination is not a cleanup guarantee. Integration acceptance remains pending.
See the [implementation contract](../../docs/design/STDLIB_API_CONTRACT.md) for the
complete inventory and remaining migration work.

Async `filesystem.read_chunk` and `filesystem.write_atomic` now share the ordinary
bounded implementation on the development branch. Reads allow chunks up to 64 KiB
and offsets up to 256 MiB; atomic writes accept at most 32 MiB. Cancelling an
atomic write does not roll back a replacement already in progress.

Development modules `filesystem/confined` and `filesystem/confined/async` expose
`root_identity`, `read`, `read_beneath` and `read_link`, sharing existing record
types. Reads resolve relative symlinks within the root and reject escape.
`read_link` returns the final link target bytes without following that link.

The development module `filesystem/staging` provides an opaque `DirectoryStage`
and `PublishMode.CreateOnly` / `PublishMode.ReplaceExisting`. Use `create`, `path`,
`create_directory`, `write_chunk`, `create_symlink`, `publish` and `discard`.
Successful publication/discard consumes the resource, including aliases. Failed
publication leaves it owned; failed discard retains ownership for retry. Legacy
`filesystem_stage` numeric handles remain supported during migration. The development async
module `filesystem/staging/async` provides matching functions using `await` and
the same publication modes. Creation cancelled before delivery is discarded;
publication may still commit after cancellation. Embedded shutdown queues cleanup on a dedicated worker. The process permits
32 retained stage tables, including pending cleanup, with 64 slots per invocation;
exhaustion returns resource_limit in the native detail. Local validation has
passed; integration and release acceptance remain pending.

### Typed digest and gzip APIs (alpha.16)

Import `stdlib/digest/sha256` or `stdlib/digest/sha256/async` for matching
`create`, `update`, `finish` and `close` operations on an opaque `Sha256Context`.
Each update accepts at most 64 KiB. `finish` returns 32 hash bytes and consumes
the context. Both modules also expose pure `hash(Bytes): Bytes`, bounded to
16 MiB; use a context for larger input. Pure hashing does not yield.

Import `stdlib/compression/gzip` or `stdlib/compression/gzip/async` for matching
`create_decoder`, `decode_chunk` and `close` operations on an opaque `GzipDecoder`.
Preserve unconsumed input using `GzipChunk.consumed`; output and input are bounded
to 64 KiB per step, with a total output budget of at most 256 MiB. Concatenated
members and trailer checks are retained.

Async operations perform one bounded CPU step, then yield. They use OpenSSL/zlib
on the VM owner thread. Cancellation does not undo a completed step. Handles
belong to their invocation, copies alias, and finish/close invalidate aliases.
The compiler cache and package checksums use the checked SHA-256 module.
Legacy `digest` remains for compatibility; package-tool gzip callers still use
the legacy `gzip` module.

### Checked UTF-8 and value methods (alpha.16)

Prefer pure `stdlib/encoding/utf8.decode(data)` for untrusted bytes. It returns
`Result[Str,Utf8Error]`; the error carries a zero-based byte offset, a decoding
category and a `render()` explanation. Empty input and embedded NUL are valid;
invalid input is rejected without inserting replacement characters.
`Bytes.decode_utf8()` still traps, and `host.decode_utf8` remains compatible.

Use `data.len()` and `data.slice(start,end)` for byte counts and half-open slices.
Invalid bounds trap. Existing `length()` and `stdlib/bytes.slice` still work.
`path.parent()` is the lexical equivalent of `path.directory()`, without I/O.

### Canonical TCP (alpha.16)

`stdlib/network/tcp/async` provides `exchange`, `serve_bounded`, finite
`serve_stream`, continuous `serve` and server-child `read_chunk`. Its limit records
use Duration fields (`client_timeout`, `admission_timeout`, `drain`) instead of
raw millisecond counts. Timeouts accept whole milliseconds from 1 ms to 60 seconds;
drain also accepts zero. Finer values are rejected explicitly, never rounded.
Use `time.milliseconds` or `time.seconds` to construct supported durations.
Existing `tcp` and `tcp_service` modules remain compatible. All original byte,
concurrency and lifetime limits remain; continuous serving still uses the existing
readiness callback and signal-driven bounded drain. No synchronous server is added.
Duration also exposes `as_nanoseconds()` and `is_less_than(right)` alongside its
compatibility names.

### Bounded console input

Import stdlib/console or stdlib/console/async for read(limit: Nat), returning
Result[Option[Bytes],ConsoleError]. Await the async variant. Limits are 1..65,536;
Some contains a nonempty chunk up to that size, and None means EOF. Short reads
are normal. Bytes are unchanged, including NUL and non-UTF-8 data. Accumulate
chunks before decoding text, since a character can span reads.

Only one read may be outstanding per process. Overlap returns busy. Cancellation
before async delivery preserves any consumed bytes for the next read. Reading
from a terminal normally waits for a line; this API does not change terminal
modes. Legacy read_line remains ordinary and shares the same input buffer.
See the [input contract](../../docs/design/STDLIB_API_CONTRACT.md#bounded-console-input-21-november-2026)
for errors, embedding permission and cancellation limits.

### Readable, structured errors

Console operations return ConsoleError; time.sleep returns SleepError; the
Command-based process.run returns ProcessError. Their async counterparts share
those types. Inspect kind for stable categories, render() for an explanation and
native for the original host details. Process errors retain executable, working
directory and limits, not arguments or environment values. Nonzero process exits
remain successful results. Existing host and process/legacy callers stay compatible.
See the [error contract and migration](../../docs/design/STDLIB_DOMAIN_ERRORS.md).

## Filesystem domain errors on the development branch

Canonical filesystem, confined and staging operations (ordinary and async) return
FilesystemError with operation context, a typed kind, native detail and render().
The [error contract](../../docs/design/STDLIB_DOMAIN_ERRORS.md#filesystem) records
all categories and migration. Use filesystem/legacy and /legacy/async for the
previous HostError results. Existing bounded/package/numeric staging modules and
compatibility aliases remain available. Compiler and testing adapters use explicit
compatibility imports. Ordinary stdlib declarations now retain module identity in
bytecode; native-owned FileKind/FileMetadata and HostError remain compatible.

## Digest/gzip errors on the development branch

The canonical typed SHA-256 and gzip modules, including their async counterparts,
now return Sha256Error and GzipError. Inspect kind, operation and native, or use
render() for an explanation. Creation-limit errors and exhausted decoding budgets
are distinct; oversized chunks can be retried, while a stopped gzip decoder must
be closed. Legacy numeric digest/gzip APIs retain HostError. See the
[resource error contract](../../docs/design/STDLIB_DOMAIN_ERRORS.md#sha-256-and-gzip-resources)
for categories, resource quotas and migration. Pure digest.hash is unchanged.

## HTTP stream domain errors (21 November 2026)

Canonical network/http_stream and network/http_stream/async now return HttpStreamError; use kind for decisions, native for original transport/TLS details and render() for explanations. Network connection failures normally arrive on read, because open only creates the stream. The legacy http_stream module retains Result[...,Str].

HTTP stream domain errors pass focused real-TLS, ordinary/async and compatibility checks, final local make check (685s, 21 November), and relocated-install real TLS source/bytecode acceptance. Compiler seed and unchanged-program bytecode artifacts remain unchanged. Integration remains pending and development CI stays off.

## TCP and diagnostic HTTP client (21 November 2026)

network/tcp/async exports TcpError, TcpErrorKind and TcpOperation. TCP callbacks retain Str contracts; forward a read_chunk error using render() or native. Legacy tcp/tcp_service remain compatible. HTTP package users can select http/client/async for detailed transport diagnostics.

TCP domain errors and the diagnostic HTTP client pass focused source/bytecode checks, final local make check (676s, 21 November), and relocated source/saved-bytecode execution. An additional disassembly check remains blocked by a pre-existing http_body arity-table mismatch, reproduced with the legacy client and previous package manifest. Compiler seed and unchanged-program oracle artifacts remain unchanged. Integration remains pending and development CI stays off.

For the alpha.16 interfaces, see the [ordinary/async reference](../../docs/reference/STANDARD_LIBRARY.md) and [migration guide](../../docs/guides/STDLIB_MIGRATION.md). These distinguish new APIs from retained compatibility imports.
