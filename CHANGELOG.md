# Changelog

Notable changes to Panackelty are recorded here. Preview releases may change
source syntax, checking behavior, standard-library APIs, and bytecode as described
in `docs/releases/RELEASE_POLICY.md`.

## Unreleased

## 0.1.0-alpha.20 - 2026-12-29

This release adds opt-in source-aware runtime diagnostics and supports the
separately released VS Code extension 0.3.0. Bytecode remains v10.

- Run source files, saved bytecode or projects with `panack run --source-errors`
  to report source locations for supported runtime failures. Reporting is bounded,
  uses a private channel and preserves ordinary program I/O and exit behaviour.
  Ordinary `run` remains unchanged; there are no new exceptions or debugger.
- Support the extension's `Run with source diagnostics` command and clickable
  workspace locations. Extension 0.3.0 publication follows the supporting toolchain;
  it is not part of the native archive.
- Distinguish certificate/trust failures as `HttpError.TlsVerificationFailure`
  in both HTTP client facades and streams. Migration: exhaustive matches on
  `HttpError` need this new case; applications may handle it alongside their
  existing TLS failure case. Package downloads now give a specific trust diagnostic.
- Establish subprocess groups in the parent, with child acknowledgement, to remove
  the competing setup race while retaining cancellation and descendant cleanup.
- Reduce duplicate application admission checks, reuse compilation across costly
  HTML validation suites, and improve nightly process/crawler diagnostics.

The independent HTTP server remains 0.1.0 with its retained alpha.18 runtime.
This release does not add language ergonomics, parser/crawler features or
concurrency APIs. Native-only runtime reporting is not a new browser capability.
Native archives and the signed/notarised macOS installer are published. Browser
0.6.0 pairs with this release; native-only diagnostics remain unavailable in WASM.

## 0.1.0-alpha.19 - 2026-12-24

This native maintenance release fixes downloading independent HTTP server
releases from GitHub. Alpha.18 introduced command ownership but rejected the
signed redirect used by the public asset service.

- Allow the signed asset redirect for checksum-verified official HTTP updates
  and repair. Generic package URL restrictions remain unchanged.
- Correct publication receipt validation for GitHub's temporary draft asset URLs.
- Keep the compiler, VM, bytecode v10, standard library and HTTP implementation
  unchanged. HTTP server 0.1.0 retains its exact alpha.18 runtime requirement;
  retain or install that runtime before selecting it with the corrected manager.

Fresh native archives and the signed macOS installer receive focused acceptance,
reusing the recorded checks for unchanged components. Browser and website pins
are not changed by this release.

## 0.1.0-alpha.18 - 2026-12-23

This small toolchain release enables independent updates to the HTTP directory
server. The language, compiler, VM, bytecode v10 and standard library are unchanged
from alpha.17.

- Keep using `panack http-server`. The bundled server remains the default;
  selecting an official independent release is an explicit update.
- Repair, roll back or remove an independent HTTP selection. Online repair can
  reconstruct lost payload copies from the original published source and retained
  runtime, admitting the result only when it matches the original installed pin.
- Refuse toolchain migrations that would lose support for an active independent
  HTTP selection. Ordinary applications cannot take ownership of this command.
- Provide a separate HTTP publication workflow with Linux and macOS acceptance.
  An independent HTTP release must still be published before online updates are
  available; this toolchain release does not itself publish one.

Existing alpha.17 programs and bytecode remain compatible. The browser stays on
alpha.17 because none of its implementation changes. Native archive and macOS
installer acceptance is recorded separately from the reused alpha.17 core tests.

## 0.1.0-alpha.17 - 2026-12-22

Alpha.17 makes Panackelty more useful for building tools and makes those tools
easier to develop, share, install and run.

### Language ergonomics

- Follow successful Result values with `<-`, discard success while propagating errors with `or return`, or recover explicitly with `or problem { ... }`. Cleanup remains ordinary explicit code; no exceptions or finally blocks are introduced.
- Use lazy `Option` defaults with `??`, conditional pattern blocks and pattern loops, and explicit loop exits. Missing input and failed operations remain distinct typed cases.
- Construct records from context, use field shorthand, update records and destructure values. Call function values directly, use named arguments and parameter defaults, and update mutable numeric/string locals with the supported compound operators.
- Write multiline strings and interpolate expressions. Exact decimal formatting is available within interpolation. The ergonomics guide explains the complete syntax and migration advice.

