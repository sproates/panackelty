# Panackelty bytecode contract

This document freezes the executable semantics shared by Panackelty compilers,
verifiers, and VMs. Version 4 introduced the semantics below with a transitional
JSON payload. Version 5 retained those semantics and replaced only the artifact
encoding with the compact binary layout specified here. Version 6 retained that
layout and added internal collection-method call targets plus Unicode
code-point string reversal. Version 7 added indirect callable invocation.
Version 8 changed integer `/` to exact rational division and added first-class
`Unit`, rational conversions, and explicit natural quotient division.
Version 9 adds explicit async activation and typed fake-service completions.
Changing executable behavior or encoding requires another bytecode version
increment.

## Version 9 binary layout

Every artifact starts with the nine bytes `PANACKBC\0`, followed by an unsigned
16-bit big-endian version. Version 9 then contains one payload with no padding
or trailing bytes:

```text
u16 version = 9
u16 function_count
function[function_count]

function = name, u8 flags, u8 parameter_count,
           name[parameter_count], u32 instruction_count,
           instruction[instruction_count]
```

Functions are sorted by ascending Unicode function name. Flags are exactly
0 (ordinary), 1 (pure) or 2 (async); all other values are invalid. `main` is the implicit entry
point and is not repeated in the payload.

The primitive encodings are:

| Form | Encoding |
| --- | --- |
| `u8`, `u16`, `u32` | Unsigned big-endian integer of the stated width. |
| `i16` | Two's-complement signed big-endian integer. |
| `name` | `u16` UTF-8 byte length, then exactly those bytes. |
| `text` | `u32` UTF-8 byte length, then exactly those bytes. |
| natural magnitude | `u16` byte length followed by a minimal unsigned big-endian magnitude; zero has length zero and nonzero values cannot start with `00`. |
| signed integer | Sign `u8` (`0` positive, `1` negative), then a natural magnitude; negative zero is invalid. |
| decimal | Sign `u8`, exponent `i16`, digit count `u16`, then packed binary-coded decimal digits, high nibble first. Digit count is nonzero; an odd final low nibble is `f`; every other nibble is `0` through `9`. |

Decimal fields encode the sign, coefficient digits, and base-10 exponent from
the abstract `Dec` value directly, preserving exact scale. All integers use
their one minimal representation. These canonical rules make it impossible for
two valid byte sequences to encode the same function table.

Each instruction begins with its one-byte opcode, followed by the operand form
in this table:

| Code | Instruction | Encoded operand |
| ---: | --- | --- |
| `00` | `CONST` | Constant tag and tag-specific data described below. |
| `01` | `LOAD` | `name` |
| `02` | `STORE` | `name` |
| `03` | `POP` | none |
| `04` | `UNARY` | `u8`: `0` is `-`, `1` is `!` |
| `05` | `BINARY` | `u8`: `+`, `-`, `*`, `/`, `%`, `==`, `!=`, `<`, `<=`, `>`, `>=`, `&&`, `||` are numbered `0` through `12` in that order. |
| `06` | `MAKE_RANGE` | none |
| `07` | `MAKE_ARRAY` | item count `u16` |
| `08` | `INDEX_GET` | none |
| `09` | `INTERPOLATE` | part count `u16`, then that many `text` values |
| `0a` | `ITER_INIT` | iterator-local `name` |
| `0b` | `ITER_NEXT` | iterator `name`, item-local `name`, end target `u32` |
| `0c` | `MAKE_RECORD` | type `name`, field count `u16`, then field `name` values |
| `0d` | `FIELD_GET` | `name` |
| `0e` | `MAKE_VARIANT` | enum `name`, variant `name`, payload count `u16` |
| `0f` | `MATCH_VARIANT` | variant `name`, failure target `u32` |
| `10` | `MATCH_FAIL` | none |
| `11` | `CALL` | callee `name`, arity `u8` |
| `12` | `JUMP_FALSE` | target `u32` |
| `13` | `JUMP` | target `u32` |
| `14` | `RETURN` | none |
| `15` | `CALL_VALUE` | arity `u8` |
| `16` | `AWAIT_CALL` | callee `name`, arity `u8` |
| `17` | `AWAIT_VALUE` | arity `u8` |

The `CONST` tags are `0` `Nat`, `1` `Int`, `2` `Dec`, `3` `Str`, `4` `Bool`,
and `5` `Void`. `Nat` uses a natural magnitude, `Int` a signed integer, `Dec`
the decimal form, `Str` a `text`, `Bool` one `u8` equal to zero or one, and
`Void` has no data.

Decoders reject truncation, invalid UTF-8, unknown tags or opcodes, reserved
flag bits, non-minimal numbers, invalid decimal nibbles, count or length limit
violations, and trailing bytes before passing the decoded table to the semantic
verifier.

## Execution model

A program is a uniquely named function table with `main` as its entry point.
`main` takes no parameters. Each function records its ordered parameter names,
effect flags, and instruction sequence. Instruction offsets are zero-based.

Every active call owns an isolated frame containing:

- its function;
- a program counter pointing to the next instruction;
- a local map initially populated by pairing parameters with arguments;
- an initially empty operand stack.

Calling a user function suspends the caller and pushes a new frame. `RETURN`
removes the callee frame and pushes its result onto the caller's operand stack.
Returning from `main` terminates execution with that value. Locals never alias
another frame's local map. Persistent collection built-ins return new values
instead of mutating inputs.

Unless stated otherwise, operands are popped last-in-first-out, instructions
advance the program counter before executing, and a produced value is pushed on
the current operand stack. Multi-value operations preserve source order: if
`a` is pushed before `b`, a two-argument operation receives `(a, b)`.

## Values

The VM uses tagged values:

| Tag | Meaning |
| --- | --- |
| `Nat` | Arbitrary-precision integer greater than or equal to zero |
| `Int` | Arbitrary-precision signed integer |
| `Dec` | Finite arbitrary-precision base-10 decimal; division must terminate exactly |
| `Rat` | Reduced arbitrary-precision numerator and positive denominator |
| `Unit` | Singleton distinct from `Void` |
| `Str` | Unicode text indexed and measured by code point |
| `Bool` | `true` or `false` |
| `Void` | Internal no-result sentinel; not a source-storable value |
| `Range` | Half-open pair of natural bounds `[start, end)` |
| `Array[T]` | Ordered persistent sequence of tagged values |
| record name | Ordered named fields for that nominal record |
| enum name | Variant name plus ordered payload values |
| `Map[K,V]` | Persistent insertion-ordered key/value entries |
| `Set[T]` | Persistent insertion-ordered unique values |
| `Bytes` | Immutable byte sequence |
| `Iterator` | Frame-local iteration state; never serialized |

Only `Nat`, `Int`, `Dec`, `Str`, `Bool`, and `Void` occur in `CONST` records.
Composite values are constructed by instructions or built-ins. `Rat` values are
constructed by `BINARY /`, not constants. `Unit` is constructed by the pure
zero-argument `$unit` builtin; `()` lowers to its ordinary `CALL`. The constant
tags and instruction encoding are unchanged. Version 7 artifacts are rejected
rather than silently acquiring different division behavior.

Integer `/` constructs `Rat`; rational arithmetic and ordering accept integer
operands and preserve exactness. Every rational is normalized; zero is `0/1`.
Rational `%` traps. `quotient(Nat, Nat)` explicitly truncates integer division.
Integer remainder follows the divisor's sign. Decimal addition, subtraction, multiplication, and remainder are exact;
decimal division traps when its exact result has a non-terminating base-10
expansion. `Nat` arithmetic traps if it would produce a negative result.

## Instructions

Stack effects use `...` for the unchanged lower stack and put the top at the
right.

