# Panackelty compiler

This directory contains the compiler being implemented in Panackelty:

Call diagnostics retain primary callback-effect and generic-argument failures while
omitting dependent duplicates. Required checks, guard obligations and type evidence
are retained. See the [reporting boundary and focused evidence](../../docs/roadmap/records/primary-cause-diagnostics.md).

Map insertion propagates hole constraints between receiver slots and arguments.
After solving, it reports unresolved inputs and checks key restrictions revealed
by context. See the [implementation and safety evidence](../../docs/roadmap/records/map-context-inference.md).

When identity emission has already refused a function, nested guarded Map
arguments receive a source-level mismatch diagnostic. This failure-only reporting
does not turn deferred guard proofs into early checking errors. See the
[diagnostic correction](../../docs/roadmap/records/map-guard-diagnostics.md).

Named/default call binding preserves actual callback types until final generic
inference. It checks complete contextual types at the original argument evaluation
point to retain guard-fact validity. See the [correction and focused evidence](../../docs/roadmap/records/named-callback-inference.md).

The development launcher and direct compiler emit v11 for programs containing public scoped capabilities
and v10 for other standalone sources and resolved applications during integration. The launcher rejects a request for v9
output before touching the destination. The VM accepts v10 and v11 for checking,
execution and disassembly, including nested programs. Recompile saved v9
programs from source before using this toolchain.
The launcher sets `PANACKELTY_VM_PATH` to the absolute VM path. Direct compiler
calls need that setting to check or disassemble saved programs.
Library-only checks keep their existing semantic checks.

Whole-artifact lookup checks a supported v10/v11 header and digest. The typed writer uses its
own module snapshot. It never reads v9 body, code or source-summary entries.
Mapped builds regenerate source origins. Locate requires the same writer
as the original build and checks exact artifact, source and map bytes.
Typed inspection uses bounded native disassembly over standard input without
executing the inspected program.

The typed writer now has an internal mapped-artifact entry point. It retains
bounded instruction-origin ranges while lowering, then produces ordered
FunctionSources and emitted-name identities without changing artifact bytes.
Child origins take precedence over enclosing constructs; generated function
completion is labelled separately. A shared SourceMapView supports v9 and v10
serialization and lookup, preserving v9 sidecar bytes. typed_source_maps.panack
checks native listings against the captured dense instruction sequences.
Coverage joins typed expression ranges and branch positions to the verified
v10 instruction layout. Ordinary compilation retains no coverage probes.

Value ergonomics reuse existing representations. The parser lowers `??` to a
match with an internal Option check; the binder preserves the original payload
type for fallback checking. Direct calls validate callable types before using
owned invocation, with method identity taking precedence over callable fields.
Contextual record literals carry field labels until binding supplies a nominal
type. The binder saves fields in source order and constructs in declaration
order. Guarded-update proof examines the saved values' evidence; emission uses
only their saved locals. None of these forms requires a new VM instruction.

The [Readable Panackelty compiler batch](../../docs/internals/READABLE_COMPILER.md) records
the source-wide readability pass, behavioural protection and measurement limits.

- `types.panack` defines file-aware source positions and half-open expression spans, tokens, diagnostics, and
  their public `file:line:column: message` header rendering.
- `diagnostics.panack` adds numbered source excerpts and aligned carets from
  retained source snapshots, with deterministic tab and Unicode display and
  header-only fallback when no valid excerpt is available.
- `lexer.panack` tokenizes the complete Panackelty lexical vocabulary,
  normalizes terminating physical line breaks while preserving continued
  expressions, and reports positioned invalid-character and unterminated-string
  diagnostics.
Expression `LocatedExpr` wrappers carry `SourceSpan(start, end)`: both endpoints
refer to the original module and use Unicode code-point offsets with one-based
line/column coordinates. Ranges include delimiters and explicit generic arguments;
method lowering retains the written receiver/method range. Parentheses extend the
outer range without changing rendering or child expression ranges. Synthetic
unlocated expressions return `None` from `expression_span`. The separate module syntax metadata also retains top-level declaration/import
spans. Statement and generated-instruction attribution remain separate.
The emitter can retain these ranges through `compile_program_with_sources`.
Its sparse entries identify function-local instruction indices and distinguish
expression operations from lowered machinery. Missing entries mean unavailable;
there is no nearest-instruction fallback. Ordinary `compile_program` retains no
entries. Production sidecar serialization and validated public CLI lookup are
documented in `../../docs/guides/SOURCE_MAPS.md`.