### HTML, crawling and useful programs

- Parse and query HTML through a reusable document API, with selector escaping, extraction helpers and bounded recovery. Use complete examples for links, products and nested sections.
- Crawl through a separate library with bounded concurrency, rolling scheduling, routes, processing identity, redirect handling, scope policy, robots.txt, per-site pacing and retries. Structured results preserve partial progress and actionable failures.
- Parse JSON through the public standard library with exact numeric values, including decimal and exponent notation.
- Follow practical guides for typed HTTP services, recursive file discovery, subprocess handling and a small build tool, alongside the language and concurrency guides.

### Workers, compiler and runtime

- Run native-owned cooperative workers through the supported HTTP and crawler APIs, with explicit ownership, snapshots, cancellation and bounded delivery. This does not expose general-purpose task creation or promise multicore execution.
- Emit and verify typed bytecode v10. Retained compiler and VM optimisation work reduces typed compilation costs and reuses unchanged compilation work; performance depends on the workload.
- Reuse unchanged application projects before parsing when compilation caching is enabled, including `check --incremental` and `compile --incremental`. Dependency contents, resolved descriptors and physical package roots are still validated.
- Consolidate native-interface contracts and strengthen validation and engineering checks while preserving explicit effects and resource ownership.

### Installation and applications

- Set up the command path automatically through the supported installer flow. Supply a signed, notarised macOS arm64 Installer package alongside the release archives.
- Use one `panack` command to create and run projects, add dependencies and prepare projects automatically. Run the bundled directory server through `panack http-server`.
- Publish application archives and install tools from an archive, Git or a local directory. Run installed tools by name, update, repair or roll them back, and clean up retained revisions.
- Discover, acquire and select exact toolchain versions, with migration, retained runtimes and explicit interrupted-invocation recovery.

### Compatibility and known limits

- Native targets remain Ubuntu 22.04+ x86-64 and macOS 15+ Apple silicon. Use matching compiler, VM and standard-library files. Alpha.17 accepts only v10 bytecode: recompile v9 and older artifacts from source, or retain their original toolchain.
- Alpha.16 predates the new management protocol. A second compatible published manager version is not yet available; cross-version interoperability must be reported separately from local rehearsal evidence.
- Managed-tool startup is accepted as an alpha.17 limitation. Separate warm-cache runs recorded tiny-tool medians of 0.41 and 0.49 seconds and asset-rich medians of 0.52 and 0.91 seconds. These are whole-invocation observations, not upper bounds or portable promises.
- The first HTML parser/crawler version is functionally accepted with documented conformance and resource limits. Comparability with Beautiful Soup on matched performance workloads remains unmet; further optimisation is deferred.
- The browser compiler, VM and library must be promoted together before the complete website rollout. Native host capabilities remain unavailable in the browser.

## 0.1.0-alpha.16 — 2026-11-28

### Functions, closures and shared State

- Define anonymous functions beside their use, with contextual parameter types and pure, ordinary or async effects. Invoke stored functions with `call`; named function values retain `@name` syntax.
- Retain immutable values in closures, including HTTP/TCP callbacks. Mutable-variable and native-resource captures are rejected with source-aware explanations. `panack explain` exposes capture decisions and binding origins.
- Share changing values through `stdlib/state` or `stdlib/state/async`. Create and read cells, or update them atomically using a pure callback. Updates run once; cancellation before commit preserves the previous value, while cancellation after commit does not undo it.
- Add standalone counters and equivalent closure/contextual HTTP services reporting request count and monotonic uptime, with explicit clock-failure and counting semantics.

### Standard library

