# Language ergonomics: agreed implementation design

Historical implementation design, preserved during alpha.17 preparation. Its
pending statements describe the dated design stage. ER01–ER14 are implemented;
use the [language specification](../reference/SPEC.md),
[ergonomics guide](../guides/LANGUAGE_ERGONOMICS.md) and
[readiness record](../releases/ALPHA17_RELEASE_READINESS.md) for current behaviour
and release status.

Prepared 2 December 2026. This is an informational design document, not the
specification of currently supported syntax. The [decision record](LANGUAGE_ERGONOMICS_DISCUSSION.md)
owns owner agreements; the [programme](../roadmap/records/syntax-improvement-programme.md)
owns scope and acceptance. The [complete examples](LANGUAGE_ERGONOMICS_EXAMPLES.md)
remain design sketches.

## Status and review boundary

All agreed features are covered below. The operational rules turn those choices
into a testable implementation contract. R1–R6 were agreed on 2 December 2026.
Implementation and behavioural acceptance are complete on `next` through
PRs #780–#784, ending at `945989a1` on 3 December 2026. The
[implementation register](https://github.com/sproates/panackelty/blob/945989a10780a4b6cd966e90de9666b7b6e1f3dc/docs/roadmap/records/language-ergonomics-implementation.md)
records ER01–ER14, the provisional 100/100 accepted baseline and validation evidence.
These features are unreleased; alpha.16 does not support the new syntax.
Release allocation remains unagreed. The separate [decimal formatting contract](DECIMAL_FORMATTING_CONTRACT.md) is
agreed but unimplemented. No finally or automatic cleanup is introduced.

The historical source comparison baseline was next commit
`f2926930359794de69ac244233fc19db41affc42`. In particular, its specification requires
immutable pattern/parameter bindings, prohibits shadowing visible locals, preserves
nominal and guarded types, limits interpolation to scalar locals and resolves
owned methods before callable fields. Keep those contracts unless a change below
explicitly says otherwise. New source syntax need not imply a bytecode change;
check that during lowering rather than promising it in advance.

## 1. Grammar, grouping and binding

Use the following statement families. These are grammar outlines; Expression and
Pattern reuse the ordinary language grammar and type checker.

```text
Name <- Expression [or ErrorName { Handler }]
Expression or return
Expression or ErrorName { Handler }
Pattern <- Expression { Body } [or { Alternative }]
Ok(Name) <- Expression { Body } [or ErrorName { Alternative }]
while Pattern <- Expression { Body } [or { Alternative }]
while Ok(Name) <- Expression { Body } [or ErrorName { Alternative }]
break
continue
return Expression
```

**R1, agreed 2 December 2026: Keep extraction and conditional pattern constructs statement-oriented.**
A lone name left of `<-` is a checked Result declaration, never reassignment or a
catch-all conditional pattern. A nontrivial existing pattern plus a success block
selects conditional matching. No `_ <-` form is introduced. Conditional blocks
and loops produce no expression value in this first implementation. A Result
binding cannot also take a success block; diagnose that mixed form.

The first top-level body brace after a conditional RHS starts its success block.
An RHS containing an unparenthesised block-bearing expression, such as if/match or
a record literal, must be parenthesised in this position. Braces inside call
arguments, strings and parenthesised expressions are not body delimiters. This
keeps the parser independent of symbol lookup and expected types.

`or` attaches to its immediately preceding extraction or Result statement and
may continue on the following line, like existing else. It is not a general
binary operator. The success block or handler closes the statement. No general
bare return is added; `or return` is the dedicated unchanged-error form.

**R2, agreed 2 December 2026: Make `??` right-associative and lower precedence than ordinary binary
operators.** It binds inside RHS expressions before the statement's `or` handler.
Thus `a ?? b ?? c` means `a ?? (b ?? c)` and `a ?? b + c` means `a ?? (b + c)`.
Calls, field access, indexes and await bind more tightly. Require parentheses
when a coalesced result is the receiver: `(option ?? fallback).method()`.

Checked names and destructured names are fresh immutable bindings, subject to
existing no-shadowing rules. Initializers cannot see the names they declare.
Handler bindings exist only inside the handler; conditional payload bindings
exist only inside the success block or current loop iteration. Reject collisions,
duplicate bound names and attempts to use branch bindings afterwards. Explicit
mutable destructuring and mutable checked bindings are not selected.

## 2. Result extraction, recovery and conditional matching

For `Result[T,E]`, evaluate the RHS once and preserve that value until dispatch.
A checked binding obtains T on Ok. Without a handler, Error returns the same E
payload in Error from the nearest function/callback. The enclosing return must
accept that Error variant under normal assignability rules; no stringification,
new error union or widening of the function signature is permitted.

An `or problem` handler binds E. Every continuing path in a recovery handler must
supply a value assignable to T; a terminating path needs no recovery value.
`return Error(convert(problem))` is explicit conversion. Named extraction keeps
the recovered T; a standalone Result handler discards the successful/recovered T.
A logging-only handler is not a substitute for a required recovery value. Unit
is supplied explicitly when T is Unit. Void remains a return marker, not a value.

`expression or return` discards only an Ok payload and returns Error unchanged
on failure. Bare Result statements do not acquire this behaviour. Ordinary `=`
retains the entire Result and continues even when it is Error.

Conditional patterns do not extract implicitly or propagate. Match the saved
value, execute the successful body if it matches, otherwise execute the optional
alternative. The body and alternative are statement blocks whose values are not
used. This is distinct from the T-valued recovery handler above.

For an Ok pattern binding its entire payload, `or problem` binds the Error
payload, consistently in conditional blocks and loops. None has no payload;
`Some(name)` can instead use plain `or { ... }`. Restrictive patterns that can
fail inside Ok must not be paired with an error-payload handler: diagnose and
suggest an explicit match. There is no generic unmatched-value binder or
`or Error(problem)` alternative syntax. Existing complex patterns remain usable
with a plain alternative where ordinary pattern checks allow them.

## 3. Control flow and explicit cleanup

Return exits the nearest function, including a lambda, and checks the returned
expression against that function's declared or contextually inferred result.
Break/continue target only loops inside the current function. Reject either
outside a loop, including inside a callback nested lexically in a caller's loop.
Continue performs the ordinary next iteration: a for loop advances its iteration;
a conditional while loop re-evaluates its condition once.

A conditional loop's alternative runs exactly once on terminating mismatch,
including mismatch on the first attempt. Break and return skip it. Continue can
lead to it only by subsequently evaluating a condition which fails to match.
The loop being completed is not a target for break/continue inside its alternative;
only an enclosing active loop, if any, can be targeted there.

Track normal completion separately from Return, Break, Continue and proven
non-returning execution. A non-Void function is valid when every reachable normal
completion provides its result; all-returning branches need no artificial tail
value. Preserve effect and resource validity checks on each reachable path.

**R3, agreed 2 December 2026: Recognise non-returning calls through verified declaration identity and
control flow, not the spelling `exit` or the Void return marker.** Seed internal
completion information from the process-exit intrinsic and propagate it through
checked wrappers, including the standard async exit wrapper. Unknown callable
values remain potentially returning. Imported/saved module information must
preserve the fact or conservatively reject a handler relying on it. No general
public Never type or user assertion that a function never returns is added.

An arbitrary Unit/Void call does not terminate a handler. An awaited operation
can suspend before it completes or terminates; this changes no async/cancellation
policy. Recursive calls alone are not proof of non-return. The HTTP and filesystem
sketches depend on proving the actual host.exit wrapper non-returning.

No exit schedules cleanup. The temporary-note sketch saves `result = ...`,
attempts removal, then combines or returns the saved outcome. Its required table:

| Operation | Removal | Result |
| --- | --- | --- |
| Ok(text) | Ok | Ok(text) |
| Error(original) | Ok | Error(original) unchanged |
| Ok | Error(cleanup) | Error(cleanup.render()) |
| Error(original) | Error(cleanup) | Both messages in the documented order |

These guarantees cover ordinary Result paths, not process exit, traps or
cancellation. There is no finally, defer, exception unwinding or cleanup helper.

## 4. Lazy Option defaults

For `Option[T] ?? fallback`, evaluate the Option once. Some supplies T and skips
the fallback; None evaluates the fallback once. The fallback must be assignable
to T under existing inference and guard rules. Do not strip nested Option layers:
for Option[Option[Nat]], the fallback must be an Option[Nat]. An unconstrained
None supplies no invented type; use context or an annotation where necessary.

The fallback observes ordinary purity and async rules. It may contain an explicit
await only where permitted; there is no implicit suspension. Both branches are
statically checked even if a constant makes one unreachable at runtime. Result
errors are never caught by `??`. Keep existing value_or methods, whose argument
evaluation may differ from this lazy operator.

## 5. Records and destructuring

A contextual literal has one unambiguous expected nominal record type, supplied
by a parameter, annotation or nested field. Field names do not select a type by
structural search. Required fields must all be present; unknown and duplicate
fields reject. `{ field }` means `{ field: field }`, reading the ordinary visible
binding. Evaluate field expressions once in written order, then arrange values
into the record's declared representation. Existing constructors remain valid.

For generics, first use existing independent argument/context evidence to fix
the expected nominal record shape. Then check its fields with the existing
constraint solver. If the nominal type remains ambiguous, ask for an annotation
or explicit constructor rather than extending inference by guessing.

An update `{ ..base, field: replacement }` evaluates base once, then replacements
once in written order, and produces a copy with the same named record type.
Unmentioned fields retain their values. Reject unknown/duplicate replacements;
there is one leading base, not multiple spreads. No mutation of the source record
or new mutable assignment target follows.

**R4, agreed 2 December 2026: Apply existing static guard proofs to the complete updated value.** A guard
on the original record does not prove a changed cross-field relationship. If the
new guard cannot be established, reject the update and direct the author to
construct a base-record candidate and call validate explicitly. Do not silently
return Result, insert a runtime trap or weaken the result's guarded type. This
preserves the existing explicit-validation boundary and the agreed same-type
update rule. Runtime-friendly update helpers are outside this syntax decision.

Destructuring reads selected fields once from one source value, permits omission
and renaming, and preserves each field's declared type. It is irrefutable record
binding, not variant filtering. Apply the same rules to for-loop items and typed
function parameters. Loop names live within one iteration; parameter names live
within the function. Nested destructuring remains outside the first contract.

**R5a, agreed 2 December 2026: A destructured parameter is positional-only until an explicit external
label design is selected.** `describe({ name, port }: Service)` still takes one
Service. Neither name nor port becomes a callable parameter label. Authors who
want named calls use an ordinary `service: Service` parameter and destructure
inside the body. This avoids inventing a second colon/label grammar.

## 6. Calls, defaults and updates

Direct invocation of a callable value uses the same argument/result/effect
checks as .call(), which remains available. Keep existing owned-method precedence
for `value.name(...)`; `(value.name)(...)` explicitly invokes a callable field.
An async callable still requires await. Evaluate the callee/receiver once, then
supplied arguments once in written order. Dynamic string invocation is excluded.

Map positional arguments to leading parameter positions, then named arguments
to their declaration names. Names may appear in any order; positional arguments
cannot follow them. Reject unknown labels, duplicate supply by either mechanism
and missing required arguments. Parameter labels are public calling contracts.

Defaults follow required parameters. Evaluate supplied arguments first in source
order, then missing defaults in declaration order using the already available
earlier parameter values. Default expressions are pure, type/guard checked in
the declaring context, and may reference earlier parameters only. Evaluate per
call when omitted, never at declaration time or when an explicit None is supplied.
Private names in a default resolve at the declaration, not in the caller's scope.

**R5b, agreed 2 December 2026: Named arguments and omission use statically resolved declarations; existing
callable-value types retain full positional arity.** Passing a function as a
value does not invent parameter labels or default metadata in Fn/PureFn types.
At a value call, supply all positional arguments; a wrapper can expose a shorter
signature. Direct declaration calls, including known methods and re-exported
identities, retain their labels/defaults. Diagnose unsupported labels or omission
at a value call with an explanation of this distinction. Adding labelled callable
types would be a separate extension.

Compound assignment is the existing binary operation followed by assignment to
an existing legal mutable target. Evaluate the target location/current value
once, then the RHS once. Check the result against the target's fixed type/guards
before writing. Invalid arithmetic must not partially change the target.
The initial arithmetic spellings are +=, -=, *=, /= and %=, matching the existing
+, -, *, / and % operators. Comparison, equality and Boolean-assignment variants
are not added by this inventory. Do not assume division preserves an integer
type or invent conversions. String += uses existing concatenation.

Postfix statement-only ++/-- for Nat/Int lower to the same checks as += 1/-= 1.
Reject prefix and expression forms, immutable targets and unsupported types.
No field/index mutation, collection-update shorthand or wrapping is introduced.

## 7. Strings

Triple-quoted text uses the same escapes and interpolation as ordinary strings.
Remove the opening and closing delimiter lines, strip common source indentation
from nonblank content lines, preserve additional indentation/internal blank lines,
and add no automatic boundary newline. An ordinary quote needs no escape inside;
three consecutive quotes require escaping.

**R6, agreed 2 December 2026: Make indentation character-based and multiline delimiters line-delimited.**
After the opening delimiter allow only horizontal whitespace before its newline;
the closing delimiter must occupy its own line, apart from horizontal whitespace.
Remove the longest common prefix of spaces/tabs from nonblank content lines;
tabs are literal characters, not display columns. Canonicalise whitespace-only
content lines to empty lines. Normalise source CRLF line separators to LF; an
explicit escaped carriage return remains a carriage return. For all-blank content,
preserve the count of content lines while removing their indentation.

Dedent source text before decoding escapes and evaluating interpolation; do not
trim whitespace/newlines produced by interpolated values. Preserve intentional
boundary blank content lines; a newline immediately adjacent to a delimiter
belongs to the delimiter line boundary. An empty multiline literal is empty text.
Use ordinary escaped quotes to represent a triple-quote delimiter in content.
Exact lexer fixtures must demonstrate the selected spelling, not rely on prose.

Inside `${...}`, parse an ordinary expression, not identifier text split at the
first closing brace. Track nested delimiters and strings so internal braces or
quotes cannot close the outer interpolation. Evaluate placeholders once, left
to right, interleaved with their literal segments. Retain current scalar types
and formatting. No implicit record/Option/Result rendering, error suppression,
await or I/O permission is introduced. Existing literal-placeholder workarounds
remain valid; no raw-string or new placeholder-escape feature is selected here.

Diagnose malformed/empty placeholders and unsupported result types at the
expression's original location. Map spans through dedent and escapes so source
carets and bytecode diagnostics identify the actual file/line. Statements such as
return and break are not interpolation expressions. Apply this equally to ordinary
and multiline strings. Existing non-interpolated strings retain exact behaviour.

## 8. Acceptance matrix

These are future test obligations, not tests already passed. Each positive case
must agree through source execution, compilation and saved-bytecode execution.
Use counter/log fixtures to observe ordering and skipped effects, with negative
fixtures asserting diagnostic category/location and absent output artifacts.

| ID | Feature | Positive and behavioural cases | Required rejection/edge cases |
| --- | --- | --- | --- |
| ER01 | Checked Result binding | Ok Unit/non-Unit; unchanged E; recovery; conversion; sync/await; nested callback return | Non-Result RHS; incompatible return/error; handler missing T; duplicate/shadowed name |
| ER02 | Statement Result handling | or return discards success only; saved Result handled once; bare = continues | Bare call must not propagate; incompatible recovery; forbidden effects |
| ER03 | Conditional blocks | Some/None and Ok/Error; optional plain or; named error payload; branch-local scope | Error binder with restrictive Ok subpattern; escaped bindings; ambiguous RHS requires parentheses |
| ER04 | Loops and exits | Zero/many iterations; one terminal or; continue then mismatch; nested loop target | Break/continue outside current function's loop; return mismatch; or after break/return must not execute |
| ER05 | Completion analysis | All-returning branches; actual async exit wrapper; normal Unit tail | User function merely named exit; arbitrary Void call; recursive/unknown callable assumed terminating |
| ER06 | Option default | Some skips effect/cost; None evaluates once; chained/nested Option; await fallback | Result as lhs; incompatible fallback; ambiguous None; forbidden effects |
| ER07 | Record construction | Context from call/annotation/nested field; shorthand; source-order effects; generics | Missing/unknown/duplicate fields; no nominal context; wrongly typed shorthand |
| ER08 | Record updates | Base once; replacements in order; untouched fields; source unchanged; valid guard proof | Invalid or unproven resulting guard; duplicate/unknown fields; multiple bases |
| ER09 | Destructuring | Partial fields; rename; loop iteration scope; typed positional parameter | Duplicate/shadowed bindings; unknown fields; variant used as irrefutable binding; invented parameter labels |
| ER10 | Calls/defaults | Direct/value calls; field/method collision; named reorder; pure lazy defaults referencing earlier parameters | Positional after named; duplicate supply; unknown/missing argument; impure/later-reference default; erased callable labels/defaults |
| ER11 | Updates | Numeric and string assignment equivalence; postfix Nat/Int; target/RHS once | Immutable/new targets; guard failure; integer /= rounding; prefix/expression ++/--; partial mutation |
| ER12 | Multiline text | Empty/single/multiple lines; common and extra indent; blank boundaries; CRLF; tabs; escaped delimiter | Malformed delimiter layout/escape; indentation changes interpolated content |
| ER13 | Interpolation | Fields/indexes/arithmetic/calls; nested delimiters; scalar parity; left-to-right effects; multiline spans | Non-scalar values; invalid expression; missing delimiter; implicit await; changed literal text |
| ER14 | Complete examples | HTTP startup/listen failures, count order and 503; all four cleanup outcomes; validate policies | Accidental early cleanup skip; framework propagation replacing handled 503; changed console-error policy |

Reuse the existing callback inference mechanism; confirm reduced annotations in
complete HTTP/State examples rather than redesign inference. Add cross-feature
fixtures for named/defaulted calls in interpolation, contextual records in call
arguments, destructured parameters with named-call rejection, and guarded updates
passed to typed functions. Preserve purity, exact arithmetic and nominal identity.

## 9. Delivery and remaining acceptance

Suggested substantive batches, not an approved delivery estimate:

1. Control flow and Result handling together: completion analysis, extraction,
   conditional blocks/loops, early exits and explicit cleanup acceptance.
2. Records and calls: construction, updates, destructuring, direct invocation,
   labels/defaults and lazy Option defaults, with evaluation-order fixtures.
3. Strings and local updates: multiline/interpolation grammar, compound/postfix
   updates and diagnostics. Split if parser or bootstrap risk warrants it.
4. Adopt complete examples and finish documentation, bootstrap, source/bytecode
   parity, performance checks and applicable integration validation.

Use focused checks while developing; refresh the bootstrap seed and run the
required full product validation once each batch settles. Document implementation
availability accurately. Published articles need their own owner review/preview;
this draft edits none. No hosted CI or main merge is authorised by this draft.

R1–R6 are agreed and recorded in the decision record.
R3 completion analysis and its failure cases were accepted with PR #780;
PR #784 added the guarded non-completing recovery regression.
Update SPEC with the
corresponding implementation, not in advance as claims of supported behaviour.
Keep formatting API design separate. The accepted implementation register supersedes the old, unagreed 100-point
proposal; do not use that historical proposal as the current denominator.
