# Panackelty architecture

The native VM supports optional caller-owned `VMFailure` storage for bounded
instruction/call coordinates captured before trap cleanup. It retains no Values
or borrowed frame pointers and distinguishes nested-artifact coordinates from
the enclosing Program. Public source diagnostics and report transport remain
separate integration work; see the
[capture contract](../roadmap/records/runtime-failure-capture.md).

[Application runtime acquisition](RUNTIME_ACQUISITION_DISCOVERY.md) inspects the
manifest requirement before acquisition, then restores and compiles with that
exact retained runtime. Protected invocation prevents retirement while the
installer prepares a missing runtime outside the mutation lock. Reacquisition
rechecks the registry and currently selected runtime's reserved commands before
publication. It does not change the user's default selection.

`src/packages/toolchain_versions.panack` owns bounded official-release JSON validation,
channel discovery and exact stable/alpha ordering for
updates. The adapter rechecks ordering under the mutation lock and uses the
current application registry for rollback. [Protected entry](PROTECTED_ENTRY_COORDINATOR.md)
pins generations before runtime access, with stable supervision, journalled
migration and reference-aware retirement. Native OS admission locking and atomic
lock publication support interrupted recovery; the compiler and VM are unchanged.

[Exact-version management](EXACT_TOOLCHAIN_COMMANDS.md) reuses the installed
installer for official acquisition without selection. The toolchain adapter
validates Panack tree-digest receipts and capability metadata, records retention
intent and publishes selection through the shared generation. No compiler or VM
policy is added to the shell adapters.

[Application lifecycle management](APPLICATION_LIFECYCLE.md) adds atomic updates,
leased invocation through a native process adapter and explicit resumable cleanup.
Panack's tree scanner supplies retirement entry identities; cleanup preserves
active and previous revisions and refuses active or uncertain use.

The [installer foundation](INSTALLER_FOUNDATION.md) keeps system package activation
separate from per-user runtime preparation. The macOS package installs an owned
bootstrap and immutable archive; first invocation verifies a private runtime copy
through the same installer used by the terminal route. Warm invocation executes
the user's pinned runtime. The [application installation layer](APPLICATION_INSTALLATION.md)
adds a separate per-user command registry with retained VM/bytecode revisions.
Panack owns manifests, acquisition and graph policy; a shell adapter publishes
the registry and executes named commands. The
[shared manager](SHARED_MANAGER_FOUNDATION.md) publishes runtime and registry
selection in one generation. A stable bootstrap reader loads versioned manager
logic; supervised leases cover core commands and application invocations.
The [invocation recovery extension](INVOCATION_RECOVERY.md) tracks inherited OS
lifetime locks and archives verified abandoned records under admission exclusion.
Runtime capability checks enforce descriptor preservation; unknown older records
and interrupted mutation locks remain protected.
The [application recovery layer](APPLICATION_RECOVERY.md) retains independent
verified revision copies for exact offline repair and immutable rollback history.
Cleanup preserves active/previous copies and quarantined originals, with separate
retirement inventories for interruption-safe removal of obsolete recovery copies.

`crawl.batch` reuses one single-page owner per context and coordinates up to sixteen owners through the shared native bridge. Owners progress cooperatively, share one serial sink and finalise once. Context admission is atomic before execution; failure stops unfinished peers. See the [concurrent group contract](../roadmap/records/crawl-concurrent-groups.md).

`http/url` provides pure HTTP reference resolution. The local `crawl/frontier` package owns immutable same-origin admission and fetch-key retention; `examples/html/crawl_site` composes that frontier with one existing owned `crawl/run` invocation per page. Parsing, admission and execution remain separate. See the [delivery record](../roadmap/records/crawl-frontier-links.md).

The internal HTML tree retains processing instructions as a distinct node kind,
with target and literal data in the existing name/text fields. Tokenisation owns
validation, comment fallback and EOF recovery; insertion uses the supported
document/table placement rules. Extraction ignores instruction data. The nodes
are inert and have no handler or pseudo-attribute execution layer. See the
[delivery record](../roadmap/records/html-processing-instructions.md).