- Provide consistent ordinary and async module paths, including `stdlib/time/async`. Async functions can read the clock and use the supported environment, console, process, filesystem, digest, gzip and network APIs through explicit `await` calls.
- Add bounded async console input, subprocess input handling, incremental SHA-256/gzip operations and filesystem staging/confined operations. Preserve typed failures, ownership and cancellation rules.
- Organise the public library around canonical module paths and documented domain error types. Follow `docs/guides/STDLIB_MIGRATION.md` when updating imports and callers from alpha.15. The website provides module API references and concept/cookbook guidance.

### Compiler and VM performance

- Reuse successful work across separate `panack compile --incremental` and `panack check --incremental` invocations through a managed persistent cache. Validate dependencies and invalidate affected work after changes; ordinary uncached commands remain available.
- Reduce repeated compiler preparation, name resolution, checking and emission work. Optimise VM callable/local lookup, argument handling, collection access, strings and immutable values without changing the bytecode version (v9).

### Compatibility and supported systems

- Native archives support Ubuntu 22.04+ x86-64 and macOS 15+ Apple silicon. The runtime uses libcurl, OpenSSL 3 and zlib; platform-specific installation guidance accompanies the archives.
- Use the compiler, VM and stdlib from the same release. The matching browser package is promoted separately as part of the release checklist; native networking and host capabilities remain unavailable in the browser.

## 0.1.0-alpha.15 — 2026-11-05

### Supported systems

- The Apple silicon archive requires macOS 15 or newer. Users on macOS 14 can continue using alpha.14. The Linux x86-64 minimum is Ubuntu 22.04.

### Packages

- Declare dependencies on local directories, local archives, HTTPS archives or pinned Git sources. Use `panack deps lock`, `restore` and `update` with `--project panack.json` to manage a project explicitly. Restore a previously acquired graph offline using its lockfile. Git is optional for projects that use only local and HTTPS dependencies.
- Package diagnostics identify the dependency, the affected file or source and the action that can resolve the problem.

### Validated domain types and compiler explanations

- Explore domain proofs and their supporting source, including guarded
  collection and indirect calls. Imported validation rules retain their own
  source in the terminal and their caller's identity in the plain report.

- Guard records with relationships between numeric fields. Prove an ordered
  range at construction or validate a replacement at runtime. Explanations
  and saved source maps identify the comparison in the guard declaration.

- Validate runtime inputs with `validate[Type](input)`. Errors retain every failed requirement in declaration order and can render a separate explanation for each one.

- Add compile-time string and collection guards. Check non-empty and non-blank
  strings, Unicode scalar length, control characters, and array, map and set
  sizes. The compiler distinguishes an invalid value from a missing proof.
  `panack explain` links each checked requirement to its declaration.

- Guarded type declarations now name their candidate, for example
  `type Positive = Nat where n => n > 0`. To migrate an existing guard,
  insert `value =>` immediately after `where`.

- Explore compiler decisions interactively with `panack explain`. Navigate source
  statements, inspect types, inference, callbacks, proofs and effects, and follow
  supporting source. Plain reports remain available with `--text` or a pipe.
- Extend instruction origins to stores, loop control, implicit results and
  returns. Reverse source-map queries show emitted instructions, shared generic
  bodies and declarations without standalone code. Invalid artifact/source
  pairs fail validation before any location is reported.

- Panack now reports unsupported expressions inside string interpolation at the
  opening dollar sign. Bind the expression to a local first. To keep literal
  placeholder text that earlier versions printed unchanged, use concatenation,
  for example `"$" + "{name[0]}"`.

### Development tools

- Reuse verified test preparation across coverage runs while executing the tests afresh. Shared compiler-test preparation also reduces the cost of full and focused validation.
- New runnable examples include directory-tree searches, an HTTP include example and typed request dispatch.

## 0.1.0-alpha.14 — 2026-10-21

### Features and fixes

- Add HTTP Server and Client API references and a practical HTTP playbook, with
  complete examples, request/response transcripts, static serving and explicit
  alpha compatibility guidance.

- Add the routed HTTP server framework for alpha.14: ordinary/contextual servers,
  named handlers, owned route and response methods, fixed request limits,
  request-local fault recovery and bounded shutdown. Replace the old finite HTTP
  and `http/service` exports; the HTTP client is unchanged. The static preview
  tool now uses a contextual fallback, retaining loopback/`--host` and confined
  file access. Add ordinary/contextual runnable examples and migration guidance.

