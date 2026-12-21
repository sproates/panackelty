# Language ergonomics: complete example review

Historical design sketches, preserved during alpha.17 preparation. Later
implementation and release allocation supersede pending-work statements below.
Use the tested [ergonomics guide](../guides/LANGUAGE_ERGONOMICS.md) for current
examples and the [readiness record](../releases/ALPHA17_RELEASE_READINESS.md)
for release status.

Design review, 2 December 2026; implementation links added 3 December 2026.
The code blocks preserve design sketches, not executable fixtures. The [discussion record](LANGUAGE_ERGONOMICS_DISCUSSION.md)
owns the decisions. The [implementation design](LANGUAGE_ERGONOMICS_IMPLEMENTATION_SPEC.md)
defines agreed operational rules and acceptance cases ER01–ER14. Design review
and implementation acceptance are complete on next; the new syntax is unreleased.

Implementation and behavioural acceptance are complete on `next` through
PRs #780–#784, ending at `945989a1` on 3 December 2026. The
[implementation register](https://github.com/sproates/panackelty/blob/945989a10780a4b6cd966e90de9666b7b6e1f3dc/docs/roadmap/records/language-ergonomics-implementation.md)
records ER01–ER14, the provisional 100/100 accepted baseline and validation evidence.
These features are unreleased; alpha.16 does not support the new syntax.
Release allocation remains unagreed. The separate [decimal formatting contract](DECIMAL_FORMATTING_CONTRACT.md) is
agreed but unimplemented. No finally or automatic cleanup is introduced.

The compiled examples at the accepted revision are the authoritative executable
forms: [HTTP closure](https://github.com/sproates/panackelty/blob/945989a10780a4b6cd966e90de9666b7b6e1f3dc/examples/network/http_state_closure/src/main.panack),
[HTTP contextual handler](https://github.com/sproates/panackelty/blob/945989a10780a4b6cd966e90de9666b7b6e1f3dc/examples/network/http_state_contextual/src/main.panack),
[temporary note](https://github.com/sproates/panackelty/blob/945989a10780a4b6cd966e90de9666b7b6e1f3dc/examples/async_temporary_note.panack),
and [validation policies](https://github.com/sproates/panackelty/blob/945989a10780a4b6cd966e90de9666b7b6e1f3dc/examples/validation_policies.panack).
The contextual HTTP example supplies an explicit AppContext generic argument;
guarded Label rendering retains concatenation where interpolation is deferred.
Port parsing preserves the existing invalid-input trap. Temporary-note cleanup
remains explicit after saving the work Result. These are tested refinements of
the sketches below, not a new syntax decision.

The baseline is core next commit `f2926930359794de69ac244233fc19db41affc42`:
[HTTP State closure service](https://github.com/sproates/panackelty/blob/f2926930359794de69ac244233fc19db41affc42/examples/network/http_state_closure/src/main.panack)
and [async temporary note](https://github.com/sproates/panackelty/blob/f2926930359794de69ac244233fc19db41affc42/examples/async_temporary_note.panack).
No published article or executable example is changed by this review.

## HTTP State closure service

```text
import http/server as http
import stdlib/time/async as time
import stdlib/state/async as state
import stdlib/host/async as host

async main(): Unit {
  arguments = await host.arguments()
  port = (arguments.first() ?? "8082").parse_nat()

  started <- await time.now() or problem {
    reported = await host.stderr(
      "Cannot start: the monotonic clock is unavailable."
    )
    await host.exit(1)
  }

  requests = await state.create[Nat](0)
  server = http.create_bound_server("127.0.0.1", port)

  server.get("/status", async (request, response): Result[Unit,Str] => {
    total = await state.update(requests, (current) => current + 1)

    now <- await time.now() or problem {
      response.status(503)
      response.send(
        "Requests counted: ${total}; uptime unavailable: the clock could not be read."
      )
      return Ok(())
    }

    elapsed = now.difference(started)
    seconds = elapsed.as_seconds()
    response.send("Requests counted: ${total}; uptime: ${seconds} seconds")
    Ok(())
  })

  await server.listen() or problem {
    reported = await host.stderr(problem.message)
    await host.exit(1)
  }
  ()
}
```

### Behaviour and assumptions

- Startup clock failure reports the original message and exits before creating
  State or a server. Listen failure reports the original message and exits.
- The counter update still precedes the request-time clock read. A clock failure
  still sends HTTP 503 with the committed count, then returns Ok from the handler.
  It does not propagate a clock error to the server or return from main.
- Success still sends the original response. The source uses as_seconds(), not
  the decimal formatting in a later article version; this sketch preserves the
  inspected source rather than silently changing its output.
- The agreed lazy ?? handles only an absent first argument. parse_nat is the existing
  method. This does not add a checked parse API or new recovery for invalid input;
  it retains the original method's behaviour. The missing-input default now parses
  the constant "8082" instead of using a numeric literal directly. The existing-API
  alternative is arguments.first().value_or("8082").parse_nat(); the literal
  fallback makes any eagerness difference immaterial in this example. The parentheses make the receiver unambiguous.
- State and route signatures supply callback parameter types. The handler's Result
  return annotation is retained for readability. Removing these parameter
  annotations must be compiled and checked when adopting the example; this prose
  review is not a claim of compiler acceptance for the whole sketch.
- The checker must recognise host.exit as non-returning for a checked binding's
  failure block. An arbitrary Unit-returning call must not receive this treatment.
  This is a required control-flow specification detail, not automatic unwinding.
- Error-reporting calls retain their original handling: their Results are bound
  but not propagated. Do not turn those ordinary assignments into checked bindings
  incidentally. The final () explicitly supplies main's Unit result.

No direct callable invocation, record literal or increment is forced into this
program: State.update is an atomic operation and must not become local counter++.

## Async temporary note

```text
import stdlib/encoding/utf8 as utf8
import stdlib/filesystem/async as files
import stdlib/path as paths
import stdlib/console/async as console
import stdlib/host/async as host

async write_and_read(file: Path): Result[Str,Str] {
  await files.write(file, "remember the milk".encode_utf8()) or problem {
    return Error(problem.render())
  }

  data <- await files.read(file, 1024) or problem {
    return Error(problem.render())
  }

  text <- utf8.decode(data) or problem {
    return Error("The note is not valid UTF-8.")
  }

  Ok(text)
}

async temporary_note(): Result[Str,Str] {
  file <- await files.create_temp_file(paths.current()) or problem {
    return Error(problem.render())
  }

  result = await write_and_read(file)
  // Attempt removal after either Ok or Error from write_and_read.
  await files.remove_file(file) or cleanup {
    result or original {
      return Error(original + "\nCleanup also failed: " + cleanup.render())
    }
    return Error(cleanup.render())
  }

  result
}

async main(): Unit {
  text <- await temporary_note() or message {
    reported = await console.write_error_line(message)
    await host.exit(1)
  }

  await console.write_line(text) or write_error {
    await host.exit(1)
  }
  ()
}
```

### Behaviour and assumptions

The write/read/decode sequence is flat, with the original error conversions and
messages. Failed writing prevents reading; failed reading prevents decoding.
Creation failure exits temporary_note without attempting removal of a nonexistent
file. Once write_and_read returns its Result, removal is attempted exactly once.
The ordinary assignment to result is essential: checked propagation there would
skip removal on failure. This guarantee concerns explicit Result-returning paths;
it does not promise cleanup after process exit, cancellation or runtime traps.

The latest review sketch replaces nested match with ordinary or handlers. The
inner handler inspects the saved Result only when removal fails; it does not
repeat write_and_read. Multi-value matching and a generic cleanup helper remain
unselected. The four cases
remain: return text if both succeed; return the original error if only the operation
fails; return the cleanup error if only removal fails; preserve both messages if
both fail. There is no finally, deferred cleanup or automatic cleanup mechanism.

The two main-level handlers preserve reporting and exit behaviour. Reporting
failure is not newly propagated. As in the HTTP sketch, host.exit's terminating
behaviour must be recognised, and the final () supplies Unit.

## Guarded-value validation

The existing [validated dispatch example](https://github.com/sproates/panackelty/blob/f2926930359794de69ac244233fc19db41affc42/examples/validated_dispatch.panack)
defines Label as a nonblank string of 1–80 characters with no control characters.
`validate[Label](raw)` returns `Result[Label,ValidationError]`; the existing
ValidationError has `render(): Str`. The following proposed helpers show three
policies using that same validation operation:

```text
import stdlib/validation as validation

type Label = Str where text =>
  text.len() >= 1 && text.len() <= 80 &&
  text.is_non_blank() && text.has_no_control_characters()

// Convert the error explicitly to fit the enclosing function.
pure checked_label(raw: Str): Result[Label,Str] {
  label <- validate[Label](raw) or problem {
    return Error(problem.render())
  }
  Ok(label)
}

// Recover with a value of the successful type, not another Result.
pure label_or_default(raw: Str): Label {
  label <- validate[Label](raw) or problem {
    Label("Untitled")
  }
  label
}

// Keep the typed validation error unchanged.
pure validated_label(raw: Str): Result[Label,validation.ValidationError] {
  label <- validate[Label](raw)
  Ok(label)
}
```

Each helper evaluates validation once. The recovery branch runs only on failure
and supplies a Label; a raw Str is not automatically accepted in its place.
The guarded constructor retains its existing checks. Recovery allows the second
helper to return Label directly. Omitting its handler would instead attempt
propagation into an incompatible return type and must be rejected.

These are design examples, not new standard-library APIs or compiled acceptance
evidence. Adoption must check valid and invalid input, lazy fallback, unchanged
ValidationError payloads, explicit rendering and rejected incompatible handlers.

## Do not force every feature into these examples

Neither complete example can blindly propagate every failure: its functions
convert errors to Str or handle them locally. Therefore the unused-success
`or return` form is not forced into these sketches where error types do not fit.
Likewise, recovery can supply a fallback value, but these original failure
policies do not call for inventing fallback behaviour. Direct callable invocation,
record literals and increments should be reviewed in their own real examples.

## Acceptance before adoption

Compile and execute the revised examples only after the required syntax exists.
Compare source, compiled and saved-bytecode behaviour to the fixed baseline.
Exercise missing/valid arguments and existing invalid-input behaviour, startup
and request-time clock failures, listen failure, counter order, each filesystem
stage failure, every operation/cleanup outcome and console failures. Verify each
operation runs once and later operations are skipped only on their intended paths.

Review lowering and diagnostics for await/or grouping, early exits in callbacks,
error-type compatibility and terminating handlers. Preserve resource and effect
rules. Run the applicable settled-product validation once per substantive batch.
Published examples and articles require the existing owner review and preview
process, with version availability stated accurately. No implementation acceptance
or release publication is claimed by these design sketches.