- `parser.panack` contains the recursive expression AST and parser for literals,
  operators, calls, explicit named function references, owned receiver calls,
  retained namespace dot calls, field access, indexing,
  blocks, bindings, assignments, and
  optional local type annotations, including exhaustive value conditionals, optional
  `else` for `Void` conditionals, repeated `else if` arms with an optional final
  `else`, and `while` and `for` statements. Pattern matching supports variant payload bindings plus
  expression and block arms. Program-level parsing accepts quoted file-relative
  and extensionless logical import declarations and guarded type declarations,
  with complete nested generic and
  array type references. Generic record fields and enum variant payloads are
  parsed alongside pure and impure functions with scoped type parameters and
  optional explicit type arguments at direct and owned receiver calls. Project
  loading executes namespace declaration/import forms and qualified types,
  references and patterns through the identity-aware pipeline. The standalone
  raw parser remains available to focused syntax contracts. It preserves dot
  calls for namespace/value classification; value dots enter owned binding.
  String scanning balances interpolation braces and nested quoted text. Complex
  placeholders lower to expression bindings and scalar interpolation with original
  source locations; simple local interpolation retains its existing representation.
  Multiline preparation removes common literal indentation and normalises CRLF.
  Compound/postfix local updates reuse checked arithmetic and assignment.
  Named arguments retain their labels until declaration binding. Parameter
  metadata carries default expressions and destructuring fields through module
  summaries. Private pure default helpers are created in the declaring module;
  body checking saves supplied arguments in written order and calls only omitted
  defaults afterwards. Destructuring lowers to one source binding and ordinary
  field reads. Generated argument blocks preserve explicit-await checks.
  `indexed_program` retains declaration order while
  building separate type/record/enum/function indexes and variant metadata.
  Construct programs through this factory, including synthetic test ASTs.
  Module combination rebuilds indexes; checker lookups preserve last-match
  behavior even for malformed declarations inspected before resolver rejection.
  Native Map operations still scan linearly; the optimisation removes repeated
  interpreted traversal, not all lookup cost.
- `resolver.panack` collects top-level functions and constructors, validates
  conflicts with built-ins, and resolves lexical names across functions,
  blocks, loops, conditionals, and pattern arms. Its pure module-graph boundary
  accepts source units already held in memory, walks the units reachable from
  an entry module, detects missing, duplicate, and cyclic graphs, and resolves
  their combined namespace without performing file I/O. Plain `name = value`
  introduces an immutable local only when no local or parameter is visible;
  explicit declarations retain the no-shadowing rule.
- `module_bindings.panack` builds per-module declaration/import inventories from
  `ParsedModule`, with visibility, declaration spans, tagged package/module/name
  identities, enum ownership and private/ambiguous export lookup. The loader
  retains these before combination and builds a name-to-declaration index for
  signature resolution. This avoids rescanning each module's full AST for every
  nominal type lookup. Collected bindings retain duplicate/reserved-name diagnostics
  with their declaration/import snapshots. Repeated resolution reuses that result
  only when both snapshots still match, including source positions; raw or changed
  bindings validate normally. This is per-compilation memory, not a disk cache.
  The loader separates physical source paths from relative
  semantic identity and passes declaration origins into resolver diagnostics.
- `project_model/` owns package manifest records, parsing and the strict
  schema-1 resolved-project descriptor shared with the independent package
  tool. The compiler consumes only the descriptor; it does not resolve locks,
  acquire packages or interpret archives. It still treats the descriptor as
  untrusted and checks physical package-root identity and source containment
  while loading.