- Detect stale example inventories and smoke transcript totals before canonical
  validation starts compiler builds; preserve all executable fixture checks.

- Add runnable owned-method and generic-method examples, with exact-output
  source and saved-bytecode checks. These demonstrate custom APIs alongside Map
  methods, persistent updates, chaining and typed callbacks.

- Complete the source syntax cutover to type-owned dot methods for
  alpha.14. A receiver call selects a method owned by its checked type; globals
  with matching names do not supply methods. Namespace calls and record fields
  retain their distinct meanings. Invoke callable fields explicitly through
  `(value.field).call(...)`.
- Remove temporary receiver-arrow syntax. Change `value->method(...)` to
  `value.method(...)`; the old spelling now reports a migration diagnostic.
  Use owned methods instead of the removed receiver-global APIs and wrappers.
  Compiler, library, packages, tools, examples and maintained tests use dots.
  Saved bytecode retains its existing VM contract. Native package and browser-consumer acceptance is recorded in
  [P15](docs/design/type-owned-dispatch/p15-consumer-acceptance.md). See the [migration guide](docs/guides/METHOD_MIGRATION.md)
  for removed globals, namespace wrappers and matching-toolchain requirements.

## 0.1.0-alpha.13 — 2026-10-15

### Features and fixes

- Add local reusable packages with strict `panack.json` manifests, explicit public
  exports, dependency aliases and application entry points. `check`, `compile`
  and `run --project` resolve confined package graphs, reject conflicting roots
  and versions, and preserve identity when the complete package tree is moved.
- Add a native HTTP client package with bounded HTTP/1.1 GET and verified HTTPS,
  typed responses and errors, cancellation, deadlines, and certificate/hostname
  verification through an internal libcurl transport. Builds support both older
  and current libcurl protocol-option APIs.
- Add a native HTTP server package with typed request handlers, GET/HEAD/POST,
  checked framing, bounded concurrent requests and independent-client tests.
  Continuous services support explicit configuration, post-bind readiness and
  signal-driven draining. Server TLS is outside the initial contract.
- Add `packages/static_http` and the installed `panack-http-server` tool for
  serving arbitrary folders. Confined asynchronous reads, directory indexes,
  query-preserving redirects, MIME types, GET/HEAD and optional no-store/noindex
  headers support website previews. Installation compiles the tool once.
- Expand `panack explain` with recorded checker decisions for inferred and
  annotated values, calls, returns, assignments, builtin arguments, collections,
  operators, conditions, matches, record fields, interpolation and effect
  boundaries. Results retain source locations and explicit unsupported cases;
  this is the accepted bounded alpha.13 outcome, not complete checker coverage.

### Checking changes and migration

- Standard-library APIs use short names in domain modules, including
  `path.from_text`, `numeric.divide` and `time.divide`. The curated `prelude`
  exposes `byte_buffer`; `bytes()` remains the constructor. Legacy flattened
  path/string and trapping filesystem wrapper APIs are removed; migrate imports
  and call sites together.
- Package manifests must pin `toolchain` to exactly `0.1.0-alpha.13`. Update
  application and library manifests together when moving to this release.
  Remote dependency restoration and package management are not included.
- Bytecode remains v9, but compiler, VM and standard library must come from the
  same toolchain. Recompile existing programs; cross-release bytecode compatibility
  is not promised.
- Linux native installations require the libcurl runtime (`libcurl4` on Ubuntu
  22.04). Source builds also require libcurl development headers and `curl-config`.
  macOS uses system libcurl. HTTP and filesystem service capabilities are native.

### Limits and development

- Coverage plan, registry and raw-record containers support up to 32 MiB, with
  individual identities still bounded at 16 MiB. Synchronous filesystem reads
  and writes also allow 32 MiB; rooted/async and process-output limits are unchanged.
- The directory server defaults to loopback, four clients, 16 KiB requests,
  1 MiB complete responses, ten-second client deadlines and one-second drain.
  It supplies no directory listings, range serving, TLS, watching or rebuilds.
  Cancelled file operations may retain a bounded worker slot until host I/O ends.
