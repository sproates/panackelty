# Self-hosting status and milestone history

The compiler seed includes the restricted typed `worker_crawl_batch_async` bridge and array-of-summary result checking. It retains bytecode v10; the seed refresh verifies compiler fixed points and standard-library source/artifact/output parity.

The development launcher, [bootstrap seed](../../bootstrap/README.md),
compiler stages and packaged compiler use v10. The direct driver defaults
to v10 and retains explicit v9 output for compatibility tests. Compiler coverage uses the v10 seed.

The [opaque record implementation](../roadmap/records/opaque-record-implementation.md)
refreshes the v10 seed for module-private representation, cache metadata and
typed schema emission. Fresh stages 2–4 and their standard-library artifacts
matched byte for byte. Opaque values use the optional `OPQ1` v10 extension;
unchanged transparent programs retain their existing wire layout.

## Earlier seed history

The [module cache](../roadmap/records/typed-module-cache.md) refreshes
the v9 seed. Reuse applies to v10 output from either compiler.
The default format and VM are unchanged.

The [example compatibility work](../roadmap/records/concurrency-integration-acceptance.md#example-follow-up)
refreshes the v9 seed. Both compiler formats produced matching v10 output
for all 61 example entry points. Default output remains v9.

The [typed writer change](../roadmap/records/typed-function-ordering.md)
refreshes the v9 seed with stable ordering by emitted function name.
The v10 compiler reproduced itself byte for byte. The default output
format remains v9.

The [native lookup change](../roadmap/records/native-value-lookup.md)
refreshes the v9 seed to skip construction of the value family
for unrelated names. The VM registry and bytecode format are unchanged.

The [shared string table](../roadmap/records/shared-cache-texts.md)
refreshes the v9 seed for the generated cache decoder. The cache
and bytecode formats are unchanged.

The [cached assembly update](../roadmap/records/balanced-cached-assembly.md)
refreshes the v9 seed after moving balanced joins to the codec and
changing the cached writer's sort. Stages 2–4 matched. The development
v10 compiler reproduced both compiler encodings. The wire format stays
unchanged.

The source-worker endpoint development checkpoint refreshes the v9 compiler seed
for the opaque type, trusted wrappers and resource restrictions, including\nargument-aware recursive generic traversal after review. Regeneration
reached the compiler fixed point and reproduced the standard-library artifact;
there is no bytecode wire-format change. Full checkpoint validation is recorded
in the [implementation record](../roadmap/records/source-worker-endpoints.md).

The published alpha.16 toolchain is self-hosted. Its compiler, standard-library
redesign, closures and State support are released; see
[alpha.16 acceptance](../releases/ALPHA16_RELEASE_ACCEPTANCE.md).
For the current bootstrap procedure, use [bootstrap/README.md](../../bootstrap/README.md).
For ongoing work, use the [live next-release status](https://github.com/sproates/panackelty/blob/next/docs/NEXT_RELEASE_STATUS.md).

The 10 December 2026 development checkpoint emits the full compiler as a verified
v10 artifact. That saved compiler passes selected source, compile and bytecode
functional cases and now compiles its full source under the normal runtime.
The verified 1,601,911-byte output is byte-identical to the ordinary v9 candidate,
with SHA-256 `dfbf57fbaa8e342bad21e0563d4ab1d21b09c6d627e901e740946acd67ea76c8`.
Shared nominal handles, proven array summaries and a 256 MiB retained
allowance remove the initial retention and token-array obstacles. This is execution
equivalence evidence, not the completed multi-stage bootstrap transition or a seed
replacement.
The default writer still emits v9; the [typed execution record](../roadmap/records/typed-artifact-execution-contract.md)
tracks the remaining transition and acceptance work.

The 12 December integration adds the opt-in writer to the normal compiler driver,
including standalone and manifest applications and format-separated whole-artifact
caching. The launcher now supports verified native v10 disassembly of source and
saved artifacts; opt-in typed source maps and locate now use exact local replay. The [current validation record](../../tests/VALIDATION_PROFILE.md#gi789-production-writer-integration-12-december-2026)
tracks the production-source fixed point and seed validation separately from the
earlier isolated proof. The seed format and default writer remain v9.

The typed source-map replay checkpoint refreshes the v9 seed to
a5e96feaa24fbc1707dcbb797eda93e30a431f1e583822e1dc197dc2c9f3fb16.
Three successive v10 compiler builds also agree at
a72df122ddf9052c9bc6c7617854e5632bed7453d143e5c2553d5116b411ad93.
Optional origin capture preserves emitted bytes. The subsequent typed sidecar
and locate integration retains exact replay with a distinct v10 profile. The default writer remains v9; the stable installation
has not changed.

The milestones below preserve evidence from earlier stages. Their seed hashes,
timings and statements such as “integration pending” describe those checkpoints,
not the current seed or outstanding release work.

## One-shot incremental compilation candidate, 7 November 2026

The self-hosted compiler now supports the launcher
`panack compile --incremental` workflow with private persisted module bodies.
The cache codec and policy are Panack code; the optional codec generator runs
only during development. No VM capability or bytecode-version change is needed.
Stages 2, 3 and 4 reproduce compiler SHA-256
`1f6c6d0f867429b44e4c151dd6cede9e7bc647e7720c500e83def26e0454fd47`.
The standard-library artifact remains
`823a5f93fe2886a44b680cb09c1d634bdf6aa8fc0f5cdff57510cfe743eb8a0d`.
See [the cache contract and measurements](COMPILER_PERSISTENT_REUSE.md).
Final local `make check` passed in 551 seconds; integration remains pending.

## Package tool separation on next

GI#200 P02 builds the Panack package tool separately from the compiler. The
compiler accepts and validates a temporary resolved-project descriptor; it
contains no archive acquisition or lock policy. The matching compiler seed is
`aa2eb354c90be0cf85f743f4b1e2673f229c087a71e6f79698df0943c5de18d6`;
stages 2, 3 and 4 reproduce it. Package-only changes rebuild the package artifact
without refreshing this seed. Generic host grants are part of the initial
interface change; there is no new bytecode version or arbitrary C FFI.

The P03a HTTP prerequisite adds three checked grants for `stdlib/http_stream`.
Its one-time seed refresh exposes generic open/read/close transport operations;
it adds no package policy to the compiler. Subsequent remote-package changes
continue to build only the separate package artifact. The seed is reproduced
through the existing stage 2/3/4 procedure, producing
`34690cbd157483b57076e508d362a480405924326ce748de3905783d35d97eed`.
The standard-library conformance artifact remains unchanged.
P03a acquisition uses these existing grants through the Panack HTTP package.
Its package-tool handoff test verifies that a package-only behaviour edit changes
neither compiler artifact nor seed and invokes no compiler build.

## Alpha.13 checkpoint

Alpha.13 is published with the self-hosted namespace-capable compiler, local
packages and migrated standard library. The compiler bootstrap still requires
successive stages to converge byte-for-byte. See [release acceptance](../releases/ALPHA13_RELEASE_ACCEPTANCE.md)
and [build instructions](DEVELOPMENT.md).

The dated records below preserve milestone evidence and their original timings.
Their former pending-release statements and performance budgets are historical,
not outstanding alpha.13 gates.

The unreleased type-owned method proof of concept remains implemented in
Panackelty. Its compiler changes use syntax accepted by the prior seed; seed
refresh and the existing fixed-point checks validate bootstrap compatibility.
P02 replaces marker-based lookup with explicit syntax and ownership metadata,
using syntax accepted by the existing seed. The refreshed P02 seed is
`6a9eba9e4610bc11b02a1229df20f89b6ba745be2b867ca0c95138311e7ded21`;
stages 2/3/4 reproduce it and retain the previous stdlib artifact. The public CLI
therefore uses the same owned-call metadata and diagnostics as the sources.
It adds no VM opcode or bytecode version.

P03 refreshes the seed to
`41456b74fb7535d0521e90d64ac1d562668aa8ad9632d5000497b2008bc186ed`
for the collection-arity diagnostic correction discovered by the Server/Map
fixture. Stages 2/3/4 reproduce that hash; stdlib bytecode and output are unchanged.
No new syntax capability or later migration seed checkpoint is claimed.

P04 refreshes the seed to
`b97ffe6165ef9037b1aa27a3d6225f958afa21129aadb06eebcd9dd4e5798b6d`
for generic nominal owners, implementation/method binders and expected-result
inference. Compiler stages 2/3/4 reproduce that hash. Standard-library bytecode
remains `eea94d9ea68fcafaa4a68d1eabb926add89f1fc8f3e2d9b6b5877353609c052b`,
with unchanged output. The isolated core-enum test uses a test stdlib; production
core/compiler sources retain seed-compatible declaration syntax. This does not
complete P09's later expanded-arrow checkpoint. See [P04 acceptance](../design/type-owned-dispatch/p04-generic-owners.md).

P05 refreshes the seed to
`2f64ce0ad979ec07080fe263ddf546aa53dc454ff3e47e807eac128687158e12`
for canonical built-in owner metadata, designated-core signature checks and array
implementation syntax. Stages 2/3/4 reproduce this hash; standard-library bytecode
and output remain unchanged. Production core methods are not migrated and the P09
checkpoint is still pending. See [P05 acceptance](../design/type-owned-dispatch/p05-builtin-owners.md).

P06 adds compiler-owned intrinsic declarations and preserves their typed identities
through checking and emission. Stages 2/3/4 reproduce seed
`99f7b745472e5361c7cca72cb8bb9afdc1591e82431dd1934d1b3506af484670`.
Standard-library bytecode and output remain unchanged. Validation is recorded in
[P06 acceptance](../design/type-owned-dispatch/p06-owned-intrinsics.md).
P07 extends the owned registry with callable and array callback identities and
preserves async method flags. Compiler stages 2/3/4 reproduce seed
`57ee20ce5916b59e85fb23db0a286c3e372124617489e09e342d8b0d50a1152c`;
standard-library bytecode remains unchanged. See
[P07 acceptance](../design/type-owned-dispatch/p07-callable-effects.md).
P08 moves 19 source methods and canonical PathError/DurationError declarations
into core, retaining forwarding functions for existing callers. Compiler support
and a validated seed were saved before library conversion. Core emission retains
local type information for tooling rechecks. Final seed and conformance evidence
are in the [P08 report](../design/type-owned-dispatch/p08-core-methods.md).
[P09's audited arrow-capable seed checkpoint](../design/type-owned-dispatch/p09-arrow-seed-checkpoint.md)
reproduces P08's saved seed and conformance artifact before broader caller migration.
[P10](../design/type-owned-dispatch/p10-stdlib-callers.md) migrates stdlib callers
and conformance programs using that accepted seed. Its report records regenerated
fixed points. [P11](../design/type-owned-dispatch/p11-remaining-callers.md) migrates
compiler and maintained source callers, saving a new verified compiler seed.
[P12](../design/type-owned-dispatch/p12-legacy-removal.md) removes compatibility
lowering and wrappers, retaining focused internal backend fixtures and adding
public rejection coverage. All project acceptance uses checked identities.
[P13](../design/type-owned-dispatch/p13-owned-dot-bridge.md) saves the bridge seed
that accepts both owned dots and arrows before maintained callers convert in P14.
[P14](../design/type-owned-dispatch/p14-dot-cutover.md) converts maintained sources
and generators to dots, removes arrow-call parsing, and verifies the dot-only seed.
[P15](../design/type-owned-dispatch/p15-consumer-acceptance.md) verifies that same
compiler/library in relocated native archives and the matched browser consumer.
The VM, saved seed and bytecode format are unchanged by P15.

## Historical P2 completion checkpoint — 2026-10-10

PR#358 merged on 2026-10-10 as `bfb34a44107d345eb9f4784e5b8ca02e64c7124d`.
It completes Slice 8's coordinated compiler/tooling and standard-library API
migration, identity-only project route, namespace-capable seed fixed points, and
native, browser and installed acceptance. The maintained identity-only audit
passes all 59 functional, compiler-contract and top-level example roots. P2 is
100% complete and contributes 20 percentage points to the modules programme;
with completed P1, 30 points are accepted. Alpha.12 promotion and package/release
verification remain under RM#143. Performance budgets remain unmet under the
accepted alpha.12 disposition recorded in ROADMAP.md and the validation profile.

The last integrated `next` commit before release preparation,
`aaf5e604d12e2044ba9de8515a1fd4777f25ecb5`, passed the hosted `Check` workflow
and a clean local canonical `make check` in 375s. The current alpha.12 release-
preparation worktree passes canonical `make check` in 373s (unit 198s, functional
12s, bootstrap 132s, release smoke 3s and quick start 1s). Its relocated archive
smoke exercises namespace execution and all six packaged source-coverage
commands. The 120s full, 60s bootstrap and 15s focused targets remain unmet. See
the [performance profile](../../tests/VALIDATION_PROFILE.md#alpha12-performance-close-out--2026-10-10).

## Historical pre-merge Slice 8 handoff — 2026-10-10

This dated candidate snapshot is retained as delivery evidence; its statements
that GI#198 remains open and Slice 8 is uncredited were superseded by merged
PR#358.

The coordinated compiler/tooling API migration, standard-library export
migration, and namespace-capable seed refresh are implemented in the current
candidate. The latest canonical `make check` passed all suites in 565s,
including the maintained 59-root identity audit, 355 functional fixture
assertions, runner smoke checks, release smoke, and quick start. The compiler
integration suite passed 207 assertions; focused
namespace body checks pass 624 assertions, and source-map, explanation, and
coverage checks pass. Fresh compiler stages 2/3/4 agree at
`54e0268ed3a2f939e22439925fb545857fc7ba0c6f67c2a7dd9cb948cd86a752`; the standard
library artifact digest is
`1ee9d9751c7e48cd2a165c0f4aae235bb324ec0d9bcbffe63c8c6eff7aa5e218`. Native
staging is Python-free. Browser runtime tests passed 21/21 against the current
core checkout. Playwright passed 24/24 across Chromium, Firefox and WebKit with
the refreshed compiler/stdlib bundle and byte-identical prior WASM; the VM and
browser host C inputs are unchanged. The exhaustive identity-only project check
passed all 59 functional, compiler-contract, and top-level example roots. The
detailed run record and timing disposition are in the
[validation profile](../../tests/VALIDATION_PROFILE.md#slice-8-follow-up-closure-audit-and-current-browser-checks--2026-10-10).

The alpha.12 performance follow-up adds a per-module declaration-name index for
signature lookup. Fresh compiler stages 2/3/4 now agree at
`9c5689c7ae348f6f109b0a21fbedcaf373a3ef0ebb00aba0929fc7a0353450bd`, and the
Euler 001 bytecode remains identical. The compiler-focused suite also splits
registered coverage-session scenarios into four isolated probes for parallel
execution, retaining all 41 assertions. Warm `make check-compiler` now passes in
82s at two workers and 77s at four, still above its 15s target. After updating
the seed namespace acceptance fixture for the new `LoadedModule` declaration
index, host-enabled canonical `make check` passed in 286s (unit 115s, functional
11s, bootstrap 133s, release smoke 0s, quick start 1s). The 120s full and 60s
bootstrap budgets remain unmet; the 115s aggregate unit phase is not a sample of
the 15s focused incremental target. This single local run confirms correctness,
not timing causation or a stable speedup. See the
[performance profile](../../tests/VALIDATION_PROFILE.md#parallel-coverage-session-probes--2026-10-10).

The checked namespace project path goes through module identity, checked
signatures/bodies/effects, and identity-aware emission. Compiler and tooling
imports now select their dependencies; standard-library modules expose the
documented APIs; test and example callers use those surfaces. Source and saved-v9
execution, seed fixed points, and native, browser-WASI, and relocated installed
acceptance pass. No public namespace release claim is made.

The loader retains checked module signatures, bodies, and effects for ordinary
files as well as namespace projects. Project compilation always uses identity
emission; the flat compatibility route has been removed. `LoadedProject.identity_ready`
records complete identity checking, and incomplete closures fail closed. The
previously deferred ordinary `map().put(...)` and `set().add(...)` case now
passes through receiver-context inference, and `core_ends_with` passes identity
checking with checked `nat()`/`dec()` conversion contracts. Coverage reports
resolve emitted module and variant identities back to the source-facing
inventory. The exhaustive audit passed all 59 functional, compiler-contract,
and top-level example roots. Compiler, functional, canonical, browser, and
installed-package acceptance pass. No test was waived and no identity check was
bypassed.

Keep GI#198 open. The compatibility audit, flat-route removal, seed fixed point,
and native, browser, and installed acceptance now pass on this candidate. Keep
Slice 8's 15% scope weight uncredited until the candidate is reviewed and
integrated. Performance: the canonical check took 565s against the unchanged
120s target and bootstrap took 133s against 60s; retain tests and budgets, with
GI#106's owner to run a paired phase profile before deciding on remediation.
Website impact: none; published feature claims remain gated.

The sections below retain earlier milestone notes as historical evidence; use
this handoff and its linked validation profile for current Slice 8 status.

The P2 aggregate/pattern/inference slice refreshes the v9 seed to
`223d479b7d81348f086ccae9a4a6b2d0740c49d3c4a772ec4948645ff7a5b31d`
(459,830 bytes). Fresh compiler stages 2/3/4 agree; the standard-library artifact
remains `614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`
with unchanged output. Constructor/field/pattern and generic-call checking now
retains nominal, parameter and expression-hole identities. Whole-body constraints
prevent one unresolved local acquiring incompatible types at separate uses.
General core/indirect calls, guard proofs and coordinated source migration remain
pending. A source-built stage-2 compiler now exercises bounded identity emission,
root-confined standalone imports and source/saved-bytecode execution. The checked-in
v9 seed remains unchanged until coordinated cutover; fresh fixed-point and release
acceptance remain required. See the
[aggregate validation evidence](../../tests/VALIDATION_PROFILE.md#namespace-aggregates-patterns-and-inference--2026-10-05).

The preceding P2 ordinary-expression/control-flow slice refreshed the v9 seed to
`385edbaa8c5c537ddb128cfeb61d51ee0d16ca46d9dfc2e4242acc2e04266491`
(430,101 bytes). Fresh compiler stages 2/3/4 agree; standard-library artifact
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`
and expected output remain unchanged. The checked subset now includes scalar
operators, control flow and lexical interpolation identities, with explicit
invalid/deferred status. Aggregate inference, core calls, proofs, effects,
emission and coordinated source migration remain future work; namespaces are
still rejected for execution. See the
[expression validation evidence](../../tests/VALIDATION_PROFILE.md#namespace-ordinary-expressions--2026-10-05).

The preceding P2 bound-body slice refreshed the v9 seed to
`9944c75c33c7bbac4311190f198f82b3870e5ad7f12619f2bbecfa35ec80839e`
(418,426 bytes). Fresh compiler stages 2/3/4 agree, and standard-library artifact
and expected output retain the fixed point below. The loader retains structural
body identities and checks a bounded type subset; inference/proofs, effects,
emission and coordinated namespace migration remain incomplete. No executable
namespace syntax or bytecode format change is enabled. See the
[body validation evidence](../../tests/VALIDATION_PROFILE.md#namespace-bound-function-bodies--2026-10-04).

The preceding P2 checked-signature slice refreshed the v9 seed without enabling namespace
execution. Fresh stages 2/3/4 produce the same compiler digest
`aa82e3d6114e66ab1515b9e39586b111da568d2b5454e2926953660a841cd625`
(394,040 bytes), and the standard-library artifact remains
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`
with unchanged expected output. Source and stdlib migration remain future work;
the checked signature table is not an executable namespace AST. See the
[validation evidence](../../tests/VALIDATION_PROFILE.md#namespace-checked-signatures--2026-10-04).

The P2 raw-reference and binding-resolution slice refreshes the v9 seed using
existing executable source syntax. Raw dot calls and qualified type/reference/
pattern spellings are retained alongside per-module tagged identities. Namespace
and selective bindings/re-exports resolve internally, while staged source forms
continue to be rejected before execution. The compiler and
stdlib remain on current syntax until the later namespace identity/migration
slices. No namespace-capable source migration or bytecode version bump is claimed.
Fresh stages 2/3/4 converge to compiler SHA-256
`ef788384cb2d33d7d908253fd7311bb1e52cebc4483e69d7ca649118090187df`;
stdlib conformance remains
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`.
Public-CLI rejection tests validate this intermediate seed; see the [namespace validation evidence](../../tests/VALIDATION_PROFILE.md#namespace-modulebinding-foundation--2026-10-04).

Per-function effect recovery refreshes the v9 seed while preserving ordinary
compilation diagnostics and artifacts. Fresh stages 2/3/4 converge to
`75b4d7cd92596ef6c5be871dfdda243b7ee02ff404f5adba2a21e94b814a6224`
(318,005 bytes); the standard-library fixed point remains
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`.
Recovery is opt-in explanation evidence for type-valid functions, with global
declaration failures and invalid function bodies explicitly unavailable.

The U3 effect query extends opt-in explanations to actual local call/await
decisions. Its v9 seed is regenerated from the prior indexed-lookup seed;
fresh stages 2/3/4 converge to
`777282023eab5e6d2760320fffb34dcefd86f281384203514bd2fdd29fad8580`
(316,297 bytes), and the library fixed point remains
`614534e2382ce7999f22652442900c3433824bb6fc72259d63c28049f46465b6`.
Ordinary checking and user artifacts retain their contracts. Validation and
measured overhead are recorded in the validation profile.

The indexed-lookup performance change refreshes the v9 seed while preserving
compiler semantics and user-program bytecode. The previous seed reproduces the
new compiler, and fresh stages 2/3/4 converge with the unchanged standard-library
fixed point. Program declaration indexes are internal compiler data, not a new
bytecode ABI or an unchecked compilation mode. See the indexed-lookup measurements
in [the validation profile](../../tests/VALIDATION_PROFILE.md).

The U3 query refreshes the v9 seed with opt-in checker evidence and
`panack explain SOURCE.panack --function NAME`. Follow-up slices add retained
explanations for proof-bearing conversions into guarded types and inferred local
types with checked initializer evidence, followed by selected builtin argument
checks including path APIs. The current extension records array, conditional and
match type joins with accepted, rejected and unavailable results. These records
remain opt-in to `explain`; ordinary
checking keeps their evidence empty. The checker now accepts a guarded source
for a compatible guarded target when the
source invariant proves the target; ordinary checks still retain no explanation
evidence. Fresh stage-2/3/4 compiler and standard-library
fixed points validate the refresh; see the [query contract](../guides/COMPILER_EXPLANATIONS.md)
and validation profile. The subsequent GI#180 delivery extends this foundation
to the maintained checker-decision inventory, interactive source navigation and
complete instruction origins. The separately compiled explorer is written in
Panack; its terminal adapter supplies host input only. See the
[current acceptance record](../history/alpha15/COMPILER_UNDERSTANDING_ACCEPTANCE.md), including
the remaining GI#435 integration. Runtime value explanations are separate.

The U2 deliveries refresh the v9 seed with complete frontend expression spans,
optional instruction-source retention and validated public source-map commands.
The previous seed builds the candidate; fresh stage-2/3/4 compiler and standard-
library artifacts converge byte-for-byte. Language syntax, emitted instructions
and bytecode v9 are unchanged. Ordinary compilation omits source tables; opt-in
sidecars preserve executable bytes. Lookup reproduces the compilation and exact
loaded source closure before accepting attribution. See the
[source-map contract](../guides/SOURCE_MAPS.md) and validation profile for trust limits,
size bounds and measured cost.

The #182 guard-fact repair refreshes the v9 compiler seed so the public CLI
rejects stale proofs after mutation. The seed refresh verifies identical
stage-2/3/4 compiler and standard-library artifacts; the bytecode format and
release version are unchanged.

The bounded TCP server addition retains v9 and refreshes the compiler seed for
`tcp_serve`, its handler signature, limits record and reserved builtin lowering.
The seed was regenerated with identical stage 2/3/4 compiler and standard-library
artifacts. The VM itself remains independent of compiler source; the new server
owner executes ordinary verified handler bytecode through resumable frames.

The compiler and standard library build on the native VM and reach a
reproducible compiler fixed point. A milestone is complete only when its behavior
has end-to-end and focused failure-case coverage in `make check`.

## Bytecode v9 migration

The async/await slice refreshes the self-hosted seed to `bootstrap/compiler-v9.bc`.
The historical v8 seed built the migrating compiler without using new source
syntax in the compiler itself. Repeated v9 compiler/stdlib builds and the seed
refresh transaction verify convergence; v8 support is retired after that bridge.
The historical milestones below retain their original version numbers.

The subsequent TCP service refresh keeps format v9 and rebuilds the compiler
seed with the additive builtin signature, effect checking and decoder validation.
The seed refresh transaction checks compiler and stdlib fixed points.

The bounded streaming-server prerequisite also keeps v9. It adds reserved
async-only identities for the context-bearing server worker and scoped chunk
reads; the seed refresh verifies identical stage-2/3/4 compiler and standard-
library artifacts. Existing `tcp_serve` EOF behavior and bytecode layouts remain
unchanged.

## Bootstrap status

The self-hosting critical path is complete. The compiler is written in
Panackelty and executes on the portable C11 VM. Build, validation, installation
and packaging use this toolchain and standard development utilities.

The completed critical path was:

1. Finish module resolution, type/refinement checking, and purity checking in
   the Panackelty-hosted frontend.
2. Freeze deterministic bytecode and verifier semantics.
3. Implement the compiler backend, artifact tooling, project loader, and CLI in
   Panackelty, then compile the complete compiler with the bootstrap toolchain.
4. Define the minimum standard-library and VM-to-host boundary required by the
   compiler.
5. Implement the portable native seed VM and validate its conformance.
6. Produce stage-1, stage-2, and stage-3 compilers and require a byte-identical
   fixed point.

Post-bootstrap language and engineering priorities are tracked in
`ROADMAP.md`.

## Milestone 1: Compiler data model — complete

- [x] Nominal records for positions, tokens, AST nodes, and diagnostics
- [x] Tagged unions for alternatives such as token and expression kinds
- [x] Exhaustive pattern matching with typed payload bindings
- [x] Pure constructors, field access, and matching
- [x] Serialized VM instructions for records and enums
- [x] Source-to-bytecode-to-VM conformance coverage
- [x] First lexer-shaped program in `examples/lexer_foundation.panack`

## Milestone 2: Collections and errors — substantially complete

- [x] Generic record and enum type parameters with constructor inference
- [x] Generic `Option[T]` and `Result[T, E]` can be expressed and used
- [x] Contextually typed empty arrays
- [x] Persistent `append` and `concat` operations
- [x] Persistent maps and sets
- [x] Byte buffers, UTF-8 conversion, and byte-oriented operations
- [x] Generic functions and explicit type arguments, with argument inference,
      abstract body checking, purity preservation, and erased version-8 calls
- [ ] Specify an ownership model for efficient collection construction
- [ ] Implement uniquely owned mutable collection builders if required by
      compiler performance measurements

## Milestone 3: Program structure and platform APIs

- [x] Relative modules and cycle-checked imports
- [x] Command-line arguments
- [x] Environment access
- [x] stderr and process exit codes
- [x] Binary file I/O end-to-end coverage, including failure cases
- [x] Rich path operations and path normalization
- [x] Diagnostic and source-position data model
- [x] File-aware primary line/column tracking and token start/end positions
- [ ] Audit full AST span fidelity and preserve mappings through lowering for
      source coverage; frontend positions alone do not provide VM source maps
- [x] Render existing positioned diagnostics with source excerpts and carets,
      including imported modules and deterministic tab/Unicode display
- [ ] Rich multi-error recovery, secondary spans, and causal diagnostics

## Milestone 4: Compiler frontend in Panackelty (`src/compiler`)

- [x] Complete the lexer for comments, identifiers, integers, decimals,
      strings, symbols, invalid characters, and malformed input
- [x] Add focused lexer coverage for every token class and failure mode
- [x] Complete the parser and recursive AST for the full language
  - [x] Scalar and array literals, unary expressions, full binary precedence,
        calls, field access, and indexing
  - [x] Blocks, optional local type annotations, bindings, assignment, tail values,
        newline termination, and explicit same-line separators
  - [x] Conditionals with block branches and optional `else` in `Void` position
  - [x] `while` and `for` loops
  - [x] Pattern matching with expression and block arms
  - [x] Import declarations and program-level parsing
  - [x] Guarded type declarations and complete type-reference syntax
  - [x] Generic record and enum declarations
  - [x] Pure and impure function declarations
- [x] Top-level symbol collection and lexical name resolution
- [x] Already-loaded module graph resolution
- [x] Type and refinement checker
- [x] Purity checker
- [x] Differential frontend tests against the bootstrap compiler

The lexer now handles the complete token vocabulary, normalizes terminating line
breaks while preserving multiline expressions, skips comments, uses half-open
source offsets, and reports positioned diagnostics for invalid characters and
unterminated strings. The current parser still handles
the complete expression precedence hierarchy, scalar and array literals, calls,
owned receiver calls, namespace dots, field access, indexing, blocks, bindings,
assignments, tail values, and
conditional expressions with optional `else`, `while` and `for` statements, and
pattern matching with payload bindings. Program-level parsing accepts quoted
file-relative imports plus extensionless `project/` and `stdlib/` logical
imports and guarded type declarations, with nested generic and array type
references. Generic
record and enum declarations plus pure and impure functions are also parsed.
The self-hosted parser now covers the complete accepted language grammar. The
resolver validates top-level symbol conflicts and function-local names, walks
the modules reachable from an entry unit in dependency-first order, rejects
missing, duplicate, and cyclic module graphs, and resolves the reachable
declarations as one namespace. The self-hosted checker validates declared and
generic types, expressions, calls, records, enums, collections, control flow,
function returns, exhaustive matches, mutable assignments, entry points, and
initializer-based local inference with complete types, fixed mutability, and no
shadowing. It retains the currently supported guarded-type and `Nat` subtraction proofs. Differential
tests compare the complete frontend's accept/reject decisions with the bootstrap
checker. The self-hosted purity pass walks guards and every expression and
statement position in pure functions, rejecting direct or transitive calls to
impure built-ins and user functions. The Panackelty-hosted frontend milestone is
complete.

## Milestone 5: Stable bytecode and VM contract — complete

- [x] Freeze and document instruction, value, call-frame, and trap semantics
- [x] Specify canonical ordering and deterministic code generation
- [x] Replace the transitional JSON payload with a compact binary encoding
- [x] Specify limits and validation rules for untrusted bytecode
- [x] Add portable golden bytecode and malformed-artifact test vectors
- [x] Prove repeated compilation produces byte-identical artifacts

The executable contract must be stable before the self-hosted backend and
native VM implement it independently.

## Milestone 6: Compiler backend and driver in Panackelty — complete

- [x] Bytecode emitter targeting the stable contract
- [x] Binary serializer and deserializer
- [x] Bytecode verifier and disassembler
- [x] Effectful project loader for file-relative and logical imports and module graphs
- [x] CLI driver for `check`, `compile`, `run`, and `disasm`
- [x] Differential compiler and artifact tests against the bootstrap toolchain
- [x] Compile the complete Panackelty compiler to bytecode with the bootstrap compiler

The compiler core will receive an already-loaded module graph so its boundary
can remain pure while import discovery and file access remain effectful:

```panackelty
pure compile_program(program: Program): BytecodeProgram
```

The effectful loader resolves and reads the module graph, including
entry-directory `project/` imports and toolchain-owned `stdlib/` imports, then
the resolver, type checker, and purity checker validate the combined `Program`
before it crosses this pure emitter boundary.

## Milestone 7: Standard library and runtime boundary — complete

- [x] Define the standard-library module layout and public API
- [x] Provide canonical `Option`, `Result`, collection, text, byte, and path APIs
- [x] Separate portable Panackelty library code from VM and operating-system intrinsics
- [x] Compile and test the standard library as part of every compiler stage
- [x] Document the stable VM-to-host ABI for terminal, file, environment, and
      process operations

`src/stdlib` contains the implicit core and explicit public modules, with a
combined prelude for the latter.
Portable Panackelty definitions are separated from deterministic VM primitives
and from the effectful named-call ABI in `src/runtime/ABI.md`. Environment and
argument inputs are snapshotted per VM and inherited by nested execution. The
standard-library conformance graph compiles with both currently available
compiler stages, and their current-version artifacts must be byte-identical.

## Milestone 8: Native seed VM — complete

- [x] Define portable value representation, allocation, and memory reclamation
- [x] Implement the VM, verifier, loader, and OS boundary in portable C11
- [x] Match Panackelty numeric, UTF-8, collection, trap, and effect semantics
- [x] Validate the native VM against independent conformance expectations
- [x] Validate malformed and adversarial bytecode on the native VM
- [x] Run the Panackelty compiler bytecode on the native VM

## Milestone 9: Reproducible bootstrap — complete

- [x] Use the bootstrap compiler to produce the stage-1 Panackelty compiler
- [x] Use stage 1 to produce stage 2
- [x] Use stage 2 to produce stage 3
- [x] Require stage 2 and stage 3 compiler and standard-library artifacts to be
      byte-identical
- [x] Build, test, and package with an allowlisted command environment
- [x] Establish a self-contained release and build toolchain

The native VM builds and runs the compiler and standard library, reproduces
their artifacts exactly, and passes the native conformance suite. The checked
seed and its digest are documented in `bootstrap/README.md`.
Stage 2 may reuse bytecode keyed by the complete source/toolchain contents; it
is verified before use and shared by the oracle and functional checks. Stage 3
and the isolated seed-refresh transaction retain their independent compilation
and byte-identity checks.
Seed refresh is now self-hosted: `make regenerate-seed` verifies the input
digest, stages compiler builds 2–4, checks compiler and standard-library
identity plus expected output, and publishes only after all checks pass. A
real refresh with an allowlisted `PATH` runs in `make bootstrap-check`; shell
failure injection runs in the unit and focused compiler suites.
The compiler source itself exercises the typed Map and Set method aliases in
its lexer and project loader, so every bootstrap stage proves those calls as
part of the fixed point.

## Rational and Unit follow-up

The compiler and bytecode tools now use explicit natural quotient division where
integer results are required. Both frontends and VMs support exact `Rat` and
first-class `Unit`. The version-8 seed replaces version 7; normal stage-2/stage-3
fixed-point and standard-library conformance gates continue to apply.

## Path and time follow-up

Both frontends and runtimes support opaque `Path`, `Duration`, and `Instant`.
The version-8 seed has been refreshed for their builtin signatures, allowing
every stage to compile the expanded prelude. Normal stage-2/stage-3 fixed-point
and standard-library artifact comparisons remain required. String path helpers
remain necessary for existing compiler loading and bootstrap compatibility.

## Typed host capability follow-up

Both frontends and runtimes support typed filesystem calls, bounded process
execution, checked UTF-8 decoding, and sleep. The version-8 seed includes their
signatures; the normal compiler and library fixed-point comparisons still apply.
`stdlib/testing` provides pure structured assertions and ordered reporting.
`stdlib/testing_files` provides sorted fixture directory discovery and
explicitly owned temporary workspaces. `stdlib/testing_commands` now checks
bounded process results and expected host errors. The testing-library foundation
and live oracle replacement are complete. Seed refresh is now self-hosted;
bootstrap implementation retirement is complete.
The Panackelty-hosted functional runner now checks twenty-five selected
success fixtures, all twenty examples, and forty-one failure fixtures. It
also checks six `run`/`disasm` failure pairs, rational traps, exact displayed
diagnostics, environment and file I/O, and a stage-two compiler driver
comparison. `runner_smoke` runs from both source and saved bytecode. The
functional suite checks fixed expectations.
The direct lexer, parser, and resolver unit contracts run in Panackelty.
The parser has 192 assertions in 38 groups; the resolver has 26 assertions
in 12 groups. The type checker now has 34 native direct
contracts using fixed source expectations. The purity checker adds 11 native
contracts with ten fixed source inputs. Fixed independent arithmetic/artifact
expectations and bootstrap identity provide additional evidence.
See `tests/ORACLE_REPLACEMENT.md`.

Direct bytecode/verification coverage runs in
`tests/runner/bytecode_unit.panack`, `tests/runner/bytecode_native_unit.panack`
and the native C verifier contracts in `tests/unit/vm/native_modules.c`.
These share fixed version-8 and malformed artifact vectors and compare exact
canonical artifacts and disassemblies. Fixture provenance and wire-format
expectations are documented in
`tests/fixtures/bytecode/contract_cases/README.md`.

The [testing guide](../../tests/README.md) describes the native and Panackelty-hosted
suites and their validation commands.

The remaining direct compiler contracts now run in
`tests/runner/compiler_contracts_unit.panack` (201 assertions) and
`tests/runner/compiler_integration_unit.panack` (133 assertions), under both
`make unit` and `make check-compiler`. They cover emitter instructions, diagnostic
rendering and source snapshots, loader/imports and driver commands, generics,
inference, types and host boundaries. The probes use fixed expectations;
their provenance is recorded in
`tests/ORACLE_REPLACEMENT.md`. Seed regeneration uses verified self-hosted stages.


Direct VM execution and loader contracts run in `tests/runner/vm_unit.panack`
against the portable corpus in `tests/fixtures/vm_contracts`. Its 174 assertions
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
The [fixture guide](../../tests/fixtures/host_runtime/README.md) describes direct native
evidence, fixed oracle fixtures and bootstrap cross-checks. Functional source
and bytecode cases verify public behaviour on both supported platforms.

Development harness checks use shell and native tools to validate repository
policy, packaging, timing, seed rejection and fixture-runner failures.
Both supported platforms run the five `make check-no-interpreter CI_SUITE=…`
partitions on the full validation route, retaining the complete check, isolated
bootstrap proof, native conformance and exact-archive checks. Informational-only edits use the documented lightweight
checks and do not rebuild or package the toolchain.

The ordinary bootstrap fixed-point check and native seed-refresh proof execute
concurrently with two workers by default. They retain separate stage artifacts,
digests, compiler/library comparisons and publication checks; neither proof
substitutes artifacts from the other. A single-worker setting runs them serially.

## Core-library migration

The compiler now uses the canonical implicit Option/Result definitions. To cross from the previous v9 seed, a temporary source copy explicitly imported the new core from compiler/types.panack. The old seed compiled that bridge; the bridge compiled the final sources with implicit loading. No staging imports or public compatibility aliases remain in the repository. The final v9 seed and digest are refreshed through the existing three-stage compiler and stdlib fixed-point proof. Bytecode stays v9.

## Slice 8 compiler and standard-library APIs

Compiler, bytecode, loader, tooling, test-runner and CLI consumers now use
selected namespace imports and public exports. The initial standard-library
export groups cover `stdlib/bytes`, `stdlib/option`, `stdlib/result`,
`stdlib/environment`, `stdlib/testing`, `stdlib/testing_commands`,
`stdlib/testing_files`, `stdlib/time`, `stdlib/host`, `stdlib/filesystem`,
`stdlib/process`, `stdlib/tcp` and `stdlib/path`. The compatibility prelude and
its consumers are migrated, and the refreshed seed accepts the coordinated
source graph through compiler/stdlib fixed-point checks. Namespace fixtures
exercise the documented APIs through source and saved-v9 execution.

The remaining compatibility issue is ordinary generic bodies that are supported
by the flat project route but not yet fully identity-checked by staged emission.
An unconditional route-removal probe failed 11 focused driver/source-map checks;
the guarded route was restored. Do not remove it until the staged checker and
source-map/driver behavior cover these bodies, then rerun the full acceptance
matrix. See the current Slice 8 handoff and validation profile.

## Source inventory compiler extension

SC2 adds opt-in source inventory commands and original-syntax traversal. The seed
is refreshed through the existing staged fixed-point procedure to expose the
commands through `panack`; generated application bytecode and bootstrap semantics
remain unchanged. No instrumentation is added to the seed or VM. See
[the inventory contract](../reference/SOURCE_INVENTORY.md).

The alpha.13 coverage-capacity correction refreshes the v9 seed through the
standard stages 2–4 fixed-point proof. The self-hosted raw/session readers accept
32 MiB containers while identity blobs remain bounded at 16 MiB. Compiler digest:
`206a9dc17af2ca4d7d85af6759729aa35a7e9cb5dc53593b038d473cfbcf4403`.

The P03b generic prerequisite adds exact-environment process launch, staged
symbolic-link creation and bounded link-target inspection. Their explicit
compiler grants refresh the v9 seed through the existing staged fixed-point
procedure; bytecode remains version 9. Package policy remains outside the
compiler. This prerequisite does not complete Git acquisition or the alpha.16
native-interface decoupling task.

P03b's Git acquisition modules use the merged prerequisite without changing
compiler sources, native sources, bytecode version or bootstrap bytes. Its source
and saved-bytecode fixtures compile with the existing seed. The package-only
handoff regression remains the check that edits do not trigger a compiler build.

P03c adds manifest/ref, lock and shared-snapshot integration entirely in the
Panack package tool. Its package-owned manifest records do not alter the frozen
compiler parser, saved seed, native operations or resolved-project schema.

P04a package diagnostics remain in the independent Panack package tool. Structured
problems and rendering change no compiler/native source, descriptor schema or
saved bootstrap artifact. The package-tool handoff and canonical bootstrap checks
remain the required build-independence evidence.

The alpha.15 inventory-capacity prerequisite refreshes the v9 seed through the
standard stages 2–4 fixed-point proof. Inventories allow 64 MiB and enclosing
coverage records 128 MiB; compiler/artifact identity bounds remain 16 MiB.
The coverage format and ordinary execution semantics are unchanged.

RM#155 refreshes the v9 compiler seed for the interpolation diagnostic. The
self-hosted compiler and project-manifest reader now print actual field values
in their own errors. Stages 2, 3 and 4 produced identical compiler bytes and
standard-library conformance output during seed regeneration.

The declaration-invalidation follow-up regenerated the version-9 seed at
`a4bd5a03be847e8523414726ea22f162c40a299b37387e4197c6c37a8da62752`.
Stages 2–4 agree; the standard-library digest remains unchanged. Its final local
check is recorded in `docs/internals/COMPILER_PERSISTENT_REUSE.md`.

## Alpha.16 async stdlib batch

The compiler seed is refreshed for logical `/async` imports and closed async
clock/environment primitives. Public ordinary modules remain compatible and
bytecode remains v9. The native clock implementation is shared between the
ordinary and async routes; package policy and stdlib wrappers remain Panackelty.

The expanded filesystem batch refreshes the v9 seed to
`919832cc31d7f222af7253aa8a9c0dc0c15d447c6c0c777d9d9cca7983132a7c`.
Stages 2, 3 and 4 produce identical compiler bytes and standard-library conformance
bytes. The standard-library fixture gains canonical wrappers and imported helpers;
all 35 pre-existing function instruction bodies remain identical after module
renumbering, and execution output is unchanged. The bytecode format remains v9.

The timer/console/process batch refreshes the v9 seed to
`af5f581b42740ae8e6edc77b25624300c9d67d4a7a99c87e35134751594087ea`.
Stages 2–4 again agree for compiler and stdlib conformance artifacts. The stdlib
oracle changes module numbering after the time-to-host import and adds time.sleep;
reviewed disassembly and identical execution output support the fixture update.
Canonical process wrappers accept Command; compiler/package/test positional calls
now explicitly use process/legacy. No bytecode version change is required.

The runtime/testing-support batch refreshes the v9 seed to
`1b881d54dc241696d3466273855a4798833dbe3799d02bca86c541a8abf07a75`.
Compiler stages 2–4 agree. The stdlib conformance artifact is unchanged from the
preceding batch. Compiler changes protect native compatibility record schemas
from same-named stdlib declarations and align the Panack bytecode reader with
source checking's closed async-service list. The seven new Panack support modules
require no new VM capability; no bytecode format change is needed.

The typed streaming HTTP batch refreshes the v9 seed to
`83437d1b496ae812624141b338fbaf82f62dfc7a95ac5397bea5516f00a9f6f0`.
Stages 2–4 reproduce it. Stdlib conformance remains
`49fd630f84c62a042c96c9b76864d040d69237f641da8063be1d3f74ff2e4a50`.
The compiler adds the opaque HttpStream type and closed ordinary/async transport
grants; VM scheduling reuses libcurl polling. No bytecode format change.

The typed digest/gzip batch refreshes the v9 seed to
`7a2b1fe262f3cf83021d4edb0f9055b3398fc0ab68c5ab50b4f92e65cd21d7dd`.
Stages 2–4 agree. The stdlib conformance artifact remains
`49fd630f84c62a042c96c9b76864d040d69237f641da8063be1d3f74ff2e4a50`.
The compiler adds opaque Sha256Context/GzipDecoder types, bounded pure hashing and
closed ordinary/async primitive grants. No bytecode format change is needed.

The encoding/value-method batch refreshes the seed to
`3073183adbe8e4d852147e3ad57c72469e50950aad49fe5bdc849c5e70ac509e`.
A candidate built against the previous core methods introduces the two trusted
adapter grants; stages 2–4 then reproduce it against the updated core library.
The stdlib conformance artifact remains unchanged. New error records and methods
are implemented in Panack; no VM or bytecode format change is required.

The canonical TCP batch refreshes the seed to
`71e925beabb5d96dde6e50d38feff706c02136adb8f945a2f9f8d4263e3dc510`.
Stages 2–4 agree, and the stdlib conformance artifact is unchanged. Compiler
emission now protects the native TcpServerLimits/TcpServiceLimits schemas from
same-named Duration records. Duration aliases and TCP conversion are Panack code;
no VM primitive or bytecode format change is introduced.

Bounded console input (21 November): ordinary/async private input primitives are
recognized by checking, effects and trusted module binding. Fresh stages 2/3/4
converge to compiler SHA-256
`26e0ff0f9f08334e58d0e6e702b31bf97894cb28f5884802bafb36a053aae98f`;
the standard-library oracle remains
`49fd630f84c62a042c96c9b76864d040d69237f641da8063be1d3f74ff2e4a50`.
Bytecode remains version 9. Final local make check passed in 654s (21 November),
plus relocated-install source/bytecode/disassembly acceptance. Integration remains
pending.

Console, sleep and process domain errors (21 November) are Panack adapters; the
compiler candidate remains byte-for-byte identical to the saved seed. The stdlib
oracle has a reviewed transformation: 47 unchanged normalized function blocks,
time.sleep result conversion, and three added supporting blocks. Old/new stdout
is identical. The new stdlib SHA-256 is
`98f2713ac7679d7ee45fefb1549f9775a19916bbfe3c42b108a65aa770d28c56`.
Final local make check passed in 621s (21 November), plus relocated source,
saved-bytecode and disassembly acceptance. Integration remains pending.

Filesystem domain errors require a refreshed seed because compiler filesystem
imports now explicitly select the compatibility facade. The same batch corrects
ordinary stdlib nominal emission so colliding constructor names retain their
original owners. Native ABI and bytecode format are unchanged. Final local make check passed in 628s (unit 393s, bootstrap 85s, functional 167s, 21 November), including packaging and installed smoke. Relocated ordinary/async source, saved-bytecode and unrelated-directory acceptance passes. Integration remains pending; development CI stays off.

Digest/gzip error adaptation (21 November) changes only the corresponding Panack
stdlib modules and tests/documentation. The compiler candidate equals the saved
seed and existing bytecode oracles remain unchanged. Focused ordinary/async source and saved-bytecode checks pass. Final local make check passed in 645s (21 November), including unit, functional, bootstrap and packaging checks. Relocated installation with a spaced path passed the ordinary/async resource and compatibility fixtures. Integration remains pending and development CI stays off.

## HTTP stream domain errors (21 November 2026)

HTTP stream domain errors require only stdlib adapters and a native transport diagnostic buffer; existing intrinsic signatures, compiler seed and bytecode oracle artifacts remain unchanged.

HTTP stream domain errors pass focused real-TLS, ordinary/async and compatibility checks, final local make check (685s, 21 November), and relocated-install real TLS source/bytecode acceptance. Compiler seed and unchanged-program bytecode artifacts remain unchanged. Integration remains pending and development CI stays off.

## TCP and diagnostic HTTP client (21 November 2026)

TCP domain errors and the diagnostic HTTP package client use existing compiler/VM capabilities; the compiler seed and unchanged-program oracle artifacts remain unchanged.

TCP domain errors and the diagnostic HTTP client pass focused source/bytecode checks, final local make check (676s, 21 November), and relocated source/saved-bytecode execution. The subsequent 22 November repair reconciles all 25 HTTP builtin arities and local-resource call permissions in the self-hosted decoder with the native verifier. Focused legacy/diagnostic-client and routed-server disassembly checks pass. The compiler seed is refreshed; unchanged-program native oracle contracts pass. Final local make check passed in 674s (22 November), including all 427 bytecode tests, public HTTP disassembly, packaging and installed smoke. Relocated TCP and diagnostic-client source/bytecode/disassembly acceptance also passed. Integration remains pending and development CI stays off.

## HTTP inspection parity (22 November 2026)

The compiler seed now includes the complete HTTP builtin arity table and the
self-hosted decoder’s local-wrapper inference. The native ABI and bytecode
format remain unchanged. Three independently built stages have SHA-256
`7f9c0fb26a11b53186997f22f99c7fe2ee494f2a73eff8fd65d99f1cb6028f6a`;
standard-library conformance remains
`dae3879804075aa6675ccbd510eb0499324888b86e1fb63abf525930ae28b409`.
The native oracle artifact contracts pass without updating their expected bytes.

CS1 development now includes noncapturing anonymous functions in the self-hosted
compiler, lowered to existing callable bytecode. Constructor/collection contextual
typing and nested explanation traversal are included. Bootstrap refresh passed byte-identical stages 2/3/4 and matching stdlib
artifacts/output. Full make check passed in 708s, including functional and installed-package
checks. Next integration acceptance passed through PR #701 and run 46042786755; this is not closure or State completion.

CS2 candidate compilation now supports immutable retained captures, including
returned/nested/generic closures and retained HTTP/TCP handlers. The checker
records capture decisions for text and terminal explanations with lexical origin
links. Bootstrap refresh passed byte-identical stages and stdlib conformance;
full local make check passed in 725s. CS2 integration acceptance passed in run 46067730132 for `31422e0`.
This is not State support or release acceptance.

CS3 State support passes final local make check (725s, 28 November). Tagged named
references use existing v9 instructions. The refreshed seed SHA-256 is
`987b93428bd3bb92becfa011c376d9379ebe97dc03ba9037b822cfbecd78331e`; stages 2/3/4
are byte-identical and stdlib artifacts/output agree. Unchanged-program artifact
checks pass. Next integration acceptance is pending.

## Shared HTTP native declarations, 29 November 2026

The HTTP contract module is ordinary trusted Panackelty source. Compiler queries
consume it directly; a separate seed-built emitter produces the checked-in C
registry include. The VM builds from that include before regeneration, avoiding
a bootstrap cycle. Installed compilers retain embedded declarations and need no
new runtime contract file or source-language syntax.

The HTTP proof refreshes the v9 seed to
`5f177e93640295ffb06292fdec003b1cfab1fa1c1e0f211ae9f64142fde02210`.
Regeneration proves compiler fixed points and preserves the stdlib conformance
artifact (`dae3879804075aa6675ccbd510eb0499324888b86e1fb63abf525930ae28b409`).
The [proof record](../roadmap/records/native-contract-inventory.md) owns current
validation and migration status. Adding a native contract still requires a
compiler/VM rebuild and seed review; ordinary library changes outside the
compiler closure do not acquire that requirement.

## Shared directory-staging declarations, 29 November 2026

The shared module now includes 21 typed ordinary, typed async and legacy staging
contracts alongside the nine HTTP contracts. The v9 seed is refreshed to
`1782f10b15815aca747b50a5c52545c5b87e7dd921ea8f6eb37ebaf11861ed9d`.
Compiler fixed points and the unchanged stdlib artifact are verified. The seed
shrinks from 1,514,100 to 1,501,493 bytes. Ordinary and async staging fixture
artifacts are byte-identical to the preceding seed's output.

Registry regeneration explicitly rebuilds the VM after writing the include. This
prevents a same-timestamp incremental build from retaining the pre-generation
registry. The isolated extension proof exercises that complete build target.
The migration record and implementation PR own final acceptance evidence.

## Shared digest and gzip resource declarations, 29 November 2026

Twenty-one digest/gzip resource contracts now share compiler queries and C
registration. Pure one-shot hashing retains its existing declaration path. The
v9 seed is refreshed to
`6fabccd69a79166a5e2f70f23680d1267010065cb94884ae98b52b5b963cc8af`.
Compiler fixed points pass and the stdlib artifact is unchanged. Seed size falls
from 1,501,493 to 1,490,108 bytes; four ordinary/async resource and error-fixture
artifacts are identical to the previous compiler's output.

When migrating an operation used by the compiler itself, generate the replacement
include using the previously registered VM before removing handwritten C rows.
An intermediate VM missing digest operations cannot run the compiler/emitter.
The final freshness check rejects retained duplicate registrations.

## Shared bounded filesystem declarations, 29 November 2026

Six ordinary/async chunk-read, atomic-write and confined-link-read contracts now
share compiler queries and generated C registration. The v9 seed is refreshed to
`83e28ccc873aba05cdfbc05497cce1ffc98127124b563206cdf13faf38352596`.
Compiler fixed points pass and the stdlib artifact remains
`dae3879804075aa6675ccbd510eb0499324888b86e1fb63abf525930ae28b409`.
Seed size falls from 1,490,108 to 1,486,799 bytes. Six ordinary/async filesystem
artifacts remain byte-identical to the previous compiler's output.
The migration record owns validation and integration acceptance.

## Shared confined filesystem declarations, 30 November 2026

Six root-identity, confined-read and directory-overlap contracts now share compiler
queries and generated C registration. The v9 seed is refreshed to
`62a1509e9d2386df4dcaa0d70c448ab6bf49bf48cf0236147944143460ccb6fc`.
Compiler fixed points pass; the stdlib artifact remains
`dae3879804075aa6675ccbd510eb0499324888b86e1fb63abf525930ae28b409`.
Seed size falls from 1,486,799 to 1,483,299 bytes. Six ordinary/async filesystem
artifacts remain identical to baseline. The migration record and implementation
PR own full validation and integration acceptance.

## Shared general filesystem and host declarations, 30 November 2026

The combined 37-operation batch brings the shared inventory to 100 and extends
its schema with explicit owner lists and direct/composite results. The refreshed
v9 seed is `4a869ab8b8251107330ac129117b05b2610720aac5b74a2dca449bfc596fa440`.
Compiler fixed points pass. The stdlib artifact remains
`dae3879804075aa6675ccbd510eb0499324888b86e1fb63abf525930ae28b409`.
Seed size falls from 1,483,299 to 1,474,713 bytes. Twelve filesystem and host
artifacts retain their baseline bytes; 25 rejected calls retain their diagnostics.
The migration record
owns final full validation and integration acceptance.

## Shared pure values and legacy host declarations, 30 November 2026

The 27-operation batch brings the shared inventory to 127, with explicit purity
and direct Void and optional Path results. The refreshed v9 seed is
`a51021e30a9bc85649b8c73c32aeea9a85a92e128d73ee4d664ef5e6b6119d9b`.
Three compiler stages reach the same fixed point. The stdlib artifact remains
`dae3879804075aa6675ccbd510eb0499324888b86e1fb63abf525930ae28b409`.
Seed size falls from 1,474,713 to 1,467,165 bytes. Twelve filesystem and host
artifacts and 25 rejection diagnostics remain identical to baseline. The native
eprint operation retains its specialised non-Void value checking. The migration
record owns full local and hosted acceptance.

[PR #763](https://github.com/sproates/panackelty/pull/763) merged as
`1ff8bb27a17076c18d810f97c8fa6c46b4121198`.
[Integration acceptance](https://github.com/sproates/panackelty/actions/runs/46337196251)
passed all 17 Linux/macOS jobs and the aggregate check.
[Check](https://github.com/sproates/panackelty/actions/runs/46337193738) and
[bounded bytecode fuzzing](https://github.com/sproates/panackelty/actions/runs/46337193737)
also passed for that revision. No acceptance remains for this batch; GI#577 stays
open for compiler-owned, generic, State, closure and specialised networking work.

## Shared specialised native metadata, 30 November 2026

All 209 VM registry rows are now generated from trusted compiler declarations:
127 fixed signatures and 82 specialised metadata records. The latter preserve
compiler/runtime names, arity, purity, async classification, source visibility,
callback and dispatch while leaving specialised type and ownership checks intact.
The v9 seed is
`fa7e4b669a0b517cfbb9fde00e3ce36a4026015fcf1678b9b8f6df1d19af8a43`.
Three compiler stages reach the same fixed point; the stdlib artifact remains
`dae3879804075aa6675ccbd510eb0499324888b86e1fb63abf525930ae28b409`.
The seed grows by 12,799 bytes, from 1,467,165 to 1,479,964 bytes. Baseline and
candidate compilers produce identical artifacts from the same compiler source.
All 661 contract assertions, 2,314 binding assertions and native artifact oracles
pass. The migration record owns final local and hosted acceptance.

[PR #765](https://github.com/sproates/panackelty/pull/765) merged as
`f2279875996b9299c4dd6506515a6fc9816e60db`.
[Integration acceptance](https://github.com/sproates/panackelty/actions/runs/46472271430)
passed all 17 Linux/macOS jobs and the aggregate check.
[Check](https://github.com/sproates/panackelty/actions/runs/46472266588) and
[bounded bytecode fuzzing](https://github.com/sproates/panackelty/actions/runs/46472266242)
also passed for that revision. No acceptance remains for this batch. GI#577 stays
open for assessment of specialised type/ownership duplication and semantic
compiler rules.

## Final native-contract cleanup accepted, 30 November 2026

The GI#577 closure assessment identifies 39 remaining specialised wrapper grants
and eight argument-count tables. These now use shared metadata, with toolchain
identity preserved and no changes to specialised type/callback/resource checks.
The [assessment](../roadmap/records/native-contract-inventory.md) records the retained semantic boundary. Full local validation passed in 930 seconds, with 749 contract assertions and
3,991 module-binding assertions. Coverage retains 107 files, 79 sessions and 122
executions, with no new executable exclusions; all 88 integrity regressions pass.
Final hosted integration acceptance passed; GI#577 is complete.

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

## Decimal formatting development checkpoint

The formatting compiler integration refreshed the v9 seed to
`4966b413c9d30b5e049d54967efd123293f4104c187ca61ca207886e31ac2158`.
Stages 2–4 are byte-identical. Standard-library conformance remains
`dae3879804075aa6675ccbd510eb0499324888b86e1fb63abf525930ae28b409`.
The [delivery record](../roadmap/records/decimal-formatting-implementation.md)
tracks outstanding acceptance; this is not a release.

The public-worker branch builds its candidate compiler and typed writer with the
accepted seed. Its ordinary source runner and source-free saved artifacts execute
the first public scope/spawn/join example. This does not replace the accepted seed
or establish final v11 browser/cache/seed acceptance. Existing v10 worker adapters
remain covered by the focused worker route.