- `module_resolution.panack` resolves an explicit binding graph with namespace and
  selective imports, original-identity re-exports, enum selectors and qualified
  functions/types. It validates missing/private/conflicting imports and cycles,
  sharing completed graph nodes across diamonds. Raw use traversal distinguishes
  namespace receivers before owned binding. Lexical values, including the name declared
  after `where` in a guard, may shadow namespace aliases. Selectively imported
  declarations still reject value collisions; type binders still reject all
  import collisions. The raw-use traversal tracks lexical value scopes, including
  values sharing an enum name or an import basename.
  Invalid lexical scopes return no misleading reference identities. Core reserved
  names remain for later checked resolution. Expression use spans are exact;
  Match-arm diagnostics point to the arm pattern. Declaration-signature type
  references retain parser spans, so invalid record fields, enum payloads,
  guarded-type bases, and function parameter/results point to their type tokens.
  Body-local type annotations and explicit call type arguments retain parser
  spans; invalid types, unsupported explicit arguments, and argument-count
  errors point to the corresponding type token, including receiver calls.
  Guard helper calls retain their declaration identity, so public guards cannot
  expose inaccessible declarations.
  The guard resolver does not itself integrate checked body/effect/emission identities. `parse_program_complete` retains the legacy single-program boundary;
  project commands use the complete checked identity pipeline.
- `module_signatures.panack` resolves staged declaration signatures to tagged core,
  nominal, binder-position parameter and callable-effect identities. Original-ID
  public reachability validates nested fields/payloads/parameters/returns and
  guard dependencies. Public reachability stops resolving further re-export
  routes once one route is proved; full graph validation still diagnoses invalid
  imports independently. Generic substitution cannot capture another declaration's
  parameters. `LoadedProject.module_signatures` retains the valid contracts for
  body/effect/emission/tooling migration. The loader
  prepares contracts across the graph before binding function bodies;
  all project programs use both passes. Graph scans are not yet indexed.
- `body_model.panack` owns checked-body records, identities and evidence types.
  `module_bodies.panack` re-exports the established names for existing consumers.
- `intrinsic_contracts.panack` owns shared intrinsic argument/evidence construction
  and State call checking. HTTP/TCP/State use neutral helper names. It receives
  value-compatibility checking explicitly as a pure callable and depends on
  `body_model.panack`, never on the main body checker. Callers validate arity
  before the shared argument checker indexes matching child/input lists.
  Nominal/resource traversal lives in `body_types.panack`; general inference
  remains in `module_bodies.panack`.
- Body checking has four supporting owners. `body_types.panack` handles signature
  lookup, compatibility, joins and resource-type traversal. Its `body_signatures`
  builder pairs an exact ordered signature set with immutable name buckets.
  The loader and typed preparation each build one index after collecting their
  complete signature set, then share it through guards, bodies, effects and
  derived contexts. Lookup compares full declaration identity within a bucket
  and preserves last-match selection. Standalone array-taking checking APIs
  build their own index for that call; indexes are not retained in body caches.
  `body_evidence.panack`
  contains read-only evidence visitors, including traversal into anonymous bodies.
  `body_domains.panack` owns guard conversion and flow-fact reasoning over checked
  values. `body_calls.panack` checks already-bound core calls and constructs their
  argument and callback evidence.
  Dependencies flow from calls to domains/types/evidence, and from domains to
  types. None imports the orchestrator. The expression/statement binding recursion
  stays together in `module_bodies.panack`, which re-exports established public
  names so consumers retain their imports. Source-body decisions are unchanged.
- `module_bodies.panack` retains structural bodies with original declaration/core
  targets, lexical binder paths, source spans and tagged local/callable types. The
  explicit explanation load can also retain proof-bearing guarded conversions;
  ordinary body checking leaves that evidence empty.
  It checks literal/local/annotation/direct-call/explicit-generic/return types,
  scalar operators, control flow, arrays, record/variant construction, fields,
  exhaustive variant patterns, inferred generic functions and known iterable/index types.
  Interpolation references retain ordered local IDs. Invalid, deferred and
  checked-subset statuses preserve numeric and callable compatibility without
  implying effects or execution readiness. Deferred spans distinguish
  unresolved expression holes, guard proofs and core operations
  outside the checked call subset from successful identity-type checks. Expression-owned holes never
  become declaration identities or rigid type parameters. Bound nodes retain
  contextual constraints for one final whole-body solve, preserving shared local
  evidence across calls/statements and rejecting contradictory/recursive solutions.
  Inferred locals cannot borrow later return evidence or hide behind unrelated
  deferred proofs. Even zero deferred spans does not certify
  effects or executable code. `LoadedProject.module_bodies` supplies the new
  consumer boundary; project emission consumes these checked identities. The obsolete full-module raw walk is
  removed from production; its low-level contracts use a test-only adapter.