- Preview requests measured about 7–13 ms locally versus sub-millisecond Node;
  the tool is accepted for development previews, not advertised as a production
  throughput replacement. Full responsive-site acceptance uses the actual tool.
- Reuse compiled probe artifacts by dependency identity while executing assertions
  on every invocation. Focused `next` checks retain separate full integration and
  release validation. Historical timing-warning values are not release gates.

## 0.1.0-alpha.12 — 2026-10-11

### Features and fixes

- Add executable file-based namespaces with `project/` and `stdlib/` imports,
  aliases, selected imports, qualified names, public declarations and re-exports.
  Cross-module declaration identities remain distinct through checking and
  emission. Source and saved-v9 bytecode run the selected entry module only.
  Imports stay within the entry tree and active toolchain; packages, remote
  dependencies and unsupported or deferred body checks are not included.
- Add repeated `else if` arms with an optional final `else`. Conditions are
  evaluated in order, and value/effect checks and source diagnostics apply to
  every arm.
- Add executable-source inventory and opt-in execution coverage commands for
  inventory, collection, aggregation and reporting. The verified baseline covers
  43 tracked compiler, bytecode and standard-library source files across its
  explicit root set; it is not whole-suite coverage or a measure of assertion
  quality.

### Checking changes and migration

- Migrate source imports to the explicit namespace model. Existing source that
  depended on flattened cross-file names or transitive visibility may need
  aliases, selected imports, qualified names or explicit public re-exports.
  The compiler reports incomplete or unsupported namespace checks rather than
  emitting unchecked programs.
- Bytecode remains v9. Use the matching compiler, VM and standard library;
  compatibility with bytecode from another release is not promised.

### Development and website

- Add three runnable namespace examples covering a multi-file trip planner,
  same-named types in separate modules, and a public re-export facade. Each is
  checked from source, compiled, and run from saved bytecode.
- Index parsed declarations for signature lookup and split coverage-session
  validation scenarios for parallel execution without reducing assertions. On
  the measured development host, declaration indexing reduced median compiler-
  source check time by 3.5%; four-worker warm `make check-compiler` fell from
  96s to 77s. Clean, bootstrap and focused validation targets remain above their
  established budgets.

## 0.1.0-alpha.11 — 2026-10-04

### Features and fixes

- Add finite concurrent TCP servers through `await tcp_serve`, named async
  handlers and `TcpServerLimits` from `stdlib/tcp`. Native Linux/macOS execution
  owns connections, deadlines and drain/cancellation cleanup; embedded listening
  is separately opt-in and browsers return unavailable. This additive API
  retains bytecode v9 and is not part of alpha.10 downloads.

- Add `await tcp_exchange(...)` for bounded native IPv4 request/response, with
  nonblocking partial I/O, total timeout, response limits and owned cleanup.
  Source and saved-bytecode clients work on Linux/macOS; WASI returns an explicit
  unavailable error. Embedded native execution requires opt-in. DNS, TLS,
  stream handles and source spawning are not included in this client API.
- Refresh the v9 compiler seed and both verifiers for the additive async builtin;
  existing v9 artifacts keep their meaning. Alpha.10 lacks the new builtin.

- Add optional compiler source-map sidecars and `panack locate` for bounded
  instruction lookup against exactly reproduced local source. Sidecars contain
  source text: review them before sharing. Unavailable lookup is explicit;
  automatic runtime source errors and stack explanations are not included.
- Add `panack explain` for bounded natural-number subtraction proofs and local
  call/await effect boundaries. Valid sibling functions can still be explained
  after a function-body type error. Explanations do not certify whole-program
  validity or provide transitive effects or runtime provenance.
- Index declaration lookup to improve compiler-sized workloads without changing
  language behavior or promising a speedup for every program.

### Checking changes and migration

- Invalidate guard proofs when mutable values change. Programs incorrectly
  accepted using stale guard facts can now be rejected; establish the required
  proof again after mutation rather than relying on the old value's guard.
- Bytecode remains v9. The alpha.11 commands and TCP additions above are
  not available in the alpha.10 native downloads or the pinned playground.

