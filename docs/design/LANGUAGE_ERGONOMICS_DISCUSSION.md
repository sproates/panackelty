# Language ergonomics discussion

Discussion checkpoint, 1 December 2026.

## Purpose and decision state

Preserve the language ergonomics discussion so a future session can resume from
its latest requirements. The programme is exploratory. Syntax, detailed semantics,
implementation scope, scheduling and acceptance criteria remain under discussion.
All code fences below contain illustrative proposed syntax.

The owner wants reduced boilerplate while retaining control over error handling.
Error propagation is the first topic, with a broader ergonomics review intended.
The existing proposal is [GI#274 — Error propagation shorthand](https://github.com/sproates/panackelty/issues/274).

## Direction accepted in principle

The owner accepted exploring this binding and handler form in principle.

```text
config <- read_config(path) or error {
    // Handle error here.
}
```

Earlier alternatives included `<=` and `as`. Discussion favoured `<-` for a
name-first binding. The owner then explicitly chose the form above as the basis
for further exploration. That establishes a working direction, with final grammar
and type rules still open.

The owner established these requirements during the discussion.

- A handler may recover by supplying a fallback value, including a default
  configuration. Requiring every handler to exit is too restrictive.
- An operation whose successful value is unused should support `or` directly,
  without introducing an unused binding.
- Concise composition should allow missing inputs and invalid inputs to be
  handled separately, together, selectively, or left to propagate.
- Compact optional-access and fallback examples express the desired reduction in
  boilerplate. Their exact punctuation and API names remain illustrative.

## Working semantic proposals

The following rules were proposed by the assistant and used to explore examples.
They remain candidates for explicit agreement.

1. Evaluate the Result-producing expression once.
2. On success, `<-` binds the unwrapped value.
3. On failure, `or error { ... }` binds the error within the handler.
4. A continuing handler supplies a value compatible with the successful value.
   A handler may instead exit through an applicable control-flow operation.
5. Omitting `or` from a `<-` binding propagates `Error(error)` from the enclosing
   function. Ordinary lexical blocks do not intercept propagation. Inside an
   anonymous function, the proposed return boundary is that anonymous function.
6. Propagation requires a compatible function return type. Conversion between
   different error types needs an explicit rule or explicit code.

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
binding. The precise typing of terminating branches remains to be designed.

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

The assistant suggested a possible explicit propagation spelling for an unused
success value.

```text
await files.write(file, data) or return
```

`or return` is an unapproved candidate. Whether to permit it, use another form,
or give bare Result expression statements propagation semantics remains open.
The discussion has established no automatic propagation rule for an ordinary
statement such as `await files.write(file, data)`.

## Real examples examined

The owner requested both detailed error handling and a concise propagation-heavy
version of two existing website examples.

- [HTTP uptime service](https://panackelty.com/playbook/async-stdlib/#complete-example-http-uptime-service)
- [Async temporary note](https://panackelty.com/reference/stdlib-filesystem/#complete-example-async-temporary-note)

The live source examples were read on 1 December 2026. Re-read them when resuming
if exact API contracts or current behaviour matter.

### HTTP uptime service

The inspected example stores its start time and service name in `AppContext`.
It uses `time.now()`, an optional environment value, a contextual HTTP server and
`server.listen()`. A clock failure in the health handler sends a specific HTTP
503 response. Startup and listener failures are reported at the process boundary.

The detailed sketch flattened matches with `<- ... or problem { ... }` while
retaining operation-specific messages. The request-time clock handler sent the
503 response and returned `Ok(())` because the request had been handled.

The concise sketch introduced a `clock_now(): Result[Instant,Str]` helper to
normalise clock errors. Its callers could use `now <- await clock_now()`.
Listener errors still required explicit conversion through `problem.message`.

Propagating a clock error from the HTTP handler changes its behaviour. It delegates
the failure to the HTTP framework instead of producing the explicit 503 response.
The framework's actual handler-error policy must be checked before choosing that
trade-off. The syntax discussion did not establish that these responses are equivalent.

### Async temporary note

The source example creates a temporary file, writes it, reads it, decodes UTF-8
and attempts removal even if writing, reading or decoding fails. It preserves
both the original failure and a cleanup failure when both occur.

The refined explicit write/read sketch is as follows.

```text
async write_and_read(file: Path): Result[Str,Str] {
    await files.write(
        file, "remember the milk".encode_utf8()
    ) or problem {
        return Error("Writing the note failed: " + problem.render())
    }

    data <- await files.read(file, 1024) or problem {
        return Error("Reading the note failed: " + problem.render())
    }

    text <- utf8.decode(data) or problem {
        return Error("The note is not valid UTF-8.")
    }

    Ok(text)
}
```

Cleanup requires care when composing this function. Retain the Result until
cleanup has been attempted.

```text
result = await write_and_read(file)
// Attempt removal and decide how to combine failures.
result
```

Changing that first `=` to `<-` under the proposed propagation rule would return
before removal when the operation fails. The proposed shorthand does not itself
provide automatic filesystem cleanup.

A more concise sketch propagated `FilesystemError` through a helper returning
bytes, attempted removal, then decoded the bytes at an outer boundary. In that
sketch a cleanup error replaced an earlier write/read error. This was a disclosed
trade-off in the example, and remains a policy choice to review. The original
example's preservation of both failures remains an important comparison case.

## Latest discussion point — missing and invalid arguments

The owner illustrated the desired reduction in boilerplate with this sketch.

```text
arguments = await host.arguments()
port = arguments.first()?.parse_nat() ?? 8082
```

The owner then clarified that the exact syntax was illustrative. The requirement
is flexibility over missing and invalid arguments. Avoid treating `?.`, `??`,
`first()` return types or `parse_nat()` return types as settled by this sketch.

The next comparison should cover all of these behaviours.

| Intent | Missing argument | Invalid argument |
| --- | --- | --- |
| Separate handling | Its own recovery or diagnostic | Its own recovery or diagnostic |
| Shared handling | A common fallback or handler | The same fallback or handler |
| Handle missing only | Recover locally | Propagate |
| Handle invalid only | Propagate | Recover locally |
| Handle neither locally | Propagate | Propagate |

Separate handling may use different defaults, messages, retries or other recovery.
Shared handling should be able to inspect which failure occurred when desired.
The assistant interpreted handling neither locally as propagation. Exact semantics
for deliberate ignoring or discarding remain open.

The assistant proposed composing two stages, obtaining the first argument and
parsing it, with handlers attachable to individual stages or the combined
operation. Preserving failure information until the programmer handles or
discards it is a proposed design principle for that composition.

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

## Resume from here

Compare candidate forms for the port example across every row of the behaviour
table before selecting syntax. Include an individually handled stage and a
shared handler around the composed operation. Keep the user's ability to choose
recovery and propagation central to the comparison.

Resolve these questions as the design develops.

- Precedence and grouping of `<-`, `or`, `await`, calls and composed expressions.
- Binding scope, shadowing, mutability and handler visibility.
- Handler result typing, including fallbacks and terminating branches.
- Option/Result composition and preservation of missing-input versus parse errors.
- Error-type compatibility and any explicit or implicit conversion mechanism.
- Propagation for unused success values, including the proposed `or return` form.
- Nested function boundaries and interaction with async cancellation and effects.
- Cleanup and reporting of multiple failures.
- Diagnostics, migration and validation requirements once a design is selected.

This checkpoint records discussion evidence and the next design questions.
Implementation approval and a final language contract remain pending.