- The staged body checker validates identity-bound contracts for indirect
  callable invocation, `len`, array `first`/`ends_with`/`sort_by`, `map` and
  `reduce`, array append/concat, and Map/Set receiver operations. Reserved core
  aliases resolve to the original core declaration identity, so a same-named
  application function cannot replace the method contract. Argument arity and
  types and result types are checked for this subset. `module_effects.panack`
  consumes the checked graph to validate pure, ordinary and async call/await
  boundaries, including callable values and imported declarations, while
  retaining local explanation evidence. Checked identities and effect legality
  still do not certify emission or executable namespace readiness.
- `expression_contracts.panack` shares exact scalar arithmetic result rules and
  string decoding/interpolation parsing between the bound checker and legacy
  checker/emitter. These contracts are a selectable public module API for the
  staged namespace migration. Nominal comparison remains tagged and is not
  rendered to names.
- `checker.panack` exports the checked type shapes and shared expression/program
  checking contracts consumed by the purity, signature, body and emission passes.
- `module_signatures.panack` resolves declaration signatures through explicit
  binding identities and exports the checked signature contracts for body and
  emission passes.
- `purity.panack` selectively imports checker, parser, resolver and lexer APIs,
  then exports the frontend effect checks consumed by emission and loading.
- `checker.panack` validates type references and generic arity, checks the full
  expression and statement AST, infers local bindings and generic constructors,
  checks generic function bodies with abstract parameters and resolves complete
  call substitutions from explicit types or all value arguments,
  rejects unresolved inferred locals at their declaration, merges nested
  constructor/array type evidence, preserves fixed binding types,
  verifies effect-bearing callable types, indirect invocation, functional array
  operations, collection built-ins, and type-directed Map/Set method aliases,
  exhaustive matches, joins control-flow
  result types, and proves the supported guarded assignments and safe natural
  subtraction facts. It accepts either one parsed program or an already-loaded
  module graph. The explicit query additionally retains subtraction decisions
  and lower-bound guard origins; ordinary checking retains no evidence.
- `purity.panack` completes the frontend by walking guarded-type predicates and
  pure function bodies, including nested blocks, branches, loops, matches, and
  call arguments. It rejects calls to impure built-ins, user functions, and
  callable values and retains inferred callable signatures through local, loop, and pattern scopes.
  It exposes complete single-source and already-loaded-module frontend entry
  points.
- `emitter.panack` defines the typed bytecode IR and lowers the complete AST to
  deterministic VM instructions, erasing generic type arguments into one ordinary
  function body per declaration, including indirect calls and the iterator
  lowering for persistent array `map`/`reduce`. It computes absolute control-flow targets
  while using persistent arrays, allocates compiler temporaries independently
  per function, and exposes differential disassembly and opt-in instruction-source
  boundaries. Both paths emit identical executable bytes; source tables undergo
  the same core-function pruning as the instruction table.
- `loader.panack` is the effectful project boundary. It resolves quoted paths
  relative to their importer, `project/` paths from the entry directory, and
  `stdlib/` paths from the active toolchain. It confines standalone imports to
  the entry directory, rejects symlink traversal, and supports an explicit
  `PANACKELTY_BOOTSTRAP_ROOT` for isolated compiler-stage builds. It loads each
  module once, retains ordered source snapshots, and supplies the identity graph
  to staged checking and emission. `LoadedProjectSources` separates fresh source
  discovery/parsing from `check_project_sources`, without changing ordinary
  loading or confinement requirements.
- `module_reuse.panack` computes conservative body-reuse eligibility from exact
  source snapshots and transitive import edges. The loader exposes
  `check_project_sources_reusing` with an explicit session-local snapshot;
  signatures, guards, global effects and final emission stay fresh. See the
  [checked-module trial](../../docs/history/performance/COMPILER_MODULE_REUSE_TRIAL.md).
- `compilation_cache.panack` owns the opt-in private local cache for successful
  check/compile/run artifacts. It fingerprints exact source snapshots, resolved
  project descriptors and toolchain bytes; hits skip checking/emission, never
  program execution. Tooling modes remain fresh. See the
  [unchanged-compilation trial](../../docs/history/performance/COMPILER_UNCHANGED_REUSE_TRIAL.md).