### Development and website

- Add a reproducible isolated build/validation baseline with explicit source,
  toolchain, cache and workload records. This measures existing behavior; it does
  not introduce dependency-aware compilation or weaken invalidation checks.
  Controlled clean validation remains above its 120-second target, and warm
  compiler validation remains above 15 seconds; performance work continues.
- Generate website release history from this changelog, distinguish prepared
  notes from verified downloads, and share navigation and footers across the
  homepage, history and playground without changing the pinned browser runtime.

### Installation and staged development

- Add an optional installer for the already published alpha.10 native archives,
  with checksum verification and versioned ownership-safe installation. This is
  an installation convenience, not a new binary release or supported platform.
- Stage namespace metadata and binding infrastructure. Public namespace forms
  still fail closed; executable namespace support has not shipped.

## 0.1.0-alpha.10 — 2026-09-30

### Breaking changes and migration

- Saved bytecode moves from v8 to v9. Recompile existing `.bc` files from source;
  the VM rejects v8 artifacts. Source checking, the compiler seed and runtime
  are packaged together.
- `Option[T]`, `Result[T,E]` and their constructors are implicit. Remove imports
  used only for these types; their names can no longer be redeclared.
- Remove `stdlib/text` and `stdlib/collections` imports. Replace imported
  `text_*` helpers with methods on strings, `array_first(values)` with
  `values.first()`, and `array_sort_by(values, @compare)` with
  `values.sort_by(@compare)`. The option/result modules retain explicitly
  imported `option_value_or` and `result_value_or` helpers.

### Language and runtime

- Text and collection methods are available without imports, including
  `.ends_with()`, `.first()` and stable `.sort_by()`. Standard method names
  cannot be captured by unrelated global functions. Suffix matching is literal
  and case-sensitive; sorting requires a pure comparator.
- Add experimental `async`/`await`, `AsyncFn` references and typed fake-read
  completions, with checked effects and nested suspension. This is a bounded
  experiment: no real networking, source spawning or resource scopes.
- Replace native-recursive calls with owned resumable VM frames and an internal
  budgeted execution API. Add fake-host task/lifecycle experiments with scoped
  joins, bounded completion queues, virtual deadlines and cancellation cleanup.
- Amortise persistent array append while preserving immutable value semantics.

### Website and development

- Add a browser playground using the existing compiler and VM through
  WebAssembly, with nine editable examples and a visual explanation of execution.
  Source compilation and execution stay on the user's device. Host capabilities
  remain more limited than the downloadable native toolchain.
- Version the complete playground asset set together to avoid mixing cached
  examples, workers, compiler and standard library across deployments.
- Expand the website's examples, installation guide and engineering information;
  publish native C coverage reports alongside it.
- Reduce duplicated validation work, reuse safe build artifacts, overlap suites
  and partition hosted checks. Keep unit, functional, bootstrap and exact-package
  gates, with additional browser checks in Chromium, Firefox and WebKit.

## 0.1.0-alpha.9 — 2026-09-26

- Add `stdlib/testing` assertions and ordered reports, `stdlib/testing_files`
  fixture discovery and temporary workspaces, and `stdlib/testing_commands`
  byte-exact child-process and host-error assertions.
- Complete repository-wide Python removal. Development tests, bootstrap,
  conformance, packaging and release validation now use Panackelty, C and
  standard host tools. A tested source policy rejects interpreter dependencies;
  Linux and macOS CI also validate with Python unavailable from `PATH`.
- Regenerate the compiler seed through verified self-hosted stages, checking
  its input digest, compiler and standard-library fixed points, and expected
  conformance output before publication.
- Replace live compiler/VM oracles with reviewed portable fixtures and fixed
  independent arithmetic expectations, preserving native fault-injection,
  sanitizer and branch-coverage gates.
- Reject Void-valued call arguments such as `print(print(1))`, which the
  self-hosted checker previously accepted incorrectly. The compiler seed is
  updated; bytecode remains version 8.
- Known development limitation: clean validation still exceeds its 120-second
  target. Validation-speed improvements are the next engineering priority;
  coverage and failure checks remain intact.