| Instruction | Operand | Stack effect and behavior |
| --- | --- | --- |
| `CONST` | `(tag, value)` | `... -> ..., value`; push a verified scalar constant. |
| `LOAD` | local name | `... -> ..., value`; read an initialized local. |
| `STORE` | local name | `..., value -> ...`; replace or create the frame local. |
| `POP` | none | `..., value -> ...`; discard one value. |
| `UNARY` | `-` or `!` | `..., value -> ..., result`; numeric negation or Boolean negation. |
| `BINARY` | binary operator | `..., left, right -> ..., result`; apply the specified arithmetic, comparison, or Boolean operation. |
| `MAKE_RANGE` | none | `..., start, end -> ..., range`; construct `[start, end)`. |
| `MAKE_ARRAY` | item count | `..., item1..itemN -> ..., array`; preserve item order. |
| `INDEX_GET` | none | `..., collection, index -> ..., item`; index `Str`, `Bytes`, or an array. |
| `INTERPOLATE` | ordered text parts | Pop `len(parts)-1` values and interleave their string forms between the parts. |
| `MAKE_RECORD` | `(type, fields)` | Pop one value per ordered field and construct a nominal record. |
| `FIELD_GET` | field name | `..., record -> ..., field-value`. |
| `MAKE_VARIANT` | `(enum, variant, count)` | Pop `count` payload values in source order and construct the enum value. |
| `MATCH_VARIANT` | `(variant, failure)` | Pop an enum. On a match, push its payload values in declaration order; otherwise jump to `failure`. |
| `MATCH_FAIL` | none | Trap because no enum arm matched. |
| `ITER_INIT` | iterator local | `..., iterable -> ...`; store an iterator for a range, array, or bytes value. |
| `ITER_NEXT` | `(iterator, local, end)` | Store the next item in `local`; if exhausted, jump to `end`. |
| `CALL` | `(callee, arity)` | Pop ordered arguments. Built-ins execute immediately; user calls push an isolated frame. Both push one tagged result, including `Void`. |
| `CALL_VALUE` | arity | `..., callable, arg1..argN -> ..., result`; dynamically resolve the callable's internal target, validate existence, arity, and the caller/callee purity edge, then invoke it. |
| `JUMP_FALSE` | target | Pop a Boolean and jump when false; otherwise continue. |
| `JUMP` | target | Continue at the target offset. |
| `RETURN` | none | Pop the frame result, remove the frame, and deliver the result to its caller. |

All jump targets refer to instructions in the same function. Short-circuit
Boolean behavior is expressed with jumps rather than eager `BINARY` operations.

Version 6 added four pure internal collection call targets emitted only from
typed method syntax: `$method_put` and `$method_get` require Map receivers,
`$method_add` requires a Set receiver, and `$method_has` dispatches between Map
and Set using the runtime value tag. It also adds the pure `reverse(Str) -> Str`
built-in, which reverses Unicode code points while preserving each code point's
UTF-8 byte sequence. Source checking establishes the collection families and
argument types; the VM retains dynamic checks for forged artifacts.

Version 7 added `CALL_VALUE`. Source-level `@name` references are represented as
opaque callable values by the language even though the current bytecode lowering
uses a private string target. Source checking supplies the `Fn[...]` or
`PureFn[...]` signature. Because the verifier does not perform stack-shape type
analysis, the VM revalidates the indirect target, arity, and purity at execution
time. Array `map` and `reduce` are compiler lowerings to `ITER_*`, persistent
array construction, and `CALL_VALUE`; they add no privileged runtime primitive.

## Verification and traps

Artifacts are untrusted. Before execution, the verifier checks the entry point,
unique function identities, signatures, instruction and operand shapes, scalar
constant tags, in-function control-flow targets, call existence and arity, and
purity edges. Verification is necessary but does not assume source-level typing.

Execution traps instead of exposing host-language failures for invalid dynamic
state, including operand-stack underflow, uninitialized locals, incompatible
runtime operands, invalid field or index access, invalid matches, missing
returns, `Nat` underflow, division failure, invalid UTF-8, invalid byte values,
and missing map keys. I/O failures are reported as Panackelty errors. Resource
exhaustion and process termination are outside the language-level trap model.

Trap wording may gain context without a version change, but the condition that
causes a trap is part of the version-9 contract.

## Resource limits

Version-9 loaders and verifiers enforce these limits before execution. They
apply equally to serialized artifacts and in-memory function tables produced by
a compiler.

| Resource | Maximum |
| --- | ---: |
| Complete artifact | 16 MiB |
| Functions | 4,096 |
| Parameters per function | 255 |
| Instructions per function | 1,000,000 |
| Instructions per program | 4,000,000 |
| UTF-8 bytes in a name | 1,024 |
| UTF-8 bytes in one string constant or interpolation part | 1 MiB |
| Items in one encoded operand collection | 65,535 |
| Digits in an integer or decimal coefficient | 4,096 |
| Absolute decimal exponent | 4,096 |

The artifact-size check occurs before payload decoding. Length and count fields
are checked before allocating or iterating their contents. These are validation
limits, not source-language fixed-width numeric semantics: arithmetic remains
arbitrary precision within the resources admitted by an artifact.

Tightening a limit requires a bytecode version change. Implementations may
reject execution earlier for unavailable process memory, which remains outside
the language-level trap model.

## Version 9 async activation and completions