- `module_cache.panack` stores one bounded typed snapshot per application.
  Transitive input keys determine reuse. The compiler verifies replayed bytes
  before publication and rebuilds incompatible entries. See
  [persistent reuse](../../docs/internals/COMPILER_PERSISTENT_REUSE.md).
- `module_emission.panack` lowers fully identity-checked bodies and canonical
  function/type/variant identities to deterministic private names. Entry `main`
  remains the launch point; imported `main` functions are internalized. The
  emitter preserves the existing version-9 bytecode format.
- `source_maps.panack` owns canonical optional sidecars and exact local replay
  validation, portable identifiers, identity-qualified function selection,
  bounded file comparison and location rendering.
  It never decodes foreign map paths or lengths. See the
  [source-map contract](../../docs/guides/SOURCE_MAPS.md).
- `explanations.panack` presents opt-in inferred-local types, array/conditional/
  match type joins, subtraction decisions, guarded-conversion proofs and effect boundaries retained by the
  checker, using loaded source snapshots. Inferred locals show the checked
  initializer type and source expression; incomplete types remain unavailable.
  See the
  [explanation contract](../../docs/guides/COMPILER_EXPLANATIONS.md).
- `driver.panack` implements `check`, `compile`, `run`, `disasm`, `locate` and
  `explain` for source and version-9 bytecode. Staged checked programs use
  identity emission for check/run/compile, validated `locate` and identity-
  qualified `explain` selection. Coordinated source/seed migration remains
  slice 8.
  Usage output is asserted by
  [the compiler-skeleton transcript](../../tests/functional/cases/compiler_skeleton/expected.stdout)
  for both source and saved-bytecode execution; update and check that fixture
  when changing the help text.
- `main.panack` is the executable self-hosted compiler entry point.

The public frontend, backend, project loader, and driver live here and execute
from the audited compiler seed on the native VM. The stage-0 implementation
and its implementation-only tests are retired. This directory contains only
Panackelty implementation sources and
documentation.
Direct lexer, parser, resolver, type-checker, and purity contracts live in
`tests/runner/compiler_{lexer,parser,resolver,checker,purity}_unit.panack`. These import the implementation
modules and use `stdlib/testing`; `make unit` and `make check-compiler` run
them on the native VM. The parser probe has 202 assertions, preserving all 192 original expanded
expectations and covering chained conditionals; the resolver checks 26 source and
module-graph assertions, including exact positioned diagnostics. The checker
and purity probes keep all 31/10 source expectations and 3/1 module contracts.
The fixed-expectation audit is in
`tests/ORACLE_REPLACEMENT.md`.

The pure backend boundary is:

```panackelty
pure compile_program(program: Program): BytecodeProgram
```

Both frontends infer `Rat` from integer division and `Unit` from `()`. Empty
parentheses lower to the pure internal `$unit` call, so no new AST variant or
constant tag is needed. Rational conversions use owned methods.
Compiler byte packing uses `quotient` explicitly under bytecode 8.

The checker reserves opaque `Path`, `Duration`, and `Instant` types and checks
their builtin signatures. The purity checker rejects `instant_now` inside pure
functions. These operations lower to ordinary verified calls; they do not add
bytecode constants or expose record constructors.

Both frontends register the typed filesystem, process, sleep, and checked-decoding
services with identical signatures and effects. These calls lower through the
existing named-call ABI; their record and enum definitions live in the stdlib.

The remaining direct compiler contracts now run in
`tests/runner/compiler_contracts_unit.panack` (250 assertions) and
`tests/runner/compiler_integration_unit.panack` (133 assertions), under both
`make unit` and `make check-compiler`. They cover emitter instructions, diagnostic
rendering and source snapshots, loader/imports and driver commands, generics,
inference, types and host boundaries. The probes use fixed expectations;
their provenance is recorded in
`tests/ORACLE_REPLACEMENT.md`. Seed regeneration uses verified self-hosted stages.


Async declarations carry a separate AST effect flag. Await uses a unary AST node
whose operand must be a call; emission rewrites only that call's final invocation,
leaving argument calls unchanged. The effect pass checks ordinary, pure and async
contexts, including inferred callable targets. AsyncFn never coerces to Fn/PureFn.

## Explicit control flow and checked Results