The internal owned-worker foundation is described in the
[implementation record](../roadmap/records/owned-worker-implementation.md).
`worker_group` wraps independent native task roots without changing ordinary
parent/child failure propagation. `worker_queue` transports bounded copied byte
messages with explicit commitment, receipt and release. `worker_wait` binds those
transfers to experimental Void and `Result[Bytes,Str]` host waits, retaining prepared
results under VM event-ring pressure and reporting leases after an operation ends.
`worker_service` owns the queues and bridges and reconciles all groups before
queue mutation. It supports separately supervised producers and sinks. The
[typed byte service record](../roadmap/records/typed-worker-service-implementation.md)
distinguishes this native byte transport from application-record dispatch,
source invocation authority and sink acknowledgement. Native service
[invocation guards](../roadmap/records/worker-invocation-authority.md) bind tokens to
one worker and a monotonic service generation, with per-queue permissions and
pre-commit revocation. [Context-bound worker admission](../roadmap/records/contextual-worker-dispatch.md)
uses the existing captured async frame path to retain compiler-produced handlers
and their contexts as worker roots. The [source endpoint adapter](../roadmap/records/source-worker-endpoints.md)
adds native-minted opaque endpoint arguments, separate typed send/receive waits
and preallocated rejection completions. Per-group cursors rotate delivery across transfers and rejections;
destruction checks task-level pending requests, including those not yet polled.
Its owner must poll and drain outcomes
independently of worker completion. The
[typed execution checkpoint](../roadmap/records/typed-artifact-execution-contract.md#current-development-execution-checkpoint)
extends this original byte-transport foundation with composite queue payloads.
The [application completion fixture](../roadmap/records/worker-application-completion-acceptance.md)
checks sink acknowledgement separately from handler completion, including a selected
synchronous file backend. No component exposes a
source task API or a completed crawler. The [single-page invocation owner](../roadmap/records/crawl-terminal-observations.md)
retains initial stop observations and bounded sink diagnostics for the source
report contract. The [async source bridge](../roadmap/records/crawl-source-run.md)
connects the local crawl package to this owner, with sequential async sink callbacks,
explicit finalisation and cancellation that quiesces a sink before releasing its item.

The development launcher and direct compiler emit only v10 for standalone
sources and resolved applications. The launcher rejects a request for v9
output before touching the destination. The VM accepts only v10 for checking,
execution and disassembly, including nested programs. Recompile saved v9
programs from source before using this toolchain.
The launcher sets `PANACKELTY_VM_PATH` to the absolute VM path. Direct compiler
calls need that setting to check or disassemble saved programs.
Instruction coverage matches the v10 executable to its exact inventory and
uses the verified listing to identify transfers between instruction positions.
Library-only checks keep their existing semantic checks.

Whole-artifact lookup checks the v10 header and digest. The typed writer uses its
own module snapshot. It never reads v9 body, code or source-summary entries.
Mapped builds regenerate source origins. Locate requires the same writer
as the original build and checks exact artifact, source and map bytes.
Typed inspection uses bounded native disassembly over standard input without
executing the inspected program.

Task owners maintain an exact count of READY roots, published only after successful
admission and adjusted by the common status-transition helper. Descendants do not
contribute. A worker group owns a private task session containing its registered
roots, so this count replaces only its preliminary runnable scan. The round-robin
cursor scan, completion/deadline/network preparation and instruction-level
failure/stop checks remain unchanged.

The internal poll_network dispatcher also handles State reservation waits.
Polling a live wait can make a task READY even while its operation remains
unfinished; the next dispatch may return it to WAITING. Same-time zero-budget
polls therefore maintain readiness without promising completion. Task-owner
sessions expose an explicit per-task native TCP/HTTP grant before their first
pump; worker groups allow it only before start. Grants are not inherited by
children and do not enable listeners or unrelated host services. The
[HTTP-worker gate](../roadmap/records/crawl-http-worker-gate.md) exercises real
requests and cancellation. The State-poll regression still exercises readiness
without enabling task networking.

Task owners count settled terminal tasks. Slots are append-only and terminal
states are permanent, so this count cannot exceed the admitted capacity. Worker
groups remember the count from their last complete outcome scan and skip that
scan when it is unchanged. A changed count still triggers the full scan, including
both collections around group stop. This adds one machine word to each private
owner/group structure without changing Value layouts, dispatch order, deadline
polling or the instruction-level sibling-failure boundary.

Task settlement also records whether a task body has finished since its last
complete reverse traversal. Only that transition can enable a join or introduce
a failure to propagate. A clean settlement pass therefore returns immediately;
a dirty pass retains the full traversal and clears the flag afterwards. Parents
precede children, so the reverse traversal resolves eligible joins and failure
propagation before clearing the flag, including cancellation of already-visited
siblings. Completion delivery, deadlines and network readiness still run on every
pump, including zero-budget pumps at an unchanged clock value.

The [website repository](https://github.com/sproates/panackelty-website) owns website source, previews, release promotion
and publication independently of native validation.

Type-owned method dispatch uses checked receiver identity
and an explicit owner/method index to select compiler-private method functions. Existing identity emission and VM
calls supply `self`; no bytecode or runtime extension is required. Public methods
remain owned by the original type across imports and re-exports; cross-module
calls check declaration visibility during binding. Owned-call syntax and method
metadata remain distinct from globals; the receiver is bound once and its checked
method identity is retained through emission. Generic record/enum methods retain
implementation and method binder boundaries; receiver substitutions precede method
inference and expected-result constraint solving. Local ownership is checked
after declaration collection, so impl order is unrestricted. Core Option/Result
methods use the same checked emission path. Dots select namespace calls or owned
methods using lexical scope and checked identity, with no receiver-to-global
fallback. Receiver arrows are rejected. See the
[compiler notes](../../src/compiler/README.md#type-owned-methods).

The body checker lowers a `validate[Type](input)` call into a block with one
private local for the input. The normalised guard produces calls bound to the
bundled validation module by identity. That Panack module builds ordered
failure data and renders messages. The saved program executes ordinary calls
and Result constructors on the VM.

## Overview

Panackelty is a compiled language whose execution contract is its bytecode virtual
machine. Source execution is convenient shorthand for compiling to bytecode in
memory and passing that bytecode through the same VM used for saved `.bc`
files. There is no separate AST interpreter.

The public implementation is self-hosted. The `panack` launcher runs the
audited compiler seed on the portable C11 VM; that compiler is implemented by
the `.panack` sources under `src/compiler`. Version-9 artifacts execute on the
same VM. Stable component boundaries live under `src/compiler`,
`src/bytecode`, `src/vm`, and `src/runtime`.

`bootstrap/regenerate-seed.sh` refreshes the seed using only the native VM,
self-hosted compiler and shell utilities. It checks the recorded input SHA-256,
verifies fresh compiler stages 2–4 and their byte identity, then checks identical
standard-library artifacts and their expected runtime output before publication.
It uses a per-seed lock and rejects changed inputs. The seed and digest are
renamed separately; interruption between them is detected as a digest mismatch
on the next refresh. See `bootstrap/README.md` for review and recovery.

Development and release workflows use the self-hosted toolchain, C11 compiler
and shell utilities. Both platform package jobs validate with an allowlisted
command environment; a repository policy check enforces the dependency boundary.
The release smoke gate extracts and relocates the final archive, enters a fresh
working directory, restricts `PATH` to runtime tools,
then checks the public CLI, source compilation and execution, bundled standard
library discovery, argument forwarding, saved bytecode, and malformed-bytecode
rejection through the extracted `panack` command alone.

## Logical view

```mermaid
flowchart LR
    CLI["Panackelty CLI"]
    Source[".panack source and imported modules"]
    Frontend["Compiler frontend<br/>lexer, parser, resolver"]
    Checker["Static checker<br/>types, guards, purity"]
    Emitter["Bytecode emitter"]
    Artifact[".bc artifact"]
    Loader["Bytecode loader"]
    Verifier["Bytecode verifier"]
    VM["Stack-based Panackelty VM"]
    Runtime["Runtime services<br/>terminal, files, built-ins"]
    OS["Operating system"]

    CLI --> Source
    Source --> Frontend
    Frontend --> Checker
    Checker --> Emitter
    Emitter --> Artifact
    Emitter --> Verifier
    CLI --> Loader
    Artifact --> Loader
    Loader --> Verifier
    Verifier --> VM
    VM --> Runtime
    Runtime --> OS
```

The major components are:

| Component | Responsibility | Current location |
| --- | --- | --- |
| CLI | Dispatches `check`, `compile`, `run`, and `disasm` | Native launcher `panack`; Panackelty driver in `src/compiler/driver.panack` |
| Compiler | Loads modules and performs lexing, parsing, checking, and emission | Public implementation in `src/compiler` |
| Bytecode | Defines serialization, loading, verification, and disassembly | Contract in `src/bytecode`; independent native loader/verifier in `src/vm` |
| VM | Executes verified instructions using isolated stack frames | Portable C11 seed in `src/vm` |
| Runtime | Implements built-ins and the effectful host boundary | ABI contract in `src/runtime`; native implementation in `src/vm` |
| Standard library | Defines portable core types and APIs over deterministic primitives and the host ABI | Panackelty sources in `src/stdlib` |
| Project website | Presents the public language overview and routes readers to source documentation and releases | Owned and deployed by `sproates/panackelty-website` |

The compiler also has an opt-in [private local compilation cache](../history/performance/COMPILER_UNCHANGED_REUSE_TRIAL.md).
Source discovery and confinement remain fresh; an exact source/toolchain/descriptor
match reuses successful bytecode for check/compile/run. Semantic checking and
emission are separated from source loading in the Panackelty loader. Tooling
modes retain their full evidence path; execution results are never cached.
A separate [checked-module trial](../history/performance/COMPILER_MODULE_REUSE_TRIAL.md) exposes
session-local reuse through the compiler library. It invalidates changed modules
and their transitive consumers, then recomputes global effects and emission. It
also feeds [one-shot incremental compilation](COMPILER_PERSISTENT_REUSE.md):
private module files preserve ordinary checked bodies across invocations.
The cache omits explanation history; fresh effect checks and emission consume
the restored typed bodies. No VM capability or bytecode-format change is involved.

## Repository layout

`src/stdlib/json.panack` is a standalone pure JSON parser. It returns ordered
tagged values with exact rational numbers and structured errors, with explicit
input, nesting, value, string and numeric bounds. It imports no project-model or
HTML code. The compiler's existing manifest parser remains a frozen bootstrap
dependency pending a separate migration. HTML build/test data generators consume
the public JSON module, filesystem and SHA-256 APIs; the runtime HTML parser
does not depend on those generator helpers.

`packages/html/src/document.panack` adds a bounded development document subset with an
indexed parent-linked tree and pure title/link extraction. A repository-only
saved-page example exercises file decoding through extraction. Document insertion
phases supply omitted wrappers and simple paragraph/list-item endings. A generated,
pinned WHATWG entity table feeds a bounded reference decoder; comments and
references share diagnostic types. Document mode and implied nodes are explicit.
Body/title text runs decode references through bounded binary-carry assembly
before node insertion. Other insertion phases retain token boundaries where tree
decisions or diagnostic ordering depend on them.
An active-formatting list retains current and original node identities for the
fourteen admitted formatting names. Token-specific reconstruction clones pending
entries and their attributes with new implied-node provenance. Formatting ends
handle absent, no-longer-open and no-furthest-block cases, then activate ordered
topology when adoption needs subtree moves. Stable IDs survive stack/list changes
and pending text edits; final output remaps parents and depths in canonical
preorder. Stored depth is only a positive stack-position hint: form removal can
shift open descendants even without topology activation. A miss uses a charged
stack search.
Nested anchors and nobr use their distinct start rules. Applet/marquee/object
push formatting markers and bound scope; matching ends clear the current marker
suffix. Buttons recover through scope and reconstruction without creating markers.
Strict parsing diagnoses a misnested marker close before copying its retained
formatting prefix. Cells and captions also create markers. A counted open-table
fast path routes table tokens using the nearest table/section/row/cell/caption
context, with separate table-scope searches and reprocessing for omitted wrappers
and endings. General scope blocks adoption across tables. Table whitespace and
head-like script/style insertion bypass body formatting reconstruction. Foster
insertion activates ordered topology and selects the live parent/reference
sibling; text coalesces with the preceding text at that location. Reconstruction
and adoption share that insertion rule. Buffered table characters retain lexical
diagnostic order and emitted-token boundaries. Templates have separate content fragments;
see the [foster-recovery record](../roadmap/records/html-foster-recovery.md).
Form pointers track stable arena identities independently of stack membership.
An in-body form end clears the pointer and removes only that in-scope form;
remaining descendants retain their parents. Table forms insert without staying
open. Hidden inputs bypass reconstruction and foster insertion, while other
inputs take the body fallback. Strict misnested endings diagnose before copying
the retained stack. See the [form/input record](../roadmap/records/html-form-input-recovery.md).
Selects use the current body rules, not a historical select insertion mode.
Select is a scope boundary without a formatting marker; option/optgroup are
ordinary implied-end elements. Shared closure paths consume those endings, while
option/group/hr starts use select-scope preparation. Nested selects and in-body
inputs pop an in-scope select. Strict separator errors stop before further scope
work; permissive mode can retain two errors at one separator. See the
[select/option record](../roadmap/records/html-select-option-recovery.md).
HTML body recovery shares implied-end handling with ruby annotations and admits
media/fallback containers, menu/dir and supported body content inside lists and
headings. Annotation starts have their own scope preparation and do not trigger
formatting reconstruction; ordinary media/ruby starts do. This adds no network
or rendering dependency. See the [body-element record](../roadmap/records/html-body-element-recovery.md).
Unknown HTML names use ordinary insertion/end rules, with explicit exclusions for
recognised specialised families. Dialog remains non-special for stack searches,
but its block-start rule prevents premature formatting reconstruction.
Title/textarea use RCDATA, while style/xmp/iframe/noembed/noframes use RAWTEXT. These modes share matching
end-tag handling, bounded assembly and original-byte diagnostics. Text-element
EOF recovery restores the enclosing insertion phase; textarea's initial-LF rule
is applied before text-node allocation. Scripts have a separate bounded boundary
scanner for data, escaped and double-escaped states, sharing text assembly and
diagnostics. Scripts stay inert; parsing neither executes code nor fetches URLs.
Plaintext has a persistent tokenizer flag independent of the current node, while
body/table processing and formatting reconstruction remain active. Its EOF follows
ordinary body rules. Late title/noframes restore the retained head. See the
[generic-element record](../roadmap/records/html-generic-elements-text-modes.md).
Early end-tag recovery preserves the insertion phase except for the specified
wrapper-closing names. Late void metadata uses the retained head pointer without
pushing head or reconstructing formatting. Image/br aliases share ordinary
void insertion after their diagnostics; stray template ends preserve table
context. Misplaced canonical doctypes leave document mode unchanged. See the
[head/document record](../roadmap/records/html-head-special-tag-recovery.md).
Repeated html/body starts merge missing attributes into stable wrapper identities.
The merge changes arena payload only; ordered topology and pending text remain
valid. Direct name comparisons and array copies consume work, while only retained
additions consume document attributes/output. A pending self-closing flag is
reported after tree processing and before reading the next token, unless void
insertion acknowledges it. Ignored tokens do not acknowledge flags. See the
[wrapper recovery record](../roadmap/records/html-wrapper-attribute-recovery.md).
Data-mode tag-opening recovery preserves literal text or creates bounded comment
nodes for malformed declarations/end openings. Ignored empty end tags do not
change insertion state. Processing-instruction states retain distinct inert nodes and malformed-comment recovery; their general input-character boundaries remain explicit.
Unsupported tree
construction fails explicitly; this is not the installed HTML API.

`packages/html/src/topology_slots.panack` stores ordered tree repair state. It retains
stable logical IDs in persistent 32-entry pages and branches, charging path reads
and copies before they occur. The parser activates it for adoption moves or
foster insertion. `packages/html/src/topology.panack` supplies ordered
attachment, subtree moves, detachment and moving all children, preserving stable
IDs and immutable failure semantics. It activates creation-order parent links,
checks all forest components and produces canonical preorder IDs with remapped
parents and recomputed depths. The parser projects payloads after applying
pending text edits. Arbitrary
link values in the storage layer are not validated as a tree. See the
[backend measurements](../roadmap/records/html-topology-backend.md).

`packages/html/src/` contains internal pure HTML tokenizer work, starting with the bounded
comment-state scanner. It uses ordinary Panackelty values and existing VM
operations; it adds no native dispatch path or exported package. See its
[component contract](../../packages/html/src/README.md) and
[implementation record](../roadmap/records/html-tokenizer-foundation.md).

```text
panackelty/
├── CONTRIBUTING.md          contributor conventions and validation
├── Makefile                 canonical validation command
├── panack                    stable command-line entry point
├── bootstrap/               audited stage-1 compiler seed
├── src/
│   ├── compiler/            self-hosted Panackelty compiler
│   ├── bytecode/            bytecode format and verifier boundary
│   ├── vm/                  portable C11 seed VM and value model
│   ├── runtime/             built-ins and operating-system boundary
│   └── stdlib/              portable modules and public core APIs
├── examples/                user-facing Panackelty example programs
├── tests/
│   ├── COVERAGE.md         specification-to-test coverage matrix
│   ├── quick_start.sh      packaged README workflow gate
│   ├── release_archive_smoke.sh  exact downloaded-artifact release gate
│   ├── unit/
│   │   ├── harness/        shell development contracts
│   │   └── vm/             native C module and fault tests
│   ├── fuzz/               opt-in bounded decoder/verifier sanitizer campaigns
│   ├── runner/             Panackelty component and functional probes
│   └── functional/         complete Panackelty program and CLI tests
├── .github/workflows/       continuous validation and releases
├── ROADMAP.md               language and engineering initiatives
└── docs/
    ├── README.md            documentation entry point
    ├── reference/SPEC.md    language semantics
    ├── internals/ARCHITECTURE.md  this implementation description
    └── internals/SELF_HOSTING.md  bootstrap roadmap
```

The [website repository](https://github.com/sproates/panackelty-website) assembles static pages with a checksummed browser
release. It runs published-native example acceptance and the pinned browser
integration suite before publication, then verifies deployed assets and source
identity. It keeps release selection independent of core release creation.
Core owns native validation, the runtime bundle contract and coverage generation;
[the coverage repository](https://github.com/sproates/panackelty-coverage) publishes
reports independently. The website owns compatibility coverage landing pages.

## Compiler pipeline

Package errors carry a `PackageProblem` from acquisition, graph and lock boundaries
to the command renderer. It retains a code, cause, phase, explanation, recovery
advice and labelled contexts. Graph traversal prepends declaring edges without
flattening the leaf cause. Native/transport failures are adapted within the
package tool; raw Git stderr and remote headers are withheld. Diagnostic rendering
escapes terminal controls and quotes suggested POSIX commands. It changes neither
the compiler descriptor nor the bootstrap inputs.

Project package resolution now has a separate Panackelty package tool under
`src/packages/`, built as `build/tools/panack-packages.bc` from the saved seed.
Dependency addition and automatic run preparation reuse that graph through
candidate root metadata. Panackelty modules own pin preservation and a recoverable
manifest/lock/cache-state transaction; the native process adapter supplies only
exclusive OS locking during mutation. Check and compile remain verify-only.
See [project preparation](PROJECT_PREPARATION.md) for publication and recovery.
The tool and compiler share records, generic JSON/path validation and the strict
resolved-project descriptor under `src/project_model/`. For a project command,
`bin/panack` asks the package tool to prepare a temporary descriptor, then gives
that descriptor to the compiler. Package-only source edits rebuild the package
tool without rebuilding the compiler or refreshing its seed. The compiler
validates the descriptor and retains its physical root and source containment
checks; lock and archive policy stays outside compiler implementation modules.
Active manifest source policy is in `src/packages/manifest.panack`. The original
shared full-manifest parser is frozen, unused by package commands, to avoid
changing the existing compiler/bootstrap input in P03a. Its removal belongs to
a separately reviewed compiler cleanup; it is not a second maintained policy.

Generic native adapters supply bounded file I/O, confined staging, zlib streams
and OpenSSL EVP digests. Panack modules under `src/packages` own archive
validation, graph acquisition, lock policy, Unicode collision checks and cache
verification. HTTPS acquisition uses `packages/http/src/stream.panack` for
response framing and bounded body folds into the existing gzip/tar pipeline.
The generic `fold_body_with_errors` preserves the consumer's error type and maps
HTTP errors separately. Archive extraction failures therefore stop streaming
with their structured package cause, without being encoded as protocol errors.
The original `fold_body` interface delegates to the same implementation.
The package tool owns redirect policy, pin verification and offline decisions.
Its build depends on the HTTP package sources; compiler sources do not depend
on this acquisition path. Directory handles and no-follow operations keep writes beneath a
private stage. Atomic rename/exchange publishes one fully verified package at a
time. Lock-bound state lives outside package sources in `.panack_modules/.state`.
A failure after some entries are published requires restore; publication is not
a transaction spanning the complete graph. VM completion, traps and synchronous
process exit release outstanding adapter handles.

P05's method owner metadata distinguishes nominal declaration identities from
closed built-in family tags. Built-in declarations are accepted only in the
loader-assigned toolchain package's designated `core.panack`; a user package name
or matching filename is insufficient. Body lookup uses that owner registry and
checks the selected binding's retained owner metadata. Source methods emit
ordinary checked direct calls. The registry adds no runtime table or opcode;
the registry now supplies intrinsic declarations and source-owned core methods.
Broader caller migration remains follow-on work.

The effectful loader obtains source modules and assigns their canonical module
identifiers. Quoted file imports are rooted at their importer, `project/`
imports at the entry directory, and `stdlib/` imports at the active toolchain's
bundled library. The explicit namespaces avoid search-order ambiguity and make
resolution independent of the process working directory after the entry path
is resolved. The pure frontend accepts those already-loaded units, parses them,
walks the graph reachable from the entry module in dependency-first order, and
combines the reachable declarations into one namespace. Graph resolution
rejects missing units, duplicate identifiers, cycles, and declarations that
collide across modules. The name resolver then checks top-level and lexical
references. Before parsing, each lexer normalizes only terminating physical line
breaks into statement separators; breaks inside continued expressions remain
soft, so the AST and bytecode do not depend on source layout. The parser preserves dot calls for namespace resolution and owned `->` calls
for canonical receiver-type lookup. Receiver dots and receiver-to-global fallback
are rejected. Map/Set methods select typed intrinsic identities before emission;
there is no overloaded source-name `has` dispatcher. Record fields retain dots.
Explicit `@name` expressions create
non-capturing callable values whose `PureFn[...]` or `Fn[...]` type retains the
declared effect. `.call(...)` emits `CALL_VALUE`; array `map` and `reduce` lower
to ordinary iterator, persistent-array, and indirect-call instructions. The VM
rechecks dynamic target existence, arity, and purity for untrusted artifacts.
The
Panackelty-hosted checker validates types across the combined
module graph, infers local bindings and generic constructor results, checks control-flow result
joins and exhaustive matches, and proves the supported guard predicates and
safe natural subtraction facts. Both frontends reject calls from pure functions
to impure functions; the Panackelty-hosted purity pass enforces that boundary
across guarded-type predicates and all nested expression and statement
positions. Only a resolved, type-checked, and purity-checked program reaches the
emitter. The emitter produces a named function table containing stack
instructions and purity metadata.

`BindingStatement` carries an empty annotation string for `mut name = value`.
`AssignmentStatement` represents plain `name = value`; the resolver checks its
initializer before introducing a previously unseen name. The checker uses the
same lexical environment to distinguish inferred immutable declarations from
assignments. Inferred types must contain no unresolved constructor/collection
parameters at that declaration. Nested generic evidence is merged recursively.
The purity pass retains checked types for inferred locals, loop variables, and
pattern bindings so callable effects survive aliases and nested scopes.
The self-hosted frontend implements
these rules. The emitter still uses the existing `STORE` instruction for both
forms; the VM and bytecode format do not change. This is local inference, not a
solver that gathers constraints from later uses.

The Panackelty-hosted emitter in `src/compiler/emitter.panack` now lowers every
accepted AST form to the stable instruction contract. Its typed intermediate
representation keeps operand shapes explicit, and differential tests require
its instruction streams and absolute jump targets to match the bootstrap
emitter.

The Panackelty-hosted serializer in `src/bytecode/codec.panack` consumes that
typed IR and writes canonical version-9 artifacts using only portable byte
buffer operations. Complete artifacts are compared byte-for-byte with the
bootstrap serializer.

Opaque records keep their field layout in checked compiler and VM schemas while
restricting source construction and representation access to the defining module.
Canonical module identity survives aliases, re-exports and versioned caches. The
v10 `OPQ1` extension marks opaque declarations; rendering uses that metadata to
redact fields, including retained snapshots. Snapshot eligibility still examines
the hidden layout. See the [implementation record](../roadmap/records/opaque-record-implementation.md).

The development-only `src/bytecode/typed_codec.panack` writer emits an opt-in v10
record profile. Its native decoder owns schema metadata independently of Program
lifetime, and typed records retain closed schema handles. The native VM also
supports generic record construction and direct calls with hidden type arguments:
opcode operands refer to caller-scoped schema expressions, which resolve into a
separate callee environment rather than ordinary source values. Actual arguments,
constructed fields and returned values are checked against those instantiated
contracts. Schema owners weakly share closed compound expression roots while
external references keep them alive. Generic-dependent expressions remain
environment-specific; no graph-child cache or strongly retained member cycle is
introduced. Weak slots and closure bits are charged to the owner, and final
handle release clears a matching slot before iterative destruction. The writer
delegates to `typed_body_codec.panack`, which consumes checked
module signatures and bodies rather than the ordinary emitter's erased calls.
After reachability and binder checks the writer pairs each function
with its emitted name and [stably sorts those pairs](../roadmap/records/typed-function-ordering.md).
The resulting order determines function indices for both mapped and
unmapped output.

During one advance of verified typed execution, the budget controller
can retain up to 16 returned nongeneric call environments. Its active
owner and slots add 17 pointers outside the 64 KiB workspace. The calls
and their types remain charged. A matching weak lookup transfers the
idle reference. Collisions release the previous occupant. Budget
pressure, closure of the budget and every exit from the advance drain
idle calls. See the [ownership and limits](../roadmap/records/scoped-call-reuse.md#ownership-and-limits).

Binder-scoped type expressions preserve inferred and explicit generic arguments;
structural local identities determine emitted names. `typed_constants.panack`
checks literal encoding bounds. Generic and non-generic source share the same
restricted lowering path.
Typed conversion sites carry source and target expressions resolved in that same
frame environment. The verifier rejects statically incompatible relations; runtime
checks actual identity and remaining parameter-dependent compatibility. Same-record
immutable widening materialises target records and nested member views, retains
unchanged scalars and leaves source aliases intact. Depth, work and schema quotas
bound the operation, with partial-value rollback. Array/Map/Set contracts validate
logical contents, including checked nominal children, under the same work allowance.
Same-kind collection widening copies the logical sequence and converts each child;
source storage, key equality and numeric representation remain intact. Collection
payload storage is ordinary value memory, separate from retained schema quotas and
snapshot accounting when admitted. Array literals and indexing use the existing instructions
and preserve child handles. A fixed allowlist admits 40 callback-free native
operations for collections, text, bytes, numbers and time values through ordinary
CALL, with normal arity/effect checks. They cannot construct nominal identity or
invoke callbacks. Source methods resolve through the canonical owned registry;
substituted receiver parameters (or the concatenation join) and signature slots
drive operand conversion.
Six scalar native helpers additionally use retained accepted call-argument
contracts: byte slicing, Duration construction and Path inspection. The compiler and native
allowlists are pinned against the owned and native contract registries in tests.
General native calls remain excluded. The internal `typed_native.c` adapter adds
six explicitly selected native Result/Option operations. Verification requires
full canonical enum declarations and concrete applications, caches each helper's
result expression in CALL's nonserialized target field, and recomputes it on
verification. Execution constructs checked variants only from that helper's fresh
result, retaining scalar payloads and releasing raw wrappers. Source values cannot
request adoption. Allocation/closed-budget failures use ordinary schema rollback;
V9 native results are unchanged.
Declared enums now use checked variant construction and exact-identity matching.
For a typed match, the subject keeps its type handle alive for that
instruction. When the call owner's canonical handle for a non-generic
declaration is identical to the subject's handle and can be retained,
the VM can borrow it after checking the expression and open budget.
Other cases use ordinary call resolution. The matcher checks the enum,
arm index and value kind. Distinct handles require a bounded type
comparison before the local variant indices can be compared. Each arm
is independent. Checked construction, conversion and snapshot copying
store the enum-local index in the slot that closures use for their call
environment. The name remains available for display and snapshot checks.
Ordinary v9 matching still compares names.

Variant values retain the same schema ownership as records; widening recursively
converts the selected payloads without changing source aliases or numeric kinds.
Source match lowering carries absolute instruction positions through nested bodies
and preserves extracted payload identities. Returning arms check the enclosing
function result and exit directly; mixed and all-returning matches retain correct
branch destinations. Conditional lowering uses existing conditional jumps,
converts value branches and discards statement results. Terminal children stop
operand lowering, leaving earlier stack values to frame cleanup. Empty statement
blocks emit no code. Operators reuse native arithmetic, equality and range
instructions; Boolean operators use short-circuit branches. The writer retains
assignment evidence and converts local rebindings to their declared contracts.
Ordinary loops reuse native iteration and jumps. Lowering carries the nearest
loop target, operand stack baseline and pending break offsets; nested loops resolve
their own breaks and preserve enclosing expression operands. Iterator locals
retain their sources under normal frame ownership. Pattern-binding loops reuse
checked matches: only the successful arm owns the loop scope, while the subject
and mismatch handlers retain the enclosing scope. Break skips the handler; normal
body completion repeats the subject. Statement-only matches discard arm values.
Typed interpolation uses the existing scalar renderer and preserves parser-expanded
expression order and exit cleanup. Text/count budgets apply before encoding; typed
literal part tables reject NUL because their native representation is C strings.
Length-bearing string values retain embedded NUL bytes.
Canonical Option/Result use minimal declarations pinned to
the core library and encoded under its toolchain identity, with the same per-artifact
ownership and limits. Their unqualified constructors and supported propagation
lowerings use typed variant instructions. The explicit-core writer entry accepts
core source as a separate pure input, checks all its bodies and retains functions
reached through checked direct calls. All project functions remain roots; recursive
core calls are visited once. Executable core names use a separate prefix while
nominal identities remain unchanged. This enables supported source core methods
without admitting unused callback algorithms. The module-input writer accepts the
existing loader's graph and complete source modules, checks every module, and
retains entry roots plus reachable direct dependencies. Imported executable names
use module-index prefixes; nominal metadata retains original package/version,
module and declaration identity. The pure writer performs no filesystem loading.
Unit, empty Bytes and lexical Path constructors are admitted. Path text/native
results use canonical checked Result and PathError construction with only their
documented errors. Unapproved native helpers, broader guarded forms and mutable
payload conversions remain outside this profile. Supported callable and State
paths are described below. The original enum-only entry retains its standalone behaviour.
See the [development wire contract](../../src/bytecode/FORMAT.md#version-10-opt-in-checked-record-profile).

The compiler uses `src/bytecode/decoder.panack` to invoke the native reader with
bounded time and output. Incremental compilation checks rebuilt programs with
reused functions using `check -`. Only listings and source maps need disassembly.
The historical v9 loader lives in `tests/runner/legacy_bytecode_decoder.panack`
for independent validation and byte-identical round trips.

`src/compiler/loader.panack` forms the effectful project boundary: it resolves
file-relative and logical imports, canonicalizes source paths, detects cycles
and missing files, and combines declarations in dependency order. The launcher
provides the source-checkout or installed standard-library root through the
compiler's environment snapshot; packaged layouts install the same source
modules beside the compiler artifact. It reads the release identifier from the
root `VERSION` file in a checkout or the installed copy and handles
`panack --version` without altering the reproducible compiler bytecode. The
checked program then crosses back into the pure emitter and serializer.

Before combination, `ParsedModule` retains declaration spans, visibility and import
binding syntax alongside each per-file `Program`. `module_bindings.panack` builds
local declaration/export inventories with tagged standalone/toolchain package,
relative module path and declaration name identities. Physical source paths remain
separate; original core bindings precede its existing internal callable renaming.
`LoadedProject.modules` preserves those source units. The resolver receives the
aligned declaration origins while creating diagnostics, so repeated name conflicts
in different files retain distinct locations.

Raw `ParsedModule` trees now retain `DotCallExpr` receivers, written method names,
arguments and explicit type arguments. Qualified type, function-reference and
variant-pattern spellings survive parsing. `module_resolution.panack` accepts an
explicit graph of module bindings and resolved import edges, follows selective and
namespace re-exports without changing declaration identity, and distinguishes a
namespace call from a value method before reserved `.get`/`.first` lowering.
A completed-node graph walk shares diamond dependencies while detecting cycles.
The raw expression resolver retains identities for guarded-type accessibility;
function bodies use the bound representation below. Both reject private or missing
bindings, namespace values and import/local/type-parameter collisions.
Expression references retain their original expression spans; type references and
pattern selectors currently use their owning declaration or match span.

`module_signatures.panack` now checks staged declaration signatures into tagged
core, original nominal, binder/position type-parameter and callable-effect
identities. Public signature reachability follows explicit exports by original
identity, including alternate aliases and transitive re-exports. It checks nested
array/generic/callable types, origin arity and guard helper accessibility; public
function bodies may still call private helpers. Substitution follows the owning
binder rather than source spelling. The loader first collects contracts across the loaded graph, then binds staged
function bodies, so recursion and declaration/import order cannot hide a callee.
All project programs traverse these passes. Nominal declaration lookup and export reachability still
scan the small loaded graph; this is not a scaling or indexing claim.

`body_model.panack` owns the checked-body data shared by consumers and the
intrinsic checker. `intrinsic_contracts.panack` owns common intrinsic call
evidence and State call contracts; value compatibility is supplied as a pure
callable. This keeps dependencies one-way from `module_bodies` through intrinsic
contracts to the model, with no reverse import. Existing body-type exports remain
available through `module_bodies.panack`.

`module_bodies.panack` retains a structural body tree with original declaration
call targets, tagged core operations, function-scoped lexical binder paths,
statement/branch order, tail-value distinction and source spans. Namespace calls
resolve before receiver helpers; direct core calls retain their spelling while
value methods select reserved lowering before user helpers. The loader uses this
representation instead of the old full-module raw-reference walk. Its bounded
identity-type checks cover literals, parameter/local references, annotations,
assignment, non-generic callable references, direct/qualified/helper calls with
explicit and inferred generic substitution, scalar operators, Bool conditions,
structural branch/array joins, known iterable/index types, and return compatibility.
Record and variant construction, nominal fields and exhaustive matches use original
declaration identities; payload bindings retain their lexical owners and types. Interpolated strings retain
ordered lexical-local children and decoded text parts, including repeated uses.
The explicit explanation load can retain the checker's proof-bearing conversions
into guarded targets, including source types, guard expressions, available bounds
and proof decisions; ordinary checking leaves this collection empty.
`expression_contracts.panack` shares literal decoding and exact numeric result
rules with the legacy checker/emitter; nominal identities never enter those
scalar helpers. Nominals compare original
identities; callable effects remain distinct, with the existing PureFn-to-Fn and
Nat-to-Int compatibility rules. Public function bodies can use private helpers.

A missing type is not successful validation. Deferred spans record operations
awaiting later contracts or proof checking: general core/indirect calls, guarded
operations, Nat subtraction and mixed Rat/integer joins. Async direct and indirect
calls retain their inferred result types for effect checking.
Empty arrays, Option/Result constructors and map/set creation carry tagged,
expression-owned inference holes, distinct from rigid declaration parameters.
Generic function calls gather all argument evidence before checking substituted
inputs; they cannot infer from a later expected result. Context constraints remain
on bound nodes until a whole-function solve checks shared-hole consistency and
recursive constraints, then specializes every occurrence together. Inferred locals
must be complete before the next statement, even when an unrelated proof is deferred.
Residual holes, including discarded empty values, remain explicitly deferred;
a known outer result does not certify unresolved children. Shared-constraint errors
currently use the original enclosing function span; precise multi-site evidence
is part of the later diagnostics slice.
Checked bodies distinguish invalid, deferred and checked-identity-subset status.
An invalid body cannot appear checked merely because its return type is known;
child obligations propagate through conditions and operators. Even checked-subset
status certifies only identity types. `module_effects.panack` checks purity,
ordinary/async calls and await legality against these exact signatures and body
identities, including indirect callable effects and explanation recovery for
separately valid functions. `module_emission.panack` lowers fully checked bodies,
replacing standalone function, nominal type and variant identities with
deterministic private names. The selected entry's `main` remains the launch point;
imported `main` declarations are internalized. Toolchain core names stay
reserved, and emitted ASTs use the existing version-9 bytecode format. The
source driver compiles staged programs for check, run and compile; saved
artifacts use the same verifier and VM. Source-map and explain/locate integration
remains follow-up work.

The loader builds one identity graph for every module in a staged project.
Quoted imports are confined to the entry directory or bundled standard library,
and symlink components in loaded module paths are rejected. Compiler bootstrap
uses an explicit `PANACKELTY_BOOTSTRAP_ROOT` for the staged `src/` closure,
separate from standalone project roots. `parse_program_complete` remains a
legacy single-program adapter and rejects staged syntax rather than applying
flat-name semantics.

Parsed `Program` values retain declarations in source order and immutable
per-kind name indexes constructed by `indexed_program`. Module combination
rebuilds the indexes against the combined declaration array; it never carries
module-local offsets into another program. Type, record, enum and function
lookups retain their separate namespaces and previous last-match semantics.
Variant entries retain the last matching owner, type parameters and payload,
including earlier variants omitted from a later duplicate enum declaration.
The resolver still sees every declaration and rejects duplicates as before.
These indexes replace repeated Panackelty declaration scans with native Map
operations; Maps currently use linear scans, so this is not a constant-time
lookup guarantee. AST/source ranges, diagnostics, evidence and emitted v9
semantics remain unchanged. No index is serialized into user bytecode.

`src/compiler/driver.panack` implements all four public compiler operations.
Source `run` compiles to version-9 bytes and invokes the runtime's verified
nested-bytecode boundary; saved bytecode follows the same decoder and verifier.
The executable `src/compiler/main.panack` obtains program arguments and forwards
nonzero status through the runtime boundary.

Local mutation is not an effect in Panackelty. The checker permits `mut` bindings,
loops, and assignment inside pure functions because their state cannot escape
the call. Terminal input/output and file access are runtime effects and
therefore remain unavailable to pure functions.

The VM-to-host ABI is frozen in `src/runtime/ABI.md`. It is a named-call
interface for terminal, file, argument, environment, process, filesystem-query,
and nested-execution services. Arguments and environment are snapshotted when a
VM starts and inherited by nested execution. Deterministic collection, text,
byte, conversion, and lexical path operations remain VM primitives and require
no operating-system authority. File-I/O conformance covers UTF-8 text, arbitrary
bytes, missing and denied paths, missing parents, invalid text, and embedded-NUL
rejection before host APIs can silently truncate a path.

Native subprocess launch has one process-group owner: the parent establishes
the child's group while the child waits on a private acknowledgement pipe.
After checking cancellation and the original deadline, the parent sends one
byte; the child verifies group membership before directory/stream setup and
execution. EOF is not permission, and unrelated inherited pipe writers cannot
delay a byte acknowledgement. Setup failures keep the child from executing;
existing group termination and child reaping retain descendant cleanup.

The standard library under `src/stdlib` has an implicit core and explicit
modules with a convenience `prelude.panack`. Canonical `Option` and `Result`
are portable enums loaded by every source compilation. Sorting and literal
suffix matching use private source-defined core functions selected by method
syntax; they add no VM primitives. Byte and checked-environment helpers remain
explicit Panackelty modules.
Generic source functions are checked with abstract type parameters. Calls infer
or explicitly supply a complete substitution, then validate their arguments and
result. Emission erases type arguments and retains one body per function, using
the existing tagged values and version-9 calls. Collection storage and lexical
path transforms remain deterministic VM primitives; array map/reduce retain
compiler lowering. Generic library helpers build on those operations. Stage tests
compile the complete prelude graph with both the bootstrap and self-hosted
compilers and require byte-identical artifacts.

## VM model

The internal `snapshot.c` boundary takes borrowed data and a closed schema, then
plans and copies the logical graph synchronously. Its bounded iterative traversal
rejects cycles and unsupported kinds, preserves shared nodes and computes exact
requested allocation sizes. Root, member and copy checks share the schema work
limit; copying lookup work is included in the physical traversal limit. Each copied
Value retains a reservation independent of queue/service lifetime. Iterative value
destruction releases that charge only after the last copied node dies. Snapshot
containers never gain lookup caches; application-created containers retain normal
behaviour. Source array backing stores and hidden suffixes are omitted.

Nominal snapshot eligibility follows parameters that reach stored fields or any
variant payload. A bounded least fixed point over the finite declaration graph
handles regular and expanding recursion without expanding type handles. Phantom
arguments retain their nominal identity but do not introduce stored resources.
The analysis reuses the existing 64 KiB schema workspace, allocates nothing and
rejects on work-limit exhaustion; stored resources remain ineligible.

Configured workspace is separate from payload quota: at most 4096 nodes and
1048576 traversal steps, plus the existing 65536 schema-work bound. The accounting
owner retains its fixed workspace until all snapshots are gone. It exposes usage
and workspace sizes separately; closing prevents new snapshots. This is a native
primitive; queue admission is owned by `worker_queue.c`.

The opt-in v10 writer now compiles both the existing byte worker adapter and the
experimental `internal/worker/typed` adapter. `WorkerEndpoint[T]` carries the
queue's exact payload type through generic `send` and `receive` wrappers. The
native owner still creates the queue and its endpoints; there is no source
constructor. Nullary `WorkerEndpoint` retains its legacy Bytes meaning and v9
behaviour. Generic and non-generic async functions
and direct awaited calls retain checked parameter and result contracts. A caller may handle
an adapter Result and return another type. Direct native worker awaits now carry
their own checked Result schema in opcode 30, independently of the enclosing
function's return type. That schema resolves in the current generic environment
and remains retained across suspension. Typed named function references now also
support checked indirect calls and awaits. Captured anonymous functions retain
their values and checked generic environments through the same call boundary.
Generic named function references still require a non-generic source wrapper.
Routed HTTP callback support is described below. The composite native
operations and new typed opcodes reject in v9 bytecode.

Saved-artifact tests compile the real internal worker adapter, remove the source,
and exercise success, closed queues and denied send permission with a one-event
completion ring. Local records, variants and collections preserve exact endpoint
identity, including when unrelated generic fields widen. Endpoint payload types
remain invariant; raw and foreign endpoints reject, and endpoint-bearing snapshots
remain forbidden. Generic awaits carry bounded type arguments through nested calls
and real worker suspension; cancellation releases their hidden environments before
and after wake publication. Independent wire tests reject invalid type arity,
binder scope and async effects, including unreachable calls. Allocation sweeps and
destruction at every instruction yield cover generic async entry. Malformed endpoint
descriptors still reject. Composite source fixtures carry records containing arrays
and Option values through generic wrappers. Source checks reject endpoint widening,
including nested record widening, mismatched sends, independently chosen receive
types, incorrect endpoint arity and calls outside the designated native owner.
Isolated owner-adapter fixtures handle all four native operations inside Bool-returning
functions, including generic receives. Native tests cover invalid completions,
registration failure, cancellation, callback reentry and retained-schema cleanup.

Typed direct-call dispatch reuses a verifier-derived function index in the
existing instruction target field. This field is not serialized for user-call
opcodes. It remains a result-schema cache for the relevant builtin calls.
Verification publishes the cache only after successful completion; dispatch
checks bounds and exact pointer identity before reading the callee's signature
or effects. Indexed frame admission retains owner, generic, argument and result
checks. External entry keeps its membership scan, and unresolved calls keep
their existing path. This changes neither instruction size nor bytecode version.

Typed TCP awaits now carry explicit argument and result schemas for exchange,
bounded servers, streaming workers, continuous services and worker chunk reads.
Admission checks exact callback effects and payloads, invariant worker/context
agreement, and canonical limits, readiness and summary records. Pending operations
retain their resolved contracts; native completion stamps only the known freshly
constructed wrappers. Public Duration/TcpError adapters use the same path.

Routed HTTP state, connection and writer operations now use invariant retained
host contracts and checked native signatures. Registration and listening preserve
handler/context relationships; request handles retain execution ownership and
expire with the request. Native completions preserve canonical result identity,
and route handlers return through checked frames. Public package fixtures use
the resolved-project/package loader and saved execution after source removal. Effect
checking spans imported wrappers as in the ordinary loader.

Outbound HTTP exchange and stream operations also carry explicit argument and
result contracts. Legacy numeric stream handles preserve their existing API;
public HttpStream values retain a nullary host contract alongside invocation
ownership. Ordinary and async operations keep their existing effects and timeout
types. Fresh native Result wrappers preserve the canonical identity and Str error
payload; public adapters retain their existing domain errors. Pending exchange
and read operations retain their result contracts through completion and
cancellation. Stream-open failures release any newly registered resource before
returning. Public client and stream fixtures use local peers and saved execution
after source removal. Decimal guards now retain exact addition, subtraction,
multiplication, negation and comparisons with lazy Boolean evaluation.

Typed filesystem calls now carry explicit argument and result contracts for the
15 stateless ordinary/async operation pairs. Canonical HostError, FileMetadata,
FileKind and confined-read records are reconstructed from fresh native results;
public wrappers retain their FilesystemError conversion. Pending calls retain
result contracts through suspension and cancellation. Checked source emission
also accepts existing record parameter destructuring, including generic fields,
renamed bindings and closure captures. Neither change adds source syntax.

Console input/output and ordinary/isolated process execution now use the same
checked host bridge in ordinary and async forms. Console reads retain unaccepted
input until checked result publication; process results retain the canonical
legacy native record before public conversion to termination and error types.
Existing capability, cancellation and blocking-operation restrictions remain.

Modern SHA-256 contexts and gzip decoders now retain opaque type and invocation
identity through ordinary and async calls. Failed result publication closes a new
resource or invalidates a dispatched mutation whose acknowledgement was lost.
Closed aliases retain their type identity without regaining access to the resource.
The bounded one-shot SHA-256 hash uses the existing pure native path. Legacy
numeric digest/gzip handles remain unsupported by the typed writer.

Modern filesystem staging now carries DirectoryStage identity through all seven
ordinary and async operations. Filesystem workers keep raw results; the VM thread
constructs checked values and accepts a new stage only after stack publication.
Cancellation or failed publication cleans up an unaccepted stage. Publishing
retains its existing filesystem effects even if its acknowledgement is lost.
Type metadata is released on the VM thread before deferred filesystem cleanup;
escaped handles retain identity without reviving a consumed stage. Legacy numeric
staging handles remain outside the typed bridge.

The typed writer gives entry-module declarations that share a supported native
name the same module-qualified names as imported functions. Calls and callable
references use the declaration identity. Native calls retain their original name.
Decimal formatting uses the existing checked scalar operation.

Async exit takes a Nat status and has a Unit signature. A valid exit ends
execution before the next instruction. Status values above 255 trap.
UTF-8 decoding accepts Bytes and returns the canonical Result[Str,HostError].
The public decoder still reports the position and kind of malformed input.

The original eleven invocation, time and environment operations cover
ordinary and async sleep and clock reads, environment presence/value lookup,
command arguments and async host output. ClockError retains its canonical time
module identity; missing and empty environment values remain distinct. Delayed
sleep completion passes through checked publication, including cancellation and
metadata exhaustion, and existing invocation grants remain in force.

Checked Void completion now preserves the existing distinct runtime sentinel
and one-slot return convention. Empty and statement-only bodies return Void;
direct, indirect and inferred generic calls retain that result contract. Native
generic async completion is also checked. Actual Void data is rejected at member
and element boundaries, while callbacks, empty containers and empty variants
with inferred Void type arguments remain valid. Existing source restrictions
on explicit async Void declarations, explicit Void type arguments and bare
return remain unchanged.

The thirteen remaining native compiler helpers now have checked emission:
five pure lexical-path operations and eight ordinary file, path, output and
process-exit operations. File writes and printing complete with Void; process
exit preserves the existing terminal outcome without manufacturing a return value.
Nested bytecode invocation now carries checked Bytes and argument-array contracts.
Each child is decoded and verified independently as v9 or v10, owns its resources
and runtime until drained, and releases its result before its program is freed.
Ordinary invocation returns Void; child process exit remains terminal for the
whole CLI process. Resumable execution still rejects nested invocation.
Production compiler transition, final bootstrap, composed concurrency and
performance acceptance remain pending. The default writer remains v9.
The binder limit is now 2,048, with explicit count diagnostics. Dependency discovery
uses a bounded iterative worklist, and flat left-associated Boolean chains retain
the existing lazy branch layout without recursive lowering of each link. Schema
resolution validates call ownership and binders before resolving leaf types
without graph scratch. Compound resolution clears visit states, initialises
depths on entry and releases only its successfully resolved prefix. Retained
guard indexes avoid rebuilding a declaration-wide base table; owner construction
still validates the graph. Structural schema limits are unchanged.
Decoded v10 artifacts have a 256 MiB retained
schema/value allowance, allocated on demand. The original 8 MiB profile cannot
hold even the typed value headers of a 2,000-function compiler input.
Live zero-argument nominal and core handles share owner-local weak indexes charged
with the owner. The core index has one slot per core type (13 pointers, 104 bytes
on the measured 64-bit host). It holds no owning references: final release clears
the slot, including release through a parent handle. Closed budgets still reject
resolution before lookup; reuse retains the existing handle under its reference
limit. Owners remain isolated. Generic handles and per-value charges remain
independent; caller-selected budgets and worker snapshot limits are unchanged.
The same budget can hold more repeated core references because their live handle
allocation is shared, while constructing an owner pays for the fixed index.
Arrays also retain a constructor-proven summary when all logical elements share
the same checked nominal stamp and kind. Runtime admission of a non-generic
nominal array checks its representative normally, then uses that proof. Append,
concat and snapshot copies preserve the complete-prefix invariant. Guards,
generic elements and unproven collections retain their bounded traversal. The
saved v10 compiler now selfcompiles to the ordinary candidate's exact v9 bytes;
default-writer transition and full bootstrap acceptance remain separate.

Compiler-cache and package checksums use checked SHA-256 contexts with the same
chunking and consuming finish semantics. Package diagnostics retain the native
error code through the structured digest error. The generated intrinsic-cache
decoder uses balanced tag dispatch; the persisted tag values and cache format
remain unchanged.

Named non-generic function references carry a retained callable schema and artifact
identity. Calls check the target, effect, arguments and result through the typed
frame boundary; ordinary text and unstamped or foreign closures cannot grant call
authority. Callable values may be stored and passed through records, arrays and
generic helpers. Pure-to-ordinary conversion preserves identical parameter and
result slots. Callable-bearing schemas remain ineligible for queue snapshots, and
callables remain forbidden as collection keys. V9 callable behaviour is unchanged.

Captured anonymous functions use opcode 32. Their generated bodies receive captures
before explicit parameters, with at most 64 parameters in total. Creation checks
captured values against the generated body contracts and retains its resolved
generic environment. Nested and returned closures retain that environment after
the creating frame ends. Pure-to-ordinary conversion preserves captures and type
arguments without changing the original alias. Existing capture restrictions apply;
captured State cells retain their shared identity and fixed payload contract.

Typed Array.map and Array.reduce now lower to iterator loops and checked indirect
calls, matching the ordinary compiler architecture. Receiver, initial accumulator
for reduce, and callback expressions are evaluated once in source order, including
on empty arrays. Checked callback evidence drives element and accumulator
conversions; reduce retains its checked seed type. Generic and captured pure
callbacks use the existing frame and ownership rules. This adds no opcode or
native callback entry point; v9 remains the default output. Empty receivers need
a resolved element type; bare empty-literal receiver inference remains unsupported
in this checked-body profile.

Typed State uses schema tag 6 with one invariant payload type. Opcode 33 creates
a checked cell for the canonical synchronous or asynchronous State API. Its payload
schema must admit immutable snapshot data; empty containers cannot hide cell,
callable or endpoint payload types. Reads
and updates retain the existing reservation and callback-frame behaviour; updates
require an exact pure callback contract and validate the replacement before commit.
Failure or cancellation before commit preserves the prior payload and releases
reservations. Cancellation after commit leaves the replacement published.
The cell retains its schema owner independently of Program lifetime, and backend
operations enforce its payload contract even when reached through native code.
State-bearing schemas remain excluded from snapshots, including empty containers
and unused variants. Immutable read results may widen; cells and aliases may not.
The typed writer rejects hidden State widening through nominal fields and joins
without changing ordinary v9 compatibility. TCP callback support is described above;
Routed HTTP support is described above.

The typed profile now admits bounded Nat/Int literal-comparison guards, string
requirements, Array/Map/Set cardinality and direct record-field relationships.
Schema tag 7 and the GRD1 extension retain predicates and resolved base contracts
independently of Program lifetime. Guarded values keep their ordinary representation
and records retain their base nominal identity. Boundaries check the base before
the predicate, including State and snapshots. Conversions preserve underlying
State, endpoint and callable invariance. Record relationships support exact Nat,
Int, Dec and Rat comparisons without per-check allocation. Source conversions
still require proof; validate retains structured errors and written-conjunct order.
Guarded receivers, record construction and operations use explicit typed conversion
boundaries. Nat/Int arithmetic predicates now retain exact integer and rational intermediate
values, positive-literal division and remainder, and lazy Boolean evaluation.
Evaluation uses bounded scratch storage and shared work accounting without
allocating during admission. Decimal guards use exact coefficient/exponent
arithmetic in the same bounded workspace, preserving the original stored
representation, including scale and the negative-zero flag. Decimal constants
retain a 256-digit bound. Mixed decimal/integer operations, decimal division/remainder validation and standalone Rat guard bases
remain unsupported by the existing source contract; source proof and constructor
limitations are unchanged. Existing generic-constructor inference and conversions such as
Array[Small] to Array[Nat] remain limited by source identity checking. Default
emission and ordinary identity checking stay on their v9 path.

Native schema metadata now includes an endpoint descriptor (tag 4, target zero,
one payload argument). A trusted owner can bind it only to a live invocation and
a typed queue with the exact payload schema. The stamped endpoint retains budgeted
metadata independently of the service; that metadata proves type identity, not
live authority. Expired tokens cannot mint new endpoints. Endpoints remain forbidden
in snapshots. Legacy untyped execution rejects stamped endpoints before
registration. Native v10 execution now accepts typed worker send/receive awaits
with checked canonical Result completions. Admission copies or rejects the input
before suspension, and pending operations retain no original send input. The await
uses its explicit Result[Unit,Str] or Result[T,Str] contract. Legacy v10 opcode 22
retains its enclosing-function result rule; new worker awaits emit opcode 30.
The generic endpoint spelling is an internal v10 implementation contract; no public
generic channel or default artifact transition is introduced by this checkpoint.

Native owners can now dispatch a live typed received lease into an unstarted
worker group. Admission requires a single-parameter synchronous handler from that
group’s verified v10 Program and exact equality with the declared queue schema.
Generic handler entry takes explicit closed type arguments in the same artifact
universe. The checked frame retains its own environment; arguments are neither
inferred from data nor supplied as ordinary source values. Missing, extra, mismatched
and foreign type arguments reject without consuming a worker slot. This
rejects mismatched empty collections as well as foreign nominal types. The existing
execution path checks actual arguments and returns; handlers can call generic
helpers. Successful admission retains the payload without copying it again. Lease
release and expected completion remain explicit owner actions, and neither implies
sink acknowledgement. Broader typed compiler coverage remains pending; generic
named function references retain the source requirement for a non-generic wrapper.

The native worker service now accepts mixed byte and fixed-schema queues. Typed
transfers use the same bounded wait records, cross-group cancellation barrier and
task-bound invocation grants. Native Void completions report readiness; the owner
reads values through received/discarded leases. Legacy byte read completions and untyped endpoint
minting refuse typed queues before transfer. A drained service can be
destroyed while escaped typed values retain their accounting owner. Typed language
completions and internal source endpoints use the checked v10 path described above.

Native fixed-schema queues now use these snapshots through the existing FIFO,
cancellation, close, abort and received/discarded lease lifecycle. Rejected sends
consume neither ticket sequence nor payload quota. Slot reclamation and payload
charges are independent: an escaped received field can keep quota occupied after
all message slots are free, and remains valid after queue destruction. Byte queues
retain their existing behaviour alongside the opt-in typed adapter.

The in-progress typed transport branch adds a native schema owner (`schema.c`)
independent of Program lifetime. It copies bounded record declarations and type
expressions, validates names, generic arities and binder scopes, and resolves
internal closed handles under an explicitly supplied environment. Owner and handle
allocations remain charged until their final references disappear; iterative release
does not need the original Program. Comparisons distinguish foreign universes and
phantom arguments and have a separate work bound. The v9 decoder does not populate
this metadata, and the opt-in v10 path uses it for typed values and calls. It is
the ownership foundation for the coordinated typed-artifact implementation, not
delivered composite transport or a new bytecode format.

Validation, resolution and comparison share one reusable heap workspace per schema
budget, instead of large automatic arrays on execution stacks. On 64-bit hosts it
occupies 64 KiB, plus the small controller header, as fixed host overhead outside
the schema allocation quota. It remains resident while that controller is retained.
These synchronous operations use the owning thread, are not reentrant and invoke
no user callbacks. The browser-runtime source bundle includes the schema module.

The native decoder also provides an internal `decode_schema` section reader. It
checks byte/count/text bounds before producing an independently copied owner, with
all transient arrays released on success or failure. Scratch allocation requests
are bounded by 290 KiB on the current 64-bit layout, outside the retained-owner
quota. The [development section layout](../roadmap/records/typed-artifact-execution-contract.md#development-schema-section-reader)
describes one metadata section, not a complete executable artifact. V10 decoding
uses the combined section reader below; v9 has no schema owner. Decoding alone
grants neither typed execution nor worker authority.

`vm_schema_owner_create_with_functions` validates and copies function contracts and
their parameter-type indexes into the same allocation as the declaration/type tables.
Contracts use unique binders, separate from record binders, and ordered executable
function indexes. Result and parameter types must be closed or belong to the
function's binder, including parameters nested in nominal applications.
`verify_schema_functions` checks ordinary arity and effect against the executable
table. That signature check alone establishes no typed-entry authority. The main
v10 verifier also checks typed instructions, hidden environments and operand
contracts before marking the program for checked execution. Serialized v9
programs are rejected at the version boundary.

`decode_schema_with_functions` combines the declaration/type section with a separate
fixed-width function-contract section. It checks counts and exact contract-section
length before allocating, then validates cross-section type and binder references
before publishing one copied owner. Contract scratch adds at most 160 KiB to the
schema reader's 290 KiB on the current 64-bit layout. All temporary arrays are freed
on success and failure. `decode_schema_full` adds the variant section and is used
by the v10 executable envelope. The compiler emits these connected sections.

`VMSchemaCall` owns a hidden generic environment separately from ordinary values.
Creation first checks whether the executable index names the contract at
that position. An out-of-bounds index or a different ID at that position
requires binary search of the ordered table. Creation then checks the
exact generic arity and owner of every argument (including unused arguments), then
resolves all parameter/result schemas atomically. The private construction
path uses the validated signature indices and checked argument owners
directly. Public resolution still validates caller-supplied expressions,
binders and owners. Its allocation and resolved handles
share the schema budget; failure rolls back partial resolution. Calls and extracted
handles can independently outlive Program and host-budget teardown. Typed frames
retain these environments and validate actual arguments, construction inputs and
completion values against their resolved contracts. Synchronous, resumable and
captured/async typed entries require verified program authority and checked
admission; metadata preparation alone does not permit execution.

After schema preflight, top-level sets of core scalars and maps from core
scalars to nominal values can validate entries in order without creating
child traversal frames. Maps require nominal checking mode and an even
number of slots. Each visit still consumes work before checking the value.
Map values still require the correct record or variant kind and full handle
comparison. Nested collections retain the general traversal.

A nominal handle borrows its enum group from the immutable schema owner
it retains. A null group denotes a record, including an empty record.
An enum with no variants still has a group. The pointer shares storage
with the base handle owned by guards. Only guards traverse or release
that base. Declaration-only queries still search the ordered table.

Record and variant values keep their header, child-pointer array, field-name
pointers and copied text in one checked allocation. The packed flag fits existing
Value padding, preserving its 80-byte size and prior member offsets on macOS
arm64. Names remain independent copies and children remain retained references;
there is no borrowed schema/program storage or global pool. Destruction releases
children before freeing the enclosing allocation once. Ordinary closure storage
retains its existing cleanup path. Snapshot accounting still charges the same
logical header, pointer and text bytes.

For non-generic record and variant construction, an empty Array with a validated
closed core or zero-argument nominal element can be checked without materialising
temporary schema handles. The specialisation applies only to a missing root
handle and preserves the ordinary resolver's budget and reference-count
feasibility checks, owner closure and the three schema/value work visits. Other
shapes, existing roots and unproved bounds use ordinary resolution. It adds no
cache or per-Value storage; populated arrays retain full element validation.

Schema type expressions also include Array/Map/Set applications and the primitive
Range identity. Collection arguments use the same ordered DAG references, generic
scopes, depth limits and charged closed handles as nominal applications. Map key
and value positions remain distinct. Metadata does not validate collection contents
or key eligibility. Enum groups classify nominal declarations separately from records,
including empty enums. Their named variants carry positional payload expressions
resolved through the enclosing nominal handle's generic arguments. All three
metadata sections are copied into one budgeted owner. Checked constructors and
runtime boundaries enforce nominal identities and supported collection contracts;
snapshot and queue admission retain their separate eligibility and quota checks.

Each function call creates a frame containing:

- the function's instruction stream;
- a program counter;
- indexed local slots or a map of named values;
- an operand stack.

Frames with indexed locals allocate the local slots followed by the first
16 operand slots in [one block](../roadmap/records/frame-storage.md).
The locals pointer owns the block. Growth updates both pointers after
successful reallocation. Zero-local frames allocate their stack on first
push. Named locals retain separate name and value storage.

On return, the VM releases all values. Within one advance an execution
can [reuse an initial block](../roadmap/records/live-call-frame-setup.md)
for the same indexed local count. It keeps at most one block for each
count from one to eight and clears the locals before binding parameters.
The operand stack starts empty. The VM frees any spare blocks at the
end of the advance, including on suspension and failure.

Instructions push and consume tagged values. `CALL` invokes a statically named
target; `CALL_VALUE` resolves a checked callable value and revalidates its
target, arity, and purity before invocation. `RETURN` removes the current frame and pushes
its result onto the caller's operand stack. `Void` functions use an internal
sentinel so the VM keeps one uniform calling convention even though `Void` is
not a source value. Branch and iteration instructions change the current
frame's program counter.

Direct and indirect calls use a temporary eight-pointer stack buffer for up to
eight arguments; larger calls use a heap array. Values needed beyond invocation
are retained by the callee or host before that array is released. Awaited calls
follow the same ownership contract. This changes allocation only, not bytecode
or argument order.

The native dispatcher keeps Panackelty call frames in an explicitly owned heap
array. Direct and indirect calls push frames; returns transfer results and pop
frames without recursive C execution. An internal resumable handle can advance
by an instruction budget, preserve suspended state and release an unfinished
invocation. The synchronous CLI uses the same dispatcher to completion.
The experimental host-controlled profile intercepts process exit, rejects nested
bytecode and requires trusted immediate adapters for effectful services; the CLI
retains its existing host behavior. `tasks.c` adds an internal bounded task session
with parent/child joins, virtual deadlines and generation-qualified fake print
acknowledgements. This proves pending-operation lifetimes without OS I/O,
public spawning or resource scopes. Source async functions now reuse its typed
fake-read completion path. Task slots remain reserved until session destruction.
The independent `tcp.c` adapter adds a bounded source-level TCP exchange using
nonblocking POSIX sockets and owner-thread polling. Each execution owns at most
one connection, retained request and bounded response; completion reuses the
validated bytes/error schema. The native CLI drives polling while suspended;
embedded execution requires explicit opt-in and can use zero-wait polling.
Destruction closes the descriptor synchronously without callbacks or threads.
Fake task sessions retain their existing capability restriction. WASI returns
an explicit unavailable error. No new source resource ownership model is implied.
Ownership and status contracts are in the
[VM guide](../../src/vm/README.md#internal-resumable-execution).

The VM retains dynamic safety checks even when source checking should make a
failure impossible. These include collection bounds, `Nat` underflow, invalid
matches, and missing returns. This keeps execution safe when bytecode did not
originate from the current compiler.

Bytecode version 9 uses the compact typed binary payload introduced by version
5, retains version-6 method/string semantics and version-7 indirect calls, and
retains exact rational division, conversions, and first-class Unit values.
Version 9 adds an async function flag and direct/indirect await opcodes.
Functions are serialized
in ascending Unicode name order; opcodes, constant tags, count widths, and
operand layouts are fixed; strings are length-prefixed UTF-8; and numeric
representations are minimal and deterministic. Repeated compilation of
identical inputs and load/reserialize round trips must therefore be
byte-identical. Semantic or encoding changes still require a bytecode version
increment.

The complete value model, frame rules, instruction stack effects, version-9
binary layout, control flow, verification boundary, and trap conditions are frozen in
[`src/bytecode/FORMAT.md`](../../src/bytecode/FORMAT.md). Structurally valid but
dynamically invalid bytecode traps at the VM boundary instead of exposing a
host-language exception.

The [VM execution guide](../guides/VM_GUIDE.md) complements that contract with actual
disassembly and recorded stack, local, and call-frame transitions for runnable
arithmetic, conditional-call, and loop examples.

Native strings record code-point count and an ASCII flag at construction.
Length reads that count; ASCII index, slice, and prefix offsets are direct,
while non-ASCII offsets traverse UTF-8. This removes repeated scanning during
compiler lexing without changing bytecode or language semantics.

The portable C11 seed VM under `src/vm/` independently decodes, verifies,
and executes version-9 artifacts. Its reference-counted values and
arbitrary-precision numerics use no third-party libraries. Boolean, Unit and Void construction
shares immutable static Values with an immortal reference-count marker;
retain/release leave those objects unchanged. Other heap Values retain ordinary
reference counting. Unit and Void retain distinct tags. This avoids repeated scalar allocation without changing
bytecode or language semantics. Fixed-expectation
tests run the complete program corpus and execute the Panackelty-hosted compiler
on the native VM. An adversarial instruction corpus also requires the VM to trap
on forged indirect
calls, arithmetic, byte, UTF-8, map, and operand-stack failures.

The same contract caps artifact bytes, functions, parameters, instructions,
names, text constants, operand collections, and numeric representations. Size
is checked before decoding, and length and count fields are bounded before
allocation or iteration. All remaining limits are
enforced for both loaded artifacts and compiler-produced in-memory bytecode.

## Use case: run source code

`panack run program.panack`, or the shorthand `panack program.panack`, compiles in memory
and executes the resulting bytecode. It does not create a `.bc` file.

```mermaid
sequenceDiagram
    actor User
    participant CLI as Panackelty CLI
    participant Compiler
    participant Checker
    participant Verifier
    participant VM
    participant Runtime

    User->>CLI: panack run program.panack
    CLI->>Compiler: load modules, lex, and parse
    Compiler->>Checker: check program
    Checker-->>Compiler: checked program
    Compiler-->>CLI: in-memory bytecode
    CLI->>Verifier: verify function table and instructions
    Verifier-->>CLI: verified bytecode
    CLI->>VM: run main
    loop Until main returns
        VM->>VM: execute instruction
        opt Built-in call
            VM->>Runtime: invoke built-in
            Runtime-->>VM: tagged result
        end
    end
    VM-->>CLI: main result
    CLI-->>User: output and exit status
```

## Use case: compile a bytecode artifact

```mermaid
sequenceDiagram
    actor User
    participant CLI as Panackelty CLI
    participant Compiler
    participant Checker
    participant Serializer
    participant Verifier
    participant FS as File system

    User->>CLI: panack compile program.panack
    CLI->>Compiler: compile source and imports
    Compiler->>Checker: validate types, guards, and effects
    Checker-->>Compiler: checked program
    Compiler-->>Serializer: function table and instructions
    Serializer->>Verifier: verify before serialization
    Verifier-->>Serializer: valid
    Serializer->>FS: write program.bc
    CLI-->>User: artifact path
```

## Use case: run saved bytecode

Running `.bc` bypasses the source compiler, but never bypasses validation.

```mermaid
sequenceDiagram
    actor User
    participant CLI as Panackelty CLI
    participant Loader as Bytecode loader
    participant Verifier
    participant VM
    participant Runtime

    User->>CLI: panack run program.bc
    CLI->>Loader: load artifact
    Loader->>Loader: validate magic and version
    Loader->>Verifier: verify decoded functions
    Verifier-->>Loader: verified bytecode
    Loader-->>CLI: executable function table
    CLI->>VM: run main
    VM->>Runtime: invoke built-ins as needed
    Runtime-->>VM: results
    VM-->>CLI: main result
    CLI-->>User: output and exit status
```

## Use case: reject an effect violation

```mermaid
sequenceDiagram
    actor User
    participant CLI as Panackelty CLI
    participant Parser
    participant Checker
    participant Effects as Effect rules

    User->>CLI: panack check program.panack
    CLI->>Parser: parse declarations and calls
    Parser-->>Checker: program AST
    Checker->>Effects: may pure caller invoke callee?
    Effects-->>Checker: no, callee is impure
    Checker-->>CLI: diagnostic#59; no bytecode emitted
    CLI-->>User: error and non-zero exit status
```

Purity metadata is also present in bytecode and rechecked by the verifier. An
invalid artifact cannot evade the source checker by directly encoding a call
from a pure function to an impure built-in.

Source tokens carry half-open offsets and one-based line and column positions.
The parser retains complete half-open expression spans, and the project loader supplies
the canonical owning-module path before parsing. Lexer and parser diagnostics
therefore use token positions directly; the resolver, type checker, and purity
checker preserve the nearest positioned expression as diagnostics flow back to
the driver. The public driver renders primary failures as
`file:line:column: message`, including failures from imported modules. The loader
retains a canonical-path-to-source map in `ProjectLoadState` and `LoadedProject`,
including sources that fail lexing or parsing. The pure `diagnostics.panack`
renderer uses these snapshots to append numbered lines and carets; it performs
no file I/O. Missing sources and invalid positions keep the original header.
The display escaping and tab contract is specified in `docs/reference/SPEC.md`.

## Bootstrap direction

```mermaid
flowchart TD
    Seed["Audited stage-1 compiler seed"]
    NativeVM["Portable native seed VM"]
    Stage2["Stage 2 compiler bytecode"]
    Stage3["Stage 3 compiler bytecode"]
    Fixed["Byte-identical compiler and stdlib artifacts"]

    Seed --> NativeVM
    NativeVM --> Stage2
    Stage2 --> NativeVM
    NativeVM --> Stage3
    Stage2 --> Fixed
    Stage3 --> Fixed
```

The bootstrap is complete: `make bootstrap-check` proves the fixed point, and
`make native-check` plus `make package` exercise the release path.
`make package` stages the conventional installed layout beneath a
single relocatable `panackelty/` archive root and adds the top-level README and
license plus the tested user-facing examples linked by the language tour. A
portable checksum target uses the host's `sha256sum` or `shasum`
implementation and records the archive's filename beside its digest. The
launcher derives its prefix from its own resolved path, so moving
the extracted directory preserves VM, compiler, version, and standard-library
discovery. Archive creation suppresses platform metadata sidecars and normalizes
stored ownership so release artifacts do not expose the build account. A
distribution test builds that archive, rejects unexpected paths,
files, and ownership, moves the extracted directory, and runs a standard-library
program through its public command.

The Check workflow runs on pull requests and pushes to `main`, avoiding a
second run on each feature-branch push. Concurrency groups cancel superseded
runs for the same pull request while preserving runs on `main`. Its validation
matrix partitions the canonical check into shared suites; focused developer
targets are not run again before them.

The CI packaging job is an explicit Ubuntu 22.04 x86-64 and macOS 15 arm64
matrix. Five clean suites per platform cover the complete check and package
proofs with only allowlisted commands visible, including bootstrap, native
conformance, exact-archive smoke testing, checksum generation and the packaged
quick start. The bytecode conformance suite retains the archive, checksum, source commit
and runner-image provenance as one workflow artifact; the stable package gates
require every suite to pass. The workflow has no tag or
release trigger, so producing validated CI artifacts cannot publish a release.

The separate tag workflow accepts only a tag equal to `v` plus the canonical
`VERSION`. Its read-only validation job runs `make check`; after that succeeds,
read-only matrix jobs rebuild the two native archives through `make package`,
which includes the fixed-point proof, native conformance, archive smoke gate,
and checksum generation. The final job depends on all three jobs, downloads
only their retained package artifacts, requires the exact six-file archive,
checksum, and provenance set, rechecks each digest and source commit, and then
uses its job-local write permission to publish the existing tag as a prerelease.

The final local package gate is the published quick start itself. It verifies
the adjacent checksum, extracts the README's marked program and expected output
from the archive rather than the checkout, installs the toolchain beneath an
isolated home, and runs the documented version, check, source-run, compile, and
bytecode-run commands with development tools absent from `PATH`. It also tests
the documented directory-swap upgrade and removal procedures. Both `make check`
and `make package` require this gate.

During `make check`, the functional compiler-driver checks reuse the
verified stage-2 compiler before the bootstrap phase produces stage 3 and proves
the fixed point. This keeps the proof singular without reducing its compiler or
standard-library comparisons. Focused compiler, bytecode, and VM targets combine
their internal suites with representative public-CLI checks. The complete validation phase timings are published in CI summaries and
retained as run artifacts; focused targets report timings when run locally.
`tests/profile_command.sh` adds opt-in inclusive wall-clock observations without
changing the validation graph or budget records. Native build commands, harness
groups, source probes and bootstrap stages carry parent labels; nested rows
overlap. Packaging CI retains clean suite profiles on both platforms, and the
separate profiling workflow collects focused native-warm measurements. `docs/internals/SELF_HOSTING.md` records the completed stages.

Self-hosted component unit probes execute on the native VM. Development harness
contracts use POSIX shell for fixtures and Make/archive/CI assertions, with a
Panackelty supervisor enforcing subprocess timeouts, signals and exact captured
bytes. Each invocation compiles that supervisor once into a temporary directory;
each shell group owns its isolated workspace and cleanup. `make unit` includes
the full harness; focused compiler checks include runner and corrupt-seed gates.
Sanitizer validation uses three independent jobs for VM contracts, oracle
programs, and the nested functional runner. Standalone sanitizer and coverage
commands execute the same complete sequence. Compiler probe scheduling puts
the longest independent checks first in the bounded worker pool. Harness and compiler checks
run concurrently in canonical unit validation and inside one CI job, keeping the
macOS matrix at five jobs. The local default assigns one worker to each suite;
runtime checks follow only after both succeed. One worker preserves serial execution.
Distribution checks build and install inside their temporary checkout with a
copied VM, retaining the shared executable unchanged for compiler commands.
CI assigns one worker to the harness and two to compiler probes. Runtime validation overlaps native corpus execution
with independent host/bytecode probes, retaining a two-worker bound. Native
conformance runs independent programs through two workers, each owning its
artifacts and captured streams; negative and archive gates remain sequential.
Bootstrap overlaps ordinary fixed-point verification with the independent
seed-refresh proof; their stages and publication checks remain isolated.

Both platforms partition `make check-no-interpreter` into five clean suites:
compiler/harness, runtime/functional, bootstrap, source conformance and bytecode conformance/packaging.
Each suite has an allowlisted tool environment. Together they retain the full
validation graph without repeating bootstrap after the complete check.

Compiled internal probes use a content-addressed cache under the build tree.
The key includes source names and bytes, the compiler seed, selected VM and
standard-library inputs. Cache entries contain verified bytecode and a digest;
publication follows a second input check. Every invocation still executes the
probe. Sanitizer and coverage executables have separate cache identities, and
public-CLI fixture compilation remains part of the behavioral tests. Independent
probes use a bounded worker pool with ordered output; setup and fixture mutation
remain serial.

## Rational and Unit values

The compiler recognizes `Rat` and `Unit` as first-class types. Integer division
emits the existing `BINARY /` instruction; the VM constructs a normalized exact
rational. Integer operands may participate in rational arithmetic. `()` lowers
to a pure `$unit` call and remains distinct from the internal Void sentinel.
Conversions and natural quotient division are pure runtime services. The native
VM owns arbitrary-precision numerator/denominator storage. Bytecode 8 rejects earlier artifacts because `/`
changed semantics. The compiler itself now uses explicit `quotient` calls.

## Opaque paths and time

The checker recognizes `Path`, `Duration`, and `Instant` as opaque types.
`src/stdlib/path.panack` owns path error declarations; `src/stdlib/time.panack`
owns clock/duration errors and portable duration arithmetic. The native VM
implements checked construction, lexical path operations, exact tick storage,
and clock reads in `src/vm/host_types.c`, declared by `host_types.h`.
Only `instant_now` crosses the host boundary. Both verifiers enforce its effect
and builtin arity; runtime tags prevent forged records from acting as opaque
values. These opaque types retain their original call-based representation;
the separate async extension adds the version-9 await instructions.

## Typed host capabilities

`src/vm/host_capabilities.c` owns typed POSIX file operations, process orchestration,
checked UTF-8 decoding, and sleep. The compiler and verifier register their exact
arities and effects. Processes use fork/exec with a launch-error pipe, a dedicated
process group, nonblocking pipe polling, bounded buffers, and monotonic deadlines.
`stdlib/host`, `stdlib/filesystem`, and `stdlib/process` define structured results.
The existing string-based file ABI remains necessary for the compiler bootstrap.

`stdlib/testing` is an explicitly imported Panackelty source module. Pure
assertions construct structured outcomes; effectful reporting prints them in
caller order. It adds no VM primitive or bytecode format change. Process checks
use the existing host APIs without introducing a second execution engine.
`stdlib/testing_files` now uses the existing typed filesystem boundary for
sorted immediate directory discovery and atomic temporary workspace creation.
Callers explicitly remove workspace contents before releasing the empty
directory; no new VM primitive or recursive removal operation is introduced.
`stdlib/testing_commands` routes through the existing typed `process_run`
boundary. Pure result comparators preserve byte-exact output and the
completed-process/host-error distinction; effectful wrappers return ordinary
`TestResult` values for deterministic reporting. It adds no new host ABI.

The [test suites](../../tests/README.md) combine Panackelty-hosted behavioral tests,
direct native C tests, and portable golden fixtures. The fixed-point bootstrap
and exact-artifact release gates provide independent evidence.
The `tests/runner/main.panack` selects twenty-five discovered success fixtures,
twenty example programs, and forty-one expected failure fixtures. It checks
source, compilation, and bytecode for successes; the failures check `check`
and `compile` diagnostics and require no bytecode artifact. Six selected
failures also assert exact diagnostics for `run` and `disasm`. Diagnostics are
normalized to `<case>` for exact comparison across checkout locations. It
verifies that every example source has a corresponding expected output and vice
versa. During `make check`, the native oracle smoke program executes this
runner and captures its successful report in a fresh check-session directory.
The functional phase reuses that observation alongside its self-hosted compiler
driver check. `runner_smoke` compares the exact report from source and bytecode;
standalone functional and oracle targets each execute the full runner. The
session is removed after the check, including on failure. Each owns an isolated workspace and reports cleanup failure. Native
harness tests inject report/fixture errors and assert failure and cleanup.

Direct bytecode/verification coverage runs in
`tests/runner/bytecode_unit.panack`, `tests/runner/bytecode_native_unit.panack`
and the native C verifier contracts in `tests/unit/vm/native_modules.c`.
These share fixed version-9 and malformed artifact vectors and compare exact
canonical artifacts and disassemblies. Fixture provenance and wire-format
expectations are documented in
`tests/fixtures/bytecode/contract_cases/README.md`.

The direct lexer, parser, resolver, type-checker, and purity contracts run in
`runner/compiler_lexer_unit.panack`, `runner/compiler_parser_unit.panack`,
`runner/compiler_resolver_unit.panack`, `runner/compiler_checker_unit.panack`,
and `runner/compiler_purity_unit.panack`
under `make unit` and `make check-compiler`. The parser imports the real compiler
module and checks 192 fixed syntax/diagnostic expectations across four entry
points. The resolver checks 26 fixed expectations for lexical names and
already-loaded module graphs, including precise imported-module diagnostics.
The checker checks 31 fixed source expectations and three module graphs.
The purity probe checks ten fixed sources and one module graph. Success requires
`ok`; failures retain specific diagnostic expectations. Independent goldens
and native/bootstrap checks are mapped in `tests/ORACLE_REPLACEMENT.md`.
The `cli_check_disasm` fixture checks source and bytecode validation, matching
disassembly, malformed bytecode rejection, and legacy source extension rejection.
The `cli_commands` fixture checks bare source/bytecode invocation, default
compile output, argument forwarding, process exit and stderr, help, and version.
The `cli_environment_files` fixture checks explicit environment overrides,
text and binary file round trips, missing paths, invalid UTF-8, and
permission denial on unprivileged POSIX hosts.
`cli_rational_failures` checks six source and bytecode runtime traps;
`cli_diagnostic_display` compares two exact diagnostic displays.
For `compiler_skeleton`, it resolves the `source.path` target physically within
the checkout and uses the verified stage-two compiler artifact for the bytecode
check when supplied by the bootstrap recipe.
For the `stdlib` case, a POSIX shell child unsets `PANACKELTY_STDLIB_VALUE`
before invoking the public CLI, preserving the functional suite's environment isolation without changing
the typed process API.

## Native VM module boundaries

The runner in `src/vm/main.c` delegates decoding to `decode.c`, semantic checking
to `verify.c`, and stack-machine execution to `execute.c`. `program.h` owns the
decoded representation and fixed opcode numbers. `value.h` owns runtime value
layout, while `vm.h` describes the invocation context. Reader and frame internals
stay private. Headers are self-contained. The inline accessors in `value.h`
check the layout flag before reading optional ownership information.

The value tag and Boolean flags share alignment padding. Ordinary values use
`Value`. Checked records and variants, closures, State cells, typed host and
endpoint handles and every worker snapshot node use `ExtendedValue`. Its
first member is a `Value` with the extended flag set. The schema handle and
snapshot reservation follow the base. Both may be present on the same node.
Constructors choose the allocation size before publishing a reference.
Packed names and pointers start after the complete header in either layout.
Borrow the original pointer to an extended value. Copying its base alone
would leave the flag set without the corresponding storage.

Schema and snapshot quotas charge and release `sizeof(ExtendedValue)` per
applicable header. The [layout comparison](../roadmap/records/compact-base-values.md)
records the sizes and worker limits on the measurement host. Native consumers
rebuild together. Serialised values and bytecode are unchanged.

Optional schema/snapshot ownership is released only when its pointer is present,
without gating cleanup on the program version. Direct typed-call scratch owns
only the successfully resolved generic prefix; failure releases that prefix and
never reads unused slots. This avoids empty cleanup calls without changing
non-null ownership or quota accounting.

Value lifetime, exact arithmetic, rendering, UTF-8 traversal, and host services
are separate translation units. Builtins are grouped into text, collections,
numerics, nested execution, and host services. One registry supplies arity, purity,
and handler selection to verification and execution. Each entry also has a static
internal execution classification, allowing special async/host dispatch without
repeated name comparisons. Capability checks, coverage gaps and external host
callback names retain their existing behavior; the classification is not encoded
in bytecode. Nested execution intentionally
calls back into the VM after decoding and verifying its child program.

With a zero count, `OP_MAKE_ARRAY` creates a fresh array value without a
temporary operand buffer or backing slots. Separate literals keep their
own identities for worker snapshot accounting. The first append allocates
storage for the new array.

Array append can share a backing store between a prefix and one extension,
with separate visible lengths. Branches, possible ownership cycles and large
object graphs copy;
dropping an extension releases its extra child immediately. This preserves
persistent semantics while amortizing eligible growth. The value model records
the bounded sharing and failure-cleanup invariants.

The Makefile compiles each component once, tracks generated header dependencies,
and reuses those objects for direct C contract tests. Native process tests reuse
the production runner. Sanitizer and LLVM branch-coverage targets use separate
build trees and also run in CI. A separately compiled fault-injection harness
redirects VM allocations and selected host syscalls, sweeps each allocation
failure position, and asserts memory, descriptor and child-process cleanup.
Production builds contain no fault controls.
See `src/vm/README.md` for the complete file map and ownership conventions.

The remaining direct compiler contracts now run in
`tests/runner/compiler_contracts_unit.panack` (201 assertions) and
`tests/runner/compiler_integration_unit.panack` (133 assertions), under both
`make unit` and `make check-compiler`. They cover emitter instructions, diagnostic
rendering and source snapshots, loader/imports and driver commands, generics,
inference, types and host boundaries. The probes use fixed expectations;
their provenance is recorded in
`tests/ORACLE_REPLACEMENT.md`. Seed regeneration uses verified self-hosted stages.


Direct VM execution and loader contracts run in `tests/runner/vm_unit.panack`
against the portable corpus in `tests/fixtures/vm_contracts`. Its 177 assertions
include native module, bigint and allocation-failure wrappers; header isolation
runs in `tests/native_headers.sh`. `make native-vm-contracts` runs this group,
and `make unit`, `make check-vm`, sanitizer and coverage gates include it.
The VM corpus checks 61 fixed execution contracts, including 21
per-artifact C return-kind assertions. Fixed independent arithmetic expectations
and builtin signatures run in `make native-oracle-contracts`.
The opt-in [fuzzer](../../tests/fuzz/README.md) reuses these independent seeds
for decoding and verification only, with unconditional cleanup and no execution
of input programs. Its smoke and manual campaign remain separate from normal
compiler builds.

Direct host, runtime and standard-library assertions run in
`tests/runner/host_runtime_unit.panack` with reviewed source and malformed
bytecode fixtures in `tests/fixtures/host_runtime`. The probe asserts native
process, file, path, environment and timing contracts and exact testing-library
reports. Direct C host checks and forced failures run under instrumentation.
The [fixture guide](../../tests/fixtures/host_runtime/README.md) describes direct native
evidence, fixed oracle fixtures and bootstrap cross-checks. Functional source
and bytecode cases verify public behaviour on both supported platforms.

### Change-aware validation routing

The Check workflow always starts on PR updates and main pushes. Its `changes`
job tests the routing/checking scripts, compares the complete merge-base-to-head
diff, and selects `docs` only when every old/new path is an allowlisted regular,
non-executable informational or audited process file. The local
`scripts/validate_change.sh` entry point consumes the same selector with staged,
unstaged and untracked inputs; its plan reports owners from
`scripts/validation_components.sh`. The
[component dependency map](../../tests/README.md#component-dependencies-and-retained-coupling)
explains why every non-document owner still selects the full integration envelope.
Unknown paths/history, executable documents,
symlinks, specifications, packaged inputs and mixed changes select `full`.
Renames are expanded to deletion/addition so neither path is hidden.

On both routes it checks documentation and local links; the documentation route
requires no native build or sockets. It checks whitespace in the change, document
conflict markers/NUL bytes, local inline/image/reference link destinations and
incoming links to informational files. It performs no network link requests
and does not validate heading fragments or implement a full Markdown parser.
The `test` and two `Package (...)` checks are short, bounded result gates on
Ubuntu. They always verify classification and the applicable execution result;
failed/cancelled/missing classification or full work fails them. The package
gates require the complete platform matrix to pass. Documentation-only changes
require full work to be skipped and produce no archive build or upload.
Cancellable `test_run` and `package_build` matrices retain every original
test, sanitizer, coverage and supported-platform packaging proof on the full
route. Ordinary validation uses the same unit subtargets as `make check`;
runtime and functional checks share a fresh session-local runner report.
Website and browser validation run independently in their own repositories;
core validation retains native checks and package acceptance.

## VM/compiler boundary audit — 2026-09-30

Work record: [modularity task #106](https://github.com/sproates/panackelty/issues/106).
Audited revision: `5b508e7704380c46ce233339d12bd4408333609b` (website PR #108).
This is an investigation, not a new execution ABI or an implementation change.

**Finding: the VM already builds and executes independently of the compiler.**
Self-hosting creates a compiler-to-VM runtime dependency, not a VM-to-compiler
implementation dependency. Separate source-module compilation is a different
problem and is not required to preserve this component boundary.

### Dependency and contract map

| Component or workflow | Actual dependency | Meaning |
| --- | --- | --- |
| `make native` | `src/vm/*.c`, their headers, C toolchain, Makefile, VERSION and profiling shell helper | No compiler source, seed or standard library is needed |
| `native-unit`, `native-fault`, native bigint and header checks | C VM objects and C test sources | A useful compiler-independent test layer already exists |
| `native-vm-contracts`, `check-vm` | Panackelty test runner compiled by `tests/run_probe.sh`; broader targets also use compiler oracles | Test orchestration introduces compiler dependencies; the fixed bytecode subjects do not require compilation |
| Compiler | Compiler bytecode executed by VM; source imports and standard library while compiling | Expected self-hosting dependency; compiled applications need only their required runtime services |
| `panack` launcher | Checks VM, compiler seed, stdlib directory and VERSION before dispatching even a `.bc` input | Runtime-only installation is rejected before its direct VM execution branch |
| `install`, `package-archive` | Full launcher, VM, compiler seed, stdlib and documentation bundle | No dedicated runtime-only package target currently exists |
| Browser target | VM core plus an appropriate host implementation | Compiler separation alone does not provide browser compatibility |

The versioned contract is [FORMAT.md](../../src/bytecode/FORMAT.md): byte encoding,
version rejection, opcode semantics, calling/effect rules, validation and runtime
traps. Observable builtin names, argument/result kinds, effects and host behaviour
also matter; consult [SPEC.md](../reference/SPEC.md), the VM builtin registry and the compiler's
corresponding declarations. Compatibility tests must compare both implementations
against independent expectations, rather than merely checking they agree.

Private C layouts and ownership mechanics in
[VALUE_MODEL.md](../../src/vm/VALUE_MODEL.md) are implementation contracts, not a reason
to freeze every internal representation in the bytecode ABI. The experimental
C resumable/task APIs are explicitly not a stable embedding ABI. Nested-bytecode
services in `builtins_vm.c` execute supplied bytecode; they do not load a compiler
implementation implicitly.

### Reproduced evidence

On Linux x86_64 with Ubuntu GCC 13.3.0, create an empty temporary directory and
copy only `Makefile`, `VERSION`, `src/vm/`, `tests/unit/vm/`,
`tests/profile_command.sh` and `tests/native_headers.sh`, preserving paths.
There must be no `bootstrap/`, `src/compiler/`, `src/stdlib/` or `panack` launcher.
From that isolated directory run:

```sh
make native native-unit native-fault build/vm/test_bigint
./build/vm/test_bigint
sh tests/native_headers.sh
```

All commands passed. Native module tests include resumable execution, task and
async contracts, decoder mutations, verification, values and ownership. The
fault suite reported **1,903 allocation failures checked**. The bigint probe
printed `8999999999999999999999999999991`,
`999999999999999999999999999999`, and `1`. The unstripped VM executable was
106,208 bytes on this host and linked libc; this is not a portable distribution
size estimate or a WebAssembly size prediction.

Next copy `tests/fixtures/vm_contracts/` into the isolated tree. A temporary Node
harness decoded each manifest entry's hexadecimal artifact, invoked
`./panack-vm <mode> <artifact>` with a 30-second timeout and 1 MiB output bound,
and compared exit status and raw stdout/stderr with the checked-in expectations.
**All 145 manifest cases passed**, including successful execution, runtime traps
and invalid artifacts. No Panackelty compiler was used to produce these inputs.
The temporary harness adds no project dependency and does not replace the
canonical Panackelty runner or its additional wrapper assertions.

For reproducibility, the harness algorithm is:

```js
const fs = require('node:fs'), cp = require('node:child_process');
const assert = require('node:assert');
const dir = 'tests/fixtures/vm_contracts/';
for (const c of JSON.parse(fs.readFileSync(dir + 'manifest.json'))) {
  const p = dir + c.name;
  const hex = fs.readFileSync(p + '.hex', 'utf8').replace(/\s/g, '');
  assert(/^(?:[0-9a-f]{2})*$/i.test(hex));
  fs.writeFileSync('case.bc', Buffer.from(hex, 'hex'));
  const r = cp.spawnSync('./panack-vm', [c.mode, 'case.bc'], {
    timeout: 30000, maxBuffer: 1048576
  });
  assert.ifError(r.error);
  assert.strictEqual(r.status, c.status, c.name);
  assert.deepStrictEqual(r.stdout, fs.readFileSync(p + '.stdout'), c.name);
  assert.deepStrictEqual(r.stderr, fs.readFileSync(p + '.stderr'), c.name);
}
fs.unlinkSync('case.bc');
```

Changing the version field of a successful fixture to v8 was rejected with
`unsupported bytecode version`. Copying the unchanged `panack` launcher into this
runtime-only tree and asking it to run a valid artifact returned status 127 and
`native toolchain not found`, confirming the launcher prerequisite above.
Some corpus descriptions and source comments still say v8, reflecting historical
origins; the decoder enforces v9. Future fixture work must distinguish historical
capture metadata from current bytes and expected semantics.

### Recommendation and bounded follow-ups

Keep the existing component architecture and repository. Do not introduce a
linker, separate repository, new bytecode version or stable C embedding ABI to
solve a separation that already exists.

A **small-to-medium implementation slice, estimated one PR**, could expose a
clearly named compiler-independent native test aggregate and a runtime-only
package. Choose explicitly between documenting `panack-vm` as the runtime command
and allowing bytecode-only `panack` dispatch without compiler files. Preserve the
full developer installation and public source commands. Include relocated archive
execution, missing compiler/stdlib, valid and incompatible bytecode, arguments,
exit/trap behaviour, checksum/provenance and supported Linux/macOS tests. Retain
all existing source/bytecode integration, bootstrap, sanitizer and coverage gates.
This slice is recommended for assessment, not yet authorised implementation.

For compiler-independent execution of the full fixed corpus, prefer a reviewed
precompiled Panackelty harness with version/digest and reproducible regeneration,
or a bounded native fixture driver. Evaluate stale-fixture and duplicated-runner
risk before selecting either. Maintain source/bytecode parity in integration CI;
independent VM tests must not silently replace compiler-to-runtime compatibility.

A browser experiment can proceed without waiting for that packaging slice.
The concrete portability concern is host integration: `host_capabilities.c`
uses POSIX processes, descriptors, `poll`, signals, `waitpid` and sleeping;
`host_types.c` uses monotonic clock access; `host.c` supplies synchronous file I/O.
The current wildcard VM build links these host implementations. A browser port
must select/adapt services and explicitly reject unavailable operations while
preserving bytecode verification and observable supported semantics. Resumable
instruction budgets do not bound expensive builtins, allocation or cleanup in
wall-clock time. No WebAssembly build, browser timing, iPhone test or resource
isolation claim was established by this audit.

Dependency-aware probe caching and separate compilation retain their original
scope in #106. This audit neither measures incremental-cache savings nor promises
a reduction in full validation time. The next choice should compare browser
feasibility, runtime packaging and cache evidence on their own user value.

## Browser ownership and website delivery

[Panackelty Browser](https://github.com/sproates/panackelty-browser) owns the
WASI build, browser host adapter, JavaScript runtime, worker/controller, UI,
examples, asset versioning and browser tests. Core supplies the explicit
`browser-runtime-bundle`; the browser repository pins its core revision.
Its native CLI/corpus comparisons also use test-only fixtures from that same
revision. The development bundle declares bytecode version 10 and includes
compiler-v10.bc. The browser build must support that manifest and seed before
moving its pin from a v9 bundle.

The browser's single Check workflow verifies deterministic builds, native/WASI
contracts and all browser scenarios before publishing a checksummed versioned
release. No browser implementation, npm lockfile, SDK installer or duplicate
browser build workflow remains in core. Native validation and bundle conformance
remain core responsibilities; a deliberate downstream dependency update runs
browser compatibility checks when core changes are adopted.

The [website repository](https://github.com/sproates/panackelty-website) owns website validation/publication and reviewed
browser pins. Core owns coverage generation and native/bundle conformance.
Core CI never provisions browser engines or deploys a website. Downstream
repositories retain their own runtime compatibility and publication gates.

The original preparation and delivery shipped in PRs #113 and #115. The historical
experiment below retains its original measurements and caveats.

## Browser-playground feasibility — 2026-09-30

Work record: [issue #110](https://github.com/sproates/panackelty/issues/110).
This bounded experiment used native baseline `a35e4e11da9412a7ede03d0c12e826d9428cb2ff`.
The existing compiler seed runs on a WebAssembly build of the VM and compiles
editable complete programs. This establishes executable Wasm feasibility under
Node, not supported browser-platform delivery or a persistent REPL.

### Prototype boundary

A disposable worker loads the existing v9 compiler seed and standard-library
sources into Emscripten's in-memory filesystem. One VM instance compiles
`/main.panack` to `/main.bc`; another instance verifies and executes that
artifact. Source, diagnostics and output remain local to the worker/page; there
is no server-side compilation or user JavaScript evaluation. Each Run creates a
fresh worker. Compiler failure prevents execution. The UI inserts output as text.

The C sources, bytecode format and seed are unchanged. The research build replaces
only `host_capabilities.c` with this deliberately restrictive adapter:

```c
#include "host_capabilities.h"
#include "vm.h"

Value *host_capability_call(VM *vm, const char *name, Value **arguments)
{
    (void)name;
    (void)arguments;
    vm.error = "VM trap: host capability unavailable in browser experiment";
    return NULL;
}
```

It rejects the whole typed capability dispatcher, including processes, typed
filesystem operations, sleeping and host UTF-8 decoding; this is broader than a
finished browser adapter needs to reject. Legacy bootstrap file calls use MEMFS,
not the device filesystem. Standard input returns EOF. The compiler's stdlib
path must be set in `preRun`, before libc snapshots the environment. Emscripten's
[filesystem overview](https://emscripten.org/docs/porting/files/file_systems_overview.html)
and [module lifecycle](https://emscripten.org/docs/api_reference/module.html)
describe the underlying mechanisms; the experiment tests their use here.

The first strict build with all native sources failed at `HC_MAX_NS`: a 32-bit
`size_t` can never exceed the 64-bit duration bound. Removing the POSIX component
avoids that compile error and unsupported process services. This does not repair
or certify the other host operations for wasm32. General 32-bit host portability
requires a separate audit rather than suppressing compiler warnings.

### Limits and cancellation

The page terminates its worker on Stop, a terminal response or a 15-second timer.
Tests terminate a running infinite loop and successfully run a new request.
The source/output bounds are 32,768 JavaScript string code units (not bytes);
an overflow diagnostic is additional output. Output accumulates in the worker,
preventing a message per printed line. Overflow posts one terminal response;
the owning page must terminate the worker. Throwing from the output callback was
insufficient in the initial experiment: libc could convert it to a write error
while the program continued. Worker termination is the cancellation boundary.

Each instance has a 2 MiB C stack, growable linear memory capped at 256 MiB,
and untrusted-bytecode verification. Compiler and runtime instances can coexist
until garbage collection; JavaScript buffers and MEMFS use additional memory.
The cap therefore is **not** a total tab/worker memory limit. Background tabs can
delay timers. Input validation, Wasm isolation and these responsiveness controls
are not a security certification, a real-time guarantee or a finished embedding
API. The current CLI execution path is reused; budgeted cooperative execution is
not required for this disposable-worker experiment.

### Reproduction and review source

The measured toolchain is Emscripten 6.0.10, SDK release
`666337b525e673e769121856d175f6f52b8ead64`, with Node 24.19.0 on Linux x86_64.
Compile the VM C sources except `host_capabilities.c`, substitute the adapter,
and use `-O2 -std=c11 -Wall -Wextra -Werror -pedantic -Isrc/vm` plus:

```text
-sMODULARIZE -sEXPORT_NAME=PanackVM
-sEXPORTED_RUNTIME_METHODS=FS,callMain,ENV
-sALLOW_MEMORY_GROWTH -sMAXIMUM_MEMORY=268435456
-sSTACK_SIZE=2097152 -sEXIT_RUNTIME=1 -sENVIRONMENT=web,worker,node
```

The SDK was isolated outside this repository. Emscripten itself uses Python;
that is an unresolved **production-build constraint**, not a new prerequisite
for Panackelty. The repository's no-interpreter policy and native validation are
unchanged. A production proposal must select a compliant build route or seek an
explicit policy decision; shipping opaque generated binaries is not a substitute
for a reproducible, reviewed build pipeline.

### Result and next gate

The [measurement record](../../tests/VALIDATION_PROFILE.md#browser-playground-feasibility--2026-09-30)
records actual Wasm execution, corpus differences, sizes and sample latency.
The architecture is promising enough for a focused browser integration proposal:
there is no need to rewrite the compiler, split repositories or introduce a new
bytecode ABI. Before production delivery, resolve the build-policy constraint,
exercise real Safari/iPhone and desktop browsers (including private-host asset
loading), test memory pressure/cancellation and define the supported host surface.
Automated browser rendering was unavailable in this environment; Node worker and
DOM-stub tests do not replace those checks. Cold network/phone performance is
unmeasured. The hosted page is supplied for user review, not labelled certified
for iOS. Persistent definitions, redefinition and state recovery remain separate
REPL design work. Public-site integration is unscheduled; estimate one or two
implementation PRs only after the toolchain/browser gates are resolved.

<a id="bounded-tcp-server-contract--proposed-implementation"></a>

## Bounded TCP server

The [source contract](../reference/SPEC.md#native-tcp-server-development-toolchain) implements
one finite awaited owner with named async handlers. `stdlib/tcp` supplies an
ordinary limits record; the compiler lowers `tcp_serve` to reserved `$tcp_serve`.
Encoding stays v9. Both verifiers require an async call and arity four. Runtime
checks validate record fields, integer ranges, actual handler ownership/kind and
completion shapes, preserving old saved user functions with the public name.

`tcp_server.c` owns a nonblocking listener and at most 32 reusable connection
slots. It retains at most 256 outcomes in acceptance order. `tcp_serve` moves
each connection through EOF-read, handler-start, handler-run, write and free
states. The additive streaming mode starts a worker on acceptance; only that
child can register a bounded read, which moves the client into readiness polling
until one chunk or EOF is completed. Per-client request bytes remain cumulative
against the same hard limit, and the worker's typed context value is retained by
the server owner for each accepted child. Poll
snapshots include the unique admission index as well as the descriptor: an
expired slot and reused descriptor cannot receive stale readiness. There are
no externally queued server completions or native producer callbacks.

`tcp_server_poll` performs bounded socket work, never user bytecode.
`tcp_server_advance` dispatches at most the supplied instruction budget, one
instruction at a time in rotating handler order. Each handler owns a child VM
context over the parent's borrowed verified program and snapshots. Ordinary
async effect checks remain active. Handler outbound TCP uses the existing
execution-owned exchange; the server rechecks these waits at most 1 ms apart
rather than exposing child descriptors. Ready handlers force a zero-wait poll.
This bounded polling adapter is not a scalable general-purpose reactor.

Per-client deadlines are checked before polling, after readiness and around
handler steps, including nested outbound awaits. Stopping closes admission and
begins bounded drain; destruction synchronously tears down child executions and
sockets. Expected client errors are reports, while handler traps/allocation
failure fail the owner. Separate embedded listening opt-in prevents existing
outbound permission from authorizing a server; children do not receive listening
permission, so recursive server invocation traps. WASI returns unavailable.

The CLI drives the same resumable dispatcher and owner pump. This does not
extend the fake-host `VMTasks` experiment into a public source scheduler or add
resource handles or general source spawning. Continuous admission is a separate
mode described below. HTTP framing
and server behavior remain in the Panackelty package.
The [roadmap](../roadmap/records/bounded-async-tcp-server.md#bounded-async-tcp-server) owns delivery state and the
subsequent broader grooming decision. Tests cover native ownership, source and
saved-bytecode peers, allocation/descriptor faults, capabilities and browser
rejection; [coverage evidence](../../tests/COVERAGE.md#bounded-tcp-server) records limits.

## Continuous HTTP service and console adapters

`tcp_server.c` reuses the finite transport's listener, reusable client slots,
request deadlines and drain pump for continuous admission. Continuous mode retains
three summary counters instead of per-client result history. It refuses sequence
wrap, so stale poll identities cannot become valid again. A child execution runs
the post-bind readiness callback before admission; readiness failure closes the
listener, and stop cancels readiness without waiting for a blocked host operation.

`execute.c` installs CLI signal handlers while a continuous service is active.
Handlers only set a `sig_atomic_t` flag; the owner pump performs stop and restores
previous dispositions when the service ends. Embedded executions retain explicit
stop and separate listening, outbound, filesystem and console grants. Request
children inherit the granted filesystem and console services, never listening.

`packages/http/src/server.panack` exposes typed routed server handles and named
async handlers. `http_runtime.c` retains listeners and drives request children;
`http_state.c` owns opaque server, connection and response state. The package owns
routing, framing, request construction and response policy. The internal
`stdlib/http_runtime` bridge carries typed handles rather than public transport
configuration. Source-launcher child executions own and drain their own runtime
before releasing the compiled program. Low-level TCP services remain separate.

`console_write.c` owns bounded asynchronous stdout/stderr workers for
`stdlib/async_host`. Four retained operations, each at most 16 KiB plus newline,
use copied input and duplicate descriptors. Workers suppress SIGPIPE using the host signal/descriptor mechanism, publish their
owned result under a mutex, and never resume bytecode. Abandonment suppresses
completion delivery; host I/O may continue until the descriptor operation returns.
Arguments use the execution snapshot and exit uses the existing CLI/embedded exit
boundary. Filesystem and console capacities are separate.

## Static directory service and installed tool

`packages/static_http` owns URL decoding, MIME selection, directory indexes,
redirects, configured headers and file-to-response policy. Its only package
dependency is `packages/http`; async file and console operations use the existing
isolated adapters. A contextual routed-server fallback carries root identity and
application policy. Generic protocol errors belong to the framework; static file
responses retain configured application headers and stricter byte limits.

```mermaid
flowchart LR
    Launcher[Website assembly and launcher] --> Tool[tools/http-server]
    Tool --> Static[packages/static_http]
    Static --> HTTP[packages/http service and server]
    Static --> Files[stdlib/async_filesystem]
    HTTP --> Transport[Existing continuous transport]
```

`tools/http-server/src/main.panack` owns CLI configuration and readiness output.
Installation compiles it to `share/panackelty/http-server-v1.bc`; the installed
`bin/panack-http-server` resolves the sibling runtime and bytecode relative to its
own location. Source packages remain installed for library consumers. Moving the
whole installation does not require recompilation or an adjacent source checkout.
Website assembly and process orchestration remain in the website repository.

## Asynchronous confined filesystem adapter

`src/vm/root_read.c` provides native worker ownership for the isolated
`stdlib/async_filesystem` module. It reuses the rooted resolver in
`host_capabilities.c`; synchronous package-loading calls retain their existing
contract. Root identity lookup supports startup validation of an empty directory.

Workers own copied inputs and their result values. A mutex protects completion
publication; only the execution owner resumes bytecode. Each execution has a
separate pending filesystem operation and an explicit embedded filesystem grant.
The native server passes that grant to children and polls pending operations
through its existing bounded service loop. Network permission alone grants no
filesystem access. The CLI's single-operation adapter can wait for completion
without spinning.

The process-wide bound is 32 retained operations. Cancelling an execution marks
its operation abandoned and returns without waiting for host I/O. An abandoned
worker frees its state and admission slot when its host call returns. No worker
retains the VM, its program or coverage state. Cancellation therefore preserves
VM lifetime safety even when a filesystem is slow; physical I/O completion and
resource release can occur later. The fault harness protects concurrent allocation
bookkeeping and can pause a read to prove this cancellation path deterministically.

Temporary-file/directory creation retains its worker until the owner acknowledges
result delivery or cancellation. A successful stack handoff transfers ownership;
otherwise the worker removes the created file or empty directory. Failed cleanup
reports the path and native error on stderr without recursive deletion. The owner
releases its result reference before waking the worker after successful handoff,
so reference counts are never shared concurrently with resumed bytecode. This
does not roll back other filesystem writes or guarantee cleanup on process exit.

## Native HTTP client (P5 proof of concept)

The alpha.17 diagnostic export shares request dispatch between GET and bounded
POST. The package owns method/header construction and byte-counted Content-Length;
the existing async stream still enforces a 64 KiB total request bound. POST
preflights that bound before opening transport. Typed application codecs are
illustrated by the gateway/greeting example, outside the HTTP implementation.

The [P5 design](../design/NATIVE_HTTP_CLIENT_DESIGN.md) keeps URL/request/response
semantics in `packages/http` and uses a private native transport intrinsic only
for DNS, connect, verified TLS and bounded raw duplex I/O. The current adapter
uses libcurl multi connect-only mode; neither libcurl's HTTP parser nor its
types and error strings cross the source boundary. The package owns response
framing and typed errors. The backend is replaceable after alpha.13 evidence.

The same adapter provides `stdlib/http_stream` for blocking command-line
consumers. It retains one 16 KiB receive buffer per connection and counts total
raw bytes against the caller's bound. A VM-owned handle table closes abandoned
connections at teardown and is reset in child/task invocation contexts. Neither
HTTP framing nor package acquisition policy enters the native adapter. The
existing async exchange path retains its original buffered API.

## Implicit core and standard methods

The loader loads the toolchain-owned `src/stdlib/core.panack` before the entry module, using the same canonical visited set. Value-dot calls select checked owned declarations; the temporary arrow-call syntax is rejected. Namespace/value classification happens before body binding; lexical values shadow namespace aliases, and neither path falls back to globals. The old core compatibility helpers are removed. All core functions use checked emission; local types and source positions survive tooling rechecks. Generic checking and purity use their source signatures. Core enums are shared with the compiler, replacing its duplicate Result definition. Reachable core algorithms are emitted through existing calls; unused core algorithms are omitted. No VM, opcode or bytecode-v9 contract changes are required. Other stdlib modules remain explicit. Native packages and browser assets must carry the matching core source and compiler seed.

## Compiler and runtime understanding: initial investigation, 2026-10-01

Programme [#180](https://github.com/sproates/panackelty/issues/180) is in progress.
This is an initial shared investigation at core revision
`2952dd27bd8f48eedb09f173a60eab9f023d6aa6`, not a delivered explanation feature or
completion of the programme's realistic-program acceptance gate. Reproduction
and observed results are in the
[probe report](../../tests/VALIDATION_PROFILE.md#compiler-understanding-probes-2026-10-01).

### Existing evidence and where it is lost (2026-10-01 snapshot)

| Workstream | Existing implementation evidence | Missing foundation |
| --- | --- | --- |
| #134: checker explanations | `TypeInfo`, local environments, `condition_facts` and `Bounds` in [checker.panack](../../src/compiler/checker.panack); effect checks in [purity.panack](../../src/compiler/purity.panack) | `CheckedExpression` retains only type information and diagnostics. Successful obligations, rule identities, assumptions and fact origins are discarded. Bounds must first be sound under mutation. |
| #173: compilation provenance | Tokens carry start/end information; the AST can retain `LocatedExpr`; emission already knows function-local instruction offsets | Parser binary-expression constructors omit location wrappers. [emitter.panack](../../src/compiler/emitter.panack) strips `LocatedExpr`; `FunctionCode` and `EmittedCode` retain no instruction/source relation. Method lowering, generated temporaries and erased generics need explicit attribution. |
| #174: inferred requirements | Local comparison bounds, concrete literal information, nominal guarded types and call substitutions | There is no general inverse constraint analysis or minimal-requirements solver. Relational guards between two variable operands and conjunction-based flow facts are not supported by the current subtraction proof. Derived requirements must be distinguished from requirements the current checker can discharge. |
| #175: semantic consequences | Resolved declarations, call expressions, declared effects and independently checked function bodies | No retained graph of proof dependencies or exported function guarantees. A weakened callee guard produces a local error, not a transitive proof report. Recompilation diagnostics alone cannot establish an unaffected property. |
| #172: runtime value provenance | [execute.c](../../src/vm/execute.c) frames retain function/PC, operands and locals during execution | [value.h](../../src/vm/value.h) has value tags and reference counts but no derivation identity. Values can be shared and old locals released. Instruction tracing alone does not explain value origins or control dependencies. |

The [loader](../../src/compiler/loader.panack) retains source snapshots, but
`PreparedProject` in the [driver](../../src/compiler/driver.panack) reduces diagnostics
to a string and does not retain those snapshots for a later explanation query.
The type-checking pass runs before the purity pass; type failure prevents the
latter from running. A report must distinguish a failed obligation from a phase
that was never evaluated.

### Correctness prerequisite

[Defect #182](https://github.com/sproates/panackelty/issues/182) is reproduced:
inside `if balance >= 2`, assignment `balance = 0` does not invalidate the
incoming lower bound. The checker accepts `balance - 2`; the VM then traps.
A write in a nested `if` reproduces the same failure. This affects the bundled
seed and a freshly compiled, byte-identical current compiler. The VM's runtime
check remains effective; this is a static proof defect, not evidence of memory
corruption. Bare immutable maps of facts do not establish immutability of the
program values they describe.

Repair must cover assignment evaluation order, nested expression writes,
branch joins and loop-carried changes. Removing a fact only after a direct
assignment is insufficient. Guarded assignments consume the same bounds and need
regression coverage too. Sound guarded decrements and fresh guards after writes
must remain usable. This prerequisite belongs within #134, not a sixth programme
workstream. Do not present a successful proof as trustworthy before this repair.

### Proposed evidence boundary

Use shared source and declaration identities, but separate static evidence,
emission mapping and dynamic execution records. This is a design recommendation
to test, not an implemented schema or an agreed public protocol.

- A static evidence record should identify the obligation and checker rule,
  source reference, outcome (`established`, `not established`, `unsupported` or
  `not evaluated`), supporting fact IDs and assumptions. Distinguish a disproved
  requirement from an inability to prove it. Produce the decision and its evidence
  together in the checker; rendering must not reconstruct reasoning independently.
- Facts need binding identity and validity across writes/control flow, plus the
  source and branch that established them. For the first subtraction slice,
  retain literal or lower-bound evidence and the required constant bound. Do not
  claim a general `amount <= balance` solver exists. Record unsupported relational
  or compound cases honestly.
- Keep opt-in evidence collection separate from ordinary compilation overhead.
  Compare check results with collection enabled and disabled. Retained source
  snapshots and per-revision identities must detect stale evidence rather than
  attaching it to changed text. Public machine output should be versioned only
  after the first consumers and stability requirements are understood.
- For #173, associate emitted function/instruction ranges with source origins and
  lowering steps. Explicitly identify generated instructions and many-to-one
  mappings. Prototype a validated sidecar before deciding whether bytecode format
  changes are necessary; bind it to the exact artifact and source revision.
  Generic bodies are erased, so a single instruction is not evidence of one
  unique generic call-site instantiation.
- For #174, start with one sufficient local requirement and recheck the proposed
  condition using the same compiler. Report alternatives and unsupported cases;
  do not call it the weakest requirement without a defined proof. General generic
  capabilities/traits and user result contracts are absent from current language
  semantics and must not be invented to fit illustrative issue examples.
- For #175, prototype explicit dependency edges from obligations to assumptions,
  declarations and call effects. Compare predictions with independently applied
  changes. An unaffected result needs positive justification within a defined
  analysis boundary; unchanged bytecode or missing diagnostics alone is inadequate.
- For #172, prototype a bounded, opt-in per-execution event graph with occurrence
  IDs, operand-origin edges and relevant control/call context. A `Value *` address
  is not a stable event ID. Define truncation, retention and effectful input
  handling before recording data; do not replay external effects to explain them.
  Initially measure a pure computation, then investigate host/async boundaries.

### Delivery sequence and remaining investigations

1. Repair #182 with direct/nested/loop/guarded-assignment regressions and a verified
   compiler seed. Establish position retention for the chosen explanation query.
2. Deliver #134's literal/lower-bound subtraction explanation from actual checker
   evidence, including rejected and unsupported cases. Expand types/effects only
   against explicit evidence and acceptance. Estimate: M / 1–2 PRs after the
   correctness repair; source-span changes may need their own PR.
3. Prototype #173's source-to-instruction mapping alongside the evidence boundary.
   Estimate: M / 1 bounded prototype PR before committing to artifact format.
4. Use that foundation for #174 sufficient-requirement and #175 dependency/change
   experiments. Each is M / 1 investigation/prototype PR; production scope and
   performance remain unknown until validated, especially across calls/recursion.
5. Investigate #172's event identity, bounded storage and control dependencies in
   parallel in the design sequence, with implementation staged after source
   mapping. Estimate: M / 1 prototype PR; broader runtime integration is unknown.

The repair estimate is S–M / 1 PR, subject to nested-write and loop findings.
These are provisional slices, not a total programme estimate or a promise that
all acceptance fits in these PR counts. All five remain in scope. Shared
evidence is a hypothesis to test, not a reason to block every workstream on one
universal graph. Shared investigation now includes bounded sidecar-integrity,
runtime-retention and positive non-impact experiments; broader dependency,
retention and external-producer cases remain open.

The [bounded semantic-impact experiment](../../tests/experiments/semantic_impact/README.md)
now establishes direct guard/effect predictions and positive local non-impact
from retained checker records. It also demonstrates why a selected guard origin
is not a complete proof dependency graph and why declaration-based effects do
not imply automatic transitive propagation. The test-only exporter and runner
change no production checker semantics or public interface; broader dependency
and guarantee machinery remains unimplemented.

### Realistic-program evaluation proposal

Use three complementary workloads and agree the final cases before acceptance:
a multi-module application with guarded accounting and generic helpers; actual
compiler/parser maintenance using source positions, bounds and collection code;
and a deterministic data transformation with an unexpected aggregate result.
Use existing code where suitable and publish complete reproducible programs.
Small probes in this investigation expose assumptions; they do not satisfy that
evaluation. Represent supported effects and imported calls, and preserve cases
that the analysis cannot answer.

Proposed initial budgets for review: no more than 5% median ordinary-check
regression on the compiler-as-input benchmark with collection disabled; bounded
static queries within twice the matching check time, reporting absolute latency
as well; a configurable hard event/byte cap for runtime tracing with explicit
truncation. Dynamic overhead needs a prototype before a defensible threshold.
These budgets are not yet accepted or achieved and small-program process timings
are not a substitute for measurements of a real workload.

An independent reviewer must complete the defined debugging/change tasks from
the output, with answers checked against real compiler/execution evidence.
Keep false claims, unhelpful answers, missing attribution and performance failures
visible in the acceptance report. The website should demonstrate verified released
behaviour only; the existing programme follow-up remains open.

## Guard fact invalidation

The #182 repair makes `check_block` thread its current bound facts through
statements. `facts_after_expression`, `facts_after_statement` and
`facts_after_block` conservatively identify writes in the AST, including branch,
match, call-argument, array/index and loop subexpressions. Written names retain
an unknown `Bounds` entry with neither endpoint asserted; unrelated facts remain.
Resolver rules prohibit shadowing, and calls cannot assign caller locals through
captured mutable bindings, so lexical names suffice for this bounded repair.

Before checking a compound expression, the checker drops incoming bounds for
all names it may write. This deliberately avoids relying on an assumed child
order or path feasibility. Direct assignment checks its RHS before discarding
the target's old bound. Loops discard loop-written bounds before checking their
condition/body to account for later iterations; while conditions can establish
fresh per-iteration facts. Effects of nested writes also invalidate the enclosing
block's facts for subsequent statements and its tail value. Guarded assignments
and function arguments consume the same corrected map as Nat subtraction.

This repairs the prerequisite found by programme #180; it does not add a new
proof system, source explanation interface or general relational reasoning.
The VM underflow trap and bytecode format remain unchanged. The earlier
investigation and timings above describe the pre-repair revision.

## Website validation and coverage publication boundary

Website source, release pins and publishing live in the [website repository](https://github.com/sproates/panackelty-website).
Core CI has only documentation and full-native routes; every non-document input
retains native validation and package gates. Its release workflow creates core
releases without promoting them on the website. Coverage generation remains in
core and publication remains in its separate coverage repository.

## Source-coverage feasibility, 2026-10-05

The [GI#131 experiment](../../tests/experiments/source_coverage/README.md) reuses the
production source-map identity contract and observes the real VM dispatcher in
a test-only build. Production VM/compiler behavior and executable v9 bytes are
unchanged. Exact expression/function reach is feasible, but source lines and
branches require a dedicated compiler inventory; existing source spans do not
define an executable denominator. Future optional dispatcher counters must
register nested and asynchronous execution identities. The external single-step
driver deliberately marks nested execution incomplete. Prefer sidecar reuse to
an unmotivated bytecode/seed migration; no production coverage format is added.

## U1 source-mapping feasibility decision, 2026-10-02

The [bounded experiment](../../tests/experiments/source_mapping/README.md) attributes
an actual bounds-index trap to exact local, imported and generic source ranges.
It uses the loaded AST, actual emitted instruction list and real VM dispatcher;
the original U1 delivery left production compiler/VM sources and v9 bytes
unchanged. Unsupported and
generated instructions remain unavailable. U1 originally re-parsed the located receiver to recover the range; the U2
frontend slice below replaces that workaround with retained expression spans.

The U1 decision was to use optional deterministic sidecars: they
preserve executable compatibility and allow safe omission. Appending the same
payload to v9 is rejected, as expected; an embedded alternative requires explicit
versioning and has no demonstrated benefit for this first consumer. The prototype
validates bytecode/source identities, instruction indices, ranges, paths and an
integrity checksum. A recomputed forged checksum still permits false attribution;
producer authenticity, exact dependency snapshots and concurrent-file handling
are addressed by the local-replay U2 contract below. Generic attribution identifies the erased body, not a
specialisation. U1 is feasibility evidence, not the programme's realistic-program
acceptance or a public diagnostic feature. See the experiment for counterexamples,
representation trade-offs and revised consumer estimates.


## U2 frontend source-span foundation, 2026-10-02

`SourceSpan` pairs original-file `SourcePos` endpoints. `LocatedExpr` now retains
that span for literals, references, calls, arrays, unary/binary expressions,
postfix chains, conditionals, matches and match-arm blocks. Offsets count Unicode
code points; line/column coordinates are one-based and the end is exclusive.
The last consumed token determines the end, excluding following whitespace,
comments and statement separators. Parentheses include their delimiters in the
outer span; method lowering retains the original written range and each argument's
own span. Synthetic expressions without origin remain explicitly unavailable.

The loader preserves the owning module path and snapshot. Resolver, checker and
purity diagnostics use the span's start while retaining a child's more specific
position. New compound wrappers give previously unpositioned errors a source
location, including imported generic bodies. Executable instructions and bytecode
v9 are unchanged. The first frontend slice did not deliver instruction mappings;
the following emission slice supplies the internal relation described below.
Serialization, authenticity and source-aware runtime diagnostics remain open.

The U1 experiment now reads retained spans instead of re-lexing/re-parsing source.
Its original compatibility and trust limitations still apply. Parser range tests,
public CLI rejection locations, existing semantic suites and fixed-point seed
refresh cover this transition. See the [validation record](../../tests/VALIDATION_PROFILE.md#u2-frontend-source-spans-2026-10-02).


## U2 instruction-source emission, 2026-10-02

`compile_program_with_sources` returns executable `BytecodeProgram` alongside
`FunctionSources`. Each sparse `InstructionSource` has an absolute instruction
index within its function, the retained original `SourceSpan`, and a `lowered`
flag. Entries are unique and ordered by instruction index; an absent entry means
unavailable. There is no attribution by nearest instruction, inferred tail shape,
or bytecode disassembly. The same emitter constructs instructions and their
entries, including both sides of branches and loop bodies. Jump-target patching
and await rewriting preserve instruction count and metadata alignment. Unused
core functions and their source tables are pruned together.

A direct arithmetic, call, index, field or construction operation uses its own
expression range; its operands retain their smaller ranges. Short-circuit,
conditional, match and collection map/reduce machinery uses the owning expression
range with `lowered = true`. Interpolation variable loads use the whole literal
range and are marked lowered; the interpolation operation uses the literal range.
Await replaces only the terminal call opcode and preserves that invocation's
range, excluding the `await` keyword. Argument calls keep their original opcode
and origin. Erased generic functions retain the definition's original module and
range, not an invented per-instantiation body.

Statement stores/pops, statement-loop machinery, implicit void values and final
returns have no retained statement/declaration range and remain unavailable.
Explicit `()` has its own expression range. An unlocated synthetic child cannot
inherit a parent's origin. Missing entries are intentional gaps, not permission
for a consumer to guess another location.

Ordinary `compile_program` disables source retention. `FunctionCode`, the
serializer, bytecode v9 and the VM are unchanged; the metadata is a separate
internal result, not a new serialized ABI. The optional path must emit identical
bytes. The native experiment exercises emitted `INDEX_GET` locations, including
nested and non-tail expressions and collection callbacks. Production snapshots,
local-replay trust, validation, compatibility and CLI fallback are delivered by
the sidecar layer below, which covers all retained instruction entries.

## U2 validated source-map sidecar and CLI, 2026-10-02

The loader records the ordered exact source closure, including implicit core,
and exposes bounded UTF-8 loading for mapping. `source_maps.panack` serialises
portable identifiers, captured source bytes, executable bytes and the optional
emitter entries; balanced chunk joining avoids repeated whole-map copying.
`driver.panack` opts into this path through `compile --source-map` and `locate`.
Normal compilation and the VM bytecode contract remain unchanged.

Lookup regenerates the canonical pair from explicitly supplied local sources.
It compares foreign bytes under locally computed read bounds without decoding
foreign metadata, then renders the fresh in-memory attribution. The local
compiler and source tree establish trust; a self-asserted producer digest does
not. The opt-in runtime coordinator below uses the same validation; source-free
verification is not added.
The [complete contract](../guides/SOURCE_MAPS.md) records source disclosure, size
limits, stable-tree assumptions, compatibility and partial output handling.
The old test-only JSON/checksum sidecar and compiler adapter are removed; the
native observer now exercises these public commands against actual VM PCs.

Project lookup reuses the resolved-package loader and its preparation context.
`project_source_maps.panack` wraps the existing canonical map in a
`PANACKPROJECTMAP1` envelope containing a length-prefixed normalized resolved
project followed by the map bytes. Normalization sorts packages, edges and
exports, makes paths relative to the source root, and removes physical root
identity numbers. The foreign envelope is compared, never decoded.

Repeated numeric frame selectors share one replay and one native inspection.
Inspection checks that function order agrees with the emitted origin table before
indices are used. The batch renderer validates every coordinate first, preserves
input order, uses declaration bindings for display names and bounds output.
Standalone map serialization and executable bytecode are unchanged.

## Private runtime failure reporting

`run --source-errors` selects a coordinator in the existing native application
runner. Its child-process helper owns signal forwarding and waits until the child
has exited before releasing invocation files. Compilation, execution and replay
are separate phases. Program stdio is inherited directly; replay output is held
until the complete bounded result is available. Native signal termination is
re-raised after cleanup rather than represented only by a numeric exit code.

The VM's internal `--failure-report FD run ARTIFACT` entry accepts an empty,
owner-only regular descriptor and marks it close-on-exec before application code.
`failure_report.c` binds capture to the decoded input bytes using the established
SHA-256 implementation. A terminal record is at most 298 bytes: eight-byte
`PANFAIL1` magic, 32 identity bytes, one flags byte, one frame-count byte, then
little-endian u32 function/instruction pairs. Flags mark origin availability,
truncation and a nested-artifact boundary. No record field supplies a path.

`failure_reports.panack` validates the exact record length, flags, count and
artifact identity. The driver retains complete local artifact/map replay before
rendering. A nested-artifact marker prevents lookup in the outer map; an unknown
origin never promotes a caller to the fault location. Ordinary execution has no
report descriptor or capture buffer. Existing native capture and source-map
contracts remain the foundation, not a second execution engine.

## Interactive compiler explanations and complete origins

`tools/explain/main.panack` consumes the existing explained loader, checked body
records and source-mapped emitter. It groups decisions by original source,
then presents requirements, outcomes and supporting origins. It does not run a
second type checker or execute the inspected program. The small native terminal
adapter translates keys and resize events; Panack implements navigation and
rendering. Installation packages both artifacts. The launcher uses the terminal
interface for function queries on a TTY and selects non-interactive output for
pipes and `--text`. Text reports and compiler errors use the shared
`diagnostic_style.panack` policy only at their final output boundary. Pure
diagnostic renderers, checking, caches and structured output remain unstyled.
The native runner refreshes private stdout/stderr terminal metadata before
capturing its environment; redirected child processes cannot inherit a parent's
terminal verdict. The public launcher consumes the command-prefix `--color`
option without inspecting program arguments. No bytecode or host-intrinsic
contract changes. Embedded callers without terminal metadata default to plain
automatic output.

The explorer's `model.panack` holds presentation records. `cache_codec.panack`
encodes one bounded successful review; `cache.panack` validates exact source and
toolchain contents before reuse, and rechecks them before atomic publication.
Source text is reread rather than trusted from the cache. Cache misses retain the
same explained-loader path, including imported diagnostics. The private entry is
optional and disposable; no compiler/VM cache or checking contract changes.
See the [explorer guide](../../tools/explain/README.md#reopening-an-unchanged-function)
for controls and input-resolution limits.

Statement and block spans survive parsing and module emission. Instruction
origins carry lowering reasons and may share an instruction index, including
call/await relationships. Validated `locate` queries work in both directions;
invalid artifact/source pairs fail before selection. Explanation retention also
records first and subsequent inference constraints, contextual applications,
callback components, local-resource permissions, proof invalidation and
assignment mutability. Ordinary checking does not retain these records.

See [acceptance evidence](../history/alpha15/COMPILER_UNDERSTANDING_ACCEPTANCE.md) for the finite
inventories, real-project audits and remaining domain-type integration.

## U3 first query: retained subtraction evidence, 2026-10-02

`check_program_evidence` uses the same checker traversal and subtraction decision
as ordinary checking. `SubtractionDecision` is the result that controls the
underflow diagnostic; opt-in `SubtractionEvidence` stores that result, operand
facts, function identity and the current expression span. Expression/block
results carry child evidence through calls, collections, branches, loops and
matches. Ordinary frontend callers request no retention.

`Bounds.lower_origin` optionally records the source span and truth branch of the
comparison that last established the lower bound. Upper-only refinements preserve
that origin; replacement lower bounds replace it; mutation invalidation drops it
with the bound. Evidence reflects the actual bound in use, including insufficient
ones. It does not reconstruct a proof from surrounding syntax or diagnostic text.

The loader's bounded explanation path retains checker results on type failure;
ordinary compilation runs purity only after successful type checking, while
explanations can check separately type-valid functions with valid declarations. Resolver
or loading errors yield no partial fabricated proofs. `explanations.panack`
formats retained decisions against loaded source snapshots; `driver.panack`
selects a function with `explain`. It reports guarded conversions only when the
checker consults facts for a guarded target; a compatible guarded source can
now convert when its invariant proves the target, while a stricter target still
needs additional facts. Guarded-to-base widening remains outside this proof
query. It also reports inferred local types from the checked initializer and its
source range, while annotated locals are omitted and incomplete results remain
unavailable. Selected builtin argument checks, including path core calls, use
retained actual/expected type decisions and source spans. Whole-project validity,
local proof status and unsupported evidence remain distinct. Generic evidence
describes source function definitions. No runtime, emitter, serialization or v9
instruction changes are involved. The detailed
[contract](../guides/COMPILER_EXPLANATIONS.md) defines scope and source limits; U3
types/effects and the other programme queries remain open. The earlier
investigation tables are historical inventories.

## U3 local effect evidence

The effect traversal returns `CheckedEffects`: ordered diagnostics and opt-in
`EffectEvidence` containing the function, expression span, boundary kind, enclosing
mode, callee classification/basis, awaited state and local violation reasons.
Ordinary and explained checking use the same predicates and recursion.
`CheckedProgram` retains global declaration validity and, only for explanation
queries, a function-name map of type validity including final return checks.
The same traversal detects global type errors in signatures and type declarations without
reordering diagnostics or repeating type analysis. `check_frontend_effects` is
shared by the frontend and loader: ordinary checking preserves its type-first
gate; explanations recover only eligible functions when declarations are valid.
Recovered effect diagnostics stay in evidence while original type diagnostics
remain unchanged. The loader carries global and per-function availability so
invalid functions cannot be mistaken for checked functions with no boundaries. The renderer reports local boundaries separately from whole-program
acceptance. Calls are classified from declarations, callable types and builtin or
constructor contracts; no transitive dependency graph, inferred effect expansion,
runtime execution or bytecode metadata is introduced. Definition evidence is
associated once and filtered by the requested function during rendering.

## Bounded runtime value provenance investigation, 2026-10-03

The [U0 experiment](../../tests/experiments/runtime_provenance/README.md) observes the
actual native dispatcher through the established test-only inclusion approach.
It attaches monotonic occurrence IDs to operand/local origins, direct calls,
returns and chronological conditional context, with bounded ring/prefix event
storage and fixed shadow metadata. It does not change the VM, bytecode, compiler
seed, source semantics or resumable execution API. Values remain owned and
computed by the VM; no runtime Value references are retained by the observer.

Evicted, discarded and unsupported evidence stays unavailable. Branch context
is execution history, not a proven causal dependency. Unsupported collections,
indirect/host/async boundaries disable further observation rather than guessing
stack effects. Payloads default to redacted; opted-in small Nat/Bool snapshots
are fixed-width, and metadata remains potentially sensitive. Source lookup in
the experiment uses the exact artifact with the existing validated U2 contract.

The evidence supports a separately scoped production scalar derivation slice,
not shipping this instrumentation: the measured recent-event observer roughly
doubles execution cost on a small loop. The linked report compares retention,
accounts for all shadow metadata, defines privacy/identity limits and estimates
2–3 production PRs. U7 and broader #172 remain unimplemented; other U0 evidence
and the programme's real-application gate remain open. ROADMAP.md owns priority.

The optional `scripts/install.sh` distribution entry point consumes published
native archives, independent of the manual archive workflow. It stages verified
files in a dedicated user-owned prefix, activates a digest-addressed release with
an atomic `current` symlink rename (GNU/BSD platform-specific flags), and provides
an owned command link without editing shell profiles. Offline harness cases
exercise failure/recovery contracts; `tests/release_installer.sh` runs the README
program through a real downloaded release on both supported CI targets.

## SC2 executable-source inventory

`src/compiler/source_inventory.panack` traverses retained original module syntax
before lowering, with separate function, expression, statement, decision, outcome
and explicit exclusion identities. The opt-in driver commands inventory explicit
source roots and their closures without execution. Exact compiler/artifact/source
envelopes are regenerated locally for validation; foreign metadata is never decoded.
The dispatcher and bytecode format are unchanged. See
[the inventory contract](../reference/SOURCE_INVENTORY.md) for scope, anchors and limits.

## Coverage container bounds

Coverage plans, session registries and raw records have a 128 MiB container bound.
Compiler/artifact identity blobs remain limited to 16 MiB; inventory blobs allow
64 MiB.
instruction-cell, execution-count and total-session budgets are unchanged.
Synchronous filesystem reads/writes allow 128 MiB so the exporter and self-hosted
reporter can exchange these bounded containers. Rooted/async filesystem, directory
listing, process-output and HTTP limits retain their separate contracts.

### Owned intrinsic declarations

The compiler supplies built-in method declarations from `owned_intrinsics.panack`
only in the designated toolchain core. A declaration carries a closed intrinsic ID
alongside its owner/name, visibility and canonical typed signature. Body checking
reuses existing primitive constraints after owner selection and retains the
selected declaration in the bound call. Emission lowers its ID to existing VM
operations. No runtime lookup, opcode or bytecode-format change is involved.

### Owned callable dispatch (P07)

The intrinsic registry supplies distinct PureFn/Fn/AsyncFn call identities and
Array map/reduce declarations. Owned resolution selects these before the existing
callable/collection checker specialises receiver signatures. Bound calls retain
the declaration ID through emission. Synthetic callable effects match their
family; async source methods retain their parser flag and use the ordinary effect
pass. No VM instruction or scheduling semantics change.

### Core source ownership and error identities (P08)

Core owns 19 source-defined methods in addition to the intrinsic registry.
PathError and DurationError move to core, with public re-exports from their former
modules. Intrinsic result checking selects the canonical core declaration when
present and retains the old-module identity for pre-conversion/custom toolchains.
Core has no imports, so the re-exports introduce no cycle.

All core functions emit from checked bodies; compatibility forwarders are removed.
Owned core methods receive private `$core_` emission names so the existing
reachability pass omits unused core algorithms while following their calls.
Source method selection still uses canonical owner metadata, not these names.
The loader emits every accepted project from checked declaration identities.
Guard validity, mutation-sensitive arithmetic proofs and effect evidence are
checked in that same pipeline.
No VM, opcode or bytecode-version change is introduced.

### Routed HTTP foundations (GI#518, in development)

The HTTP package's internal `request.panack` adapts legacy transport requests to
raw path/query and owned header-access methods. `routing.panack` validates route
references and selects handlers, fallback, 404 or path-specific 405 independently
of sockets. These modules are not exported as a completed routed-server API.
The VM records structured fault categories separately from error text; recovery
is not enabled until request ownership and cleanup are implemented. Existing HTTP
client and low-level service contracts remain unchanged during this foundation.

### Generic acquisition prerequisites

The process runtime shares one bounded launch/collection implementation between
the positional `process/legacy.run` and `run_isolated` adapters. The latter constructs an exact explicit
environment and omits automatic coverage-ticket propagation. Existing callers
retain inheritance and coverage behaviour. The compiler grants each operation
only to its designated standard-library wrapper.

Canonical ordinary and async process facades accept a Command record and return
an explicit Exited/Signalled termination. The async adapter uses process_async.c:
four retained workers, copied inputs/environment, a 32 MiB input-payload bound,
and owner-thread coverage-ticket preparation. Workers share the native bounded
launch/collection code; cancellation kills/reaps without blocking the scheduler.
Embedded executions require a process grant, propagated to HTTP/TCP handlers.
No bytecode format change is required.

The staging adapter also supports exclusive symbolic-link creation beneath its
retained directory handle. Bounded link inspection opens ancestors without
following links and reads the final link's native target bytes. The adapter does
not interpret Git trees or package containment rules. Those policies remain in
the separately compiled Panack package tool. P03b uses these generic additions
for controlled Git acquisition.

P03b implements that acquisition boundary in four Panack modules:
`git_process` owns the isolated Git invocation, `git_inventory` validates tree
records, `git_links` checks physical link containment, and `git_snapshot` builds
the staged snapshot and canonical digests. Git supplies verified object access;
Panack owns source validation, bounds, materialisation and rejection policy.
The caller receives the stage only after validation and must publish or discard
it. P03c adds `git_refs` for explicit selector resolution, `git_cache` for
whole-snapshot verification and physical subdirectory resolution, and
`git_acquisition` for locked acquisition and shared publication. The graph owns
one physical snapshot per URL/object-format/commit and turns sibling path edges
into Git lock edges. The package manifest types evolve within `src/packages`;
the frozen compiler parser and resolved descriptor remain unchanged. Neither
P03b nor P03c introduces a compiler or native operation.

Package diagnostic detection sites may replace family-level explanations with
the known cause and matching recovery advice. Native filesystem codes receive
plain-language descriptions; unknown codes remain explicit. Archive and Git
validation retain the same bounds while distinguishing path, metadata and link
failures in their explanations.

Package command validation runs before filesystem or acquisition work. Selected
updates require an existing lock before graph resolution. Input diagnostics
distinguish read failures and byte bounds from JSON/record validation; graph
errors retain conflicting directories, versions and dependency chains. These
changes remain within the independently compiled Panack package tool.

### Compiler validation progress observation

The compiler-source fixture uses a native supervisor and a separately linked
test VM to observe module checking and compilation stages. Compile-time test
hooks in VM execution are absent from normal builds; compiler-specific observation
and deadline policy live under `tests/compiler_watchdog`. This does not add a
compiler host capability or change the seed. Module passes have independent hang
allowances, with an outer process backstop and saved failure evidence. See the
[watchdog guide](../../tests/compiler_watchdog/README.md).

## Local source-coverage preparation reuse

`scripts/source_coverage_cache.cjs` owns the repository collector's disposable
preparation cache. It binds canonical roots, compiler/VM identities, source and
resolution inputs and generation settings; authenticates receipts with a separate
private local key; and publishes complete validated plans atomically. A hit copies
verified preparation into the current private workspace before the existing
bounded reader checks source and inventory identity. The baseline runner retains
ownership of fresh execution, assertions, sessions and report generation.
Compiler/VM interfaces and coverage formats do not change. The cache is not a
source of test outcomes, and the coverage publisher still receives static reports
only. See the [cache contract](../history/performance/COVERAGE_PERFORMANCE_BASELINE.md#slice-b-local-authenticated-plan-reuse).

`scripts/source_coverage_hosted.cjs` owns the hosted transport boundary: successful
core `next` producer selection, bounded import and local reauthentication. The
workflow downloads the selected immutable artifact with digest enforcement;
only then does the importer treat its producer as trusted. Receipt contents
alone never confer remote trust. Preparation artifacts contain no local key or
execution evidence and are distinct from the static publisher's exact report
name. Failed transport or import causes fresh preparation. See the
[hosted contract](../history/performance/COVERAGE_PERFORMANCE_BASELINE.md#slice-c-hosted-preparation-and-matched-acceptance).

## VM execution preparation

Value cleanup drains dead values iteratively without allocating. Rendering uses
an explicit ancestor stack, preserving output and propagating allocation failure.
Neither traverses container depth on the native C stack. The VM ownership guide
documents the bounded deep-value regressions and remaining limits.

After successful bytecode verification, direct CALL and AWAIT_CALL instructions
carry borrowed links to builtin registry entries or functions in their owning
Program. Execution uses these links without repeated name lookup; call arity and
effect checks remain. Indirect calls retain runtime resolution. Names remain for
diagnostics, and neither these links nor any new opcode are serialized. Native
embedders must retain an immutable verified Program throughout execution and
re-verify after replacing instructions. See [VM ownership](../../src/vm/README.md).

Verification also assigns local-variable slots per function. Parameters occupy
the first slots in argument order; LOAD, STORE and iterator instructions carry
derived slot indexes. Call frames hold a zeroed array of value references, so
skipped assignments retain the uninitialised-local trap. Slots survive async
suspension and release their values when frames unwind. Slot indexes share the
instruction's derived call-link storage and are never serialized. Failed
verification invalidates both caches; unverified native test programs retain
name-based local access. Preparation uses a temporary sorted name table, freed
before execution.

Verification assigns derived slots to Nat, Int, Decimal and string constant
instructions. Each execution lazily allocates a pointer table and constructs each
used literal once, retaining it until execution cleanup. Results retain their own
references after the cache is released. The slots reuse instruction metadata and
are not serialized. Separate executions have separate caches; unverified native
programs keep uncached construction. See the
[literal reuse measurements](../history/performance/VM_LITERAL_REUSE_TRIAL.md) for memory retention
and per-execution table costs.

String addition, byte append/concatenation and array concatenation allocate final
result storage directly, without a temporary concatenated buffer. Byte storage
retains its trailing NUL and strings retain cached Unicode metadata. Array
results retain each element independently of the input arrays. Size overflow is
rejected before allocating or reading inputs; serialized bytecode is unchanged.
String addition combines the input code-point counts and ASCII flags instead
of scanning the result. Constructors for raw-byte producers still calculate
metadata by scanning; both paths share allocation and copying.

Maps and sets may lazily memoize a scalar-key lookup index containing positions
into their ordered entries. Equality resolves hash collisions, and updates
produce a new unindexed value. Unsupported keys or index allocation failure
retain the linear scan. The derived index changes neither observable ordering
nor equality, is not serialized, and is freed with its owning value. See the
[value model](../../src/vm/VALUE_MODEL.md) for ownership and the trial record.

### Incremental encoded-function reuse

The one-shot incremental path retains per-module encoded function records and
compact effect facts, under exact toolchain, graph, declaration and transitive
source keys. Loading/parsing, signatures, guards and global effect permissions
remain fresh. Only changed modules need checked-body lowering and instruction
emission. Assembly recomputes core reachability over all cached/fresh records,
merge sorts the retained names and writes version-9 bytecode. The header
and ordered records use [balanced joins](../roadmap/records/balanced-cached-assembly.md)
shared with source maps. Records are saved before core pruning;
newly reachable helpers therefore remain available after edits. The normal rich
explanation/source-map path is preserved. The previous body cache remains a
comparison/fallback during adoption. See the
[cache contract](COMPILER_PERSISTENT_REUSE.md) and
[measured trial](../history/performance/COMPILER_EDIT_PROFILE.md#encoded-function-cache-trial-8-november-2026).

Standalone incremental compilation has an optional source-input ledger ahead of
loading. Exact current source/toolchain content keys permit an unchanged whole
artifact hit without parsing. Misses use normal discovery; package and rich
tooling paths keep their existing checks. This adds private cache metadata only,
with no VM bytecode or native capability change. See
[the fast-path contract](COMPILER_PERSISTENT_REUSE.md#standalone-unchanged-build-fast-path).

Edited standalone incremental builds can reuse parsed declaration summaries as
well as compiled functions. Exact source/toolchain keys protect the summaries;
ordinary discovery and binding still run. An explicit body-availability tag prevents
partial modules from being body-checked. Missing compiled code restores complete
parsing, and unsuccessful preparation falls back to full discovery. Summaries retain
loader diagnostics and implicit validation imports. This remains module-level reuse,
with fresh signature/effect checks and conservative dependency invalidation. See the
[summary contract](COMPILER_PERSISTENT_REUSE.md#standalone-declaration-summary-reuse).

### Async stdlib selection

The `stdlib/<domain>/async` module convention keeps selection at the import
boundary. Clock and environment operations use immediate async VM dispatch;
existing host and confined-filesystem operations are re-exported without new
workers or duplicated implementations. Bytecode remains v9. Native installs and
browser source bundles preserve the nested stdlib directory layout.

### Staging resource identity in development

The native staging adapter can return an opaque DirectoryStage value containing
a slot and a reference-counted invocation identity. The identity outlives the
stage table when values remain alive, preventing allocator address reuse from
reviving a stale handle. Retaining a value does not retain the VM or directory descriptors. Worker leases
retain the native table and exclusively reserve their stage. VM shutdown drops
its table reference; cleanup waits until the last lease is released. The legacy Nat API is
kept for existing callers. The native value is not a serializable bytecode
constant and does not change bytecode v9. The candidate compiler exposes DirectoryStage through the ordinary staging module.
Table and identity reference counts are atomic; shared stage mutation is excluded
by a per-stage busy flag. The async dispatcher retains leases and copies worker arguments. Creation reserves
a slot before dispatch, then hands ownership over only after successful result
delivery. Cancelled creation cleans up on its worker. Embedded teardown transfers the table reference to one persistent cleanup worker
using an intrusive queue, without allocation or host I/O. Global admission limits
retained tables to 32 (64 stage slots per invocation), bounding queued resources
while cleanup is slow. Startup failure or capacity exhaustion refuses creation.
The CLI drains queued cleanup only after its owned runtime stops; event-loop
execution destruction never waits for cleanup. Active leases still retain their
tables independently until their operations return. Process termination cannot
guarantee cleanup of an outstanding blocked host operation.


Canonical runtime/bytecode and testing modules are Panack adapters over the existing
host and test support. Async test helpers use the filesystem/process/console async
services and preserve shared test type identities. They add no native capabilities.
Native adapter record spellings are reserved for their owning stdlib declaration
during emission, preventing a new same-named record from changing the native schema.
The Panack decoder shares the source resolver's closed async-service classification
with effect checking, while independently checking call mode and arity.

### Typed streaming HTTP lifetime

HttpStream values retain a reference-counted invocation table and nonreused slot.
A pending read acquires exclusive use and independently retains the table.
Completion releases that use; cancellation closes the slot, including a received
but undelivered chunk. VM teardown marks the table closed, closes idle slots and
lets pending leases observe teardown safely. Typed and legacy numeric slots are
not interchangeable. Failed handle-result allocation destroys the unopened
transport rather than leaking an inaccessible slot.

The async adapter polls the existing libcurl transport on the owner thread and
uses the scheduler's read-completion path. External fake completions cannot
satisfy a real pending stream read. No blocking worker or new bytecode encoding
is introduced. Deadlines are monotonic nanoseconds; curl's millisecond timeout is
only a rounded-up backstop. Framing remains in Panack HTTP package code.

### Bounded CPU resource adapters

Digest and gzip use reference-counted invocation tables shared by opaque values.
VM teardown closes provider resources before releasing its table reference;
outliving values retain only a closed table. Common adapters serve legacy numeric
and typed handles without mixing their namespaces. New CPU async dispatch runs a
bounded step on the owner thread and requests a scheduler yield before resumption.
OpenSSL/zlib retain hashing/decompression responsibility; no worker or bytecode
format change is introduced. The stdlib contract records the hard input/output
bounds and cancellation behavior.

### Pure encoding adapter

The encoding/utf8 module reuses the existing pure native UTF-8 validation and
decoding capability through an exact trusted-function grant. Valid input returns
the native string directly; a Panack pass classifies invalid input and produces
typed errors with byte offsets. No native ABI or bytecode format changes. Core
Bytes slicing delegates to the existing bounded slice primitive; Path.parent
and Bytes.len delegate to their existing methods.

### TCP migration adapters

The canonical network/tcp/async module validates exact Duration values in Panack
and delegates to the existing async TCP modules. It introduces no VM primitive,
worker or scheduling mechanism. Compiler emission reserves TcpServerLimits and
TcpServiceLimits runtime names for their legacy millisecond schemas; new records
with Duration fields receive distinct names. Readiness/summary records retain
their canonical owner. Conversion occurs once per exchange or server admission,
not per byte or per accepted client.

## Console input broker

console_read.c owns process-wide stdin admission and a 64 KiB retained-byte buffer.
One detached worker polls a duplicated descriptor and reads at most the requested
bound. It owns no VM values or source-program pointers. Cancellation marks its
operation abandoned without joining; completion retains consumed bytes and frees
the abandoned operation. The owner creates Result/Option/Bytes values only after
completion and acknowledges delivery after an async stack push succeeds. Failed
allocation leaves the native bytes available to the next reader. The mutex
protects admission, completion and retained bytes. EOF and read errors also await
acknowledgement. Hosts reporting a valid device as non-pollable are handled by
letting read establish EOF or the actual error.

Ordinary and legacy line reads use the same broker. Legacy reads acknowledge only
the bytes through a newline, retaining read-ahead for subsequent callers. The
embedding API adds an explicit console-input grant and polling operation; the
existing generic polling entry point routes input completions too. HTTP child
creation does not grant stdin. VM destruction abandons pending input safely.
The one reader slot remains occupied if an underlying host read has not returned.

## Panack domain-error adapters

console/errors, time/errors and process/errors own typed error records, pure
classifiers and render methods. Canonical ordinary/async wrappers translate native
Result errors through these modules; the native HostError record and worker ABI
remain unchanged. Raw native detail is retained inside the domain record. Process
errors copy paths and limits but not arguments, environment or input/output data.
The test-process compatibility adapter unwraps native explicitly. No VM/compiler
source or bytecode version change is involved. Successful calls add a small Panack
result-conversion step; failure context and rendered text are built only as needed.

## Filesystem error boundary and nominal identity

Filesystem domain errors are pure Panack conversion/rendering around the existing
native operations. Compatibility facades unwrap native detail; the compiler and
package tool retain those HostError contracts. The filesystem module still owns
native FileKind and FileMetadata. Module emission qualifies ordinary stdlib
declarations just as project declarations, preserving only core and explicitly
owned native ABI names. This prevents cross-module constructor/record collisions
without changing the VM or bytecode format. Successful operations add a result
conversion and operation-context value; render text is built only on request.
This is not a performance optimisation; final suite timing is recorded separately.

Artifact impact for this batch: compiler seed 1,408,796 -> 1,423,631 bytes;
stdlib conformance bytecode 6,787 -> 19,753 bytes. The latter includes the complete
filesystem error renderer/converter. Final local validation took 628s versus
621s for the preceding batch; these are single runs with different work, not a
controlled runtime benchmark. Existing GI#106 validation-budget reassessment stays
open with the delivery owner; no new performance budget is introduced.

## Resource error adapters

SHA-256/gzip domain errors are Panack conversion and rendering around the existing
OpenSSL/zlib adapters. Operations retain sizes, requested creation limits and the
final-input flag without retaining input or opaque handles. No extra native call
is used to enrich an error. Success adds a small result/context conversion; text
is rendered only on request. The compiler seed, VM, native ABI and bytecode format
are unchanged. Exact compiler/oracle equality provides compatibility evidence;
this is not a performance optimisation or a controlled runtime benchmark.

## HTTP stream domain errors (21 November 2026)

Typed HTTP transports own a CURL_ERROR_SIZE buffer for the easy handle lifetime. Connection/read/write failure code and available detail are copied into bounded native text before cleanup. Panack owns categorisation/context/rendering; legacy transport strings remain unchanged. No request bytes are retained. A fixed per-transport buffer and failure-only text construction are added; this is not a performance optimisation. Successful canonical calls also construct small operation context and convert Result. No controlled runtime speed claim is made; existing GI#106 timing review remains open.

HTTP stream domain errors pass focused real-TLS, ordinary/async and compatibility checks, final local make check (685s, 21 November), and relocated-install real TLS source/bytecode acceptance. Compiler seed and unchanged-program bytecode artifacts remain unchanged. Integration remains pending and development CI stays off.

## TCP and diagnostic HTTP client (21 November 2026)

TCP domain conversion lives in Panack, preserving legacy/native strings and avoiding false classification of callback-origin errors. HTTP client/async reuses the parser and URL validation, reads through typed async streams and joins bounded chunks using binary-carry assembly with at most 25 slots. This adds Panack result conversion and bounded chunk storage; it is not a performance optimisation. Compiler, VM and bytecode do not change in this batch. Runtime allocation/latency is not characterised by correctness tests; GI#106 remains open.

TCP domain errors and the diagnostic HTTP client pass focused source/bytecode checks, final local make check (676s, 21 November), and relocated source/saved-bytecode execution. The subsequent 22 November repair reconciles all 25 HTTP builtin arities and local-resource call permissions in the self-hosted decoder with the native verifier. Focused legacy/diagnostic-client and routed-server disassembly checks pass. The compiler seed is refreshed; unchanged-program native oracle contracts pass. Final local make check passed in 674s (22 November), including all 427 bytecode tests, public HTTP disassembly, packaging and installed smoke. Relocated TCP and diagnostic-client source/bytecode/disassembly acceptance also passed. Integration remains pending and development CI stays off.

The self-hosted decoder infers local-resource wrappers once per decoded program,
using the native verifier’s conservative fixed-point rule. This adds inspection
work only; execution and emitted user-program bytecode are unchanged. The compiler
seed grows by 5,036 bytes (1,423,631 to 1,428,667). No runtime speed claim is made.

Final local validation took 674s (unit 397s, bootstrap 86s), versus 676s for the
preceding batch. These are contextual suite timings, not a controlled performance
benchmark. Historical budget warnings remain subject to GI#106 reassessment.

### Noncapturing anonymous function bodies

AnonymousExpr retains parameters, result annotation, effect spelling and source
spans. BodyAnonymousFunction owns a separately checked BoundFunctionBody. Ordinary
data-flow walks do not execute that payload at creation; evidence collectors enter
it deliberately. Expected callable inputs flow through compound expressions and
constructor payloads, without backward result inference for ordinary calls.
Generated private functions lower to existing callable references and survive
module body/code caches. The VM and bytecode version are unchanged. CS1 rejected captured locals; CS2 adds retained environments below.

CS2 runtime groundwork adds an internal V_CLOSURE value owning a lexical target
and immutable capture references. Its value graph is checked iteratively for
resource eligibility, and array append follows its ownership edges. Candidate source lowering constructs it through the
reserved pure `$intrinsic_closure` builtin (target, capture array, explicit arity).
Construction resolves the target and checks arity and recursive capture safety. CALL_VALUE/AWAIT_VALUE accept
internal closure values and validate the target, combined arity and call effect.
Captures occupy the parameter prefix; ordinary frame ownership retains them
through suspension and releases them on completion, cancellation or trap. Named
callable representation is unchanged. Capture explanations and local CS2 validation
are complete; integration acceptance passed in run 46067730132 for `31422e0`.

Retained host callbacks use a borrowed VMCallable descriptor containing the target
function and optional closure. HTTP state retains registered values; TCP servers
retain worker/readiness environments until destruction. Each child frame retains
its captures. Descriptor validation checks program membership, explicit arity and
async effect before entry. Captured iterable values create fresh internal cursors
per loop; V_ITER itself remains capture-ineligible.

Capture decisions reuse retained BodyTypeCheckEvidence on capture reads. The
checker records allowed/rejected status and its reason only in explanation mode.
The text renderer and terminal explorer resolve origins through retained lexical
identities, including nested parameter shadowing, and existing statement spans.
This introduces no body-cache schema or bytecode-format change. Ordinary
compilation does not collect this presentation evidence.

### Shared State cells

The ordinary and async State modules expose one compiler-owned `State[T]` type.
The checker enforces payload eligibility and pure update callbacks; module effect
facts carry generic payload obligations through call graphs and cached code.
The private code-cache format is PANACK-CODE-2; encoded bytecode remains v9.
The VM's `state.c` owns payload admission and reservation ownership. The execution
scheduler invokes transforms on budgeted frames and commits at their return
boundary, releasing reservations on every unwind. See the
[State memory contract](../../src/vm/VALUE_MODEL.md#state-ownership-and-collection-keys).

### Shared native-contract ownership

The compiler's `native_contracts.panack` is a trusted leaf declaration module
shared by source checking and `native_registry.panack`, a build-time C emitter.
The nine HTTP-streaming, 21 directory-staging, 21 digest/gzip resource, six
bounded filesystem, six confined filesystem, 18 general filesystem and 19 host
rows, plus 27 pure-value/legacy-host rows in `src/vm/native_registry.inc`, are
derived from it.
The emitter recognises their
existing nominal types and distinguishes HTTP, filesystem and CPU-resource
dispatch, including dedicated confined-read and root-identity async handlers.
The existing nominal root-identity and confined-read result types are resolved
through their canonical stdlib declarations. Direct and fallible results support
a closed set of array and optional types. Explicit owner pairs preserve multiple
wrappers without granting the cross-product of module and function names.
Purity is explicit and feeds both source-effect checking and generated C flags.
The added pure hashing, decoding, slicing and path/time operations stay pure;
legacy I/O and process exit remain impure. Compiler-owned generic methods and
nested execution retain their specialised checking.
The remaining 82 VM operations now use `NativeSpecialisation` metadata for
compiler/runtime names, arity, effects, source visibility, callback and dispatch.
All 209 VM rows are generated. The original row order is preserved
because VM lookup is linear. Source and lowered names stay distinct; registry
presence alone grants no source access. Legacy transport-await classification
remains narrower than namespace async classification. Generic type inference,
callback checking, owned-method lowering and resource rules remain explicit.
A clean VM uses the checked-in include; regeneration then uses that VM and the
checked-in seed. Freshness checks compare complete output before publication.
This avoids a generator/VM bootstrap cycle and adds no installed data loader.

The declaration's module/function permission does not replace the binding
layer's canonical toolchain identity check. Its lifecycle/platform fields name
existing runtime responsibilities. Native call verification still checks names,
arity and effects; runtime value kinds, execution permissions, handle ownership,
cancellation and teardown remain enforced independently. Public names and
bytecode v9 are unchanged. The [HTTP proof record](../roadmap/records/native-contract-inventory.md)
tracks the extension procedure and remaining broader migration.

## Exact decimal presentation

`stdlib/format.decimal` retains ordinary named/default argument binding. Its
canonical toolchain declaration additionally requires a numeric input, including
guarded numeric bases. The private `format_decimal_numeric` specialisation is
granted only to that wrapper. Shared native metadata declares arity three and
purity for both source checking and bytecode verification. The VM validates
numeric operands, precision and mode again for untrusted bytecode. It rounds
integer coefficients and rational remainders exactly, using digit positions for
decimal scaling so extreme negative exponents do not allocate giant powers of ten.

The internal HTML document parser tokenises complete doctype declarations using
bounded state transitions and the existing text builder. Initial declaration
metadata is retained separately from its tree node. Optional identifiers preserve
missing/empty distinctions; mode selection distinguishes no-quirks, limited-quirks
and quirks. Later declarations cannot change mode. Retained identifier bytes are
charged once, alongside the node-name charge; strict initial-mode diagnosis
precedes retained allocation. See the [doctype record](../roadmap/records/html-doctype-recovery.md).

The internal HTML `Options.scripting` field selects noscript tokenisation and tree
construction independently of strictness. Disabled parsing uses a dedicated
head-noscript insertion phase and normal body markup; enabled parsing reuses
RAWTEXT. Both preserve scope/adoption classification and table routing. Existing
callers explicitly select disabled parsing. This is a tree-construction policy,
not script execution. See the [noscript record](../roadmap/records/html-noscript-recovery.md).

Embedded SVG/MathML parsing keeps namespace metadata on internal elements and
attributes. Foreign dispatch precedes HTML insertion-mode routing; integration
points re-enter HTML rules, and scope/adoption/table predicates distinguish
namespace from local spelling. CDATA is available only with a foreign current
node. Literal NUL follows the selected character rules. Foreign name/attribute
adjustment and namespace-declaration diagnostics precede allocation. All content
remains inert, and extraction recognises HTML titles/anchors rather than foreign
namesakes. See the [foreign-content record](../roadmap/records/html-foreign-content.md).

### HTML template content ownership

The internal document arena includes `TemplateContent` fragments. Each fragment
is allocated immediately after its HTML template owner; its parent edge records
ownership rather than ordinary DOM child membership. The template stays on the
open-element stack, while insertion redirects to its fragment. Ordered topology
retains and bounds this edge during foster/adoption repair. Extraction skips
fragment subtrees in both target discovery and descendant text collection.

Template frames retain the enclosing document phase and table count, plus the
template insertion mode. Nested frames isolate virtual table/column/section/row
contexts. Closing a template or recovering EOF restores its enclosing frame,
clears the formatting marker and preserves the outside form pointer. Templates
bound scope searches. SVG/MathML elements with the same name have no content
fragment unless HTML integration rules actually create an HTML template.

Shadow-root creation and script execution are disabled. Template DOM patching
with the `for` attribute is an explicit unsupported boundary. See the
[template record](../roadmap/records/html-template-content.md).

### HTML frameset replacement

Frameset document phases share the tokenizer, bounded arena and diagnostics.
Frameset eligibility distinguishes an explicit/populated body from an eligible
implied body, including foreign literal NUL provenance. Replacing that body pops
the open stack to html but preserves arena identities and pending formatting.
After ordered topology projection, one charged pass removes the old body and
its descendants and remaps surviving parent indices. Discarded allocations
continue to consume the cumulative budgets. Ordinary documents do not run this
pass. Frame URLs and noframes fallback remain inert; see the
[frameset record](../roadmap/records/html-frameset-documents.md).

### HTML fragment context

Document and fragment entry points share the internal HTML tree builder. Fragment
initialisation keeps context metadata separate from the synthetic open HTML root.
The adjusted current node supplies foreign integration and tokenizer context;
virtual table/template modes do not pretend the context is an open stack element.
An external form pointer uses a sentinel outside the stack. Template table forms
are retained without replacing that pointer. Foster insertion without an actual
table falls back to the first open element.

Final projection removes the synthetic HTML root, remaps parents/depths and emits
`FragmentRoot`. Source offsets remain relative to the snippet. Context metadata,
internal allocation and projection consume existing resource budgets. Extraction
shares the document walker and skips owned template contents. See the
[fragment record](../roadmap/records/html-context-fragments.md).

### HTML input diagnostic cursor

Each raw tokenizer read advances a bounded UTF-8 input cursor through its read
region, including diagnostic lookahead. Pending-token reuse does not rescan.
Input errors merge before equal-offset tokenizer errors; retention caps do not
stop counting. Standard comment-scanner intervals keep their existing diagnostic
ownership. Strict tokenizer failures arbitrate with preceding input errors;
resource failures retain precedence. Input bytes are preserved, so references
and source-coordinate normalisation remain separate concerns.

HTML data-state NUL is a singleton token. It reaches insertion-mode processing
before body/table rules discard it, retaining head/frameset/after-body transitions
and initial-newline semantics. See the
[input recovery record](../roadmap/records/html-input-character-recovery.md).

### Opaque HTML values

`packages/html/src/selector_names.panack` owns literal identifier serialization and CSS
identifier decoding. Serialization copies only a bounded input prefix and uses
binary-carry byte pieces; decoded selectors are scanned and charged before
assembly. The live piece spine is logarithmic, avoiding repeated checks of a
growing flat collection. Unicode ranges and strict escape errors are pinned in
the [identifier contract](../roadmap/records/html-selector-identifier-helper.md).

The `panackelty.html` package has one public export, `document`, consumed as
`import html/document as html` through a manifest dependency named `html`.
Native archives install its complete source tree, licence and API reference.
Internal relative imports stay inside the package; no compiler or VM changes
are required for packaging.

`packages/html/src/html.panack` wraps the internal parser/query engine with opaque immutable
documents, fragments, nodes and elements. Parse completion validates canonical
order and builds paged parent/child/sibling links within the remaining work budget.
Handles share the prepared tree; diagnostics remain outside element equality.
Selectors and text reuse prepared order without repeated whole-tree validation.
Balanced concatenation constructs result arrays with explicit copy-work and peak
storage allowances. The [delivery record](../roadmap/records/html-public-handles.md)
documents ownership tests. [Recovered-page preparation](../roadmap/records/html-recovered-preparation.md)
uses paged adjacency and original-to-canonical indices with balanced output
assembly above 1,024 nodes, retaining a bounded flat-map fast path for smaller
trees. Nominal order values avoid repeated scalar-array argument validation.

### Internal HTML query engine

`packages/html/src/query.panack` consumes parsed node arrays without changing the parser.
It validates internal tree indices and uses a charged order index only where
creation order differs from preorder. Selector plans are compiled completely
before matching, with bounded explicit ancestor alternatives for mixed child and
descendant chains. Scope boundaries and separate template fragments apply to
selectors, navigation and text. These development indices are not the proposed
public handles; the package exports only the opaque facade as `html/document`.
See the [query contract](../roadmap/records/html-navigation-selectors.md).

### Crawl site policy and pacing

The crawl package's prepared site policies contain bounded packed robots rules.
A run-owned origin table coordinates request admission across its worker VMs;
waiters use cancellable source timers and recheck the gate. The table is borrowed
by page/callback VMs and released only after their destruction. The typed pacing
bridge uses the existing v10 host-call instruction and validates its Nat/Str
result before publication. See [robots and pacing](../roadmap/records/crawl-robots-pacing.md).

GET retries are implemented entirely in `packages/crawl/src/run.panack` and
`retry.panack`. Pure policy helpers classify failures and calculate bounded waits;
the existing async timer suspends a page during backoff. Each transport attempt
re-enters robots/pacing under the same deadline, preserving redirect history and
one shared retry allowance. The scheduler, page handler and sink are not replayed.
See [bounded retry handling](../roadmap/records/crawl-retry-handling.md).

`packages/crawl/src/scope.panack` owns opaque, bounded origin allowlists. Canonical
ordering and a cached SHA-256 identity separate policy comparison from the full
snapshot payload. Routed submission checks scope before native admission; the GET
loop checks each destination before selecting its prepared robots/pacing policy.
`InScope` redirects retain the existing deadline and redirect/retry ledgers.
These source policies do not change registry ownership or the bytecode bridge.
See [origin scope](../roadmap/records/crawl-scope-policy.md).

## Registered crawl captures

Route registration snapshots immutable callable captures into the same bounded
byte budget as pending request contexts. Each value retains its snapshot reservation;
failed registration releases partial copies without consuming a route slot.
The callable retains its resolved schema environment, allowing generic factory
results without changing bytecode or native signatures. Registered page invocation
uses the existing typed callable worker entry point. Worker frames retain captures
and schema environments independently of registry closure; immutable capture data
is shared across pages, while each page context still gets its own bounded copy.
State, nested callables and resource handles are rejected recursively, including
empty capability containers. See the [delivery record](../roadmap/records/crawl-route-captures.md).

## HTML canonical parent remapping

After forest validation and preorder traversal, topology materialisation finds
each parent on the previous emitted node's ancestor chain. It verifies the original
ID and depth and emits the parent's canonical output position. Backward output
parent links bound lookup; inspected ancestors and output copying remain charged.
This removes the growing ID map without changing recovery or detached-component
validation. See the [foster budget record](../roadmap/records/html-foster-budget.md).

## Application source publishing

`src/packages/application_sources.panack` owns the selected inventory, bounded
immutable snapshots, publisher lock verification and isolated Git acquisition.
The application driver orchestrates commands, portable tar creation and registry
publication using those policies. Archive, directory and Git sources share the
existing runtime preparation, compilation and generation lifecycle. See the
[contract and acceptance record](APPLICATION_PUBLISHING.md).

## Independent HTTP ownership

The managed launcher selects either the distribution's HTTP server or an explicit
official application revision. `src/packages/http_release.panack` validates fixed
publisher metadata; `scripts/http-ownership.sh` checks the receipt within the
existing whole-revision pin. Generic application admission still refuses reserved
commands. The application driver reuses atomic generation publication, recovery
copies and invocation leases. Installer and toolchain transitions check an explicit
HTTP ownership capability. No manager or bytecode format change is required.
Small external recovery records retain original control files. After loss of both
payload copies, online repair reacquires the same official archive and restores
its locked source using the verified retained runtime. The complete rebuilt tree
must match the existing registry pin before publication; the external record
cannot authorise changed application contents. Eligible retirement compares and
removes the matching record, preserving altered records for diagnosis.
See [the contract and acceptance limits](INDEPENDENT_HTTP_TOOL.md).

### Public scoped worker integration

The candidate public worker API uses `scoped_control` to retain a typed request
from an execution, `worker_scope` to admit and supervise cooperative tasks, and
`scoped_run` to drive a root scope from the ordinary CLI. Requests complete between
VM dispatches. `scoped_preview` writes bounded failure summaries into storage
reserved before dispatch. The separate scoped snapshot path permits same-owner
capabilities in contexts and captures, while result snapshots still forbid them.
See the [integration record](../roadmap/records/public-worker-capabilities.md#public-operation-integration)
for tested behaviour and the remaining consumer/acceptance work.

## Public nested worker continuations

`scoped_run.c` shares option validation and typed outcome construction between
root and child calls. `worker_scope.c` attaches each child continuation to its
caller's generation-checked task record. Only the root pumps execution. Child
completion resumes the caller after quiescence and retires the child owner;
caller cancellation tears down that owned subtree before exposing its outcome.

Admission charges every ancestor, including the waiting parent task. Scope wait
operations belong to the caller's scope, not the child's own allowance. Borrowed
channel operations similarly count against the caller's branch. Registry operation
counts subtract loans and add borrowed waits, avoiding double charging at common
ancestors. Queued payloads remain charged to the destination channel owner.

Scoped snapshots use a trusted synchronous authority predicate to admit local
capabilities and ancestor Sender/Receiver endpoints. Ordinary snapshots retain
their previous restrictions. Channel payload checks use the destination owner's
ancestry, so a descendant-owned endpoint cannot escape through an ancestor queue.
No source integer can select an owner, no host grants are added and v11 remains
the bytecode format. See [nested public workers](../roadmap/records/public-worker-nested-public.md).