Version 9 implements the bounded source-to-VM await slice (issue #102).
The function layout is unchanged: flags are exactly 0 (ordinary), 1 (pure), or
2 (async); combining effects or setting reserved bits is invalid. Opcodes `16`
and `17` (hex) are `AWAIT_CALL name,u8 arity` and `AWAIT_VALUE u8 arity`.
Only async functions may execute them, and their targets must be async. Ordinary
calls cannot enter async functions. Async ordinary calls must target pure code.
These rules apply to direct verification and dynamic indirect invocation.

The fixed async intrinsic `async_fake_read(Bool)` has the completion schema
`Result[Bytes,Str]`: exactly one `Bytes` payload named `Ok`, or one `Str` payload
named `Error`. Its name identifies this schema in bytecode; it is not a generic
host callback or a user-supplied type claim. Wrong kinds, variants and arities
trap before resumption. The Bool selects the deterministic CLI fake success or
error; hosts may deliver other values within that exact schema. Await preserves
owned frames and returns the result in the current task. No dormant operation
value, spawning, scope or resource instruction is introduced. Async `main`
returns Unit; the runtime validates this entry-point result as well.

The completed migration used a temporary v8 bridge and the historical seed to
build v9 and prove a fixed point. The bridge is removed; the toolchain rejects v8
with an explicit version diagnostic. Recompile saved v8 artifacts from source.
Cancellation remains a host-owned terminal task outcome; queued or late delivery
cannot revive a cancelled task. Fake requests have no external producer, so this
contract makes no claim about real network cancellation or producer quiescence.

### Additive native TCP service

The development runtime recognises `$tcp_exchange(Str,Nat,Bytes,Nat,Nat)` as an
async-only named builtin with `Result[Bytes,Str]` completion. Ordinary CALL is
rejected and AWAIT_CALL requires arity five in both verifiers. Its completion
uses the same bytes/error schema as fake read. No flags, opcodes or layouts
change; source `tcp_exchange` lowers to this reserved intrinsic. Existing v9
user functions named `tcp_exchange` keep their behavior; old v9 runtimes reject
the new reserved intrinsic as unknown. See the
[source service contract](../../docs/reference/SPEC.md#native-tcp-exchange-development-toolchain)
for argument bounds, host availability and EOF framing.


### Additive finite TCP server service

`$tcp_serve` is an async-only builtin of arity four. Its operands are numeric
IPv4 `Str`, port `Nat`, a named async callable taking one argument, and a
`TcpServerLimits` record. Completion is `Result[[Result[Unit,Str]],Str]`; see
[the source contract](../../docs/reference/SPEC.md#native-tcp-server-development-toolchain).
The seven record names/order and Nat conversions are checked dynamically.
The callable is resolved against the current program, requires async/non-pure
kind and one parameter, and must return `Result[Bytes,Str]`. Parameter types are
not serialized in v9, so dynamic execution and result checks remain necessary.
Ordinary CALL, non-async AWAIT and wrong arity fail verification; runtime repeats
call-effect checks. Source `tcp_serve` lowers to the reserved identity; previously
saved user functions called `tcp_serve` keep their meaning. Older v9 runtimes
reject the new intrinsic. No wire encoding or existing opcode changed.

The streaming server uses `$tcp_serve_stream` (arity five) and
`$tcp_server_read_chunk` (arity one), both async-only reserved builtins with
`Result[Bytes,Str]` read completion and the existing finite-server completion
schema. Source names lower to these identities; ordinary CALL, non-async AWAIT
and incorrect arity are rejected by both verifiers. The stream owner resolves
its one-argument async worker from the verified program, retains and passes the
context value, and grants the chunk-read capability only to that child. Runtime
checks enforce the positive 16 KiB chunk bound, server-child scope and cumulative
request limit; source types and context parameter types are not serialized in v9.
EOF is represented by `Ok(empty Bytes)`. This prerequisite is additive and does
not change existing bytecode layouts or the EOF behavior of `$tcp_serve`.

Retained anonymous functions use the reserved pure builtin `$intrinsic_closure`
(arity three): target symbol, an array of captured values, and the explicit
argument count. This is an additive v9 runtime capability, not a new opcode or
constant encoding. Older v9 runtimes reject the unknown intrinsic. Noncapturing
anonymous functions and named references retain their existing string encoding.
The constructor resolves a non-builtin function, checks that captures plus the
explicit arity match its parameters, and recursively rejects resource-bearing
capture graphs. Captures occupy the generated function's parameter prefix;
CALL_VALUE and AWAIT_VALUE supply that prefix and enforce the existing call-effect
rules. The compiler rejects a combined parameter count above the existing u8
limit of 255. Function types remain erased, so runtime primitive checks still
apply to forged inputs. Host-retained HTTP/TCP callbacks use the same checked
capture prefix. Each loop over a captured iterable creates a fresh cursor; raw
internal iterator cursors remain ineligible. Bootstrap refresh and full local
validation passed; CS2 integration acceptance remains pending.

## Version 10: checked record profile

The development compiler and bootstrap seed use v10 exclusively for output.
The native VM checks, runs and disassembles only v10. The v9 layout below
is historical. Only the tests retain an independent v9 decoder.

The magic remains `PANACKBC` followed by NUL. After the big-endian u16 version (10)
and u16 function count, three sections appear, each prefixed by its big-endian u32
byte length: declaration/type schemas, function contracts, and variant metadata.
Their exact tables are documented in the [typed execution contract](../../docs/roadmap/records/typed-artifact-execution-contract.md).
The respective wire limits are 256 KiB, 160 KiB and 192 KiB. A decoded artifact owns
an independent 256 MiB retained schema/value budget, allocated on demand and
retained by live call environments, concrete types and typed value headers.
This measured compiler-workload allowance replaces the initial 8 MiB profile
and intermediate 128 MiB allowance;
it does not change schema-section limits or caller-supplied native budgets.
Existing artifact, function, instruction and name limits
continue to apply. V10 executable names must be nonempty UTF-8 without NUL; string
literals retain embedded NUL. No trailing bytes are permitted. The per-artifact
budget is not a shared service budget across independently loaded Programs; that
host integration remains part of composite transport delivery.

Live zero-argument nominal type handles share one weak slot per declaration in
their owner. The bounded index is charged to the owner, retains no handles and is
cleared before each handle's final release. Generic applications still use
structural comparison; every distinct typed value header remains charged.

After the sections, functions retain their v9 encoding. Opcode 24 is
`TYPED_RECORD`: u32 type-expression index, then u16 field count. Values are popped
in declaration field order. Names come from the verified declaration, not from
instruction operands. Checked construction validates every field before publishing
an ordinary immutable record with an internal retained type handle. The record
header is charged to the schema budget; copied record names and payload storage
remain ordinary value allocations, not queue snapshot accounting.

Opcode 25 is `TYPED_CALL`: a function name in the usual u16-length encoding,
u8 ordinary argument count, u8 hidden type-argument count, then that many u32
type-expression indexes. Both counts are at most 64. Hidden arguments are resolved
in the caller's schema environment and passed separately from source values into
the callee's environment. The verifier checks exact generic arity and caller binder
scope, including nested type expressions. Ordinary CALL can target only a
non-generic function. Native entry without a hidden environment cannot enter a
generic function, and main must be non-generic.

Opcode 29 is `TYPED_AWAIT_CALL`. It has exactly the operands and bounds of
`TYPED_CALL`, and requires both caller and callee to be async. It cannot target a
native operation. Hidden arguments resolve in the caller's environment before
callee entry, then remain owned by the callee frame across suspension. Return,
trap and cancellation release that environment through normal frame cleanup.
Ordinary AWAIT_CALL remains the non-generic form. Both typed call opcodes are
exclusive to v10; v9 rejects them during decoding.

Opcode 30 is `TYPED_NATIVE_AWAIT`: a function name in the usual u16-length
encoding, u8 ordinary argument count (at most 64), then one u32 result
type-expression index. It accepts only the four worker natives listed below,
in an async function. The result must be canonical Result[Unit,Str] for send or
Result[T,Str] for receive, with all parameters scoped to the caller's binder.
The VM resolves that expression in the current frame and checks it against the
endpoint before registration. The pending operation retains the resolved schema
until completion or cleanup; it does not borrow the frame's enclosing return type.
This extends the unreleased v10 profile, not the version number. V9 and older
experimental readers without opcode 30 reject it; use the matching development VM.

Opcode 34 is `TYPED_TCP_AWAIT`: a u16-length operation name, u8 argument count
(at most 64), that many u32 argument type-expression indexes, then a u32 result
type-expression index. It requires an async caller and one of five exact names:
`tcp_exchange`, `tcp_serve`, `tcp_serve_stream`, `tcp_server_read_chunk`, or
`tcp_service`. Legacy `$` aliases and unrelated native operations are not accepted.
Every expression must be valid in the caller's binder scope. This extends the
unreleased v10 profile; v9 rejects the opcode.

The verifier checks the complete native signature, including canonical toolchain
Result variants and TCP record identities, field names and field types. Server
workers are AsyncFn values returning Result[Bytes,Str]; streaming and service
workers receive exactly the explicit context type. Readiness callbacks receive
canonical TcpServiceReady and return Result[Unit,Str]. Context and callable
contracts are invariant. Same-spelled user records and enums do not substitute
for toolchain declarations. At execution, resolved contracts and actual arguments
are checked before native registration or listener creation.

Pending operations retain their closed contracts through suspension, completion
and cleanup. The bridge constructs checked readiness, summary, Result and outcome
array wrappers only for the known native outputs. It does not adopt arbitrary
callback-owned records. Callback entry and return continue through checked frames,
including captured generic environments. HTTP host-state callbacks remain outside
this bridge.

Opcode 36 is `TYPED_HOST_CALL`, with the same name, argument count, argument
schema indexes and result schema index encoding as opcode 34. It admits these
15 filesystem names and their `_async` forms, with an exact signature table:

| Operation | Arguments | Success type |
| --- | --- | --- |
| `fs_read_chunk` | Path, Nat offset, Nat limit | Bytes |
| `fs_atomic_write` | Path, Bytes | Unit |
| `fs_read_link` | Path root, Path relative | Bytes |
| `fs_root_identity` | Path | FilesystemRootIdentity |
| `fs_read_beneath` | Path root, Path relative, Nat limit | FilesystemRootRead |
| `fs_directories_overlap` | Path, Path | Bool |
| `fs_metadata` | Path | FileMetadata |
| `fs_read` | Path, Nat limit | Bytes |
| `fs_write` | Path, Bytes | Unit |
| `fs_list` | Path | Array[Path] |
| `fs_remove_file`, `fs_remove_directory`, `fs_create_directory` | Path | Unit |
| `fs_temp_directory`, `fs_temp_file` | Path parent | Path |

The same opcode also admits four console/process names and their `_async` forms,
bringing the fixed host table to 38 operations:

| Operation | Arguments | Success type |
| --- | --- | --- |
| `console_input` | Nat limit | Option[Bytes] |
| `console_output` | Str message, Bool stderr, Bool newline | Unit |
| `process_run`, `process_run_isolated` | Path executable, Array[Str] arguments, Bytes stdin, Path directory, Array[Str] environment, Duration timeout, Nat output limit | ProcessOutput |

Console input uses canonical `core.panack` Option with None and Some variants.
The process native result is specifically `process/legacy.panack` ProcessOutput:
exit_code:Nat, signal:Nat, stdout:Bytes and stderr:Bytes, in that order. The
modern public ProcessOutput and termination/error conversions remain source
wrappers; they cannot substitute for the native record contract.

Fourteen modern resource operations extend the host table to 52 entries. Each
name below also has an `_async` form:

| Operation | Arguments | Success type |
| --- | --- | --- |
| `sha256_create` | none | Sha256Context |
| `sha256_update` | Sha256Context, Bytes | Unit |
| `sha256_finish` | Sha256Context | Bytes |
| `sha256_close` | Sha256Context | Unit |
| `gzip_decoder_create` | Nat output limit | GzipDecoder |
| `gzip_decoder_decode` | GzipDecoder, Bytes, Bool finish | GzipChunk |
| `gzip_decoder_close` | GzipDecoder | Unit |

GzipChunk is the canonical `gzip.panack` record with consumed:Nat, data:Bytes and
finished:Bool in that order. Resources retain backing contracts and invocation
ownership; a stamp cannot grant access to a foreign or closed resource. Creation
constructs its checked result before publishing the slot. Failed stack publication
closes the newly created resource. A dispatched update/decode whose checked
acknowledgement cannot be published invalidates the resource; this preserves the
existing lost-acknowledgement rule rather than rolling back a mutation. Rejection
before dispatch does not invalidate a resource. Async operations perform one
bounded CPU step and retain their existing scheduler yield. Legacy numeric
digest/gzip operations remain outside this bridge.

Fourteen modern staging operations extend the host table to 66 entries. Each
name also has an `_async` form:

| Operation | Arguments | Success type |
| --- | --- | --- |
| `stage_create` | Path parent | DirectoryStage |
| `stage_path` | DirectoryStage | Path |
| `stage_directory` | DirectoryStage, Path relative | Unit |
| `stage_write` | DirectoryStage, Path relative, Bytes, Nat offset | Unit |
| `stage_symlink` | DirectoryStage, Path relative, Path target | Unit |
| `stage_publish` | DirectoryStage, Path name, Bool replace | Unit |
| `stage_discard` | DirectoryStage | Unit |

Stage operations retain invocation ownership and filesystem capability checks.
Async workers produce raw values; only the VM thread constructs checked headers
and results. Creation is accepted after checked stack publication. Unaccepted
creation is cleaned up through the existing worker protocol. Slot reservations
remain monotonic, including failed async creation. Published filesystem effects
are not undone if result publication fails; the original stage stays consumed.
VM teardown releases retained type metadata before handing filesystem cleanup to
a worker. Escaped checked values keep their own stamps alive; backing tokens
retain contract identities for comparison without dereferencing released metadata.
Legacy numeric staging operations remain unsupported in this profile.

The preceding results are canonical `Result[Success,HostError]`. Ordinary names require an
ordinary caller; `_async` names require an async caller. Legacy CALL/AWAIT_CALL
cannot bypass these contracts. All schema expressions must be valid in the
caller binder, and actual arguments are checked before entering the native
operation. Existing capability checks and filesystem semantics still apply;
blocking operations remain unavailable in resumable execution.

Eleven invocation services extend the host table to 77 entries, in the following
order after `stage_discard_async`. These names are explicit; an `_async` suffix
does not imply that an unlisted counterpart exists.

| Operation | Arguments | Result |
| --- | --- | --- |
| `host_sleep` | Duration | Result[Unit,HostError] |
| `host_sleep_async` | Duration | Result[Unit,HostError] |
| `instant_now` | none | Result[Instant,ClockError] |
| `instant_now_async` | none | Result[Instant,ClockError] |
| `environment_get` | Str | Str |
| `environment_has` | Str | Bool |
| `environment_lookup_async` | Str | Option[Str] |
| `command_args` | none | Array[Str] |
| `host_arguments_async` | none | Array[Str] |
| `host_stdout_async` | Str | Result[Unit,HostError] |
| `host_stderr_async` | Str | Result[Unit,HostError] |

ClockError is the canonical zero-parameter enum in `time.panack`, with the sole
zero-payload variant ClockUnavailable. Option and Result retain their canonical
core declarations. The VM validates and retains returned collections, reconstructing
nominal variants under the retained result contract. Delayed sleep completion uses
that same checked publication path; cancellation releases its retained contract. Environment
lookup preserves missing versus empty values. Argument and output access retain
the existing invocation grants. Output already written is not rolled back when
its acknowledgement cannot be published. Legacy CALL/AWAIT_CALL cannot bypass
these contracts.

Eight ordinary compiler services extend the host table to 85 entries, ordered
as follows after `host_stderr_async`:

| Operation | Arguments | Result |
| --- | --- | --- |
| `path_resolve` | Str | Str |
| `read_file` | Str | Str |
| `read_bytes` | Str | Bytes |
| `write_bytes` | Str, Bytes | Void |
| `file_exists` | Str | Bool |
| `print`, `eprint` | checked non-Void value | Void |
| `process_exit` | Nat | terminal; Void descriptor |

Printing retains the actual argument contract, including inferred generic and
composite values. The Void descriptor for process exit supplies no runtime value:
embedded execution ends with VM_EXITED and the existing status, while ordinary
CLI execution retains its established exit and cleanup behaviour. Unreachable
function epilogues satisfy the existing structural RETURN requirement.
The five pure compiler lexical-path helpers (`path_join`, `path_suffix`,
`path_parent`, `path_is_absolute` and `path_with_suffix`) use CALL with their
existing native argument checks. No source API or v9 behaviour changes.
Two nested invocation services extend the host table to 87 entries, ordered as
`run_bytecode` then `run_bytecode_args`. Both are ordinary calls returning Void;
their arguments are respectively Bytes and Bytes, Array[Str]. The existing
public `host.run` wrapper uses the latter. This adds no public no-argument entry
point and admits neither legacy CALL nor async invocation in typed artifacts.

The supplied bytes are independently decoded and verified, and may contain v9
or v10 code. A child owns its decoded program and resource tables, drains its
runtime before releasing that program, and discards its main result before
returning Void to the parent. The first operation inherits invocation arguments;
the second borrows the supplied strings for the child's lifetime. Both inherit
the environment. Parent arguments remain unchanged. Child traps propagate, and
process exit terminates the CLI process rather than returning a child status.
Embedded resumable execution continues to reject both services before consulting
a host adapter. The checked bridge retains these existing execution policies.

The verifier checks toolchain package/module identities and complete field and
variant shapes: `host.panack` HostError has operation:Str, code:Str and
native_code:Nat; `filesystem.panack` FileMetadata has kind:FileKind and size:Nat;
FileKind has four empty variants RegularFile, Directory, SymbolicLink and
OtherFile. `package_filesystem.panack` FilesystemRootIdentity has device:Nat and
inode:Nat, and FilesystemRootRead has identity:FilesystemRootIdentity and
contents:Bytes. A matching user declaration cannot supply these identities.
Only fresh native results receive checked nominal wrappers; scalar and structural
values retain their existing representation. Pending operations retain their
result contract until completion or cleanup. Console input owns an unaccepted
read through checked reconstruction and stack publication in both ordinary and
async execution. Failure or cancellation before acceptance releases the read
without consuming its pending bytes. Console output and process effects retain
their existing semantics; result-construction failure does not undo output or
child-process effects. Console input, console output and process capabilities
remain distinct from filesystem capability.
This extends the unreleased v10 profile; v9 rejects opcode 36.

Opcode 35 is `TYPED_HTTP_CALL`, with the same name, argument count, argument
schema indexes and result schema index encoding as opcode 34. It admits the 34
existing HTTP state, writer, connection, body, lifecycle and transport natives through a
fixed signature/effect table. `http_state_context` is pure; connection invocation,
listening, continuation, close and destroy require an async caller. Other entries
are ordinary operations. The existing pure `http_bytes_slice` stays on its scalar
helper path. The ten outbound operations are `http_transport_exchange`,
`http_stream_open/read/close`, and `http_stream_open/read/close` with either
`_typed` or `_async` suffixes. Exchange and the `_async` forms require an async
caller; other stream forms remain blocking ordinary operations. Exchange and
legacy open use Nat milliseconds; typed and async open use Duration. Legacy
open returns Result[Nat,Str], public stream open returns Result[HttpStream,Str],
exchange/read return Result[Bytes,Str], and close returns Result[Unit,Str].

The complete signature ties Server[T,H] to its context and registered handler,
and Connection[R,W] to request, writer and connection-worker contracts. Ordinary
and contextual listen operations check their distinct handler shapes. Creation
may retain an unconstrained H; listening requires the exact async callable shape.
Native `http_connection_continue` returns Result[Bytes,Str]; its source wrapper
maps successful completion to Unit. Known fresh native Option/Result wrappers
receive canonical stamps. Invoked route handlers return through checked frames,
without reinterpreting their already checked results as fresh native values.

Schema tag 8 is an invariant host contract: target 0 is
HttpServerState[T,H], target 1 is HttpConnectionState[R,W], target 2 is
HttpResponseState, target 3 is HttpStream, target 4 is Sha256Context and target 5
is GzipDecoder, and target 6 is DirectoryStage. Targets 2–6 have no arguments.
Hosts cannot name a binder themselves;
their arguments follow the existing predecessor, scope and depth rules. Host
contracts are excluded from structural-only checks and transferable snapshots,
including when hidden inside empty collections or unused variants. Existing
capture and collection-key restrictions remain in force.

Only the trusted native creation paths stamp fresh host values. Raw or foreign
handles cannot acquire authority through matching names or ordinary conversions.
Shells retain their closed contracts independently of Program lifetime. Connection
and writer access also checks request execution ownership and expiration; a type
stamp does not revive an ended request. Registration, invocation and lifecycle
operations check actual values before mutation. Pending native completions retain
their result contracts until completion, cancellation or cleanup. V9 behavior is
unchanged, and v9 artifacts reject opcode 35 and the typed schema sections.

Stream handles also retain their existing invocation and slot identity. The
schema stamp proves type identity, not that an alias is still open. Failed open
completion construction rolls back the new resource. Cancelling a pending read
closes its stream as before. Public domain-error adapters run as checked source;
the native bridge reconstructs only its known Result wrappers with Str errors.

Opcode 31 is `TYPED_FUNCTION`: a function name in the usual u16-length encoding,
then a u32 callable type-expression index. Callable schema tag 5 uses target 0
(ordinary), 1 (pure) or 2 (async), with parameter types followed by the result
type: 1 through 65 slots. A reference must match a verified non-generic source
function's complete signature and effect. Native targets and generic named
references remain outside this profile. Construction creates a stamped
zero-capture closure, retaining its schema owner independently of Program lifetime.

Opcode 32 is `TYPED_CLOSURE`: a u16-length function name, u8 capture count,
u8 generic-argument count, that many u32 type-expression indices, then a u32
callable type-expression index. It consumes the captured values in declaration
order and produces one checked closure. The generated source function receives
captures before explicit parameters, with at most 64 parameters in total. Generic
arguments and the callable expression resolve in the creating frame. Construction
checks the capture values and callable signature against the resolved target
contract, then retains the captures and generic environment. Neither ownership
depends on a pointer into the creating frame or Program. Nested closures use the
same path. Existing capture restrictions still apply.
Closure equality retains its existing lexical-body and captured-value semantics;
equality does not supply or substitute a checked invocation environment.

V10 CALL_VALUE and AWAIT_VALUE use their existing u8 arity operands (at most 64).
They accept only same-artifact stamped callable values and recheck the target,
signature and effect before checked frame admission. Text and raw legacy closures
cannot recover authority, including through native callable-resolution entry points.
Pure-to-ordinary callable conversion is allowed only with identical parameter and
result slots; it preserves captures and generic environments and retains the
original alias unchanged. Callable schemas, including
empty containers of callables, are not transferable snapshot data. Callable values
remain forbidden collection keys. V9 decoding rejects opcodes 31 and 32 and keeps its
existing indirect-call semantics.

State schema tag 6 has target zero and exactly one payload argument. A stamped
State cell retains this invariant closed contract independently of its Program.
Opcode 33 is `TYPED_STATE_CREATE`: a u16-length name (`state_create` or
`state_create_async`) followed by a u32 State type-expression index. It consumes
one initial value. The expression resolves in the current generic frame; creation
checks the payload contract and existing State data-eligibility rules. The payload
schema must also admit immutable snapshot data, so empty containers or unused
variants cannot hide State, callable or endpoint types. Ordinary
creation requires an impure caller, while asynchronous creation requires an async
caller. V9 rejects this instruction.

Typed `state_read`/`state_update` use CALL and their `_async` counterparts use
AWAIT_CALL, with the existing one/two-argument arities. They require a same-artifact
stamped cell. Updates require an exact pure one-argument payload-to-payload callable
and execute through the retained checked callback frame. The backend validates
stamped payloads on reads, reservations and commits, including native access.
Rejected commits leave the old value and reservation unchanged so normal unwinding
can abort safely. Busy operations retain their cell and callback while waiting.
State schema ownership survives cell aliases and closure captures. Cells cannot
widen; immutable read snapshots may use supported conversions. State-bearing
schemas are not transferable, even in empty collections or unused variants.
The typed writer rejects mutable payload widening without changing raw-v9 State
compatibility or equality semantics.

Guard schema tag 7 refers to a non-generic guarded declaration and has no type
arguments. The declaration has no record fields and cannot also be referenced
as an ordinary nominal type or enum. This development profile supports Nat and
Int guards formed from candidate-to-integer-literal comparisons, parentheses,
`&&`, `||` and `!`. It also supports the documented string and collection
requirements, and direct field relationships on concrete record bases. Dec guards
support exact addition, subtraction, multiplication, negation and comparisons.
Standalone Rat guard bases remain unsupported by the source language. Nat/Int
guards also support arithmetic terms, exact fractional intermediates, Boolean constants and
short-circuit Boolean evaluation.

An optional `OPQ1` extension follows the base tables and any `GRD1` extension.
It contains four ASCII marker bytes, a u32 nonzero count, and that many u32
declaration indices in strictly increasing order. The indices identify ordinary
opaque records, never enums or guarded declarations. Counts remain bounded by
the schema declaration limit. No extension is emitted when there are no opaque
records. Duplicate, reversed, unknown, truncated and trailing extensions are
invalid; both known extensions may occur at most once and only in this order.
Ordinary declaration rows and instructions are unchanged. Updated readers accept
older transparent v10 artifacts; older readers reject the unfamiliar extension.

Opacity controls source access and value rendering. Runtime field operations
remain available to compiled owner code; this marker is not bytecode authority
or authentication. Native schema ownership, reconstruction and snapshots retain
the flag, while stored layouts remain available for type and snapshot validation.

The schema section may contain a `GRD1` extension: four ASCII bytes, a u32
guard count and a u32 predicate-node count, followed by the descriptors and nodes.

Each descriptor contains four u32 values: declaration index, base type-expression
index, node start and node count. Descriptors are ordered by declaration index
and partition the node table. A guard has 1–64 nodes, with at most 4096 nodes
overall. Its last node is the root; all nodes must be reachable from it.
The base expression is closed: Nat, Int, Dec, Str, a concrete Array/Map/Set, or a
concrete record type. Record bases may instantiate generic declarations but cannot
be enums. Guard-base edges participate in handle resolution and depth limits;
cycles in handle construction reject. Ordinary recursive record fields retain
their existing declaration-traversal rules.
The writer checks the same graph before emission. It caches completed heights
by full type identity across interning requests, with bounded entries and visits,
so repeated guarded arguments do not repeatedly expand their shared bases.
The existing 256 KiB schema-section limit also applies. Decoder literal scratch
storage is bounded separately from the 64 KiB declaration-name budget.

Each node contains a u8 tag, u32 left and right indexes, and a u16-length UTF-8
literal. Comparison tags 0–5 mean `<`, `<=`, `>`, `>=`, `==` and `!=`; both
indexes are zero. Their literals are canonical signed decimal integers, with at
most 256 digits excluding the optional minus sign. Leading zeros, plus signs,
negative zero and whitespace reject. Tags 6 and 7 mean AND and OR; tag 8 means
NOT. Boolean nodes have empty literals and refer only to earlier nodes within
their guard; NOT uses only the left index and has a zero right index. Partial,
unknown or trailing extension data rejects. Older v10 schemas without guards
need no extension.

Tags 9 and 10 mean minimum and maximum length. They have zero indexes and a
canonical nonnegative integer literal. They apply only to Str, Array, Map and
Set bases. String length counts Unicode scalars; collection length counts elements,
map entries or distinct set members. The writer normalises the existing closed
natural arithmetic allowed in source bounds before encoding these literals.

Tags 11 and 12 mean nonblank and control-free text. They apply only to Str,
have zero indexes and an empty literal, and follow the language's Unicode
White_Space and C0/C1 control definitions. Tags 13 and 14 mean strict and
non-strict field ordering. Their indexes name two direct fields of the concrete
base record, and their literal is empty. The resolved fields must have the same
underlying Nat, Int, Dec or Rat type. A field may be compared with itself.
Tags 15–30 extend numeric guards with typed expression nodes:

| Tags | Meaning | Operands |
| --- | --- | --- |
| 15 | Candidate value | Zero indexes, empty literal |
| 16 | Natural constant | Zero indexes, canonical nonnegative integer literal |
| 17 | Numeric negation | Left predecessor, zero right, empty literal |
| 18–20 | Addition, subtraction, multiplication | Two predecessors, empty literal |
| 21–22 | Division, remainder | Left predecessor, zero right, positive integer literal |
| 23–28 | `<`, `<=`, `>`, `>=`, `==`, `!=` | Two numeric predecessors, empty literal; equality also accepts two Booleans |
| 29 | Boolean constant | Left is 0 or 1, zero right, empty literal |
| 30 | Decimal constant | Zero indexes, canonical unsigned `integer.fraction` literal |

Arithmetic nodes apply only to Nat/Int/Dec guard bases. Decimal operands must
remain distinct from integer and rational operands, including in comparisons.
Decimal constants may appear in an otherwise integer guard. Tag 30 requires at
least one digit on each side of exactly one dot, no leading integer zeros except
the single digit `0`, and at most 256 digits excluding the dot. Fractional zeros
are retained. Negative decimal constants use tag 17. Decimal division and remainder
are rejected; the existing source validation contract does not support them.
Tags 0–5 remain restricted to Nat/Int bases.

For integer operands, division produces an exact rational intermediate; remainder requires an integer operand and uses the
positive divisor's Euclidean remainder. Integer negation produces Int; negating
a rational intermediate preserves Rat, and decimal negation preserves Dec. Other
operations retain the ordinary numeric promotion and Nat-underflow rules. The verifier
checks operand kinds, local predecessor references, reachability and a Boolean
root, including for unused declarations. Tags 6–8 require Boolean predecessors.
All constants retain the 256-digit limit.

Term equality follows ordinary execution: Nat and Int representations are
distinct when neither operand is Rat; Rat participation compares exact numeric
values. Decimal equality compares exact values across scales and signed zero.
Boolean equality compares the two Boolean values. Unary negation retains
Int identity even for zero. Source `==` and `!=` always use term nodes 27 and 28.
Legacy tags 0–5 keep their mathematical integer comparison contract for existing
artifacts; compact ordered comparisons remain available to the writer.

For guards containing term nodes, evaluation follows the root and memoises reached
nodes. Legacy-only graphs retain their existing eager, bounded evaluator. In the
term evaluator, AND and OR evaluate the
left operand first and skip an unnecessary right operand. Skipped arithmetic
does not consume evaluation work or trigger underflow. Executed arithmetic
errors reject admission; exhausted work or scratch returns a limit status, never
a false predicate result. Decimal arithmetic uses an exact coefficient and signed
exponent. Exponent addition and scale alignment are checked before arithmetic;
alignment consumes the existing work allowance before materialising powers of ten.
Decimal comparisons avoid materialising powers of ten. Original admitted values
retain their scale and stored negative-zero flag; source rendering is unchanged.
Integer and rational arithmetic is exact; fractions need not be reduced internally. Evaluation reuses the existing schema workspace,
with an 8192-limb arena, 8192 limbs of operation scratch and a 512-limb bound per
materialised numerator or denominator buffer. Candidate values, metadata constants
and sign-only negation views borrow their limbs; division can retain its numerator
while materialising a denominator. Operations on these views still obey the
shared work and scratch limits. The 65536-unit validation-work limit still applies.

Guard metadata and parsed constants belong to the retained schema owner and its
budget. Predicate evaluation uses bounded work without executing callbacks.
Each guard handle retains its resolved base independently of Program lifetime.
Guarded values retain their ordinary representation and a record keeps its base
nominal stamp. Base validation precedes predicate evaluation. Checked admission,
conversion, return, State and snapshot boundaries recheck the predicate against
the value. Source compilation still requires the existing proof for implicit
conversions; these runtime checks do not replace it. Explicit `validate` retains
its canonical `ValidationError` result and ordered conjunct diagnostics.
The typed checker explicitly retains proven numeric constructors, branch results
and array elements. Ordinary v9 identity checking keeps its existing path.
Generic constructor inference and whole-container guard widening retain their
existing identity-checking limits. For example, construct `Small(8)` before
passing it to `Some`; an inferred conversion of `Some(8)` to `Option[Small]`
is not admitted by this profile.
String scans and numeric field comparisons consume the shared validation-work
budget. Exact rational comparison uses bounded reusable scratch space without
per-check allocation. Checks remain usable after the schema budget closes.
Structural-only checking still rejects nominal schemas hidden beneath guards,
including empty collections of nominal values. Snapshot eligibility follows
guard bases and all declared members, so guards cannot hide excluded State,
callable or endpoint types.

Opcode 26 is `TYPED_CONVERT`: u32 source type-expression index, then u32 target
type-expression index. It consumes one value and produces one converted value.
Both expressions resolve in the caller's hidden environment. Verification rejects
invalid scope and statically incompatible relations, including unreachable sites;
parameter-dependent compatibility is checked after runtime substitution. Runtime
conversion validates the actual source identity before producing any target value.

Supported conversions are core identity, Nat-to-Int, and recursive widening of
arguments of the same immutable record declaration or collection kind in the same
loaded universe. Array and Set convert their element contracts; Map converts ordered
key/value contracts. Collections retain their ordinary representation and are checked
recursively at argument, return and record-member boundaries. Stored nominal children
must already carry the exact checked identity. Empty collections still require a
supported schema. The structural-only native predicate remains structural-only.
Array construction, append and concatenation also maintain a conservative summary
when every logical element has the same checked nominal stamp and runtime kind.
For a direct, non-generic nominal element contract, runtime checking validates the
first element's full owner/type identity and uses that constructor-proven summary
for the remainder. The summary belongs to the immutable logical prefix, not shared
backing storage. Snapshot copies preserve it only with the same copied element
kinds and retained stamps. No identity is inferred from shape or the first element
alone. Generic elements, guards, scalars, maps, sets and unproven arrays retain their
existing bounded traversal. The 65,536-visit limit and snapshot quotas are unchanged.
Widening creates new records, recursively converting stored nominal fields and
sharing unchanged scalar values. Original aliases retain their identities. Nat
representation remains unchanged, preserving equality and numeric key hashing.
Conversions do not adopt untyped nominal lookalikes, cross universes, narrow Int
to Nat, or support mutable State payload widening. Guard conversions apply the
ordinary underlying conversion relation, then recheck the target predicate.
Unchanged bases retain the original value; widened composite bases use the
existing checked reconstruction path. A failed target check releases the new
value and preserves the original alias.
Same-enum widening converts the selected
variant's payloads recursively and retains its variant name; empty variants still
retain their full generic identity. Records and variants share the header quota.

Opcode 27 is `TYPED_VARIANT`: u32 enum type-expression index, u8 local variant
index, u16 payload count. The count is at most 64 and must equal the declaration.
Execution resolves the enum in the current hidden environment, validates every
payload and publishes an ordinary immutable variant with a retained closed handle.
Opcode 28 is `TYPED_MATCH`: u32 enum type-expression index, u8 local variant index,
u32 mismatch instruction target. Both operations require a scoped enum expression
and an existing variant. Matching pops the subject and requires its exact closed
enum identity before comparing the variant. A mismatch branches; a match pushes
payloads in declaration order, retaining their identities. Invalid identities trap
rather than taking a mismatch branch. No ordinary variant constructor can stamp a value.

One 65,536-step work allowance and a 32-level stored-value depth limit cover each
conversion. New record headers and retained schemas use the existing schema quota;
record names, collection storage and ordinary payload storage remain outside that quota, as with
construction. Converted record graphs are materialised without alias memoisation;
repeated paths consume the shared allowance. Failure releases partial values and
handles without changing source references or charges. This is not queue snapshot
accounting or completion of the broader transport conversion contract. Changed
collections copy their logical sequence, recursively converting elements without
copying hidden backing storage or lookup caches. A single temporary pointer array
is bounded by the remaining work allowance before allocation; all partial elements
are released on failure. Existing ordering, cardinality and numeric representation
are preserved, so lookup indexes can be rebuilt by the existing value layer.

Each decoded typed call owns at most 256 bytes of type-expression indexes; these
share the existing instruction operand union, so ordinary instruction storage does
not grow. Resolution temporarily owns at most 64 handles, charged to the artifact
schema budget and released after callee admission or failure. Binder-scope checks
use at most 32 recursive levels and 65,536 expression visits per instruction.
The runtime costs of generic resolution still require measurement as part of final
typed-transport performance acceptance; this checkpoint claims correctness, not a
completed performance assessment.

Core target 12 is Void, matching only the existing V_VOID sentinel, never Unit.
It is valid as a function or callable result, including a result resolved from a
generic environment. Actual Void members and elements are rejected at data
construction and checking boundaries. Inferred nominal and collection type
arguments may still be Void: empty collections, empty variants and callbacks
returning Void retain their existing behaviour without storing the sentinel.
Void itself is not eligible for snapshots, and snapshot eligibility retains its
existing conservative traversal of generic arguments.

Void completion uses existing CONST tag 5 and the one-slot RETURN convention.
Empty and statement-only function bodies synthesize that sentinel; discarded
calls pop their physical result. Terminal paths do not synthesize a second result.
Materialization is confined to return boundaries, preserving ordinary statement
instruction counts.
Existing source rules still reject bare return, explicit Void type arguments and
explicit async Void declarations. Native inferred generic async Void completion
is checked; source await-disposition rules remain unchanged. This adds no opcode or artifact version and does
not change v9 output.

The native profile supports generic record, collection and core contracts,
synchronous and async functions, constants including Void, LOAD, STORE, POP, FIELD_GET, UNARY, BINARY,
MAKE_RANGE, ITER_INIT, ITER_NEXT, INTERPOLATE, direct CALL and AWAIT_CALL,
CALL_VALUE, AWAIT_VALUE, TYPED_FUNCTION, TYPED_CLOSURE, TYPED_STATE_CREATE, TYPED_CALL, TYPED_AWAIT_CALL,
TYPED_NATIVE_AWAIT, TYPED_TCP_AWAIT, TYPED_HTTP_CALL, TYPED_HOST_CALL, TYPED_CONVERT, MAKE_ARRAY, INDEX_GET, RETURN, TYPED_RECORD, TYPED_VARIANT,
TYPED_MATCH, JUMP, JUMP_FALSE and MATCH_FAIL. Every function must have exactly one matching
contract at its executable index. Constructor types resolve in the current frame's
environment; phantom arguments remain part of nominal identity. The standalone
source writer lowers checked module bodies, retaining inferred and explicit generic
arguments, declaration identities and lexical local identities. Generic and
non-generic functions share that path. It supports literals, local bindings,
record/declared-enum construction, expression-valued matches, array literals, indexing,
direct calls, field access and returns, with at most 64 body
levels and 32 schema levels. It emits conversions at annotated local, argument,
record-field, array-element and return boundaries, rejecting unsupported conversions before emission;
match-arm results also convert to the checked common result type. Nested lowering
uses absolute instruction positions, and payload locals are stored in reverse stack
order. Returning arms use the enclosing function's result contract and exit without
an end jump; fall-through arms convert to the common match result. All-returning
matches are terminal, so the writer does not append an unreachable result conversion.
Conditional expressions use existing JUMP_FALSE/JUMP instructions and absolute
instruction positions. Value-producing branches convert to the checked common
result; statement branches discard unused values. Returning branches terminate
without a join jump. No-else branches fall through on a false condition. Empty
statement blocks emit no instructions.
Terminal children propagate through supported operand positions without emitting
the enclosing operation. Earlier operands remain owned by the frame and are
released on return. The checked body's existing type requirements still apply;
for example, an all-returning match subject has no enum type and is rejected by
the body checker before lowering.

Unary negation/not, arithmetic, comparisons, equality and range construction use
the existing VM operators and retain their numeric and equality semantics. Boolean
AND/OR lower to conditional jumps, so a skipped operand cannot assign or return.
The checked body must still provide compatible operator operand types, including
a Bool type for Boolean operands. Local reassignment uses retained assignment
evidence and converts the value to the declared local contract before STORE.
This rebinds a local; it does not mutate a stored record or change mutable
container conversion rules. The writer retains checker evidence for this purpose;
ordinary compiler output remains unchanged.

Ordinary while/for loops use existing conditional jumps and iterator instructions.
A for iterable is evaluated once; a while condition is evaluated on every pass.
Array iteration retains the existing element identity, and Bytes/Range iteration
produces Nat values. Iterator state stays in a private frame local and follows
normal replacement/frame cleanup. Loop bodies discard unused values.
Break targets are patched when the nearest loop is closed; continue jumps to that
loop's condition or iterator advance. Lowering tracks operand stack depth and
pops only unfinished operands above the loop-entry baseline. A nested loop's
condition or iterable uses the enclosing loop scope, matching checked-body exit
rules. Loop bodies establish their own scope. Break patch metadata is bounded by
the instruction budget and must be empty at function completion.

Pattern-binding while loops use checked variant matches. The first arm repeats
from the subject on normal completion or continue; its break exits without running
an or handler. A mismatch selects the relevant handler once and then exits.
The subject and mismatch handlers retain the enclosing loop scope, so their
break/continue target an enclosing loop or are rejected if there is none. Return
always exits the enclosing function. Only the successful arm establishes a new
loop scope. Arm values are discarded for the loop statement; ordinary Void-result
matches likewise support statement-only arms. Nominal payload extraction retains
the same checked identities as other matches.

Interpolation uses the existing INTERPOLATE instruction. The checked source path
accepts scalar values; parser-expanded expression interpolation retains ordinary
left-to-right evaluation, calls, returns and loop-exit cleanup. Literal parts must
number one more than the operands, with at most 65,535 parts and 1 MiB of UTF-8
per part. The writer checks the encoded instruction size against its 16 MiB bound
before assembly, in addition to cumulative code limits. Native verification rejects
zero counts and missing part tables. Literal parts use C strings, so the typed
writer and decoder reject embedded NUL there; length-bearing Str values and
constants retain NUL bytes when rendered. The v9 decoder is unchanged.

Record parameter destructuring uses the canonical parser expansion into checked
field extraction and local bindings. Renamed and generic fields, empty patterns
and captured bindings retain ordinary evaluation order and identity checks.
There is no additional opcode or source syntax for destructuring.

The standalone writer includes the canonical Option/Result declaration shapes under
the toolchain `core.panack` identity. SignatureCore Option/Result applications become
nominal enum schemas, and Some/None/Ok/Error use checked variant instructions, never
legacy native constructors. A consistency test pins the minimal declarations to
`stdlib/core.panack`. Both declarations and their binders, text and payload tables
count towards the normal limits, even when unused. They remain local to each loaded
artifact; a core name does not grant cross-universe identity or toolchain authority.
Generic widening, nested matches, early returns and the supported `<-`/`or` lowering
use the same checked identities. Unsupported core methods remain outside this
profile. The two source-string entry points reject imports; resolved imports are
accepted through the module-input entry described below.
Nat values can satisfy Int contracts without changing representation. Ordinary record/variant construction,
unapproved builtin calls, unsupported callable forms, unsupported async instructions and
other opcodes reject during verification. All frame-entry routes require verified
typed eligibility and matching actual arguments. Results are checked before return.
There is no implicit adoption of an untyped record, same-spelled foreign universe,
or structurally similar nominal type. Nat remains compatible with Int without
changing the stored numeric representation.

Typed AWAIT_CALL accepts non-generic async functions and four worker natives:
worker_send_async, worker_receive_async, worker_send_value_async and
worker_receive_value_async. The value operations reject in v9. Async effects and
arity must match both the function contract and executable metadata. The source
writer emits WorkerEndpoint[T] as tag 4 with target zero and exactly one payload
argument T; nullary WorkerEndpoint retains its Bytes argument. The native owner
must bind that descriptor to an exact typed queue and live token. A raw legacy
endpoint is not implicitly upgraded. The generic source adapter is internal and
requires v10 compilation, the development launcher default.

The writer emits TYPED_NATIVE_AWAIT with the checked call's own Result contract:
Result[Unit,Str] for send and Result[T,Str] for receive, matching endpoint payload T.
The enclosing function may handle that result and return a different type.
Legacy v10 AWAIT_CALL worker instructions still derive their canonical Result
contract from the enclosing function. Adapter calls return through the ordinary
typed frame boundary.
TYPED_AWAIT_CALL supports generic async functions. AWAIT_VALUE supports checked
named async references and captured async closures. Asynchronous State creation,
read and update use the paths described above. TCP, HTTP, filesystem (including
staging), console, process, SHA-256 and gzip natives use their explicit contract
bridges; other async natives remain unsupported.

The pure native CALL allowlist contains these 41 callback-free operations:
`map`, `set`, `map_put`, `map_get`, `map_has`, `set_add`, `set_has`,
`append`, `concat`, `len`, `slice`, `reverse`, `starts_with`,
`starts_with_at`, `is_digit`, `is_letter`, `is_whitespace`, `nat_from_str`,
`utf8_encode`, `byte_append`, `byte_get`, `byte_len`, `bytes_concat`,
`utf8_decode`, `quotient`, `nat`, `dec`, `duration_ticks`, `instant_add`,
`instant_difference`, `instant_before`, `http_bytes_slice`, `duration_nanoseconds`,
`path_native_bytes`, `path_display`, `path_absolute`, `path_directory`, `bytes`, `$unit`, `path_current` and `sha256_hash`.
Common verification checks exact
arity and effect. Neither typed call opcode can target a native operation. These operations
produce scalar/structural values or retain stored children; none creates nominal
identity or invokes a callback. Incorrect operand kinds and invalid inputs trap
in the existing implementations. Wrong nominal contents cannot pass a later typed
argument, record construction or return boundary. Collections carry no nominal
stamp of their own, and native calls do not infer or attach one.

Array.map and Array.reduce lower to ITER_INIT/ITER_NEXT loops, persistent append
for map, and checked CALL_VALUE instructions. They introduce no native callback
entry point or opcode. The receiver, reduce seed and callback are evaluated once
in source order before iteration, even for empty input. Checked callback evidence
supplies element, accumulator and result conversions; reduce preserves its seed
type across iterations. Generated locals avoid interference between live operations;
a nested receiver can reuse the outer site's names before the outer state exists.
Callbacks retain the existing typed argument/result, purity and environment checks.
Empty receivers require a resolved element type. Bare `[].map(...)` and
`[].reduce(...)` still leave an unresolved receiver in the checked-body pipeline
and reject in this profile; an annotated array or typed helper result is supported.

The standalone writer selects other owned methods by checked intrinsic identity and
uses canonical registry signatures. Concatenation uses its checked result type
to widen both arrays; other admitted generic methods take their parameters from
the receiver. Substituted slot contracts drive argument conversion, including nested nominal values passed to append/concat or map/set
operations. Operands execute in source order; terminal children suppress the call.
Tests pin the writer and verifier allowlists against the owned registry and the
six approved scalar helper contracts, plus empty Bytes, Unit and lexical Path
constructors. Scalar helper lowering requires complete,
accepted argument evidence from the native-call checker, converts inputs to those
contracts and preserves evaluation order and terminal exits. These helpers return
only Bytes, Unit, Duration, Str, Bool or Path. Six additional CALL targets have a
closed native-result adapter: `path_to_text`, `path_append`, `path_filename`,
`duration_from_seconds`, `path_from_text` and `path_from_native`. All other native nominal results remain excluded.
This enables core byte slicing, Duration arithmetic/ratio and Path inspection,
without admitting filesystem access or callback execution.
For these six helpers, verification locates a concrete canonical Result/Option
schema. It checks toolchain package identity, core module, declaration name,
generic arity, complete variant names/order and payload parameter slots, concrete
success type and the complete PathError/DurationError declaration. A matching name
alone is insufficient. At most one bounded type-table search per helper occurs
per verification. The derived result index is cached in CALL's unused in-memory
`target` field; it is never serialized, and there is no new opcode.

After that synchronous native helper returns, the runtime validates the cached
schema and its fresh raw result shape, then creates typed outer and error
variants through the ordinary checked constructors. Scalar payloads are retained;
raw wrappers are released. Already-stamped wrappers, unexpected variants and wrong
payload kinds reject. This adapter is not callable from source and cannot adopt
an arbitrary operand-stack record or variant. Handles and headers share the
artifact schema budget; allocation failure releases partial results. Repeated
verification recomputes cached indexes. V9 calls keep their existing raw results.
The writer interns the native result type even when the source discards it.

The explicit-core entry `compile_typed_source_with_core(source, core_source)`
checks the supplied toolchain source and retains transitively reached core bodies.
All project functions are roots. Core calls use `$core_` executable names, sorted
with the same naming rule as declarations, while schemas retain original module
and declaration identities. The source caller is responsible for supplying the
intended toolchain core; this is not a project-module import or file loader.
Unused core bodies are checked but not emitted, so unused callback methods do not
expand the executable profile. Reached unsupported operations still reject.
Core records/enums have the same declaration limits as project types. Dependency
discovery uses an iterative worklist with a global 4,000,000-node budget and a
4,096-function bound, including recursion. Its node budget is distinct from the
emitted-instruction budget. The shared binder table permits 2,048 entries; nominal
declarations remain limited to 256. Diagnostics identify the exceeded bound and
report the relevant counts. Code emission still has a 64-level body limit, except
that homogeneous left-associated Boolean chains are lowered iteratively using
the existing lazy branch layout. Mixed and right-nested expressions retain the
depth limit; evaluation order and short-circuit behaviour are unchanged.
The enum-only `compile_typed_source` entry preserves its existing contract and
requires no core input. Both entries support checked source callbacks; neither
loads general imports.
The opt-in writer rejects user function declarations with these native names,
because the current executable CALL namespace gives native names precedence.
The ordinary compiler's naming behaviour is unchanged.

Field and array-element extraction preserve retained typed children. Equality/rendering continue to
use the existing value representation and ignore the internal schema handle.
Nested checked records and extracted fields can outlive their Program. Decimal
guards retain the bounded arithmetic contract described above.
State updates, TCP callbacks and routed HTTP callbacks use the checked bridges
described above. Worker binding and
composite queue admission use the checked internal adapter described above.
Version 9 retains its original format
and execution semantics; a v9 artifact cannot contain opcodes 24 through 36.

The module-input entry `compile_checked_typed_modules(graph, modules, entry_module)`
accepts up to 256 complete source modules and their ordered resolved binding graph.
Duplicate module identities, mismatched graph bindings, unavailable bodies and
invalid graphs reject. All module signatures, bodies and effects are checked.
Every entry function is a root; only directly reached functions from other modules
are emitted. Their executable names use `$moduleN_` prefixes, while canonical core
names retain `$core_`. Schemas include all loaded record/enum declarations and
preserve standalone, toolchain or manifest package identity, including exact
package name and version. Unsupported nominal declarations still reject even
when unused; unsupported function operations reject when reached. The existing
loader owns path resolution, visibility and import edges. The pure writer adds
no filesystem or manifest-discovery policy. This entry enables supported module
imports without broadening the native, callback, async or guarded-type profile.

The scalar constructors `bytes` and `$unit` return empty Bytes and Unit.
`path_current` returns the lexical Path `.`. The Path text/native result adapters
share the canonical Result[Path,PathError] contract, but accept only their documented
EmptyPath and PathContainsNul error variants. Native byte paths need not be UTF-8;
conversion to text still reports PathNotUtf8. Constructors use the existing native
implementations and schema budget/rollback rules; they do not access the filesystem.

## Candidate v11 scoped controls

The public worker integration adds schema kind 9, `SCOPED`, with target 0 for
`Scope` (no arguments), target 1 for invariant `Task[R,E]` (two arguments),
target 2 for internal `ChannelControl[T]`, target 3 for `Sender[T]` and target 4
for `Receiver[T]` (one invariant argument each).
Only the canonical toolchain `workers.panack` identities receive these descriptors.
A value carries an owner identity, slot, generation and closed schema; ordinary
record construction cannot mint it. V10 rejects scoped descriptors.

Opcode 37, `SCOPED_CALL`, uses the typed-host operand layout: intrinsic name,
argument count, argument type-expression indices and result type-expression index.
V11 verification checks exact contracts for `scoped_run_async`, `scoped_spawn`,
`scoped_join_async`, `scoped_cancel`, `scoped_stop`, `scoped_channel`,
`scoped_send_async`, `scoped_receive_async`, `scoped_close` and `scoped_release`, including effects and binder
scope. Raw calls cannot invoke these controls. Runtime resolution checks the closed
contracts again before handing a retained request to the owner.

Completion returns a checked typed value to the suspended execution. Spawn and
cancel hand off between dispatches; they do not recursively execute another task.
Join can remain pending. A root scope is driven by the normal CLI execution loop;
embedded executions require their owner to service requests. Nested scope requests
are explicitly unsupported in this first slice.

`Channel[T]` is a canonical opaque nominal record containing native control,
sender and receiver capabilities. Only its sender/receiver projections are public;
construction, destructuring and control access remain private. The channel native
contract checks the complete record layout and generic field bindings. Release
requires its native control capability, not a numeric ID or an endpoint alone.
Send/receive retain one owner-held queue ticket per suspended task. Completion or
cancellation acknowledges that ticket and releases any committed receive lease.
Channel payload schemas permit ordinary snapshot data and same-scope Sender/Receiver
tokens; Scope, Task, Channel control, State, callables and host resources remain
excluded. Ordinary snapshots still reject every scoped capability.

The candidate writer emits v11 only when scoped descriptors occur. Existing
non-scoped artifacts remain v10 during integration. The published compiler seed
and browser consumer are not promoted by this change.
