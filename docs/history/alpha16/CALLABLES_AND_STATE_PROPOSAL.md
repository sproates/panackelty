# Anonymous functions, closures and explicit state

> Archived delivery record. Status, commands and measurements below describe the
> original work. For current use, start with [the documentation index](../../README.md).

Contract for RM#162: Real-program fixes, approved 23 November 2026.
Based on next at `9e7e911`. Owner approval takes effect on merge of PR #700.
This contract does not describe implemented syntax or amend the current language
specification. The owner selected this
design task after completing the expanded async stdlib batch.

## Outcome

A developer can write a small handler inline, retain the immutable values it needs,
and explicitly share a changing value between calls. The acceptance program is an
HTTP status endpoint reporting uptime and its request count. The same facilities
must work outside HTTP, including returned functions and concurrent async tasks.

The existing [discussion](ASYNC_DESIGN_DISCUSSION.md#anonymous-functions-closures-and-explicit-state)
records preferences, including decisions that were deliberately left open. This
proposal supplies recommended answers; it does not retrospectively call them agreed.

## Recommended contract

### Anonymous functions use the existing callable types

```text
increment = (current: Nat) => current + 1
label = (name: Str): Str => { "Hello, ${name}" }
read_clock = async () => { await time.now() }
```

Parameters may omit types when an already-known expected callable signature
supplies them. For example, `state.update(requests, (current) => current + 1)`
gets Nat from State[Nat], and a route handler gets its parameter types from the
route method. An isolated `(current) => current + 1` still requires an annotation.
Resolve the callback parameter types from the receiver, other typed arguments or
an annotated target before checking an unannotated callback. Its locally inferred
result may then determine remaining generic result parameters. For example, with
`values: [Nat]`, `values.map((x) => x + 1)` obtains x: Nat from the receiver, then
infers the callback result and map result parameter U as Nat. Not every generic
argument must be known before the body is checked. Do not infer an unknown input
parameter type backwards from its body, solve circular constraints or guess among
overloads. Explicit annotations must match the expected parameter types. Context supplies types, not permission to perform effects.
A result annotation is optional when the body determines a single result type;
otherwise the diagnostic asks for it. This is local callable checking, not a wider
change to binding or generic inference. Block bodies follow existing named-function
result rules. Zero parameters use `()`. Arrow bodies extend the expression grammar;
they do not change named-function declarations or match-arm syntax.

An unmarked anonymous function whose body is pure has type `PureFn`. An unmarked
body performing ordinary effects has type `Fn`. An explicit `pure` prefix is also
allowed and enforces purity. `async` is explicit and produces `AsyncFn`, even if
that particular body never suspends. The result annotation, when present, describes
the function's result, not an internal task type. Async result requirements remain
those of existing named async functions. Nested function creation does not execute
its body or acquire its effects.

Existing `@named_function`, `PureFn[A,R]`, `Fn[A,R]`, `AsyncFn[A,R]` and `.call(...)`
remain. PureFn can still widen to Fn. No automatic conversion between ordinary and
async callables. No new `callback(...)` sugar, generic anonymous-function syntax,
constructor references or self-recursive anonymous bindings in this batch. Named
recursion and returning a closure remain supported workflows.

### Capture immutable bindings, not mutable variables

A closure retains the values of referenced immutable lexical bindings at creation.
Only bindings actually referenced by its body are captured. Parameters can be
captured too. An uninitialised binding, including the closure's own binding, cannot
be captured. Shadowing follows normal lexical scope. Captured bindings are not
assignable inside the closure.

```text
prefix = "Hello"
greet = (name: Str) => "${prefix}, ${name}"
```

The retained values survive the creating function returning. Captures are values,
not pointers to stack locals. Ordinary value semantics still apply; sharing an
immutable representation internally does not expose mutable aliases.

Implicit capture of a `mut` binding is rejected, even if this closure only reads it.
For a snapshot, first bind its current value to an immutable local. For shared
updates, use explicit state. Local mutable variables declared inside the anonymous
body belong to each invocation and retain existing purity rules.

A captured State handle refers to the same cell in every invocation. Capturing the
handle does not read or update that cell; those operations are effects. Do not
infer that a closure is pure simply because its captured bindings are immutable.

All closure environments reject resource-bearing captures, including closures
called immediately. There is no escaping/nonescaping distinction or escape-analysis
work in this batch. Apply this recursively through records, enums, collections,
generic instantiations and the environments of captured callables.

The prohibited native categories at this baseline are:

| Native category | Public values affected | Reason |
| --- | --- | --- |
| HTTP server state (`V_HTTP_STATE`) | Server, ContextualServer and raw HttpServerState | The server retains handlers; capturing it can create a cycle |
| HTTP writer state (`V_HTTP_WRITER`) | ResponseWriter / HttpResponseState | Lifetime and mutation belong to one response |
| HTTP connection (`V_HTTP_CONNECTION`) | Native connection capability and wrappers | Request/connection lifetime |
| Directory stage (`V_DIRECTORY_STAGE`) | Staged filesystem publication handle | Owned publication/cleanup lifecycle |
| HTTP stream (`V_HTTP_STREAM`) | Streaming transport handle and wrappers | Owned stream/cleanup lifecycle |
| SHA-256 context (`V_SHA256_CONTEXT`) | Digest resource handle | Mutable resource/cleanup lifecycle |
| gzip decoder (`V_GZIP_DECODER`) | Decoder resource handle | Mutable resource/cleanup lifecycle |

Tasks and suspended execution contexts are also ineligible. New resource kinds
must be classified before being made capture-eligible; generic erasure and raw
bytecode cannot bypass the check. This is a structural capability check, not a
ban on every type returned by a native API. Instant, Duration, Path, Bytes,
filesystem metadata/root identity, completed process results and ordinary request
metadata are data and can be captured when all their fields are eligible. An
iterator may be captured only with its existing value/snapshot semantics and an
eligible backing value; never by retaining a suspended execution context.

Other safe closures and State handles are permitted. The State payload restriction
below prevents a cell from retaining a closure or another cell and completing a
cycle. Restricted resources may still be passed as call parameters and used under
their existing lifetime rules; this proposal does not introduce ownership transfer.

### State is an explicit shared cell

Use matching ordinary and async modules:

```text
import stdlib/state as state
// Or, in async code:
import stdlib/state/async as state
```

Proposed ordinary signatures, with corresponding async signatures under `/async`:

```text
create[T](initial: T): State[T]
read[T](cell: State[T]): T
update[T](cell: State[T], transform: PureFn[T,T]): T
```

All three are effectful, including creation. Both modules expose the same State
identity. Generic argument syntax stays consistent with existing generic calls.
The handle is copyable and aliases one cell; it cannot be constructed by user code,
serialised or ordered. Equality compares cell identity, never the current payload:
two aliases of one cell compare equal, and two separate cells containing zero do
not. Comparison is pure and does not acquire the cell reservation or read its
contents. Generic `same[T](a: T, b: T): Bool { a == b }` and recursive container
comparison use this same rule when T contains State. This covers arrays, record
fields and Map values. Existing immutable aggregate Map keys and Set elements remain supported.
Neither State nor callable values, including containers holding them, are eligible
keys/elements merely because equality is defined for them.
Its lifetime ends when its last reachable reference is released. There is no
manual close or use-after-close state.

Callable equality also needs a defined rule. Preserve existing named-reference
equality. For anonymous functions, compare the lexical function-body identity and
the captured values recursively in that body's capture layout. Copies compare
equal; separate evaluations of the same body with equal captures also compare
equal. Different lexical bodies do not compare equal merely because their source
text matches. Captured State values compare by cell identity, without reading
payloads. No new allocation identity is observable for closure creation, so creating
a pure closure does not introduce a hidden identity-generating effect. Widening a
PureFn to Fn preserves its callable identity. Collection comparisons follow the
same rule for eligible container positions, including Map values. This proposal
does not add callable hashing or broaden Map-key/Set-element eligibility.

Payloads are immutable data values: primitives and recursively compatible records,
enums and collections, including guarded types. State handles, callable values,
tasks and native/resource handles are excluded recursively. The compiler must
check generic instantiations too. This deliberately avoids cycles through cells
and callbacks, hidden resources and unresolved ownership rules. A new public trait
system is not part of this proposal.

`read` returns a snapshot. `update` reserves the cell, reads its current value,
invokes the pure transformation once, and atomically replaces the payload on
successful completion. The return value is that committed new value. All other
reads and updates of that cell wait for the reservation to be released, including
ordinary and async callers. Unrelated cells and tasks can progress. Two successful
overlapping increments of zero return 1 and 2 in some order and leave 2 stored.
Task scheduling, waiter fairness and response delivery order are not promised.

The callback cannot await, read another cell, write a cell, perform I/O or call
ordinary effectful functions. This prohibits source-level suspension and reentrant
state access, not scheduler preemption. The VM continues its ordinary scheduling
and deadline checks while executing the callback. A waiting ordinary call must not
block the VM's scheduler or the reservation owner. This requires internal cell
reservation/waiting support, not a new public lock API or an OS worker thread.

Purity is not a termination or time bound. Other tasks can run while a long callback
holds this cell, but callers waiting for that cell cannot proceed until completion,
failure or cancellation. Existing timeouts remain applicable; no automatic new
state-update deadline is introduced. A nonterminating update without a cancellation
or timeout can therefore keep its cell reserved indefinitely.

Cancellation or a trap before commit discards any candidate replacement, retains
the old payload, releases the reservation and wakes waiters. Cancellation while
waiting removes the waiter without invoking its callback. A callback that has
started is never retried: successful updates execute it once, aborted updates
execute it at most once and may stop partway through. Commit is the indivisible
boundary: cancellation before it prevents replacement; cancellation after it cannot
undo replacement, even if the caller never receives the result. The verifier and
runtime must enforce these rules through ordinary and async entry points alike.

Allocation failure follows the existing VM failure policy and must release any
reservation during unwinding. These operations have no invented recoverable
host-error Result wrapper. No durable storage, multi-cell transactions, actors,
public locks or channels are introduced.

A read followed by other work and then an update based on the old snapshot can
still overwrite intervening changes. Read-modify-write logic belongs inside the
update callback. No separate `write` API is necessary for this first contract:
replacement is expressible by a pure callback returning the replacement value.

### Why module functions rather than handle methods?

Earlier sketches used `requests.update(...)`. A shared State type cannot give its
method a different effect simply because its import changed. Using
`state.update(requests, ...)` keeps one handle type, makes the selected interface
visible and follows the stdlib module convention without inventing import-dependent
method resolution. This is an explicit departure from the illustrative article,
for owner review; do not silently rewrite the published article.

## Complete target example

The runnable [closure example](../../../examples/network/http_state_closure/README.md)
and [named contextual example](../../../examples/network/http_state_contextual/README.md)
implement this contract. Both include their project manifest and dependency lock.

```text
import http/server as http
import stdlib/time/async as time
import stdlib/state/async as state
import stdlib/host/async as host

async main(): Unit {
  match await time.now() {
    Error(problem) => {
      reported = await host.stderr("Cannot start: the monotonic clock is unavailable.")
      await host.exit(1)
    },
    Ok(started) => {
      requests = await state.create[Nat](0)
      server = http.create_bound_server("127.0.0.1", 8082)
      server.get("/status", async (request: http.Request, response: http.ResponseWriter): Result[Unit,Str] => {
        total = await state.update(requests, (current: Nat) => current + 1)
        match await time.now() {
          Error(problem) => {
            response.status(503)
            response.send("Requests counted: ${total}; uptime unavailable: the clock could not be read.")
            Ok(())
          },
          Ok(now) => {
            elapsed = now.difference(started)
            seconds = elapsed.as_seconds()
            response.send("Requests counted: ${total}; uptime: ${seconds} seconds")
            Ok(())
          }
        }
      })
      match await server.listen() {
        Ok(done) => (),
        Error(problem) => {
          reported = await host.stderr(problem.message)
          await host.exit(1)
        }
      }
    }
  }
}
```

The handler captures `started` and `requests`; request/response are its parameters,
not captures. This counts committed increments for this server instance, including
clock failures and cancellations or failures after the increment commits. A request
cancelled after handler entry but before commit is not counted. It does not count
unrelated routes or requests rejected before invoking the handler. Uptime starts at the
startup reading and is an exact duration, not a wall-clock date. `as_seconds()`
returns an exact rational; choosing decimal formatting is separate presentation.
A restarted process starts its count again.

An equivalent version using a named handler and the existing contextual server
must also be provided. Anonymous functions are an option, not a prerequisite for
state. Both forms must produce the same counter and failure behaviour.

## Diagnostics and acceptance cases

Diagnostics must identify the source expression, explain the violated rule and
show a relevant remedy. Avoid internal instruction numbers or vague effect errors.
These are proposed wording examples, with actual source excerpts/locations supplied
by the implementation:

- `count` is mutable and cannot be captured by this function. Bind a snapshot
  before creating the function, or use State when calls need to share updates.
- This state update calls `time.now()`, which reads the clock. An update callback
  must be pure. Read the clock before the update and pass the resulting value in.
- This state update awaits work. Its callback cannot await work while
  holding the cell reservation. Await that work before starting the update.
- This function captures `response`, a response writer whose lifetime belongs to
  the current request. Pass the writer to the function when it is called instead.
- State cannot store this payload: field `callback` contains a callable value.
  Store the data the operation needs and keep the callback outside the cell.

Acceptance includes:

1. Pure, ordinary and async anonymous functions; expression/block bodies; explicit
   result annotations, contextual parameter typing, annotation-required failures
   without context, and useful failures for incompatible results/effects. With
   `values: [Nat]`, both `values.map((x) => x + 1)` and
   `values.map((x: Nat) => x + 1)` produce [Nat]; a body returning Str determines
   [Str] without requiring the result parameter U to be known beforehand.
2. Existing named references and collection callbacks retain behaviour; `.call`
   checks arity, type and effect. Source and saved bytecode agree.
3. Returned, nested and copied closures retain captures after the creator returns.
   Snapshot, shadowing and per-call local mutation have unambiguous tests.
4. Mutable capture and restricted capabilities fail through nested containers,
   aliases and generic instantiations, including immediate closures. Test every
   listed native capability and allowed immutable native-produced data. A handler
   cannot capture its owning server and form a retained-reference cycle.
5. State aliases share updates; separate cells stay independent; ordinary/async
   interoperability works. Reads are snapshots and updates return committed values.
   Direct/generic/nested State equality, including arrays, records and Map values,
   uses stable cell identity. State and callable Map keys/Set elements remain
   rejected, including when nested inside aggregate keys/elements. Callable equality distinguishes lexical bodies, compares captures,
   preserves named references and has no fresh allocation identity.
6. Overlapping successful updates never lose an increment. Test unrelated-task
   progress and request deadlines during a long callback, same-cell read/update
   waiting, ordinary/async contention, waiter cancellation, cancellation partway
   through a callback, failure before commit, cancellation after commit, reservation
   release and no retries. Use controlled scheduler tests, not timing-dependent
   sleeps. Verify the HTTP count at the commit boundary, not handler entry.
7. Bad bytecode cannot forge captures or State handles, violate their types/effects,
   escape host capabilities, or bypass update restrictions. Resource cleanup is
   bounded across creation/drop loops and cancellation.
8. Both forms of the real HTTP example run from a relocated installation; clock
   failure gives the stated 503/count behaviour. Pure callback examples work
   independently of HTTP. Explain output identifies effects, capture origins and
   rejected captures; documentation and website examples match the final contract.

## Delivery after contract approval

Provisional weights describe this bounded programme, not all RM#162 or alpha.16.
CS1–CS3 are accepted after local and hosted integration validation.

| Slice | Deliverable | Weight | Status | Earned |
| --- | --- | --- | --- | --- |
| CS1 | Anonymous functions using existing callable types; effects and diagnostics | 20 | Complete: PR #701 and integration run 46042786755 passed | 20 |
| CS2 | Safe retained captures, verifier/lifetime support and explanations | 30 | Complete: PRs #704/#705; integration run 46067730132 passed | 30 |
| CS3 | Ordinary/async State API, atomic update and cancellation semantics | 30 | Complete: PR #707 and integration acceptance | 30 |
| CS4 | Both service examples, installed acceptance, reference and website guidance | 20 | Complete: core PR #708 and website PR #80 published and verified | 20 |
| Total | Working callable/state feature | 100 | CS1–CS4 accepted | 100 |

Order: CS1, then CS2 and CS3, then CS4. CS3 can use named pure callbacks; it need
not depend on closure syntax. Implement related work in a development branch with
local focused checks and no CI, following the alpha.16 trial. Batch integration
where practical; provisionally two or three implementation PRs, not one PR per
small edit. The contract itself is one documentation PR.

Before runtime edits, confirm closure representation, value ownership and verifier
changes against the existing VM. Do not promise to preserve the bytecode version:
if closure/cell representations require a format change, document compatibility
and bootstrap migration before implementation. Existing ordinary function-call
performance is a regression workload; measure named calls, noncapturing/capturing
callbacks, repeated state updates and allocation cleanup. No performance claim is
made by this design-only change.

## Owner review checkpoint

The recommended answers needing agreement are: effect inference and contextual
parameter typing for anonymous functions; rejection of implicit mutable capture;
module-level State operations with scheduler-preemptible atomic updates; cell
identity equality and structural closure equality; and data-only State payloads
with the explicit capture restrictions above. Approve or revise this contract before implementing it.
Website documentation and the earlier illustrative article need review against the
final design; no website or article changes are authorised by this document.


## Review corrections, 23 November 2026

The owner requested addressing Frank's review of PR #700. This revision separates
atomicity from scheduler preemption, specifies before/after-commit cancellation and
reservation cleanup, defines generic/container equality for State and closures,
lists prohibited capture capabilities without escape analysis, allows parameter
types from an already-known callable context, and counts committed increments in
the service. These are revised recommendations, not implementation or final owner
acceptance. The four slice weights and zero earned contribution are unchanged.

Second review clarification, 23 November: callback input types must be known
before body checking, but its local result can determine remaining generic output
parameters, including map's U. Existing Map-key/Set-element eligibility is
unchanged; State/callable equality applies in allowed value positions. Acceptance
cases cover both rules. No scope, weight or implementation-status change.

Owner approved merging PR #700 on 23 November and requested a stop afterwards.
The contract is accepted on merge; CS1–CS4 remain unstarted, with zero earned
implementation contribution. No implementation is authorised by this stop point.


## CS1 development checkpoint, 25 November 2026

The owner resumed implementation on `feature/rm162-anonymous-functions` from next
at `207c067`. The anonymous-header parser now retains typed or context-dependent
parameters, optional result types, explicit effect markers and source spans;
parenthesised expressions remain distinguishable without consuming their tokens.
Focused parser coverage includes duplicate names and missing separators/types.
All 224 parser assertions pass and the candidate compiler builds and verifies.
This helper is not yet connected to general expression parsing: anonymous functions
are not a supported executable feature at this checkpoint.

Remaining CS1 work is explicit expression syntax and body representation,
contextual parameter/result checking (including map), pure/ordinary/async effects,
noncapturing callable lowering, diagnostics and source/bytecode regression cases.
Existing AST, bound-body cache codecs, source inventory and explanation walkers
must handle the new expression before integration; do not encode it as a magic
ordinary call or bypass module identity. CS2 owns retained environments and their
runtime lifetime work. Missing captures in CS1 must receive a clear diagnostic.

No CI or final full validation has run for this in-progress checkpoint. Do not
refresh the bootstrap seed or integrate a partially supported language feature.
Run the compatibility preflight and final validation after the CS1 batch settles.
No performance improvement is claimed; candidate build success is not acceptance
of the slice. Stable weights and zero accepted implementation contribution remain.

## CS1 development checkpoint, 27 November 2026

27 November: CS1 now parses complete anonymous expressions, including block and
nested bodies. Parameter scopes, qualified annotations, source inventory and
cache encoding retain the new syntax. Focused checks cover 237 parser, 31 resolver,
38 source-span, 28 inventory and 2,042 module-binding/cache assertions; the
candidate compiler builds and verifies. Anonymous functions still fail closed at
type checking: contextual types, effects and noncapturing lowering remain. No CI,
bootstrap refresh or final full validation; no implementation slice is accepted.

The AST has a distinct `AnonymousExpr` carrying effect spelling, parameters,
result annotation and body. It is not represented as an ordinary call. Both
expression and block bodies retain their original source spans, including
parameter and result annotations. Rendering parenthesises anonymous expressions
so a call on the function cannot be confused with a call inside its body.

The cache schema appends an expression tag without renumbering existing tags.
Round-trip cases cover typed, contextual, async and nested syntax. The module
resolver visits parameter/result types and bodies with a separate parameter
scope; source inventory visits body decisions. Scalar guard analysis does not
treat creation of a function as execution of its body.

The next implementation step is a bound callable body with contextual input
types, result checking, its own effect boundary and generated function lowering.
The temporary development diagnostic and defensive emission trap must be replaced
by that checked path before CS1 acceptance. No user-facing specification or
website claim has changed, because executable support is not delivered yet.

## CS1 working execution checkpoint, 27 November 2026

27 November, working execution checkpoint: CS1 now checks and lowers noncapturing
anonymous functions using the existing bytecode format. Pure, ordinary and async
bodies have separate effect scopes. Direct annotated targets, direct return
values and callback arguments supply parameter types; map results infer from the
body. Generated functions survive body/code caches and generic type identities.
The focused module-binding/cache suite passes 2,151 assertions, including effect
rejection and fresh/cached equivalence. Source and saved-bytecode execution agree
for the new runtime fixture; the async fixture passes. A confirmed remaining gap
is contextual typing through conditional return branches. Full contextual
propagation, explanation/diagnostic acceptance and final compatibility/full
validation remain before CS1 acceptance. No CI or bootstrap refresh; CS2–CS4 and
the zero accepted implementation contribution are unchanged.

`BodyAnonymousFunction` retains a separately checked `BoundFunctionBody`. Ordinary
data-flow walks do not enter that body at function creation; effect checks and
evidence walks enter it deliberately. Noncapturing bodies lower to private
functions and ordinary callable references. No VM or bytecode-version change is
needed for this subset. Captured local reads and writes are diagnosed rather than
implemented ahead of CS2.

Call checking gathers non-lambda argument types before checking direct anonymous
arguments. Known input types flow into the body; unresolved result parameters
remain available for the existing generic inference pass. Generic owner types
are rebound at the anonymous boundary and translated back for the outer callable
type. Generated functions and their effect facts are included in each module’s
encoded cache, not just in fresh emission.

Focused runtime fixtures are under
`tests/fixtures/compiler_contracts/anonymous_functions/`. They cover typed and
contextual callbacks, arrays returning Nat and Str, returned/generic functions,
ordinary printing and async success/failure. The source and saved-bytecode
ordinary outputs match; cold/warm local compilation outputs also match. The
cache unit tests independently assert that unchanged module bodies are reused.

Before acceptance, complete expected-type propagation through compound return
expressions and call arguments (including conditionals and matches), review
retained explanations and diagnostics, register final functional acceptance,
refresh the bootstrap at the final checkpoint, and run compatibility preflight
plus the final full suite. Do not merge this development checkpoint as CS1 done.

The unchanged explanation, purity and source-map regression probes also pass
(266, 39 and 48 assertions respectively). Runtime output is checked against the
fixture’s fixed `stdout.txt`, not only compared between execution modes.


27 November, compound contextual typing checkpoint: expected callable inputs now
flow through if/match results, block tails, reassignment and compound callback
arguments. Nested anonymous bodies also receive an explicit result annotation.
Argument checking replays compound callbacks in source order after gathering
input types, preserving mutation-based invalidation of guarded facts. A paired
regression accepts guarded subtraction without a preceding mutation and rejects
it when an earlier argument writes the guarded variable. Runtime selection
effects occur once.

The module-binding/cache suite passes 2,180 assertions, explanations 266 and
purity 39. Candidate source execution and verified saved bytecode match the
expanded fixed transcript. Remaining work is the contextual-type acceptance
audit (including aggregate/constructor positions), explanation/diagnostic review,
final functional registration and compatibility/full validation. CS1 remains in
progress, with zero accepted implementation points; CS2–CS4 remain planned. No
CI or bootstrap refresh. The extra checking pass is limited to calls containing
compound callback expressions; ordinary calls retain their current path. No VM
or bytecode changes. Website claims remain unchanged until feature acceptance.


27 November, collection and evidence checkpoint: known array element types now
reach anonymous parameters, including nested arrays, returned arrays and callback
arrays supplied as arguments. Existing record constructor signatures also supply
callback inputs. Regressions reject incompatible parameter types, impure bodies
in pure callback arrays and unannotated inputs without context. Explanation
evidence retains the exact anonymous body expression and its checked result; the
missing-parameter diagnostic is asserted verbatim. The module-binding/cache suite
passes 2,205 assertions. Expanded source and saved-bytecode transcripts match.
The candidate passes native-oracle-artifacts for unchanged-program bytecode.

CS1 remains in progress: finish the constructor/generic contextual boundary audit,
end-to-end explanation review, functional registration and final bootstrap/full
validation. No CI or bootstrap refresh. CS2–CS4 remain planned and accepted
implementation contribution stays zero. The array pass reuses source-order child
checking; no VM, bytecode-format or runtime representation change. No website
publication; the proposal and test evidence describe development support.


27 November, CS1 acceptance checkpoint: constructor context now supplies callback
inputs through generic records and enum payloads, including nested arrays and
qualified constructors. Ordinary function calls retain input-only inference; a
regression rejects deriving an anonymous parameter from the receiving result.
Explanation traversal enters anonymous bodies for type-at-position, inferred
locals and guard evidence. The public CLI checks the original source locations.

The module/cache suite passes 2,219 assertions. Ordinary and async functional cases
pass source, compile and saved-bytecode checks; the CLI explanation fixture also
passes all three modes, with 121 internal assertions. The fixture inventory and
its mutation tests pass (616 outer transcript assertions). Candidate unchanged-
program bytecode compatibility passed. Bootstrap refresh produced identical
stage 2/3/4 compilers (88fa8a2ec9c850afb7e64bc714bca7eec194e9e8524e5821b8338e0be53c25ad)
and matching standard-library artifacts/output. Final make check is running.
CS1 remains unaccepted pending that result and integration; CS2–CS4 remain planned.
No development CI or website publication. Specification and architecture now
describe noncapturing support; closures and State are not claimed. The runtime
and bytecode version are unchanged. Constructor-context inference is restricted
to constructor calls with an expected type; ordinary calls keep their rules.

Validation environment note: the initial full run stopped after 269 seconds at
the packaged HTTP port probe, which the local execution sandbox denied. The
same port probe and complete relocated-package smoke check pass with host access.
The required full suite is being rerun with localhost networking available; no
product behaviour or test expectation was changed to bypass this restriction.


CS1 final local acceptance, 27 November: make check passed in 708 seconds with
host access (unit 421s, bootstrap 94s and functional 220s; bootstrap overlaps
unit). Relocated-package smoke and quick-start passed. The suite caught a stale
watchdog observation hook after the contextual block checker was introduced; the
test-only observer now recognises both block entry points, with explicit stall,
recovery and unchanged-budget assertions. No production VM or timeout policy
change was needed. Earlier sandbox failure and the watchdog failure were fixed
before this successful final run.

CS1 implementation and local acceptance are complete, pending next integration
and hosted acceptance. CS2–CS4 remain planned. Accepted implementation points
stay at zero until integration acceptance; RM#162 remains open. The measured
full-run duration is evidence, not a new performance target. No development CI
or website publication occurred.


CS1 merged into next through [PR #701](https://github.com/sproates/panackelty/pull/701) at `14b709d` on 27 November. [Integration run 46042786755](https://github.com/sproates/panackelty/actions/runs/46042786755) is running; hosted acceptance remains pending. Local make check passed in 708s. CS2–CS4 remain planned; accepted implementation contribution stays zero until that run is verified.


CS1 accepted, 27 November: [PR #701](https://github.com/sproates/panackelty/pull/701) is merged and [integration run 46042786755](https://github.com/sproates/panackelty/actions/runs/46042786755) passed for `14b709d`. Full local make check passed in 708s. Subsequent status changes contain informational Markdown only. CS1: Anonymous functions is complete (20/20 points); CS2: Retained captures (30), CS3: State (30) and CS4: Examples/documentation/installed acceptance (20) remain planned. Programme earned contribution is 20/100. RM#162 remains open; CS1 has no separate issue to close. No website publication or closure/State completion is claimed.


CS2 started, 27 November, on feature/rm162-retained-captures from next 4cc5d00.
The first runtime checkpoint adds an owned closure value with lexical target
identity and retained capture values. Equality compares target and captures, not
allocation identity. Capture eligibility follows actual ownership edges through
collections, records, variants and other closure environments, including hidden
shared-array suffixes. A non-recursive worklist with a visited-pointer set avoids
revisiting shared graphs. Native resources, Void, iterators and unclassified new
value kinds fail closed. Array append checks now follow closure ownership edges
to prevent introducing shared-storage reference cycles.

This is runtime groundwork, not executable source closure support. No instruction
or builtin constructs the new value yet. Source capture analysis, checked
construction/invocation, verifier/effect/arity enforcement, async/native handler
integration, iterator snapshots, cache/provenance evidence and final functional/
full validation remain. CS2 is in progress with zero earned points; CS1 remains
accepted and programme progress is 20/100. No CI, bootstrap rebuild or website
change accompanies this checkpoint.

CS2 representation and invocation direction: keep named references unchanged.
A closure owns its target symbol and capture layout; the future construction path
must resolve a real non-builtin target, validate the environment and check the
hidden-parameter count before invocation. Existing call-edge effect checks must
apply to ordinary, awaited and host-retained invocation. Runtime primitive/type
checks remain mandatory for forged bytecode, not only source diagnostics. This
checkpoint introduces no encoded constants or opcodes and makes no final
bytecode-version compatibility promise. Iterators are temporarily rejected until
snapshot and repeated-invocation semantics are implemented; that is not a change
to the accepted CS2 contract.

CS2 checked invocation checkpoint, 27 November: CALL_VALUE and AWAIT_VALUE now
accept internal closure values. Captures precede explicit arguments in the
callee frame; target lookup, arity and the existing pure/async call-edge rules
are checked before entry. Named references keep their existing path. Small
combined argument lists use stack storage; larger lists use a temporary borrowed
pointer vector, with frame ownership handled by the existing retain/release path.
Native tests cover argument order, repeated invocation, the effect matrix,
missing/builtin targets, arity mismatch, suspension, cancellation and callee
traps. Source construction/lowering, host-retained callbacks, iterator snapshots,
cache/provenance and final slice acceptance remain. No bytecode format or compiler
seed change. CS2 remains in progress with zero accepted points (programme 20/100).

CS2 source-lowering checkpoint, 27 November: referenced immutable lexical values
now become closure captures, including captures used by nested closures. Generated
functions receive a hidden capture-parameter prefix; the public callable signature
retains only explicit arguments. Generic types are rebound to the anonymous body
while lexical declaration identities remain available for provenance. Capture
reads are children of the creation node; the nested function body remains a
separate effect scope. Known mutable/resource captures are diagnosed, and the
runtime validates target, layout and resource graphs again at construction.

The reserved pure `$intrinsic_closure` builtin is an additive v9 capability;
there is no opcode or constant-layout change. Older runtimes reject the unknown
intrinsic. Noncapturing and named callables remain unchanged. The compiler rejects
combined capture/explicit parameter counts beyond v9's 255-parameter limit.
Ordinary and async candidate fixtures pass source execution and saved bytecode,
including creator-return lifetime, nested/generic captures, captured callbacks,
collection callbacks, equality and repeated awaits. This is candidate evidence;
the public launcher still uses the unchanged bootstrap compiler. Host-retained
callbacks, iterator snapshots, dedicated capture explanations, bootstrap refresh
and final acceptance remain. CS2 stays in progress; programme earned contribution
is 20/100. No development CI or website publication.

CS2 retained-host checkpoint, 27 November: HTTP routes and fallbacks, contextual
HTTP handlers, TCP workers and service readiness callbacks now retain closure
environments. The shared checked callable descriptor preserves target identity,
explicit arity and async effects; child frames retain captures independently and
server destruction releases retained environments. Verified-program target lookup
uses the existing index. No throughput improvement is claimed.

Native lifetime and allocation-failure checks pass, including sanitizer checks.
The candidate HTTP fixture passes ordinary/contextual routes and fallback in
source and saved-bytecode modes after the creating function returns. The binding
and cache suite passes 2,265 assertions. Captured arrays and ranges can be iterated
from the start on every invocation; loop-created closures retain each iteration's
value. Source and saved-bytecode transcripts agree.

Iterator clarification supersedes earlier pending-snapshot notes: source iteration
exposes iterable values, not the VM's mutable V_ITER cursor. Each loop creates a
fresh cursor. Raw internal cursors remain capture-ineligible; no new public
iterator API or cursor snapshot feature is introduced.

The existing zero-grace TCP cancellation assertion failed once, then passed on
retry and under sanitizers. No timeout or assertion was weakened; watch this
case during final validation. Capture explanations, bootstrap refresh, public
launcher/full validation and integration remain. CS2 is not accepted; programme
progress remains 20/100. No development CI or website publication.

CS2 explanation checkpoint, 27 November: the checker now records capture eligibility
and reasons in explanation mode. Text and terminal views show accepted/rejected
captures and follow lexical identities to declaration context, including shadowed
parameters. Evidence is not inferred from diagnostic text. The ordinary body cache
retains lexical identities but omits explanation evidence; explain checks source
afresh. No cache-schema or bytecode-format change is needed. The terminal's generated
instruction description names closure creation rather than its reserved intrinsic.
Candidate CLI explanation checks pass (123 cases), and unchanged-program bytecode
contracts pass. Bootstrap refresh and final local validation are in progress.
CS2 remains unaccepted and programme progress stays 20/100. CS3 State and CS4 final
examples/installed/website acceptance remain planned; no website publication or
CI has been started by this development checkpoint.

CS2 local acceptance, 27 November: full `make check` passed in 725s, including
unit/functional suites, fixed-point bootstrap, packaging, relocation and quick
start. The existing zero-grace TCP assertion passed in this full run. Focused
capture checks passed 2,313 binding/cache assertions and 123 CLI cases; terminal
navigation, capture origin and TTY restoration passed. Bootstrap compiler and
stdlib conformance outputs matched across stages. Unchanged-program bytecode
compatibility and native closure lifetime/allocation/sanitizer checks passed.
The 725s broad run versus CS1's 708s is not a controlled performance comparison;
existing historical advisory budget warnings remain unchanged.

CS2 implementation and local acceptance are ready for integration. CS2 remains
unaccepted until next integration CI passes; no task points are earned early.
CS1 remains 20/20, CS2 0/30 pending integration, CS3 State 0/30 and CS4 examples/
installed/website acceptance 0/20. Programme accepted progress remains 20/100.
RM#162 stays open; CS2 has no separate issue to close. The existing CS4 website
follow-up covers closure examples/reference updates; nothing is published here.

CS2 integration correction, 27 November: PR #704 merged at `149f629`. Integration
run 46067182572 passed both platform package checks but failed coverage policy:
the new capture_explanations.panack file was missing from the manifest. The follow-up
adds it to eligible compiler sources and refreshes declaration exclusions with the
production parser/inventory (53 eligible files, 556 excluded declarations). No
executable code or coverage threshold is excluded or relaxed. All 77 hosted-policy
tests pass locally. Product code is unchanged from the 725s full validation.
CS2 acceptance awaits the repaired integration gate; programme progress stays 20/100.

CS2 complete, 27 November: retained captures and explanations merged through
[PR #704](https://github.com/sproates/panackelty/pull/704); coverage inventory was
reconciled in [PR #705](https://github.com/sproates/panackelty/pull/705).
[Integration run 46067730132](https://github.com/sproates/panackelty/actions/runs/46067730132)
passed for `31422e0`, including both platform package checks, coverage policy and
the integration gate. Full local make check passed in 725s; focused terminal,
CLI, cache, lifetime, allocation-failure and sanitizer evidence is recorded above.
CS2 earns 30/30 points. CS1 remains 20/20; CS3 State (30) and CS4 combined examples,
installed acceptance and website guidance (20) remain planned. Accepted programme
progress is 50/100. RM#162 remains open; there is no separate CS2 issue to close.
No State implementation, release or website publication is claimed.

### CS3 runtime foundation, 27 November 2026

CS3 is in progress on `feature/rm162-state-cells`, based on accepted CS2.
The internal VM cell owns an immutable payload and compares by cell identity.
Reservations retain the cell, exclude competing reads/updates and support atomic
replacement or rollback. Tests exercise two contending owners, an independent
cell, snapshots retained across commits, invalid reservation ownership, rejection
of nested cells/captured callables and cleanup after dropping external handles.
No scheduler or public State entry point is connected yet.

Payload admission follows the entire ownership graph, including hidden array
suffixes. Admitted array storage is sealed against later extension through an
alias; otherwise a resource could enter the retained graph after validation.
Subsequent appends copy that storage and preserve the normal immutable values.
This costs a copy when appending to a stored array; it does not change bytecode
or compiler output. Performance acceptance remains part of the completed slice.

Focused native State and existing closure/collection tests pass. State creation
and commit pass all 17 injected allocation-failure sites without leaks or lost
reservations. AddressSanitizer/UndefinedBehaviorSanitizer pass the State tests.
Two initial test fixture construction errors (missing record field names and an
uninitialized iterator payload) were corrected before these successful runs.

Next: connect reservations to execution scheduling, cancellation and traps; add
ordinary/async modules and compiler payload/effect checks. Named function values
currently use legacy string targets, so the public API also needs a distinct
callable representation before runtime payload admission can reject all callable
values. These internal tests do not establish that source or untrusted-bytecode
State admission is complete. Bootstrap/full validation and integration await the
completed slice. No CI was triggered. CS3 earns 0/30; accepted programme progress
remains 50/100, with CS4 planned.

### CS3 execution scheduling, 27 November 2026

Ordinary and async internal State operations now share the reservation machinery.
An update runs its pure callback once on the execution's normal budgeted frame
stack. A busy read/update waits without blocking other executions; polling starts
work only after the owner releases the cell. Frame unwinding releases reservations
and pending arguments on traps, cancellation and allocation failures. Commit is
at the callback return boundary, before delivering the result to its caller.

Controlled instruction-budget tests cover overlapping updates returning 1 then 2,
ordinary/async contention, independent-cell progress, waiting cancellation,
mid-callback cancellation, callback traps, cancellation after commit, retained
capture callbacks and rejection of callable replacement payloads. Virtual-time
task tests stop an endless callback at its existing deadline and resume a waiting
reader; no sleep or timing threshold is involved. Forged effect tests reject
impure callbacks, effects inside pure-labelled callbacks and pure callers trying
to create/update State. Unrelated host-print completions cannot resume State waits.

The complete native module regression suite passed, including task, resumable,
HTTP/TCP and coverage checks. State and call-link sanitizer checks passed; 57
State allocation-failure sites and existing closure allocation-failure checks
passed. Self-review checked frame ownership, retained waits, callback effects,
commit ordering and both execution cleanup paths. No CI, bootstrap refresh or
full compiler suite was run at this intermediate checkpoint.

Public ordinary/async modules, compiler generic payload restrictions, distinct
named-callable representation, user diagnostics and source/bytecode acceptance
remain. This checkpoint establishes runtime scheduling behaviour, not completion
of CS3 or the public untrusted-bytecode payload contract. CS3 remains 0/30 and
the accepted programme remains 50/100.

### CS3 source API checkpoint, 27 November 2026

The candidate compiler supports `stdlib/state` and `stdlib/state/async` with
`create`, `read` and `update`, sharing `State[T]`. Primitive grants are limited to
those toolchain declarations. The operations are effectful; update requires
`PureFn[T,T]`. Checked call results reject cells, callables and resources inside
payload types, including the tested generic record/wrapper instantiation.
Runtime payload admission remains the backstop for erased generic values.

Newly compiled function references are tagged callable values rather than strings,
so State can reject them without rejecting ordinary text. Existing v9 string-target
callables still execute; the bytecode format is unchanged. Captured-function
construction accepts both representations. An initial lowering change used a raw
string for the generated function target and therefore lost its reachability edge;
the retained-callback source test caught this. Function expressions now retain that
edge and the constructor accepts the checked reference.

`tests/state_cells.sh` covers ordinary/async source and saved-bytecode execution,
retained State captures, named/anonymous updates, identity equality, string payloads,
and rejection of nested cells/callables/resources and impure use. It is registered
in functional validation. Candidate checks pass, as do the existing named/anonymous
function transcripts and 2,313 binding/cache assertions. Native State/closure and
sanitizer checks pass; 59 State/reference allocation-failure sites pass. Both new
modules are registered as unmeasured in the source-coverage inventory, with their
focused evidence named; the existing bounded corpus is unchanged. Reviewed manifest
and declaration-exclusion hashes are refreshed and policy tests pass.

Remaining acceptance: audit generic/recursive type admission and the full untrusted
bytecode contract, refine State-specific diagnostics/explanation evidence, extend
rejection coverage, and complete bootstrap/artifact compatibility and one final full
validation before integration. This is a development checkpoint, not completed CS3.
No CI ran. CS3 earns 0/30; accepted programme progress remains 50/100.

### CS3 generic admission checkpoint, 27 November 2026

Generic helpers now carry closed State-payload requirements through direct,
transitive, recursive and anonymous-function calls, including helpers returning
Void. Requirements propagate over finite parameter indices, avoiding expansion of
recursive generic types. Code-cache entries retain the call and payload facts;
the private code-cache format is now PANACK-CODE-2, while bytecode remains v9.
A cold/warm cache regression changes only the caller and proves that reused helper
code still rejects a callback payload.

Map keys and Set elements reject cells and callbacks recursively. Existing
immutable record keys remain supported, as do cells stored in Map values. Earlier
wording describing existing keys as scalar-only was inaccurate: the compiler
itself uses record keys. This corrects that description without removing existing
aggregate-key support. Runtime values maintain a forbidden-key flag during
construction, so lookups do not require a new recursive allocation or traversal.
The malformed-bytecode regression caught a null child during partial record
construction; flag propagation now handles that unwind path without dereferencing
it. The complete native module suite, sanitizer call-link regression and all 59
State/reference allocation-failure cases pass.

Focused source and saved-bytecode tests pass, including generic closure payloads,
recursive helpers and cached caller edits. The binding/cache suite passes 2,313
assertions; all 77 coverage-policy tests and documentation checks pass. Declaration
exclusions were recomputed with the production parser; measured scope is unchanged.
Final bootstrap, full validation and
integration remain outstanding. CS3 is still in progress (0/30); accepted
programme progress remains 50/100. No CI was triggered.

### CS3 local acceptance, 28 November 2026

Ordinary and async State cells now pass final local `make check` in 725 seconds,
including native, compiler, functional, bootstrap, archive relocation and quick-start
checks. The final seed is `987b93428bd3bb92becfa011c376d9379ebe97dc03ba9037b822cfbecd78331e`;
three bootstrap stages are byte-identical and stdlib artifacts/output agree.
Unchanged-program artifact checks pass. The full run includes 2,313 binding/cache
assertions, State source/bytecode and cold/warm caller-edit acceptance. Separate
sanitizer and 59 allocation-failure checks passed during development.

The final audit gives forged handles a specific diagnostic, preserves source spans
for tagged named references, and documents State ownership, cancellation and generic
type erasure. Four old test expectations were corrected after reviewing the emitted
instruction offsets and package members: one disassembly, two instruction-source
traces, and the inventory entries for the two new modules. The final full run has
no failures. Runtime payload/callback safety remains enforced with v9 bytecode;
source generic/refinement proofs are not reconstructed from erased bytecode.

Performance: the final full run is comparable to CS2's 725-second run, with no new
numeric budget claim. Collection-key checks use a propagated flag rather than a
recursive walk per lookup; generic obligations converge over finite parameter sets.
Existing historical validation-budget warnings remain informational.

CS3 implementation and local acceptance are complete, pending next integration
checks. CS3 earns 0/30 until that result; CS1 and CS2 retain 20/20 and 30/30.
CS4 combined HTTP examples, installed acceptance and website guidance remains 0/20.
Accepted programme progress is 50/100. RM#162 stays open; CS3 has no separate issue.
Website follow-up remains with CS4; no release or website publication is claimed.

CS3 accepted, 28 November: [PR #707](https://github.com/sproates/panackelty/pull/707) merged at `a5a4a08`; [integration run 46081707303](https://github.com/sproates/panackelty/actions/runs/46081707303) passed. The next workflow ran coverage policy and integration result gates; full platform builds were intentionally skipped. Full local make check passed in 725s. CS3 earns 30/30; accepted callable/State progress is 80/100 (CS1 20/20, CS2 30/30, CS4 0/20).

CS4 started on `feature/rm162-state-examples`: equivalent closure and named contextual HTTP examples, a standalone counter, and focused source/bytecode tests now cover increasing uptime, concurrent increments, uncounted routes, startup clock failure and post-commit clock failure. All cases also pass from a relocated installation with compiler/stdlib overrides removed and the installed compiler hash matched to the validated seed. No compiler or VM source changed. The example-only validation reuses the CS3 product baseline; the mistakenly invoked broad packaging conformance run was stopped, and package assembly/quick-start reused its unchanged native-check prerequisite. Website State API/reference guidance is prepared separately for preview review and approval; CS4 remains unaccepted. RM#162 stays open.


## Callable and State programme complete — 28 November 2026

CS4 is accepted (20/20): core [PR #708](https://github.com/sproates/panackelty/pull/708) and [integration run 46088757576](https://github.com/sproates/panackelty/actions/runs/46088757576) passed. Focused source/bytecode and relocated-installation checks cover both HTTP handler styles, the standalone counter, concurrent counts and clock failures. Website [PR #80](https://github.com/sproates/panackelty-website/pull/80) was approved after preview review and published at `d51cfcc`. [Publication run 46091796386](https://github.com/sproates/panackelty-website/actions/runs/46091796386) reused successful PR validation, including browser/mobile tests, and passed exact deployed-byte/provenance checks. Live concept pages for anonymous functions, closures and State, the cookbook and State API reference were verified. All four concept teaching programs and 55 local website tests passed.

CS1 20/20, CS2 30/30, CS3 30/30 and CS4 20/20: this bounded programme is complete at 100/100. RM#162 remains open as the ongoing real-program-fixes allocation; no separate CS4 issue exists. Alpha.16 is not released, and alpha.15/playground pins are unchanged.