## 0.1.0-alpha.8 — 2026-09-24

- Split the native VM into separately compiled modules, with self-contained
  headers, clearer formatting and documented ownership contracts.
- Fix cleanup after allocation failures in decoding, record construction,
  frame growth, interpolation, arithmetic and nested execution. Failed
  allocations now trap instead of leaving incomplete runtime values.
- Correct full-width unsigned integer conversion and make exact decimal
  comparison independent of allocation success.
- Exact decimal division removes redundant fractional trailing zeros to match
  the reference interpreter: `1.00 / 2.0` now prints `0.5` and `0.00 / 2.0`
  prints `0`. Bytecode remains version 8.
- Expand VM tests with allocation/syscall fault injection, persistent ownership
  sequences, rich bytecode mutations and seeded numeric properties. CI runs
  native sanitizers and publishes line/branch coverage reports.

## 0.1.0-alpha.7 — 2026-09-24

- Typed filesystem APIs accept `Path` and return structured `HostError` values:
  bounded byte I/O, sorted directory enumeration, symlink-aware metadata,
  directory creation/removal, and explicitly owned temporary files/directories.
- Process execution supports exact executable paths, arguments, working
  directories, environment overrides, concurrent byte streams, output limits,
  and monotonic timeouts. Nonzero exits remain completed process results;
  launch failures, timeouts, and limit failures are separate errors.
- Checked UTF-8 decoding and exact-duration sleep complete the initial host API.
  Negative or oversized sleep/timeout durations are rejected before execution.
- Bytecode remains version 8; these APIs require the updated compiler and VM.
  The prelude exports new host, filesystem, and process types, so conflicting
  user declarations must be renamed or imports narrowed.
- This POSIX preview does not promise atomic writes, recursive filesystem
  operations, secure path/process containment, or portable suspension timing.

## 0.1.0-alpha.6 — 2026-09-24

- Opaque `Path` values preserve POSIX native filenames, with checked text/byte
  construction, escaped display, and pure lexical operations.
- Exact signed nanosecond `Duration` values support arithmetic, rational seconds,
  and checked division without rounding.
- Opaque monotonic `Instant` readings support deadlines and elapsed time. Clock
  reads are effectful and return structured errors; arithmetic remains pure.
- Bytecode remains version 8. New APIs require the updated compiler and VM;
  older runtimes reject their new builtin calls. Existing string path helpers
  remain for bootstrap compatibility.

## 0.1.0-alpha.5 — 2026-09-24

- Exact `Rat` values: integer `/` produces a normalized fraction; arithmetic with
  integers stays rational. `.nat()` and `.dec()` convert exactly or trap.
- First-class `Unit`, written `()`, supports generic success payloads such as
  `Result[Unit,Str]`, collections, and callbacks while remaining distinct from Void.
- Breaking change: bytecode 8 replaces version 7. Recompile existing artifacts.
  Replace truncating natural division with `quotient(a, b)`; existing `Dec`
  division keeps its exact-decimal behavior. Rounded conversions remain deferred.

## 0.1.0-alpha.4 — 2026-09-24

### Highlights

- Generic source functions with abstract body checking, inference from all value
  arguments, explicit complete type arguments, receiver-first calls, recursion,
  and purity preservation. Type arguments erase into ordinary version-7 calls.
- Portable `option_value_or[T]`, `result_value_or[T,E]`, and `array_first[T]`
  standard-library helpers, with a runnable generic-functions example.
- A VM execution guide with actual instruction listings, recorded execution
  traces, and tested arithmetic, branch/call, and loop examples.

### Compatibility

- Bytecode remains version 7. Generic calls erase type arguments and retain one
  ordinary function body; the native VM instruction set is unchanged.
- Constraints, generic function references, partial type arguments, and
  return-context inference remain deferred. Generic callbacks require a
  non-generic wrapper.
- The standard library exports three new helper names. Imports still share a
  program-wide namespace, so programs declaring the same names must rename
  them or narrow their imports.
- This remains an experimental preview for Linux x86-64 and macOS arm64 under
  the existing release policy.