The parser lowers checked Result extraction to ordinary exhaustive matches.
Conditional patterns expand their mismatch arm against the resolved enum, so
unimported alternative variants retain their declaration identities. Internal
unary markers represent explicit returns, loop exits and conditional loops;
source code cannot spell those operators. Existing recursive traversals retain
their operands, captures, effects and source locations.

Body contexts carry the nearest function result and loop nesting. Internal
completion evidence lets a terminating branch join a value-producing branch
without introducing a public `Never` type. Conditional loops invalidate assigned
guard facts before checking an iteration. Their mismatch handlers use the outer
loop context.

`completion.panack` proves process termination through resolved, directly
analysable wrapper declarations. Recursion, unknown callable values and wrappers
with local bindings or loops remain conservative. Declaration summaries retain
these wrapper bodies solely as completion evidence; ordinary body checking still
requires complete modules. Transitive source hashes invalidate cached callers
when wrapper behaviour changes.

Emission uses existing return and jump instructions. Loop exits discard pending
expression operands above their loop's entry depth. Conditional-loop success
arms resolve their own exits before mismatch handlers are emitted in the outer
context. No VM opcode or exception mechanism is added.

## Implicit core loading

The project loader loads bundled `core.panack` once, then checks module declarations,
bodies and effects before emitting executable code. Owned calls carry selected
declaration identities through emission. The parser never rewrites receiver dots
to global calls. Value dots enter the owned-call binder after namespace/value classification.
The parser rejects the former arrow syntax. Lexical values shadow
namespace aliases, and lookup failures never cross that boundary. Only designated toolchain declarations may name implementation
primitives. The emitter prunes unreachable owned core algorithms. Raw backend
test helpers accept explicit AST operations; they do not establish public source
acceptance.

## Mutable guard facts

The checker invalidates bounds for assigned locals across statements, nested
expressions and loop iterations. Compound expressions conservatively discard
incoming bounds for every local they may write; fresh branch/loop guards can
restore facts. Direct guarded decrement remains valid because its RHS is checked
before the assignment kills the old fact. Regression fixtures named
`fact_mutation_*` cover stale subtraction and guarded-type proofs, nested writes,
loop-carried changes, fresh facts and unrelated bindings. No new explanation
command or relational constraint solver is introduced by this repair.

The mutation regression suite also covers upper bounds, false branches,
short-circuit writes, declaration initialisers and match subjects. A 48-case
matrix pairs stale-proof rejection with freshly guarded acceptance and actual
VM execution against hand-calculated results. Existing public CLI failure tests
exercise `check`, `compile`, `run` and `disasm` for the mutation fixtures and
verify failed compilation leaves no artifact.

## Retained effect decisions

`purity.panack` runs a single shared traversal in ordinary and explanation modes.
`CheckedEffects` returns unchanged diagnostics plus opt-in `EffectEvidence` for
local calls and await constraints. Ordinary compilation runs the pass only after
successful type checking. Explanation queries can select type-valid functions
after a sibling body error, using global declaration validity and per-function
status from `CheckedProgram`. Global frontend failures suppress recovery; invalid
bodies yield no effect records. The shared frontend/loader helper preserves original
type diagnostics, exposing recovered violations only as local evidence. Function names are attached
at definition boundaries; type guards retain diagnostics without function evidence.
The explanation renderer consumes these decisions and loaded source spans, never
reconstructing effects from diagnostic text. See
[the explanation contract](../../docs/guides/COMPILER_EXPLANATIONS.md) for local-versus-global
status, declared callable effects and unsupported transitive/runtime questions.

### Executable-source inventory

`source_inventory.panack` walks retained original syntax and serializes versioned
source eligibility independently of emitted instructions. `inventory` and
`inventory-check` use explicit roots, exact compiler/artifact/source identities
and local replay. See [the contract](../../docs/reference/SOURCE_INVENTORY.md).

## Type-owned methods

The parser retains `DotCallExpr` until namespace/value classification. Value calls
normalize to the internal `OwnedCallExpr` binder node; that node has no separate
source spelling. The lexer recognizes the former arrow token only so the parser
can issue an explicit rejection diagnostic. Receiver, argument and explicit type
argument spans remain attached to the call. Each method has
`OwnedMethodSyntax` metadata alongside its source declaration. The implementation still uses `$owned$Owner$method` function identities
as an internal signature/emission bridge, never to select a method.

