# Language ergonomics discussion

Historical design record, preserved during alpha.17 preparation. References below
to current decisions or remaining work describe the dated discussion. ER01–ER14
and decimal formatting are implemented and allocated to alpha.17. Use the
[language specification](../reference/SPEC.md), [ergonomics guide](../guides/LANGUAGE_ERGONOMICS.md)
and [release readiness record](../releases/ALPHA17_RELEASE_READINESS.md) for the
current contract and status.

Discussion checkpoint of 2 December 2026; delivery status updated 3 December 2026.
Dated discussion entries retain the decisions and pending work as understood then.
The status below and final handover supersede their implementation-status wording.

## Purpose and decision state

This record owns the current design decisions. The
[implementation design](LANGUAGE_ERGONOMICS_IMPLEMENTATION_SPEC.md)
collects precise rules and future acceptance cases. R1–R6 are now agreed.
The [example review](LANGUAGE_ERGONOMICS_EXAMPLES.md)
applies them to complete HTTP and filesystem examples and guarded-value validation.
Implementation and behavioural acceptance are complete on `next` through
PRs #780–#784, ending at `945989a1` on 3 December 2026. The
[implementation register](https://github.com/sproates/panackelty/blob/945989a10780a4b6cd966e90de9666b7b6e1f3dc/docs/roadmap/records/language-ergonomics-implementation.md)
records ER01–ER14, the provisional 100/100 accepted baseline and validation evidence.
These features are unreleased; alpha.16 does not support the new syntax.
Release allocation remains unagreed. The separate [decimal formatting contract](DECIMAL_FORMATTING_CONTRACT.md) is
agreed but unimplemented. No finally or automatic cleanup is introduced.

| Topic | Current decision |
| --- | --- |
| Result propagation and recovery | Agreed: `<-`, `or problem { ... }`, and unused-success `or return` |
| Cleanup | Explicit ordinary code; no finally, deferred cleanup or exception unwinding |
| Optional values | Lazy Option default `??` agreed; Option and Result stay separate; general `?` composition is excluded |
| Contextual record literals | Agreed, including optional same-name field shorthand |
| Record updates | Agreed: `{ ..config, port: 9090 }` creates a modified copy |
| Record destructuring | Agreed in bindings, loops and function parameters: select fields and optionally rename bindings |
| Named function arguments | Agreed, including positional arguments before named ones |
| Conditional pattern blocks | Agreed: `Pattern <- expression { ... } or { ... }`, with optional `or` and no implicit propagation |
| Default parameters | Agreed: pure defaults evaluated lazily per call; earlier parameters may be referenced |
| Multiline strings | Agreed: triple quotes, common indentation removal, no automatic boundary newlines |
| Expression interpolation | Agreed: expressions evaluated once, left to right, retaining scalar formatting and ordinary effect rules |
| Conditional pattern loops | Agreed: repeat on a match; optional `or` runs once on mismatch; Result `or problem` binds the error payload |
| Explicit string formatting | Decimal formatting contract agreed; implementation and acceptance pending |
| Grouped imports | Existing `::{...}` support covers the suggestion; no new spelling selected |
| Basic early exits | Agreed: `break` exits the nearest loop, `continue` advances it, `return value` exits the nearest function |
| Callable values | Direct invocation agreed; retain `.call()` compatibility |
| Updates | Compound assignment and statement-only postfix Nat/Int `++` and `--` agreed |
| Callback annotations | Use existing unambiguous contextual inference; adoption remains unverified |
| Multi-value matching and cleanup helper | Unselected; no new mechanism required by the latest cleanup example |
| Optional access and collection-method updates | Unselected pending convincing real examples |

The existing error-propagation proposal is
[GI#274](https://github.com/sproates/panackelty/issues/274). Reuse its assessment;
this discussion does not close it or authorise implementation.

## Error propagation and recovery: design settled

The owner accepted this binding and handler form as the settled design on
2 December 2026. Implementation is not claimed or authorised by that decision.

```text
config <- read_config(path) or error {
    // Handle error here.
}
```

Earlier alternatives included `<=` and `as`. Discussion favoured `<-` for a
name-first binding. The owner then explicitly chose the form above as the basis
for exploration, then settled the behaviour described below. Parser details and
implementation diagnostics still need specification without reopening that behaviour.

The owner established these requirements during the discussion.

- A handler may recover by supplying a fallback value, including a default
  configuration. Requiring every handler to exit is too restrictive.
- An operation whose successful value is unused should support `or` directly,
  without introducing an unused binding.
- Concise composition should allow missing inputs and invalid inputs to be
  handled separately, together, selectively, or left to propagate.
- Compact optional-access and fallback examples express the desired reduction in
  boilerplate. Their exact punctuation and API names remain illustrative.

## Explicit cleanup boundary

The owner explicitly does not want a `finally` block. Do not introduce finally,
automatic cleanup, deferred cleanup or exception-style unwinding under another
name. Cleanup remains ordinary programmer-written code. Saving a Result with
`=` allows cleanup to run before its outcome is inspected; checked extraction
with `<-` may return early and must not silently arrange cleanup.

## Settled error-handling rules

The following rules form the settled Result-handling design.

1. Evaluate the Result-producing expression once.
2. On success, `<-` binds the unwrapped value.
3. On failure, `or error { ... }` binds the error within the handler.
4. A continuing handler supplies a value compatible with the successful value.
   A handler may instead exit through an applicable control-flow operation.
5. Omitting `or` from a `<-` binding propagates `Error(error)` from the enclosing
   function. Ordinary lexical blocks do not intercept propagation. Inside an
   anonymous function, the return boundary is that anonymous function.
6. Propagation requires a compatible function return type. Error conversion is explicit code; there is no silent
   stringification or widening of the function return type.
7. Ordinary `=` retains the entire value, including a Result. Initially restrict
   `<-` to Result; converting an Option into a meaningful Result is explicit.
   Optional-value composition is designed separately; it does not silently add
   new meanings to this Result binding.
8. Handlers run only on failure; fallback expressions are lazy. Subsequent
   statements run only after success or recovery. The operation is evaluated once.
9. A bare Result expression statement acquires no automatic propagation semantics.
   Discarding a successful payload is distinct from ignoring an entire Result.
10. `or` has one handler meaning: recovery supplies a successful payload, while
    explicit `return Error(...)` propagates or converts a failure. The earlier
    suggestion that `or error => expression` implicitly converts and propagates
    is withdrawn. If an arrow shorthand is added, it must retain block semantics.

A fallback example illustrates requirement 4.

```text
config <- read_config(path) or error {
    log(error)
    default_config()
}
```

A handler could choose between recovery and propagation.

```text
config <- read_config(path) or error {
    if is_missing_file(error) {
        default_config()
    } else {
        return Error(ConfigError(path, error))
    }
}
```

A handler which only logs needs a compatible result if execution continues to a
binding. Implementation must check that every continuing branch supplies a compatible
payload, and distinguish terminating branches correctly.

## Handling an operation without binding its success value

The owner identified the unnecessary `written` variable in the filesystem sketch
and requested this form.

```text
await files.write(file, "remember the milk".encode_utf8()) or problem {
    return Error("Writing the note failed: " + problem.render())
}
```

This makes `or` useful independently of `<-`. For a Unit-producing operation,
success continues to the next statement. Recovery can also supply Unit.

The owner's latest decision on 1 December 2026 keeps one spelling for propagation
when the successful value is not needed:

```text
await files.write(file, data) or return
```

The earlier proposal to also allow an underscore checked binding is withdrawn.
Bind a name with `<-` when the successful value is needed; write the operation
directly with `or return` when it is not. This decision does not change any
existing wildcard syntax elsewhere in the language.

Evaluate the operation exactly once. On Ok, discard only the successful payload
and continue, including when that payload is not Unit. On Error, return
Error(error) unchanged from the nearest enclosing function, including an
anonymous function. Ordinary blocks and loops are not return boundaries.
Propagation requires a compatible Result return type; this form introduces no
conversion, cleanup, exceptions or automatic propagation for bare calls.

```text
data <- read_file(path)                  // Keep success; propagate failure.
write_file(path, data) or return          // Discard success; propagate failure.
result = write_file(path, data)           // Keep the whole Result for later handling.
```

Here `or return` is the specifically proposed unchanged-error propagation form;
it is not the recovery block form with a missing return expression. Grammar,
precedence and diagnostics still need design review. No general bare-return syntax
or implicit handling of arbitrary value types follows from this decision.

### Required propagation checks

Test checked named bindings and statement-oriented propagation with Ok(Unit),
Ok(non-Unit), Error, synchronous and awaited operations, nested blocks/loops,
and nested callbacks. Verify one evaluation, no later effects after propagation,
unchanged error payloads, compatible return checking and the nearest-function
boundary. On success, named bindings retain the payload while `or return`
discards it. Reject propagation from Unit/Void functions or incompatible Result
error types with an actionable diagnostic. In pure functions retain ordinary
effect checks. Neither form may schedule cleanup. Retaining a Result with = must
continue into explicit cleanup on failure. These are proposed implementation
tests, not claims that new syntax has been tested or implemented.

## Complete examples and explicit cleanup

The [example review](LANGUAGE_ERGONOMICS_EXAMPLES.md) fixes the inspected source
baseline and contains the complete HTTP State closure service and temporary-note
sketches. It preserves HTTP 503 handling, request-count order, explicit cleanup
and both failure messages. Earlier sketches that changed the HTTP error policy
or let cleanup replace an original failure are superseded for this comparison.

The latest cleanup sketch uses the already agreed `or` handler with a saved
Result. It proposes no new matching syntax or cleanup helper:

```text
result = await write_and_read(file)

await files.remove_file(file) or cleanup {
    result or original {
        return Error(original + "\nCleanup also failed: " + cleanup.render())
    }
    return Error(cleanup.render())
}

result
```

Ordinary `=` preserves the operation's Result so removal runs after either Ok or
Error. `result or original` inspects that saved value; it does not repeat the
operation. Successful removal leaves the original Result unchanged. Failed
removal returns its error, including the original error if both failed. This is
a review sketch applying the settled rules, not a separately validated program.
No cleanup is promised after cancellation, a runtime trap or process exit.

## Missing and invalid input requirements

The earlier question-mark sketches are superseded by the Option decision below.
The user needs remain valid and do not require one general composition operator.

| Intent | Missing argument | Invalid argument |
| --- | --- | --- |
| Separate handling | Its own recovery or diagnostic | Its own recovery or diagnostic |
| Shared handling | A common fallback or handler | The same fallback or handler |
| Handle missing only | Recover locally | Propagate explicitly |
| Handle invalid only | Convert absence to a meaningful Result and propagate | Recover locally |
| Handle neither locally | Convert absence to a meaningful Result and propagate | Propagate |

Use ordinary Option/Result operations and functions. Absence is not implicitly an
error; any translation must be explicit. Shared handling can preserve the cause
when the programmer needs it.

## Optional values: decision, 2 December 2026

The owner agreed to exclude general `?` composition. Option represents presence
or absence; Result represents success or failure. Do not introduce an operator
that silently combines or translates these outcomes. The speculative
`arguments.first() ? parse_port` form and special `or missing` / `or invalid`
selectors are withdrawn. Handler names such as problem remain ordinary bindings.

The owner agreed to include `??` on 2 December 2026 after reviewing its overlap
with `value_or`. It supplies an Option default. For Some, return the payload;
for None, evaluate and return the fallback. Evaluate the Option expression once
and evaluate the fallback only for None. The fallback must have a compatible
payload type. It must not swallow a Result error or implicitly convert between
Option and Result. Existing `value_or` remains available.

```text
value = optional_value ?? fallback
```

This is convenience syntax with lazy evaluation. Equivalence to a `value_or`
call depends on that method's argument evaluation rules; an eagerly evaluated
fallback can have different side effects and costs. Check the existing API
before describing the two forms as operationally identical. Precedence,
association, chained defaults and nested-Option typing remain specification
work. Inclusion of `??` is settled; implementation and validation remain pending.

Optional method/field access is unselected; revisit it only with a convincing
real example. No optional chaining or general composition feature is committed.

The owner's concrete example expresses separate handling through ordinary calls:

```text
port <- parse_port(arguments.first() ?? "8082") or problem {
    report(problem)
    return Error(problem)
}
```

Here parse_port and report are illustrative helpers, not claims about existing
API names. The first argument is an Option; absence supplies "8082" before
parsing. Parsing produces a Result; invalid input reaches the normal or handler,
while success binds port. Propagation still requires a compatible enclosing
return type. No new function-argument passing rules are introduced.

The earlier five-way handling table remains a set of user needs, not a demand
for one new operator. Meet those needs using explicit Option/Result handling,
ordinary functions and the settled recovery design. No hidden conversion between
the two types, catch boundary, special error label or automatic cleanup follows.

## Contextual record literals: working design, 2 December 2026

The owner accepted the working design: context supplies the named record type;
the literal supplies its fields. An inline record literal can be passed directly
to a function expecting that record, without repeating the constructor/type name.

```text
output <- process.run({
    executable: executable,
    arguments: [],
    stdin: input,
    working_directory: paths.current(),
    environment: process.ExactEnvironment([]),
    timeout: time.seconds(5),
    output_limit: 64
})
```

The expected Command type identifies the record. Field names and values must
satisfy that type. This is contextual construction, not structural equivalence
between separately declared records with the same fields. It applies where the
expected record type is unambiguous, including typed function parameters,
annotated bindings and nested record fields. Without an expected record type,
require an annotation or explicit construction rather than searching for records
with matching fields. Existing explicit record construction remains available.

This does not automatically generalise to enums, arrays or every composite type.
Detailed generic-context inference and block/literal parsing need specification.
The owner subsequently agreed these details on 2 December 2026:

- Optional field shorthand: `{ executable }` means
  `{ executable: executable }`. The value is the ordinary in-scope binding of
  that name, checked against the field type. It is not an implicit default or
  a search for a suitable value. Explicit spelling remains available.
- Reject missing, unknown and duplicate fields. Required fields must be supplied;
  no field defaults are introduced by this decision.
- Fields may be written in any order. Evaluate each supplied expression exactly
  once, in written order, rather than record-declaration order.

These are settled record-literal design rules; implementation remains pending.
No language implementation is included in this decision.

## Direct callable invocation: agreed design

The owner agreed that function values can be invoked directly: next() rather
than requiring next.call(). The callable's existing argument, result, purity
and async checks remain unchanged; async invocation still requires await.
This covers callable locals and parameters and expressions returning callables.
The recommendation is to retain .call() for compatibility; removal is not part
of this scope. Callable record-field versus owned-method name resolution remains
an implementation design detail to specify explicitly before supporting ambiguous
forms. No runtime lookup is implied by ordinary direct invocation.

String-based invocation was raised only as thinking aloud. It is not selected
work: no dollar-prefixed name resolution, arbitrary invoke-by-name, reflection
or function registry feature is added to this programme.

This records design agreement, not an implemented compiler capability.

## Compound assignment: agreed design

Compound assignment follows existing operator and assignment rules. It is not
restricted to numeric addition: examples include +=, -=, *= and /= wherever the
underlying operation and assignment are valid. String += is concatenation through
the existing string + operation. The precise supported operator spellings should
be enumerated from the existing operator set during implementation specification.

The target must already be assignable and mutable. The result must fit its fixed
type and guards; compound assignment adds no implicit rounding, coercion or guard
bypass. For example, /= must not silently round a fractional result to fit an
integer target. Evaluate the right operand once, and locate/read an assignment
target once; preserve ordinary operand order and failure behaviour.

Examples such as scores[next_index()] += 1 illustrate why target evaluation must
not be duplicated. They do not approve indexed mutation, mutable record fields,
new setter behaviour or any other new assignment target. Only existing legal
assignment targets are included. Collection-method update shorthand remains a
separate, unselected possibility; compound assignment does not add new operators.

Acceptance should compare each supported form with its existing operation and
assignment, including numeric and string cases, immutable targets, incompatible
results, guards and failures. Implementation remains pending.

## Increment and decrement: agreed design

The owner agreed postfix statement-only ++ and -- for Nat and Int, including
guarded forms wherever the equivalent assignment is valid.

```text
count++       // Equivalent to count += 1.
remaining--   // Equivalent to remaining -= 1.
```

Both require an existing mutable assignment target and preserve the underlying
arithmetic, type and guard checks. No wrapping, implicit conversion or bypass of
bounds is introduced. Target evaluation follows compound assignment's once-only
rule, without expanding the language's legal assignment targets.

These operations have no expression value. Reject result = count++, send(++count)
and other use inside expressions. Prefix ++count and --count are not included,
even as standalone statements. Write count++ followed by send(count) to make
ordering explicit. The design introduces no old-value/new-value return distinction.

Acceptance covers Nat/Int and guarded cases, mutable versus immutable targets,
decrement boundaries under existing rules, rejected expression and prefix forms,
and equivalence to += 1 or -= 1. This is design agreement, not implementation.

## Multi-value matching and cleanup helper: unselected

The owner agreed to leave multi-value matching and a proposed combine_cleanup
helper unselected. The operation/cleanup truth-table example was cumbersome and
did not demonstrate enough benefit for either addition. Neither is a required
implementation deliverable or an accepted API. Revisit only when actual recurring
code establishes a clear need; do not invent examples to justify the syntax.

The latest temporary-note sketch uses ordinary `or` handlers with a saved Result
and preserves both failures. This decision does not add finally, automatic cleanup or new wildcard
syntax. It is a scope decision, not delivered functionality or completion credit.

## Callback annotations: agreed design principle

The owner agreed to omit redundant callback annotations where existing context
unambiguously determines the type. Explicit annotations remain available and
must agree with the receiving signature. Retain them where they are necessary
or useful to readers; do not guess ambiguous types from programmer intent.

For example, a State[Nat] input supplies the type of current in:

```text
await state.update(requests, (current) => current + 1)
```

This uses existing contextual inference. Verify complete State and HTTP examples
before editing them, including source/bytecode behaviour and diagnostics. It is
not a claim that every annotation can be removed or approval for a broader type
inference redesign. Design agreement does not count as completed example adoption.

## Broader programme outline

The assistant proposed these review areas. The owner requested a review of the
entire ergonomics programme, while its detailed scope remains to be agreed.

| Area | Candidate questions |
| --- | --- |
| Error handling | Propagation, recovery, error context and conversion |
| Bindings and inference | Repeated annotations and readability |
| Functions and callbacks | Declarations, anonymous functions, captures and returns |
| Control flow and patterns | Conditionals, matching, destructuring and early exits |
| Collections and iteration | Traversal, transformation, filtering and accumulation |
| Types and construction | Records, enums, guarded values and updates |
| Modules and methods | Imports, qualification, calls and generic arguments |
| Effects and async | Visibility of purity, suspension and state changes |
| Diagnostics and tooling | Discoverability and actionable compiler feedback |

Programme weights, delivery slices and implementation estimates remain unset.

## Additional ergonomics topics

Recorded at the owner's request on 2 December 2026. Record updates, destructuring, named
function arguments, conditional pattern blocks, default parameters and multiline
strings are now agreed at design level. The owner subsequently requested discussion
of expression interpolation, which is now also agreed at design level.
Implementation approval and validation remain separate. Proposal sketches add no
delivery commitment or completion credit.

### Record updates: agreed design

The owner agreed the following spelling and behaviour on 2 December 2026:

```text
updated = { ..config, port: 9090 }
```

Create a modified copy, retaining every field not explicitly replaced. The base
value remains unchanged, and the result has the same named record type as the
base. Unlike construction without context, the base supplies the record type.

- Replace only existing fields, using values of the correct types.
- Reject duplicate field replacements.
- Evaluate the base once, then replacement expressions once in written order.
- The complete resulting value must satisfy any guards on its type.

This complements the agreed contextual record literals. It does not introduce
in-place field mutation or structural equivalence between named record types.
Detailed grammar and guard-checking diagnostics remain specification work;
implementation and behavioural validation remain pending.

### Destructuring bindings: agreed design

The owner agreed extracting several record fields in one declaration, optionally
renaming bindings, on 2 December 2026:

```text
{ host, port } = config
{ host: upstream_host, port: upstream_port } = upstream
```

Select only the fields needed; other fields may be left unmentioned. In the
renaming form, the name before the colon identifies the field and the name after
it declares the local binding. Evaluate the source expression once and check
selected field names against its record type. Each new binding has the field's
type and follows ordinary binding scope, shadowing and immutability rules.
Reading fields this way does not change the source record.

Nested destructuring and explicit mutable-binding forms remain unspecified;
this agreement does not select additional pattern forms. Detailed grammar and
diagnostics remain specification work. Implementation and validation are pending.

### Named function arguments: agreed design

The owner agreed the following call syntax and rules on 2 December 2026:

```text
connect(host: address, port: 8082, timeout: time.seconds(5))
```

Ordinary positional calls remain available. Positional arguments may precede
named arguments, but may not follow them:

```text
connect(address, port: 8082, timeout: time.seconds(5))
```

Named arguments may appear in any order. Evaluate argument expressions exactly
once in written order, even when that differs from parameter declaration order.
Reject unknown names, missing required arguments and supplying the same parameter
more than once, including through a positional argument and a named argument.
Existing argument type and effect checks continue to apply.

Parameter names become part of the public calling contract: renaming a parameter
can break callers using its name. This supplies individual function parameters;
it does not construct a contextual record literal. Detailed grammar and callable
signature treatment remain specification work. Default parameter values are a
separate proposal below. Implementation and validation remain pending.

### Conditional pattern blocks: agreed design

The owner proposed and agreed this spelling on 2 December 2026:

```text
Some(user) <- find_user(id) {
    greet(user)
} or {
    report("User not found.")
}
```

Evaluate the expression once. If the value matches the explicit pattern, run the
success block with extracted bindings available only inside that block. Otherwise,
run the optional `or` block. If `or` is absent, a mismatch skips the success block
and continues. Neither outcome implicitly propagates an error or converts a value.
Existing match-pattern type checks apply; no new pattern forms are introduced.

The explicit success block distinguishes conditional matching from a checked
Result binding:

```text
user <- load_user(id)          // Bind Ok; propagate Error unless handled.

Some(user) <- find_user(id) {  // Match conditionally; no implicit propagation.
    greet(user)
}
```

Here `or` handles unsuccessful extraction: a pattern mismatch in the conditional
form, or an Error in the existing Result-handling design. A bare conditional
`or { ... }` does not implicitly bind the unmatched value. For an Ok Result
pattern, the agreed `or problem { ... }` form binds the Error payload, as detailed
in the conditional-loop section below. The earlier
`if Pattern = expression` and `if Pattern <- expression` sketches are superseded;
no separate if-pattern form is selected.

Precise grammar, disambiguation of the success block, branch typing and whether
the construct can produce an expression value remain specification work. The
agreement covers the shown conditional execution form. Implementation and
behavioural validation remain pending.

### Default parameter values: agreed design

The owner agreed default parameter values on 2 December 2026. Allow common calls
to omit an argument while permitting explicit overrides.

```text
async fetch(url: Str, limit: Nat = 65536) {
    ...
}
```

The declaration above is a sketch. Calls can omit the defaulted argument or
supply it explicitly:

```text
await fetch(url)
await fetch(url, limit: 4096)
```

- Required parameters precede parameters with defaults.
- Evaluate a default only when its argument is omitted, once per call.
- Defaults may refer to earlier parameters.
- Evaluate supplied arguments in written order, then missing defaults in
  parameter declaration order.
- Initially require default expressions to be pure. I/O and suspension remain
  explicit in the function body.
- Apply ordinary parameter type and guard checks.

Passing None explicitly supplies that value; only omission selects a default.
Detailed grammar and treatment of defaults in callable signatures remain
specification work. Implementation and behavioural validation remain pending.

### Multiline strings: agreed design

The owner agreed triple-quoted multiline strings with predictable indentation
handling on 2 December 2026:

```text
message = """
    Cannot load configuration.
    Check the path and try again.
"""
```

- Ignore the opening and closing delimiter lines.
- Remove common indentation from nonblank content lines, preserving additional
  indentation within the text.
- Preserve internal line breaks and blank lines.
- Add no automatic leading or trailing newline.
- Retain ordinary string escapes and `${name}` interpolation.
- Ordinary double quotes need no escaping inside the text; three consecutive
  double quotes require an escape.

The example produces two lines with no leading indentation or boundary newline.
Detailed rules for tabs, whitespace-only lines and delimiter escaping remain
specification work. Implementation and validation remain pending.

### Expression interpolation: agreed design

The owner requested this additional discussion on 2 December 2026. The current
specification restricts `${name}` to local scalar identifiers; fields, indexes,
calls and other expressions must first be assigned to a local. The parser also
explicitly rejects a closed placeholder containing anything but a local name.

The owner agreed expression interpolation on 2 December 2026:

```text
"Listening on ${config.host}:${config.port}"
"Next attempt: ${attempts + 1}"
"Received ${data.len()} bytes"
"Cannot save: ${problem.render()}"
```

Allow expressions inside `${...}`, including field access, arithmetic and calls.
Evaluate each expression exactly once, from left to right. Retain the existing
supported scalar types and their formatting. Ordinary type and effect rules
apply; interpolation grants no additional permissions or implicit await.
Use the same behaviour in ordinary and multiline strings.

Records, Option and Result still require explicit conversion to suitable text;
this change does not introduce automatic rendering or broaden scalar conversion.
Precise parsing of nested strings/braces, source locations and diagnostics remain
specification work. Implementation and behavioural validation remain pending.
Acceptance must cover evaluation order and counts, existing scalar formatting,
ordinary effect restrictions, nested expressions and rejected non-scalar values.

The owner has discussed all six additional topics and expression interpolation.
Record updates, destructuring, named arguments, conditional pattern blocks,
default parameters, multiline strings and expression interpolation are agreed
at design level. This does not claim implementation or completed acceptance.

## Further ergonomics review

### Record destructuring in loops and parameters: agreed design

The owner agreed this extension on 2 December 2026. Apply the existing record
binding rules in loop bindings and function parameters:

```text
for { name, enabled } in services {
    if enabled {
        start(name)
    }
}

describe({ name, port }: Service): Str {
    "${name}:${port}"
}

describe(service)
```

The examples illustrate syntax, not existing Service or start APIs. Each loop
iteration extracts the selected fields from its item, with bindings scoped to
that iteration. A destructured function parameter still receives one record
argument; its annotation identifies the record type. Extract fields from the
supplied value without re-evaluating the argument expression.

Fields may be omitted and local bindings renamed using the agreed record
binding rules. Preserve ordinary type, scope and immutability rules. This covers
record destructuring that cannot fail, not conditional variant patterns such as
Some(...). Mismatching variants require explicitly conditional behaviour.

Exact grammar, diagnostics and the interaction between destructured parameters
and named-call parameter names remain specification work. Implementation and
validation remain pending; no callback-specific syntax or new patterns are
selected incidentally.

### Conditional pattern loops: agreed design

The owner agreed conditional pattern loops and their optional plain `or` block
on 2 December 2026:

```text
while Some(item) <- iterator.next() {
    process(item)
} or {
    report("No more items.")
}
```

The helper calls are illustrative. Evaluate the condition expression once before
each iteration. On a match, bind extracted values inside that iteration and run
the body. On a mismatch, finish the loop. With no `or` block, continue after the
loop. With `or`, execute that block exactly once for the terminating mismatch,
including when the first condition evaluation does not match.

Do not execute `or` after an explicit break, function return or another early
exit. It handles pattern mismatch, not loop completion by every possible path;
it is not finally, deferred cleanup or exception unwinding. The basic early-exit
rules below now settle break and continue. Successful pattern bindings are
unavailable in the mismatch block.

No implicit propagation or conversion occurs. In particular, `while Ok(item) <-
next_item() { ... }` stops on Error; it does not report or propagate that error.
The ordinary pattern and effect checks still apply.

The owner subsequently agreed consistent Result handling for both conditional
blocks and loops on 2 December 2026:

```text
while Ok(item) <- next_item() {
    process(item)
} or problem {
    report(problem)
}

Ok(user) <- load_user(id) {
    greet(user)
} or problem {
    report(problem)
}
```

For these Result forms, `problem` is an ordinary user-chosen binding for the
Error payload, with the same meaning as in checked Result bindings. It is not
the whole unmatched Result and is scoped to the handler. The loop handler runs
once on the terminating Error, not after an explicit exit. Reporting or
propagation remains explicit programmer-written code.

For `Some(item)`, None has no payload; use plain `or { ... }`. More complicated
patterns and alternative cases retain explicit match. The proposed requirement
to write `or Error(problem)` is withdrawn, as is generic unmatched-value binding.
This agreement does not make an Ok value failing a more restrictive nested
pattern into an Error or introduce new pattern forms.

Grammar, diagnostics and behavioural acceptance remain outstanding. Future tests
must cover first-attempt mismatch, multiple successful iterations, one evaluation
per condition attempt, one mismatch-handler execution, binding scope and handler
suppression on explicit exits. Implementation remains pending.

### Basic early exits: agreed design

The owner accepted the familiar early-exit forms as part of this ergonomics
programme on 2 December 2026:

```text
break         // Exit the nearest loop.
continue      // Start the next iteration of the nearest loop.
return value  // Exit the nearest function or callback.
```

These extend the function-return behaviour already agreed for Result handling.
A loop exit targets the nearest enclosing loop within the current function;
it does not cross a function or callback boundary. For conditional pattern loops:

- Break exits the loop without executing its `or` block.
- Continue evaluates the condition again. If it then fails to match, execute
  the optional `or` block according to the ordinary mismatch rules.
- Return exits the nearest function or callback without executing loop `or`
  blocks on the way out.
- None of these operations schedules cleanup or unwinding.

Existing explicit cleanup must remain visible in the program. Labelled exits
from nested loops and value-producing loops are separate, unselected choices.
This agreement does not select an additional bare-return spelling or change
`operation() or return`, the separately agreed Result propagation form.

Precise grammar, return-type checking, diagnostics for loop exits outside loops
and control-flow validation remain specification work. Acceptance must cover
nested loops and callbacks, skipped later effects, continue followed by mismatch,
and suppression of mismatch handlers on break/return. Design agreement does not
claim compiler implementation or completed behavioural validation.

### Grouped imports: existing capability

Review confirmed grouped selective imports already exist and are used by the
compiler, for example in src/compiler/path_support.panack:

```text
import stdlib/compiler_paths::{join, suffix, parent}
```

The parser accepts `::{...}` selectors. The earlier suggestion adds no demonstrated
capability gap; no additional import spelling or implementation work is selected.

### Explicit string formatting: agreed direction

The owner agreed ordinary formatting functions returning text on 2 December 2026,
using the same functions inside interpolation or independently:

```text
"Elapsed: ${format_decimal(seconds, places: 2)} seconds"
```

`format_decimal` is an illustrative API name, not an existing or final signature.
The named argument uses the agreed proposed call syntax. Any rounding affects
only the displayed text, not the original numeric value. This direction avoids
introducing a separate interpolation formatting mini-language.

The earlier `.dec(2)` sketch was not an existing API. Existing `.dec()` converts
a rational to its exact finite decimal representation; it does not choose a
number of displayed decimal places. Preserve that conversion contract.

The [decimal formatting contract](DECIMAL_FORMATTING_CONTRACT.md) records the
subsequent owner agreements of 3 December 2026. The API is format.decimal for Nat,
Int, Dec and Rat, with required guarded DecimalPlaces (0–1000) and five rounding
modes, defaulting to nearest/ties-to-even. It returns Str, rounds only the display,
emits exactly the requested fractional digits and normalises rounded zero. Output
is locale-independent, without grouping or scientific notation. Dynamic precision
uses explicit validation; the fractional limit does not bound total output size.
Narrow compiler support is selected rather than general overloading or traits.

The original format_decimal spelling above remains historical. Implementation
and acceptance are outstanding. Locale, grouping, padding and alignment remain
outside this contract; design agreement is not an implementation test result.

Result error-payload access is also settled consistently for conditional blocks
and loops; more complicated alternative matching remains explicit match.

## Complete-example review

The [complete HTTP and temporary-note sketches](LANGUAGE_ERGONOMICS_EXAMPLES.md)
apply the selected design to a fixed source baseline. They preserve the explicit
cleanup policy and HTTP 503 behaviour, apply the agreed optional default and
identify control-flow/inference checks needed before adoption. They are design
review material, not executable examples or acceptance evidence.

## Specification review: R1 agreed

On 2 December 2026 the owner agreed the statement and grouping distinction:
a single name before `<-` is a checked Result binding; a pattern followed by a
success block is conditional matching with no automatic propagation. Conditional
blocks and loops produce no expression value in this first version.

Parenthesise an RHS with its own blocks to make the success-block boundary
unambiguous. Ordinary call expressions need no extra parentheses. An `or` handler
may start on the following line, like else. The implementation specification's
R1 records the corresponding parser contract. Implementation remains pending.

## Specification review: R2 agreed

On 2 December 2026 the owner agreed that ordinary operators, calls and field
access bind more tightly than `??`. Thus `option ?? base + extra` means
`option ?? (base + extra)`. Chained defaults associate to the right:
`first ?? second ?? fallback` means `first ?? (second ?? fallback)`.
Only evaluate later alternatives when needed. Parenthesise the chosen value
before using it as a receiver: `(optional_text ?? "default").len()`.
The implementation specification's R2 records this grouping; implementation
and behavioural validation remain pending.

## Specification review: R3 agreed

On 2 December 2026 the owner agreed recognition of non-returning calls through
verified function identity and behaviour. The actual host.exit operation counts
as terminating, as can checked wrappers that always terminate through it. A
function merely named exit does not qualify; neither Unit nor Void implies
termination. A recovery handler ending in such a verified terminating call needs
no replacement success value. This introduces no new syntax or public Never type.
The implementation specification's R3 defines the conservative completion rules;
compiler implementation and acceptance evidence remain outstanding.

## Specification review: R4 agreed

On 2 December 2026 the owner agreed the existing proof-or-explicit-validation
boundary for guarded record updates. Accept an update when the compiler can
prove the complete updated value satisfies its guard. Otherwise reject the
shorthand and require construction of a base-record candidate followed by
explicit validate. Do not silently return Result, insert a runtime trap or
weaken the guarded result type. The original record remains unchanged even if
validation of the candidate fails. Implementation and acceptance remain pending.

## Specification review: R5a agreed

On 2 December 2026 the owner agreed that destructured function parameters are
positional-only. In `describe({ name, port }: Service)`, the function receives
one Service; name and port are extracted field bindings, not call-site labels.
Use `describe(service)` to supply it. Authors wanting a named call instead declare
an ordinary `service: Service` parameter and destructure in the body, allowing
`describe(service: config)`. No additional external-label syntax is introduced.
This settles R5a; the subsequent R5b decision is recorded below.

## Specification review: R5b agreed

On 2 December 2026 the owner accepted the initial restriction that callable values
require every argument positionally. Their callable types retain parameter types,
result and effects, without labels or defaults. Calls to statically resolved
declarations retain named arguments and omission of defaulted arguments.
Consequently `fetch(url)` may use a default while, after `callback = fetch`,
`callback(url, 4096)` supplies both arguments. No implicit preservation of names
or default metadata is introduced when storing or passing the function value.
Labelled/defaulted callable types remain a separate possible extension.
Implementation and behavioural acceptance remain outstanding.

## Specification review: R6 agreed

On 2 December 2026 the owner agreed precise multiline whitespace rules. Content
starts on the line after the opening delimiter, and the closing delimiter occupies
its own line. Remove common indentation from nonblank content lines, preserving
extra indentation. Keep intentional blank lines while removing whitespace from
otherwise blank lines. Tabs are literal characters, not a number of spaces.
Normalise source-file line endings to LF and remove source indentation before
interpolation, preserving whitespace supplied by interpolated values. Add no
automatic leading or trailing newline. Implementation and validation remain pending.

## Delivery handover

Implementation and behavioural acceptance are complete on `next` through
PRs #780–#784, ending at `945989a1` on 3 December 2026. The
[implementation register](https://github.com/sproates/panackelty/blob/945989a10780a4b6cd966e90de9666b7b6e1f3dc/docs/roadmap/records/language-ergonomics-implementation.md)
records ER01–ER14, the provisional 100/100 accepted baseline and validation evidence.
These features are unreleased; alpha.16 does not support the new syntax.
Release allocation remains unagreed. The separate [decimal formatting contract](DECIMAL_FORMATTING_CONTRACT.md) is
agreed but unimplemented. No finally or automatic cleanup is introduced.

Precedence, scope, recovery typing, laziness, explicit error conversion, callback
boundaries and diagnostics were settled in the implementation design and exercised
by the accepted compiler and source/bytecode tests. Explicit cleanup acceptance
covers all four work/cleanup outcomes.

Decimal formatting behaviour is now agreed in the linked contract; implementation
and its acceptance matrix remain outstanding. Multi-value matching, a cleanup helper and optional
access remain unselected; general question-mark composition remains excluded.
Publication of this record does not select a release or authorise article edits.