## 0.1.0-alpha.3 — 2026-09-15

### Highlights

- Local bindings may omit type annotations: `name = value` declares an immutable
  local when the name is not visible, and `mut name = value` declares a mutable
  local. Assignments retain fixed types and require mutability; shadowing remains
  prohibited. An unknown assignment target now declares a local instead of
  reporting an unknown-name error.
- Inferred initializers must determine complete types without evidence from later
  statements. Nested collection and constructor evidence combines consistently;
  unresolved types request an annotation. Numeric defaults, guarded domain types,
  and callable effects are preserved. Function signatures remain explicit.

### Compatibility

- Assigning to an unknown local name now declares an immutable binding instead
  of reporting an error. A misspelled assignment can therefore introduce a new
  variable; unused-binding warnings are not yet implemented.
- Existing explicit local annotations remain supported. Function parameters,
  return types, and record fields still require annotations. Incomplete local
  types cannot be resolved from later assignments or uses.
- Bytecode remains version 7. This is an experimental preview for Linux x86-64
  and macOS arm64 under the compatibility policy in `docs/releases/RELEASE_POLICY.md`.

## 0.1.0-alpha.2 — 2026-09-15

### Highlights

- Positioned compiler errors now include numbered source excerpts and carets,
  including imported modules. Source snapshots, four-column tabs, and visible
  Unicode/control escapes keep excerpts accurate and aligned.
- Faster native string operations and self-hosted compiler validation, with
  cached character metadata and direct indexing for ASCII strings.
- Validation and packaging now support source checkout paths containing spaces.
- Optimised native builds, reusable unit-test compiler probes, and reduced
  duplicate CI work keep development feedback within the validation budgets.

### Compatibility

- The accepted language syntax and bytecode format remain unchanged (version 7).
- Diagnostic output now includes source lines and carets after positioned
  headers. Tools that consume compiler stderr should allow these extra lines.
- This remains an experimental preview for Linux x86-64 and macOS arm64,
  subject to the compatibility policy in `docs/releases/RELEASE_POLICY.md`.

## 0.1.0-alpha.1 — 2026-09-04

The first public developer preview.

### Highlights

- Self-hosted Panackelty compiler running on the native C11 VM
- Arbitrary-precision `Nat` and `Int` values and exact base-10 `Dec` arithmetic
- Guarded domain types and explicit pure/effectful function boundaries
- Records, generic tagged unions, exhaustive matching, persistent collections,
  callable values, modules, and a bundled standard library
- Verified, deterministic version-7 bytecode
- `check`, `compile`, `run`, and `disasm` commands
- Python-free, relocatable download archives with SHA-256 checksums and build
  provenance for both supported platforms
- Download-first quick start and a compact tour backed by packaged, tested
  example programs
- Primary `file:line:column` locations for lexer, parser, name-resolution, and
  type-checking failures, including failures in imported modules
- A structured public bug-report form that collects version, platform, minimal
  input, reproduction command, expected behavior, and complete output

### Preview limitations

- Source and standard-library compatibility are not yet stable
- Bytecode compatibility is not promised across Panackelty releases
- The initial binary targets are Linux x86-64 and macOS arm64
- Windows, package management, concurrency, generic source functions, traits,
  and a single-file executable are not included
- Diagnostics outside the primary lexer, parser, name, and type failures do not
  yet consistently include source locations; source excerpts are not rendered

See `docs/releases/RELEASE_POLICY.md`, `docs/reference/SPEC.md`, and `ROADMAP.md` for the complete preview
contract and remaining work.

### Release verification

- Published from annotated tag `v0.1.0-alpha.1`; each provenance file records
  the exact tagged source commit
- Passed complete validation and exact-archive smoke tests on Ubuntu 22.04
  x86-64 and macOS 14 arm64 in the release workflow
- Published exactly two archives with adjacent SHA-256 checksums and build
  provenance, all tied to the tagged source commit
- Downloaded all six public assets from the GitHub release and independently
  verified both archive checksums
- Repeated the packaged quick start with the downloaded macOS arm64 archive;
  the downloaded Linux checksum matched the exact archive exercised by the
  Ubuntu release job