Declaration collection attaches `OwnedMethodIdentity` (canonical owner identity
and source method name) to the binding. Each module has a separate owner/method
index. Lookup first selects the original package/module identity, then the owner
and method; aliases and re-exports cannot change that identity. Ordinary function
and import lookup excludes methods. Checked signatures and call targets retain
that same binding, including visibility and effects.

`module_resolution` visits the receiver and arguments without global lookup for
the method name. `module_bodies` binds the receiver once, selects its method,
checks visibility, and passes the bound receiver into the shared argument checker.
Emission uses the selected declaration and ordinary VM calls. It performs no
second method lookup and adds no opcode or runtime dispatch table. Diagnostics
use source names such as `Fruit.apple` rather than internal bridge names.

The parser's project-route gate uses explicit method metadata and owned-call
nodes. Legacy visitors reject an unresolved owned call; ordinary dot lookup and
field access are unchanged. Scope and limitations are in the
[specification](../../docs/reference/SPEC.md#type-owned-methods-bounded-proof-of-concept).

The P03 `owned_server_map` functional project verifies that Server-owned `get`
and `put` coexist with the existing Map dot-call path, including inside Server
methods. Import aliases, facade re-exports and an unrelated same-named Server
retain separate owner identities. This is a numeric dispatch regression, not an
HTTP server implementation. Collection arity diagnostics render the actual
argument count, including the receiver, rather than an interpolation placeholder.

P04 adds explicit implementation binders to `OwnedMethodSyntax` and retains every
`OwnedImplementationSyntax` header on `ParsedModule`, including empty blocks. Flattened
function signatures retain implementation binders before method binders for the
existing signature/emission bridge; source explicit arguments address only the
method suffix. Signature checking validates local record/enum ownership after
all declarations have been collected, uniform owner arguments, binder uniqueness
and implicit self. The body binder obtains implementation substitutions from the
checked receiver and fixes them before inferring method parameters. Expected
result constraints can solve remaining holes; unresolved owned-call substitutions
fail the existing identity-emission gate.

Option and Result use their canonical toolchain declarations for method lookup,
while retaining their existing `SignatureCore` representation. Core namespace
staging no longer prevents loading the entry module. Core owned methods use
checked identity emission; the unmigrated core helpers retain their bootstrap
lowering. The isolated `owned_generic_core` compiler-driver fixture exercises
this route without migrating production stdlib methods ahead of P08.

P05 introduces `MethodOwnerIdentity`: nominal declaration identities and
registered built-in family tags are separate variants. `builtin_owner_arity`
is the closed registry; `builtin_owner_module` identifies the toolchain package's
exact `core.panack`. Signature checking requires that identity even for empty
built-in impls. The loader already assigns toolchain identity from its configured
stdlib root, independently of user package names. Built-in lookup checks both the
selected module and retained method metadata, with no ordinary-function fallback.
Array source spelling retains its syntax span while `[T]` and `Array[T]` share the
Array family key. Option/Result remain nominal core declarations. Intrinsic tags,
production core migration and callable ownership are later packets.

P06 adds `owned_intrinsics.panack`, the closed operation-ID and signature registry.
Only designated core binding collection injects these declarations. Checked owned
calls retain the selected declaration through specialised primitive checks and
emission; emission selects a primitive from the typed ID, never from the receiver
method spelling. P12 removes the legacy dot/global dispatch paths.

P07 adds owned array `map`/`reduce` and effect-specific callable `call` identities.
Callable registry signatures are family schemas; the checked receiver supplies
arity and concrete argument/result types. Intrinsic IDs select existing lowering
only after owned lookup, and synthetic signatures carry pure, ordinary or async
effects. Source impl methods preserve their async declaration flag. The
[P07 report](../../docs/design/type-owned-dispatch/p07-callable-effects.md) records
callback/effect rejection tests and exact HTTP-shaped handler execution.

P08 moves source core operations into impl blocks and canonical PathError and
DurationError declarations into core. Their old modules re-export the same types.
Path intrinsic checking shares canonical error lookup with duration checking.
All source modules use checked identity emission. Ordinary source functions
cannot reach internal primitives; designated toolchain declarations have closed
identity-based grants. Private core emission names preserve reachability
pruning for owned algorithms. See the
[P08 report](../../docs/design/type-owned-dispatch/p08-core-methods.md).

## Owned caller migration on next

Compiler and bytecode implementation callers use owned dot methods after
GI#525 P14. P12 removes the compatibility frontend and receiver wrappers.
Internal operation strings and VM primitive identities are not caller APIs.
See the [P11 report](../../docs/design/type-owned-dispatch/p11-remaining-callers.md)
for seed evidence and the exact retained test-input boundary.

When adding a production compiler module, update
`tests/source_coverage/manifest.json` and review the associated policy digests.
Run `node --test tests/source_coverage/manifest.test.cjs tests/source_coverage/policy.test.cjs`
before integration. These quick inventory/policy checks are separate from
`make check`; passing the full product suite does not establish manifest completeness.

Standalone and resolved application commands can validate a successful source-input ledger
before invoking the loader. `compilation_cache.panack` rereads bounded source and
toolchain bytes and verifies the existing whole-artifact key; a miss returns to
normal loading. Projects first validate their current resolved descriptor and
read each source through its owning physical package root; rich tooling retains
its current path.
See [persistent reuse](../../docs/internals/COMPILER_PERSISTENT_REUSE.md#standalone-unchanged-build-fast-path).

After a standalone input-key miss, the loader reads complete sources before
the compiler selects reusable modules.

The async stdlib module paths use the existing logical-import hierarchy. The
parser allows the reserved `async` token as a path segment. Closed primitive
grants, signatures and effect checks cover `time/async.now` and
`environment/async.get`; both require await and remain impure. Diagnostics for
ordinary clock/environment calls in async functions point to these imports.

## Shared native declarations

`native_contracts.panack` owns 127 fixed contracts: nine HTTP-streaming,
21 directory-staging, 21 digest/gzip resource, 30 filesystem and 19 console,
process, clock, environment and async host operations, plus 27 pure-value and
legacy host operations. Each records inputs,
a direct or fallible result, purity and ordinary/async effect, explicit canonical
stdlib module/function owner pairs,
C callback/dispatch, lifecycle and platform family. Resolver, checker, purity,
bindings and body checking query this leaf module. Their toolchain-package checks
still protect source ownership; applications cannot declare a native operation.

`NativeSpecialisation` records metadata for the other 82 VM operations: canonical
compiler and runtime names, arity, purity, async classification, source visibility,
callback and dispatch. These operations retain compiler-owned type and ownership
rules, including generic collections, State, closures, HTTP/TCP callbacks and
nested execution. They never enter the fixed-signature body checker. The three
virtual call/map/reduce operations have no VM registry row and remain compiler
instructions. Lowered method and transport aliases keep their existing visibility.

When adding a declaration to `value_native_specialisations`, include its
compiler name in `value_native_candidate`. This filter skips building the
value declarations for unrelated names. The declaration still determines
the result. The native contract suite checks that every specialised name
returns the complete declared record.

`native_registry.panack` validates these trusted declarations and emits the C
registry include for all 209 operations. The original row order is preserved
because VM lookup is linear. Run `make native-registry-write` after editing them; the target
rebuilds the VM after emission. When moving existing handwritten rows, generate
the replacement include with the previously registered VM before deleting those
rows, so the emitter retains the operations it needs. Rebuild the compiler and
refresh the seed. `make native-registry-check` rejects
stale output and residual duplicated declarations. The checked-in C include lets
a clean native VM build run before the seed-built emitter is available.

This schema covers pure and impure operations with direct or `Result` outputs,
including direct `Void`. Its closed type vocabulary includes `[Path]`, `[Str]`,
`Option[Bytes]`, `Option[Str]` and `Option[Path]`; it is not a general type parser. Multiple wrappers, including
testing helpers and owned methods, retain exact module/function grants.
Pure hashing, UTF-8 decoding, byte slicing and path/time value operations retain
their pure effect. Legacy I/O and process exit remain impure. CPU-resource callbacks and scheduling remain distinct
from filesystem and HTTP dispatch. Confined reads and root-identity queries
retain their dedicated async dispatch; directory-overlap checks use the general
filesystem scheduler. Existing nominal root-identity/read types retain their
canonical declaration identities. It adds no generic native declarations, new
resource kind or dynamic loading.
Runtime value/owner checks, permissions, cancellation and platform errors stay
in the VM. See the [migration and proof](../../docs/roadmap/records/native-contract-inventory.md).
