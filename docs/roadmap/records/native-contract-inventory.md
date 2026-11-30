# Native-interface contracts: inventory and migration

<a id="rm-174"></a>

**RM#174: Native-interface contracts. Done for alpha.17: 127 fixed signatures, metadata for all 209 VM operations and specialised wrapper grants accepted.**
[GI#577: Reduce compiler coupling in native-interface declarations](https://github.com/sproates/panackelty/issues/577).
Inventory baseline: `a170faa7312b36d861fbc83c52f0c1b3ec8f42ed`, 29 November 2026.

The owner selected this engineering work after E1–E9 completed. This first slice
provides an inventory, compares mechanisms and proposes a bounded HTTP-streaming
migration. On 29 November the owner continued with the revised recommendation:
a trusted Panackelty declaration module consumed by the compiler and a C emitter.
The initial HTTP-streaming proof and subsequent accepted batches are recorded
below. The inventory and mechanism comparison retain their original baseline;
current progress is reported in the dated migration and acceptance sections.
GI#577 is complete. The completed engineering-assurance programme keeps its own
100/100 baseline; this work does not extend its denominator.

## Finding

HTTP streaming contracts are maintained independently in five compiler files
and the VM registry. There are nine entries: three legacy operations,
three typed ordinary operations and three typed async operations. Adding the
original three operations in [PR #576](https://github.com/sproates/panackelty/pull/576)
changed all five compiler files, the VM registry, runtime implementation and
lifecycle integration, a source wrapper, and the compiler seed and digest.

Use one checked-in declaration per operation. A trusted Panackelty module of
records is the recommended starting point for discussion. The compiler could
read the records directly and a build tool could emit C registry rows from them.
A restricted file generating both outputs remains an option if specialised
compiler lookups justify the extra parser. The proof would cover all nine
entries and retain the public wrappers and runtime resource checks.

## Declaration inventory

Paths below refer to the baseline, so subsequent line movement does not change
the evidence. The inventory covers declaration sites and registry families; only
HTTP streaming is expanded operation by operation. It is not an assertion that
all native operations fit one schema without further assessment.

| Maintained site | Repeated information and consumers | Proposed treatment |
| --- | --- | --- |
| [resolver.panack](../../../src/compiler/resolver.panack), `source_builtin`, `is_builtin`, `is_async_builtin` | Recognised names, source visibility and closed async classification | Derive lookups from the declarations. Retain source-only and bytecode-only naming distinctions. |
| [checker.panack](../../../src/compiler/checker.panack), builtin result, arity and argument branches | Argument/result type spellings and argument counts | Derive from one signature. Preserve existing query interfaces during migration. |
| [purity.panack](../../../src/compiler/purity.panack), `is_impure_builtin` | Effect classification | Derive explicit effect values, including ordinary, async and local-resource distinctions where applicable. |
| [module_bindings.panack](../../../src/compiler/module_bindings.panack) | Authorised stdlib module/function owners and module-level intrinsic visibility; built-in type identity | Derive operation permissions. Keep canonical module identity checks and existing type rules. |
| [module_bodies.panack](../../../src/compiler/module_bodies.panack) | Intrinsic recognition, argument/result `SignatureType` construction and resource restrictions | Feed the shared signatures to the existing checks. Leave structural inference and resource rules explicit. |
| [owned_intrinsics.panack](../../../src/compiler/owned_intrinsics.panack), `owned_intrinsic_declarations`, `owned_intrinsic_lowering` | Receiver, method, type parameters, inputs and result in records consumed by bindings and [module signatures](../../../src/compiler/module_signatures.panack). A separate mapping lowers each checked method identity. | This is an existing model for declarations in Panackelty. It has no HTTP stream entries. Preserve method identities during later assessments. For example, `Duration.ticks` lowers to `duration_ticks`, while four distinct receiver methods lower to `len`. |
| [builtins.c](../../../src/vm/builtins.c) and [builtins.h](../../../src/vm/builtins.h) | Names, arities, purity, execution dispatch and C callbacks | Generate registry rows. Preserve internal dispatch semantics and unknown-operation rejection. |
| Source wrappers | Public API signatures and error conversion | Keep readable source APIs. Check their calls against the native signatures and retain their public error conversions. |

The C registry has **209 entries** at this baseline, counted from its initializer
rows. They include host capabilities and language machinery, so 209 is neither
a count of public APIs nor a commitment to migrate every entry identically.

| Registry family | Representative operations | Boundary for later batches |
| --- | --- | --- |
| HTTP streams | `http_stream_open/read/close`, typed and async variants | First proof below. |
| Filesystem and staging | `fs_read`, `fs_read_beneath`, `stage_create`, async and legacy variants | Fixed signatures are candidates; retain confinement, atomicity and resource lifetimes. |
| Digest and compression | `sha256_hash`, `sha256_create`, `gzip_decoder_decode`, legacy variants | Distinguish pure hashing from resource operations and scheduler dispatch. |
| Console, environment, clock and process | `console_input`, `environment_lookup_async`, `instant_now`, `process_run` | Preserve ordinary/async differences, host bounds and platform errors. |
| HTTP server and TCP | `http_state_create`, `http_connection_invoke`, `$tcp_exchange`, `$tcp_serve_stream` | Generic state/callback contracts and lowering need a separate assessment. Do not force them into the first fixed-signature schema. |
| Path/time values and core operations | `path_from_text`, `duration_ticks`, `len`, `$method_get` | Pure conversions and generic collection operations have different requirements. |
| State, closures and nested execution | `state_create`, `$intrinsic_closure`, `run_bytecode` | Keep specialised checking, capture safety, execution ownership and bytecode-only symbols explicit. |

Additional consumers must be included in migration tests:

- [Panack bytecode decoder](../../../src/bytecode/decoder.panack) uses compiler
  recognition, arity and effect queries, with its own lowered-name and local-effect
  handling. Changing the compiler tables also changes this verifier's inputs.
- [Native verifier](../../../src/vm/verify.c) resolves the VM registry and checks
  call existence, arity and effect edges. It does **not** prove full source-level
  argument types. Runtime value-kind and resource checks remain necessary.
- VM async classification currently depends on the `async_service_only` callback;
  local-resource classification recognises particular callbacks. Generated rows
  must preserve these relationships or replace them explicitly with tested metadata.
- Nominal resources such as `HttpStream` also appear in compiler binding,
  signature and body rules, and VM value/capture handling. Adding an operation
  on an existing resource is different from introducing a new resource type.
- E8's [intrinsic_contracts.panack](../../../src/compiler/intrinsic_contracts.panack)
  provides shared checking helpers. It does not yet own these nine declarations;
  streaming uses `body_check_typed_intrinsic` in the body checker.

## HTTP-streaming proof case

The following are **native** signatures. Each operation is impure. The three
`_async` entries require await in async code; the others are ordinary calls.

| Native name | Arguments | Result | Authorised wrapper, relative to `src/stdlib/` |
| --- | --- | --- | --- |
| `http_stream_open` | `Str, Nat, Bool, Bytes, Nat, Nat` | `Result[Nat,Str]` | `http_stream.panack:open` |
| `http_stream_read` | `Nat` | `Result[Bytes,Str]` | `http_stream.panack:read` |
| `http_stream_close` | `Nat` | `Result[Unit,Str]` | `http_stream.panack:close` |
| `http_stream_open_typed` | `Str, Nat, Bool, Bytes, Nat, Duration` | `Result[HttpStream,Str]` | `network/http_stream.panack:open` |
| `http_stream_read_typed` | `HttpStream` | `Result[Bytes,Str]` | `network/http_stream.panack:read` |
| `http_stream_close_typed` | `HttpStream` | `Result[Unit,Str]` | `network/http_stream.panack:close` |
| `http_stream_open_async` | `Str, Nat, Bool, Bytes, Nat, Duration` | `Result[HttpStream,Str]` | `network/http_stream/async.panack:open` |
| `http_stream_read_async` | `HttpStream` | `Result[Bytes,Str]` | `network/http_stream/async.panack:read` |
| `http_stream_close_async` | `HttpStream` | `Result[Unit,Str]` | `network/http_stream/async.panack:close` |

Typed wrappers convert the native `Str` error into `HttpStreamError` with operation
context. Legacy timeout arguments are milliseconds; `Duration` is represented in
nanoseconds. These differences must survive generation. Arity is derived from
the argument list, never entered a second time.

Ownership has two meanings here: which source module/function may invoke a
primitive, and which execution owns a runtime handle. Both need recording.
[http_transport.c](../../../src/vm/http_transport.c) validates typed handles
against their owner and slot, separates typed and numeric legacy slots, prevents
overlapping reads, and closes a stream when a pending read is cancelled. Closing
invalidates aliases. Owners survive while referenced handles/pending reads need
them; teardown closes their transports. This is runtime enforcement, not a
compile-time linear ownership guarantee.

[execute.c](../../../src/vm/execute.c) implements async start/poll/finish/cancel.
[host.c](../../../src/vm/host.c), [tasks.c](../../../src/vm/tasks.c),
[builtins_vm.c](../../../src/vm/builtins_vm.c) and
[tcp_server.c](../../../src/vm/tcp_server.c) participate in teardown or child-VM
isolation. [value.c](../../../src/vm/value.c) releases typed-handle owners.
These are implementation responsibilities, not redundant signature tables.

In an embedded execution, the VM checks network permission before dispatching
any of the three async stream operations. It traps if the embedder has not
enabled networking. With permission, open and close return directly and a
pending read can yield to the scheduler. This permission belongs to the
execution and applies independently of transport support.

Native transport uses libcurl with asynchronous DNS. On WASI the operations
remain registered. A valid open that reaches the transport returns an `Error`
reporting that HTTP transport is unavailable on the host. Read and close still
validate their handles. The platform field should describe these outcomes.

## Mechanism comparison

| Option | Benefit | Cost and risk | Assessment |
| --- | --- | --- | --- |
| Source-visible native declarations | Contracts appear beside source APIs; could eventually reuse language types directly. | Requires a trusted declaration form, parsing/binding rules, extraction for C registration and bootstrap support. Ordinary packages must not be able to declare a pure alias for an impure primitive. Wrappers alone cannot replace VM metadata. | Viable future design, but larger than the first proof. Current wrappers already provide public discoverability. |
| Trusted ordinary Panackelty declaration module | The compiler and a C emitter import the same leaf module of records. The existing language supplies records, enums and type checking. Only C needs generating. | The compiler embeds the records, which affects seed size. Reconstructing or scanning a table on every query could slow checking. The module is executable toolchain source and requires review as such. | Preferred for discussion because the compiler already consumes declarations this way for owned methods. Measure lookup and bootstrap cost in the HTTP proof. |
| Restricted contract file generating Panackelty and C | One maintained signature can produce specialised compiler lookups and C registry rows. A closed grammar restricts the input to data. | A parser, schema and two generated outputs need maintenance and freshness checks. The compiler still embeds its declarations and requires a seed refresh when they change. | Consider this if the owner wants a data-only input or direct record lookups prove too costly. |
| Compiler loads contract data at runtime | Could avoid recompiling the compiler for compatible data changes. | Adds installed-data discovery, integrity, compiler/VM compatibility, cache invalidation and source/bytecode agreement requirements. | Defer unless measured rebuild costs justify this additional boundary. |

Both leading options embed contracts at build time and preserve the existing
public syntax. The trusted Panackelty module is selected for the HTTP proof.
The comparison above preserves the rationale and fallback if measurements expose
a material lookup or bootstrap cost.

Each declaration needs a unique native name, ordered argument types, result
type, effect, canonical stdlib owner path and function, runtime callback and
dispatch identifiers, resource lifecycle category and platform behaviour. Limit
the proof's type vocabulary to the known types above and `Result`. The lifecycle
category identifies operations such as create, read and close. Source permission
identifies which wrapper may invoke each one. Map dispatch identifiers to
reviewed implementation hooks.

On a clean checkout, build the native VM from the checked-in C registry
include. Use that VM and the checked-in seed to compile and run the emitter.
For a separate contract file the emitter would also produce the Panackelty
lookup module. Regenerate to temporary files in deterministic order and compare
each output byte for byte with its checked-in copy. Freshness checks must fail
on a difference. The initial VM build must work before the emitter is available.
When changing a declaration, validate all inputs before replacing the outputs,
then rebuild the VM and candidate compiler from the updated inputs and verify
the seed fixed point. Reject duplicate names, unknown types, invalid effects,
missing owners and unsupported dispatch combinations before publishing outputs.

Wire the chosen declaration or lookup module into the compiler's actual import closure,
namespace-seed fixture and coverage inventory. Wire the C include into native
header dependencies and the explicit browser source bundle. Include generator
sources and input in regeneration/freshness dependencies. Installed compilers
consume embedded tables; they do not read a mutable external contract file.
Only the maintained declaration source is edited to change these contracts, while
normal public wrappers and native implementations remain authored code.

## Rebuild requirements and extension procedure

This matrix distinguishes necessary artifact changes from conservative validation
and cache invalidation. It is based on [Makefile](../../../Makefile),
[seed regeneration](../../../bootstrap/regenerate-seed.sh) and the earlier
[compiler/stdlib boundary assessment](../../design/COMPILER_STDLIB_BOUNDARY_ASSESSMENT.md).
No timings or changed build behaviour are measured by this documentation slice.

| Change | Current requirement | With shared declarations |
| --- | --- | --- |
| Library/package policy using existing operations, outside compiler closure | Recompile affected program/package artifacts; no inherent compiler, VM or seed change. | Same. |
| Source in the compiler's loaded closure, including implicit core | Rebuild affected compiler artifact; assess resulting seed/conformance changes. | Same. |
| C implementation fix with unchanged native contract | Rebuild VM; validate source/bytecode and bootstrap as applicable. VM identity can invalidate compiler caches, but no inherent seed-byte change. | Same. |
| Comparable operation on existing types/effects | Edit five compiler declaration sites, VM registry, implementation, wrapper/tests; rebuild compiler and VM and refresh seed/digest. | Edit one contract entry plus implementation, wrapper/tests; regenerate outputs, rebuild compiler and VM, refresh seed/digest. No hand edits to independent compiler tables. |
| New resource kind, type rule, effect or scheduler mechanism | Additional compiler/value/lifecycle/verification work and applicable bootstrap changes. | Still additional work; outside the promise of table generation. |

**Before:** define wrapper and native signature; update resolver, checker,
purity, bindings and body checking; register the C callback and dispatch; implement
runtime checks/lifecycle; build candidate; run focused parity cases; regenerate
seed; run applicable full validation and packaging/platform checks.

**Proposed after:** add one contract entry and its implementation and wrapper;
regenerate and inspect derived declarations; run schema/freshness and independent
contract cases; build candidate and compare diagnostics/artifacts; refresh seed;
run full validation and affected platform/package checks. A new dispatch strategy
still needs explicit execution code. Fewer authored declaration sites is the
acceptance measure, not fewer generated files or a promised speed improvement.

## Migration and acceptance

This document is the bounded inventory/design deliverable. The following stages
are proposed sequencing, not an agreed weighted implementation programme.

1. Agree the mechanism. Implement the chosen declaration source and emitter,
   then migrate all nine HTTP stream entries through the existing compiler
   query interfaces and C registry.
   Remove their superseded branches in the same implementation PR. Reject a
   migrated name appearing in both shared and legacy declaration sources.
2. Prove equivalence and the extension procedure. Preserve existing emitted names
   and bytecode v9. In an isolated compiler and VM build, add a comparable
   operation, its authorised test wrapper and a test implementation with an
   independently specified result. Compile a program using the wrapper. Run it
   from source, check its saved bytecode with both verifiers, then run the saved
   artifact and assert the same result. Record the hand-edited files, generated
   files and build steps alongside the PR #576 baseline. The operation stays in
   the fixture toolchain.
3. Review remaining registry families individually. Start with compatible fixed
   host signatures, leaving generic/callback/lowered operations explicit until
   their contracts fit. Remove each migrated duplicate rather than retaining a
   permanent second authority. Estimate batches after the HTTP proof.

Required proof evidence:

- Independent expected signatures/effects for the nine operations, rather than
  tests generated solely from the same input. Mutation cases must reject stale
  output, duplicate names, bad types, missing owners and incorrect async dispatch.
  Swap the valid dispatch identifiers for async read and close, which have the
  same arity. The independent behaviour test must catch the swap by reading a
  known chunk and checking that close invalidates the handle.
- Existing public source and saved-bytecode cases in
  [http_stream_async.sh](../../../tests/http_stream_async.sh),
  [http_stream_errors.sh](../../../tests/http_stream_errors.sh) and
  [http_client_package.sh](../../../tests/http_client_package.sh), including TLS.
  Retain errors, EOF, bounds, close behaviour and scheduler progress.
- Rejected wrong arity/type, numeric handle used as typed handle, pure calls,
  ordinary await, async misuse, unauthorised source ownership and forged module
  identity. Compare diagnostics/check explanations against the baseline.
- Independently constructed bytecode with unknown names, wrong arity and invalid
  effect edges, checked by both verifiers. Wrong runtime value kinds and foreign,
  closed or forged handles still need runtime tests; verification does not supply
  source typing. Preserve cancellation, teardown and allocation-failure tests in
  [VM HTTP tests](../../../tests/unit/vm/http.c) and
  [native fault tests](../../../tests/unit/vm/native_faults.c).
- Run each async operation in an embedded VM with networking disabled and
  assert the HTTP transport permission trap. With networking enabled, exercise
  open, a pending read and close against the native fixture. Build the browser
  runtime from the matching bundle and execute a valid open on WASI. The typed
  public wrapper must return the `Unavailable` error category.
- Compare unchanged-program artifacts, verify candidate and seed fixed points,
  run canonical `make check` and validate native Linux and macOS.

Estimate: one documentation PR now; roughly two to three implementation PRs for
HTTP generation, integration and acceptance, depending on whether they can stay
reviewable together. Broader migration remains unestimated. Bootstrap dependency
wiring and preserving the two verifier paths are the main uncertainties.

[GI#313](https://github.com/sproates/panackelty/issues/313) retains public API
ownership/discoverability and networking extraction. This design supplies its
shared native declaration mechanism; it does not move protocol parsing into C or
start another stdlib reorganisation. [GI#106](https://github.com/sproates/panackelty/issues/106)
retains build-efficiency acceptance. Measure fresh and reused compiler generation,
VM build, artifact size and validation cost during the proof; do not invent new
performance thresholds here.

## Design-slice delivery limits (PR #753)

Self-review checked the inventory against the named source sites and PR #576's
file list. This is informational documentation, with documentation/link checks;
no product tests are claimed as rerun. Implementation acceptance above remains
pending. There is no runtime, build-time or artifact-size effect from this change,
and no website impact because no public capability or release claim changes.
Existing broader performance concerns remain under their current records.

## HTTP proof delivery, 29 November 2026

The selected mechanism is implemented for the nine streaming entries in
`src/compiler/native_contracts.panack`. Existing compiler query interfaces now
consume it, and `src/compiler/native_registry.panack` derives the C registry rows.
The old nine-entry branches and handwritten C rows are removed. The declaration
module grants access only through the existing canonical toolchain-owner checks.
The first family is explicitly impure, ordinary or async, with fixed inputs and
a Result payload/error. Other families retain their existing checks.

For a comparable addition, edit one declaration, its stdlib wrapper and native
implementation. Run `make native-registry-write`, rebuild the VM/compiler, refresh
the seed and run applicable checks. The include is generated, not independently
maintained. A new type or dispatch mechanism still needs its own implementation.
The isolated extension test follows that procedure with `http_stream_probe` and
asserts `proof` from both source and saved bytecode. Both verifiers check the
artifact. No test operation enters the product registry.

The proof has 20 independent signature/emitter assertions. Stale output and
a swapped async read/close dispatch are rejected. Eight baseline/candidate
check/explain cases and two HTTP bytecode artifacts are byte-identical. Native
permission tests distinguish denied execution, allowed open/close and pending
read. Full local and platform evidence follows below. The implementation PR records
Linux integration acceptance. Registry freshness and the isolated extension/mutation
proof also run in the nightly compiler lane, because the next merge policy gate
defers execution to nightly validation. GI#577 remains open for broader applicable
registration batches.

A fresh compiler build measured 13.94 seconds before and 13.92 seconds after on
this macOS arm64 host; a populated-cache candidate build took 0.17 seconds.
These are single observations, not a speedup claim. The compiler seed shrinks
from 1,516,405 to 1,514,100 bytes. Generated C rows are identical to their previous
initializers, so this change does not alter runtime dispatch or transport work.
The added isolated extension/mutation test contributes validation work, which is
included in the full-check measurement rather than hidden as a separate cost.
No website change is needed because public APIs and release claims are unchanged.

The local source-coverage collection passed its integrity gate with **107 files,
79 assertion sessions and 122 executions**. The previous 105-file scope and all
prior sessions are retained. Five existing files add imports; the two new
modules exclude one record, three imports and three namespace qualifiers, with
no excluded executable failure paths. This is a dirty candidate report, not a
published coverage update. The reviewed exclusion hash is
`6f589e2c0d457d7c6aed815e6e002ec52d6eeb47a476b2bbd84c9133819cf2df`.

A matching WASI build executed the ordinary public streaming wrapper and returned
`HttpStreamErrorKind.Unavailable` for a valid open. Native tests separately cover
allowed and denied embedded async operations. A source application imitating
`network/http_stream.panack:read` was rejected as a removed global primitive;
matching the source path/function alone does not grant toolchain identity.

Final local `make check` passed in **827 seconds**, including unit, functional,
bootstrap, installed/package and quick-start checks. Coverage collection overlapped
the earlier phases, so this is not a controlled validation-speed comparison.
Documentation/link and whitespace checks pass. Self-review covered the source
queries, generated-row parity, build dependencies, canonical ownership, seed and
new failure cases. No source-language, public API or bytecode-format change needs
a specification or user quick-start revision.

## Directory-staging migration, 29 November 2026

The next bounded batch moves 21 existing declarations: seven typed ordinary,
seven typed async and seven legacy numeric-handle operations. Create, path,
directory, write, symlink, publish and discard/close now use the shared compiler
contracts and generated C registry. This brings the maintained inventory to 30.
The result error is the existing nominal HostError; the existing Path and
DirectoryStage types are admitted by the emitter. No new resource type is added.

The emitter restricts staging to the filesystem platform family and dispatch.
Typed and legacy ordinary callbacks remain distinct. Directory staging still
enforces confinement, atomic publication, alias invalidation, execution ownership
and cleanup in runtime code. Platform errors and public APIs do not change.
All 209 registry rows retain identical fields; moving staging rows into the
generated include changes only their position in the name-based lookup table.

Independent contract assertions are taken from the preceding compiler/VM
interfaces, including wrapper permissions and ordinary/async classification.
Cross-family dispatch and legacy/typed callback substitutions must be rejected.
Existing staging ordinary/async source and saved-bytecode fixtures, native
publication/confinement tests and cancellation/cleanup tests provide behaviour
evidence. Full local validation passed in 826 seconds. The implementation PR records
exact-commit cross-platform acceptance.

This is an intermediate GI#577 slice. No website change is required because
public interfaces and published release claims are unchanged.

The regeneration target now forces a dependent VM rebuild after emission.
Validation exposed an old executable when object emission and linking shared a
timestamp tick; the native verifier correctly rejected the missing operations.
The extension proof now builds the initial VM from the old include and uses
`make native-registry-write` before executing the new operation, covering the
complete incremental path.

A fresh candidate compiler build took 13.62 seconds, compared with the earlier
HTTP observations of 13.94/13.92 seconds. These are single observations, not a
speedup claim. The seed shrinks by 12,607 bytes. All 209 registration rows retain
identical field values; runtime implementations are unchanged. Ordinary and
async staging artifacts match the baseline and pass both verifiers and lifecycle
execution. Wrong-type, wrong-arity, purity, await misuse and unauthorised-source
cases retain identical rejection diagnostics.

Source coverage retains 107 measured files, 79 assertion sessions and 122
executions. Review against the accepted HTTP report found only exclusion line
movement in module_bodies.panack and native_registry.panack; exclusion identities
and reasons are unchanged. The completed candidate report passes the integrity
gate with reviewed hash
`32c6e66a71d7a90217e86fdb0bf8817f18183e65083df4665d81be88b68dd83d`.
Coverage policy regression tests pass. This is local candidate evidence, not a
published coverage report.

Final local `make check` passed in **826 seconds**, including unit, functional,
bootstrap, installed/package and quick-start checks. Coverage collection ran
concurrently, so this is not a controlled speed comparison. Documentation and
whitespace checks pass. The specification and public quick-start were reviewed;
no language, bytecode, public API or installation syntax changes need revisions.

### Timestamp-independent registry rebuilding

Hosted macOS compiler acceptance exposed a second timestamp edge in the initial
rebuild correction: forcing the include dependency could rebuild the object
without relinking an executable whose timestamp compared equal. Regeneration
now invalidates only the registry object and development VM, then rebuilds them.
The isolated extension proof future-dates both stale outputs before regeneration;
executing the added operation therefore proves correctness independently of
clock granularity or skew. No compiler or runtime implementation changes are
needed. The follow-up PR records local and exact-commit hosted acceptance.

The preceding include-forcing implementation fails the controlled timestamp
regression with an unknown call; explicit invalidation passes. Final follow-up
`make check` passed in **791 seconds**, including all unit, functional, bootstrap
and installation/package checks. Product sources, compiler seed and coverage
scope are unchanged from the staging delivery, so their parity and coverage
evidence remains applicable. The implementation PR records final hosted results.

## Digest and gzip resource migration, 29 November 2026

This batch shares 21 existing resource-operation contracts: four typed ordinary,
four typed async and four legacy digest operations, plus three typed ordinary,
three typed async and three legacy gzip operations. The maintained inventory
reaches 51. Pure one-shot sha256_hash returns Bytes directly and remains for
the later pure-operation assessment; this batch does not expand the schema to
pure or non-Result operations.

The emitter admits the existing Sha256Context, GzipDecoder and GzipChunk types,
requires CPU-resource async dispatch and preserves separate digest/gzip and
typed/legacy callbacks. Runtime update/output limits, corruption and truncation
errors, handle ownership, finish/close invalidation, cancellation and cleanup
remain unchanged. All 209 VM registration rows retain identical field values.

Sixty-seven contract assertions retain the preceding handwritten interfaces and
reject cross-family scheduling, callback substitution and pure hashing expressed
as an impure resource. Four ordinary/async CPU-resource and resource-error
artifacts are byte-identical to baseline, pass both verifiers and execute their
assertions. Five invalid-use cases retain identical diagnostics.

A fresh compiler build took 13.50 seconds, compared with the previous staging
observation of 13.62 seconds. These single observations do not establish a
speedup. Seed size decreases by 11,385 bytes. Fixed points and the unchanged
stdlib artifact pass. Full local validation passed in 826 seconds; the
implementation PR records exact-commit cross-platform acceptance.

Generate replacement rows with the previous registered VM before removing
handwritten registrations used by the compiler itself. The final state must
contain no duplicate maintained rows. This is a bootstrap editing sequence, not
a new runtime dependency or a reason to retain parallel registration tables.

This remains an intermediate GI#577 slice for alpha.17. Public APIs, language
semantics and bytecode v9 are unchanged. No website update is needed.

Source coverage retains all 107 measured files, 79 assertion sessions and 122
executions. Review found only exclusion line movement in module_bodies.panack
and native_registry.panack; identities and reasons are unchanged. The completed
candidate report passes the integrity gate with reviewed hash
`b870fd62546ba3470230b443f875cf4640b4c3e08e32537665891693129df8a6`.
This is local candidate evidence, not a published coverage update.

Final local `make check` passed in **826 seconds**, including unit, functional,
bootstrap, installation/package and quick-start checks. Coverage ran concurrently,
so the timing is not a controlled speed comparison. Coverage policy regression,
documentation and whitespace checks pass. The specification and public quick-start
were reviewed; their language, API and installation claims remain unchanged.

## Bounded filesystem migration, 29 November 2026

Six existing contracts now share declarations: ordinary and async chunk reads,
atomic writes and confined symlink reads. This takes the maintained table to 57.
The schema keeps the existing Path, Bytes, Nat, Unit and HostError types.
Canonical wrapper ownership, filesystem callbacks and async dispatch are unchanged.
All 209 VM registration rows retain identical fields.

The remaining filesystem families need a separate assessment: some admit multiple
authorised wrappers or return compound values. This slice does not expand the
schema to accommodate them. Runtime confinement, bounds, atomic publication,
errors and cancellation remain in their existing implementations.

The contract suite passes 75 assertions, including wrong-callback and
wrong-scheduler rejection. Six ordinary/async general, confined and error-fixture
artifacts are byte-identical to baseline, pass both verifiers and execute their
assertions. Five invalid-use cases retain identical diagnostics. Unchanged-program
native artifact oracles pass. Full local validation passed in 834 seconds; the
implementation PR records exact-commit integration acceptance.

This is an intermediate GI#577 slice. Public APIs, language semantics and bytecode
v9 are unchanged. No website update is needed because published API and release
claims are unaffected.

Coverage integrity retains 107 measured files, 79 assertion sessions and 122
executions. Only exclusion line numbers move in module_bodies.panack and
native_registry.panack; every identity and reason is unchanged. The reviewed
policy hash is
`6feb48837093980ee825271eb4969c5f7efca3c36293e534b9b2a7900c0e03b7`.
This is local candidate evidence, not a published coverage update.

The refreshed seed is 3,309 bytes smaller, at 1,486,799 bytes. Unchanged application
artifacts and runtime implementations support no runtime performance impact; no
speedup is claimed. Compiler validation timing is recorded with the final run.

Final local `make check` passed in **834 seconds**, including unit, functional,
bootstrap, installation/package and quick-start checks. Coverage ran concurrently,
so this is not a controlled speed comparison. Policy regression and documentation
checks pass. The specification and public quick-start remain accurate because
this migration changes declaration ownership, not language or public API behaviour.

## Confined filesystem migration, 30 November 2026

Six ordinary/async root-identity, confined-read and directory-overlap contracts
now share declarations, taking the maintained inventory to 63. The existing
FilesystemRootIdentity and FilesystemRootRead nominal types fit the schema
without adding a generic type parser or changing their canonical declarations.
All six operations have one authorised wrapper each.

Root identity and confined reads retain distinct async dispatch handlers;
directory-overlap checks retain general filesystem dispatch. Ordinary calls
retain host_capability_call. All 209 runtime registry rows preserve their field
values. Runtime confinement, identity checks, limits, errors and cancellation
implementations are unchanged.

The contract suite passes 84 assertions, including rejection of root/read/general
filesystem dispatch substitution and the wrong ordinary callback. Six existing
general, confined and error-fixture artifacts remain byte-identical to baseline,
pass both verifiers and execute their assertions. Six invalid-use cases retain
their diagnostics, including rejection of an application-defined lookalike
FilesystemRootIdentity record. Native artifact oracles pass.

Remaining general filesystem operations need separate treatment of multiple
authorised wrappers (including testing_files) and the array result of directory
listing. These are different concerns from the nominal records migrated here.
Pure operations and other host/network/specialised families remain; GI#577 stays
open for alpha.17. Full local validation passed in 827 seconds; the implementation
PR records exact-commit integration acceptance.

No website change is needed: public API, installation, language and bytecode-v9
claims remain accurate. The specification and quick-start were reviewed.

A fresh compiler build took 13.69 seconds. The seed shrinks by 3,500 bytes to
1,483,299 bytes; fixed points pass and the stdlib artifact is unchanged. These
observations do not establish a compiler speedup. Runtime implementations and
application artifacts are unchanged, so no runtime performance impact is expected.

Coverage integrity retains 107 measured files, 79 assertion sessions and 122
executions. Only exclusion line numbers move in module_bodies.panack and
native_registry.panack; identities and reasons are unchanged. The reviewed hash
is `1465c792a004ec36a791b91196dd0c5a17fe26ec1ab541e4d61d2e1d14382112`.
The completed candidate passed the unchanged integrity gate against the reviewed
policy; source and toolchain hashes still match. This is local candidate evidence,
not a published coverage update. Policy regression tests pass.

Final local `make check` passed in **827 seconds**, including unit, functional,
bootstrap, installation/package and quick-start checks. Coverage ran concurrently,
so the timing is not a controlled performance comparison. Self-review covered
canonical nominal types, wrapper grants, dedicated dispatch, removed duplicate
declarations and obsolete checker helpers. Documentation and whitespace checks pass.

## General filesystem and host migration, 30 November 2026

This batch adds 37 operations: 18 general filesystem, four console, four process,
four clock/sleep, three environment and four async host operations. The shared
inventory reaches 100. Generic networking, State, closures and pure operations
retain their separate checking and remain outside this batch. GI#577 stays open.

The schema now distinguishes direct values from fallible results and supports
the closed array/optional shapes used by these operations. Explicit owner pairs
preserve every wrapper grant, including testing_files helpers, its owned
remove_empty method and console output helpers. No cross-product permission is
granted. Source module identity checks remain mandatory.

All 209 VM registration rows retain their baseline field values. Public APIs,
runtime implementations, scheduling, resource bounds and platform errors are
unchanged. Contract tests cover 206 assertions, including invalid owner lists,
malformed composite types and wrong dispatch/callback substitutions. Console,
process and filesystem source/bytecode checks and extension mutations pass.
Compiler and stdlib fixed points pass. Full local validation passed in 790
seconds; hosted integration acceptance passed; see the evidence below.

No website change is needed because public API, language, installation and
bytecode-v9 claims remain accurate. The specification and quick-start were
reviewed. Unchanged runtime implementations and application bytecode support no
expected runtime performance impact; no compiler speedup is claimed.

The first full run stopped at an existing TCP test which assumed a connected
peer was ready after one nonblocking poll. The isolated test passed; the test now
uses its existing bounded drain helper before asserting the same server error.
Runtime code and the rejection assertion are unchanged. The final full validation passed
after this test-only correction.

Coverage integrity passes for all 107 measured files, 79 assertion sessions and
122 executions. The only added exclusions are the non-executable NativeOwner
record and NativeResult enum declarations. Existing semantic exclusion sites and
reasons are retained; imports, line numbers and declaration IDs move with the
refactor. The reviewed hash is `c8853603681f679c458e2737e214cd7eafe727f7857f06f7f12f076a7216aecb`. Source and toolchain hashes match
the completed candidate. This is local evidence, not a coverage publication.

The corrected TCP callback test passed ten focused runs. The final `make check`
passed in **790 seconds**, including unit, functional, bootstrap, packaging,
installation and quick-start checks. Coverage-policy regression tests pass
(79 tests). Hosted integration acceptance passed; see the evidence below.

[PR #761](https://github.com/sproates/panackelty/pull/761) merged as `3f46b830ef7bc943750041508fd79f9b8669d8b0`.
[Hosted acceptance](https://github.com/sproates/panackelty/actions/runs/46329457907) passed all
17 validation jobs and the aggregate check. Check and bounded bytecode fuzzing
also passed for that commit. No acceptance remains for this batch; GI#577 stays
open for the remaining families.

## Pure values and legacy host migration, 30 November 2026

This batch adds 27 fixed-signature operations, bringing the inventory to 127:
20 pure operations and seven impure legacy host operations. It covers one-shot
hashing, UTF-8 decoding, byte slicing, native path values, duration factories,
compiler string-path helpers, arguments, exit and compiler file I/O.

Explicit purity feeds the compiler effect query and generated VM flags. Direct
Void and Option[Path] results preserve existing signatures. Canonical PathError
and DurationError identities and exact wrapper/owned-method grants are retained.
All 209 VM registry rows preserve their fields. Obsolete path-checking helpers
and duplicated declarations are removed; nested execution remains separate.

The contract suite passes 342 assertions, including pure/impure substitutions,
async misuse, callback substitutions and rejection of Void arguments. The
extension proof now adds both ordinary and pure operations without changing
compiler query tables, exercising source, both verifiers and saved bytecode.
Full local validation passed in 874 seconds. The unchanged policy checker accepts
coverage across 107 files, 79 assertion sessions and 122 executions, with no new
exclusions. All 79 integrity regressions and documentation checks pass. Hosted
integration acceptance passed; details follow below.

Compiler-owned generic methods, State, closure and specialised networking
contracts remain for assessment. This is an intermediate GI#577 batch. The
209-entry registry is not a commitment to force every operation through one
schema. Public API, language and bytecode-v9 behaviour are unchanged; no website
update is needed. Unchanged runtime implementations and application artifacts
support no expected runtime performance impact; no compiler speedup is claimed.

The native eprint operation remains with specialised non-Void value checking.
Its public wrapper accepts Str, but its native ABI accepts any non-Void value.
Two explanation-evidence regressions exposed that distinction during coverage
collection. The fixed-signature migration excludes it and retains its existing
checking and permissions; no regression assertion was weakened.

[PR #763](https://github.com/sproates/panackelty/pull/763) merged as
`1ff8bb27a17076c18d810f97c8fa6c46b4121198`.
[Integration acceptance](https://github.com/sproates/panackelty/actions/runs/46337196251)
passed all 17 Linux/macOS jobs and the aggregate check.
[Check](https://github.com/sproates/panackelty/actions/runs/46337193738) and
[bounded bytecode fuzzing](https://github.com/sproates/panackelty/actions/runs/46337193737)
also passed for that revision. No acceptance remains for this batch; GI#577 stays
open for compiler-owned, generic, State, closure and specialised networking work.

## Specialised registry metadata, 30 November 2026

The remaining 82 VM entries use a separate metadata record for compiler/runtime
names, arity, purity, async classification, source visibility, callback and
dispatch. Together with the 127 fixed contracts, all 209 registry rows are
generated. This does not claim 209 fixed signatures: specialised type, owner,
callback, generic inference and resource rules remain in their existing checkers.
The three virtual call/map/reduce instructions have no VM registry rows.

Baseline queries cover every registry name, lowered aliases and unknown names.
All query results and all 209 registry rows retain their prior values and order.
Preserving order avoids moving State/HTTP later in the VM linear lookup. The
661 contract assertions cover query parity, exact generated metadata, duplicate
and malformed names, invalid aliases, visibility, callbacks, effects and dispatch.
All 2,314 module-binding assertions and native artifact oracles pass. Full local
validation passed in 884 seconds. Coverage retains 107 files, 79 assertion
sessions and 122 executions; only one non-executable record declaration is newly
excluded. All 79 integrity regressions and documentation checks pass. Hosted
integration acceptance passed; details follow below.

Public language and bytecode-v9 behaviour remain unchanged. No website update is
needed. Runtime implementations are unchanged; compiler lookup cost is assessed
with baseline/candidate self-compilation before final validation. Remaining work
is assessment of specialised type/ownership duplication and the boundary between
shared declarations and semantic compiler rules. GI#577 stays open.

Self-compilation of the same source produced identical compiler artifacts. After
partitioning metadata lookup by namespace, candidate runs took 14.07 and 14.25
seconds against baseline runs of 13.73 and 13.70 seconds. This small sample shows
about 0.45 seconds of lookup cost, not a speed improvement. Runtime callbacks,
registry fields and application behaviour remain unchanged.

[PR #765](https://github.com/sproates/panackelty/pull/765) merged as
`f2279875996b9299c4dd6506515a6fc9816e60db`.
[Integration acceptance](https://github.com/sproates/panackelty/actions/runs/46472271430)
passed all 17 Linux/macOS jobs and the aggregate check.
[Check](https://github.com/sproates/panackelty/actions/runs/46472266588) and
[bounded bytecode fuzzing](https://github.com/sproates/panackelty/actions/runs/46472266242)
also passed for that revision. No acceptance remains for this batch. GI#577 stays
open for assessment of specialised type/ownership duplication and semantic
compiler rules.

## Final ownership and semantic-boundary assessment, 30 November 2026

The final cleanup moves all 39 specialised wrapper grants into
`NativeSpecialisation.owners`: six State, 24 HTTP runtime, seven transport/test
and two host operations. The other 43 specialised records deliberately grant no
wrapper permission. Both compiler ownership queries now derive from exact
module/function pairs. The toolchain-package identity check remains mandatory;
a matching path in an application or package cannot acquire native privileges.
The validator rejects malformed and duplicate owner pairs and source-owner grants
on runtime-only operations. Eight specialised argument-count tables now consume
the existing arity metadata, preserving their previous fallback and diagnostics.

### Retained semantic rules

| Family | Retained compiler responsibility | Why it remains |
| --- | --- | --- |
| State | Infer the payload type; require a pure update callback; reject unsafe payload/capture shapes. | The signature depends on the caller's type argument and callback. These are semantic checks, not another native registration. |
| HTTP and TCP | Check canonical nominal types, context-dependent handler shapes, callback effects and server limits. | Runtime records carry generic context types and callable relationships that a fixed list of type names cannot express. |
| Closures and virtual call/map/reduce | Check callable arguments/results, inference and capture safety; lower compiler-only instructions. | Three virtual instructions have no VM registry row, and their arity/types depend on the callable. |
| Collections and guarded scalar values | Resolve owned methods, infer element/key/value types and preserve guarded/canonical identities. | Owned-method declarations already have their own maintained source in `owned_intrinsics.panack`; inference and lowering implement those language operations. |
| Legacy output and nested execution | Preserve non-Void output acceptance and nested-program argument/result checks. | Broadening these to fixed strings or weakening nested execution would change language behaviour. |
| Runtime resources | Enforce ownership, lifetime, cancellation, cleanup, bounds and platform availability. | These are runtime implementations and checks on untrusted bytecode, which shared declarations cannot replace. |

The closure boundary for GI#577 is the duplicated native contract, not removal of
all operation-specific compiler code. Comparable fixed host additions now change
one maintained contract and their runtime implementation; generated registration,
compiler recognition, types, effects and wrapper grants follow from it. Existing
extension and mutation tests prove that path. A new type, callback form, resource
or dispatch mechanism still needs its semantic implementation and applicable seed
refresh. Ordinary library policy stays in Panackelty.

No further registration or wrapper-permission migration is identified by this
assessment. Full local validation passed in 930 seconds and hosted integration
acceptance passed. GI#577 is complete. Language, public API and bytecode-v9 behaviour are unchanged;
there is no website impact. Performance evidence and final acceptance results
are recorded below.

Focused validation preserves all 209 registry fields and their order. Six State,
TCP-limit and async-library artifacts match the baseline and pass both verifiers;
eleven invalid State uses retain identical diagnostics. All 3,991 module-binding
assertions pass, including the full 39-by-39 wrapper-pair matrix and rejection of
untrusted packages, unknown names and runtime aliases. The ordinary/pure native
extension proof passes, and stale-registry/swapped-dispatch mutations reject.

The refreshed seed is 1,477,994 bytes, 1,970 bytes smaller than the accepted
metadata baseline. Its SHA-256 is
`9f449361bc12748bf508ed00014030eb543471a82741c958ce0615b8a2f1cf8d`.
Three-stage fixed points pass and the stdlib artifact remains
`dae3879804075aa6675ccbd510eb0499324888b86e1fb63abf525930ae28b409`.
Baseline self-compilation took 15.41/15.36 seconds; candidate runs took 15.30/15.14
seconds, producing identical artifacts. This small sample shows no regression;
it does not establish a general speed improvement. Runtime implementations and
the generated registry are unchanged.

Coverage integrity retains 107 files, 79 assertion sessions and 122 executions.
The review against the accepted metadata report found one added import, one
updated import and shifted declaration positions; no executable exclusions or
thresholds change. Source and toolchain hashes match the report. The reviewed
exclusion hash is
`af137030da406cd095b852780954dfbb2b5a72d131845f7fcb01ddf5b74fe135`.
The unchanged policy checker accepts the report and all 88 integrity regressions
pass. Full local validation passed in 930 seconds; hosted integration acceptance
also passed, as recorded below.

[PR #767](https://github.com/sproates/panackelty/pull/767) merged as
`a27d9b4d9448a21a4394707b9902684aedc55af2`.
[Final integration acceptance](https://github.com/sproates/panackelty/actions/runs/46482879455)
passed all 17 Linux/macOS execution jobs and the aggregate gate.
[Check](https://github.com/sproates/panackelty/actions/runs/46482874238) and
[bounded bytecode fuzzing](https://github.com/sproates/panackelty/actions/runs/46482886913)
also passed for that revision. The compiler logs confirm the exact merged source,
749 contract assertions, extension execution and stale/dispatch mutation rejection.

The first matrix attempt timed out in the macOS source-mode CLI proof fixture
(120-second aggregate limit); compilation and saved-bytecode cases passed.
The focused local repeat and the unchanged-code hosted rerun passed. The precise
reason for the initial timeout remains unconfirmed; no timeout was relaxed.

GI#577 is complete for the assessed native-contract scope. All 209 VM registry
rows, 127 fixed signatures and specialised wrapper grants consume shared
declarations. Generic inference, callback/capture safety and runtime resource
checks remain deliberate semantic implementations, as documented in the closure
assessment. No acceptance remains. This does not publish alpha.17 or extend the
completed E1–E9 programme, which remains 100/100.
