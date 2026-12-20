# Write clearer Panackelty

Alpha.17 makes common operations shorter while keeping their types, effects and
control flow explicit. Errors are still values, records still have named types,
and asynchronous calls still need `await`. Existing constructors, `match`,
positional calls and `.call(...)` remain useful.

This guide covers the accepted ergonomics changes together. Each marked complete
program below can be saved as `main.panack` and run with a matching toolchain using
`panack run main.panack`. The final section gives migration advice.

## Follow the successful path

`value <- operation()` extracts a successful `Result` value. On `Error`, it
returns that error from the current function. It evaluates the operation once.
Use this when the function's return type accepts the original error.

When the error types differ, handle the conversion at the call. Here validation
produces a structured error; `parse_port` promises `Str`, so it renders the error
explicitly. Missing input gets a default, while invalid input remains an error.

<!-- example:ergonomic-results -->
```panack
import stdlib/validation as validation

type Port = Nat where value => value > 0 && value <= 65535

pure parse_port(text: Str): Result[Port,Str] {
  if text.len() == 0 || text.len() > 5 { return Error("Use 1 to 5 digits.") }
  encoded = text.encode_utf8()
  for index in 0..encoded.len() {
    if encoded.at(index) < 48 || encoded.at(index) > 57 {
      return Error("Use decimal digits.")
    }
  }
  port <- validate[Port](text.parse_nat()) or problem {
    return Error(problem.render())
  }
  Ok(port)
}

pure configured_port(arguments: [Str]): Result[Port,Str] {
  port <- parse_port(arguments.first() ?? "8082")
  Ok(port)
}

main(): Void {
  print(configured_port([]))
  print(configured_port(["9000"]))
  print(configured_port(["wrong"]))
  recovered <- parse_port("wrong") or problem { Port(8082) }
  print(recovered)
}
```
<!-- end-example -->

Output:

<!-- output:ergonomic-results -->
```text
Ok(8082)
Ok(9000)
Error("Use decimal digits.")
8082
```

The final call deliberately recovers. An `or problem { ... }` arm can produce
a replacement success value, or leave the current function with `return`.
`problem` is a name you choose for the error payload. Recovery must still satisfy
the success type and its guards: the fallback here is a valid `Port`.

### Ignore success, handle failure

When no successful value is needed, use `operation() or return` to propagate an
unchanged error, or `operation() or problem { ... }` to handle it. Both forms
discard success. With an async operation, keep the `await`:

```panack
await crawl.emit(output, item) or return
```

This is a fragment inside an async function returning `Result[...,Str]`, with
the crawler's endpoint and item in scope. The same form works for a
`Result[Unit,E]`. There is no `_ <-` binding. A standalone recovery statement
also discards its result at the end of a function; finish a Result-returning
function with an explicit result, such as `Ok(())`.

### Default an absent value

`option ?? fallback` is for `Option`, not `Result`. It evaluates the fallback
only for `None()`. `Some(value)` supplies its value without running the fallback.
The existing `value_or(...)` method evaluates its arguments normally, so it is
different when producing the fallback has a cost or an effect.

There is no general `?` chain. Choose the missing-value policy first, then call
the ordinary function, as in `parse_port(arguments.first() ?? "8082")`.
Parenthesise a defaulted receiver: `(arguments.first() ?? "8082").len()`.

## Use a pattern when only one case matters

A conditional pattern block makes a local decision without returning an error
automatically. Payload bindings exist only inside its successful block. The
optional `or` block handles a mismatch. For an `Ok(...)` pattern, `or problem`
can bind the Result's error payload.

<!-- example:ergonomic-patterns -->
```panack
pure lookup(name: Str): Option[Str] {
  if name == "ada" { Some("Ada") } else { None() }
}

main(): Void {
  Some(user) <- lookup("ada") {
    print("Hello, ${user}")
  } or {
    print("User not found")
  }

  names = ["ada", "unknown", "ada"]
  mut cursor: Nat = 0
  while Some(name) <- (if cursor < names.len() { Some(names[cursor]) } else { None() }) {
    cursor++
    Some(user) <- lookup(name) { print(user) }
  } or {
    print("Finished")
  }
}
```
<!-- end-example -->

Output:

<!-- output:ergonomic-patterns -->
```text
Hello, Ada
Ada
Ada
Finished
```

The loop evaluates its subject once per attempt. Its `or` block runs once on
pattern mismatch, including a mismatch on the first attempt. `continue` starts
the next attempt; `break` and `return` skip the mismatch block. The analogous
`while Ok(value) <- operation() { ... } or problem { ... }` handles a Result.

These constructs are statements, not value-producing matches. If a function
must return a value from either block, write `return value` in each block or use
an exhaustive `match` expression. `return` exits the nearest function or callback;
`break` and `continue` target the nearest loop in that function. They cannot jump
out through a callback. There are no labelled exits or loop result values.

## Build and adapt named records

An expected record type lets you omit its constructor name. That type can come
from an annotation, a function parameter or a containing record field. It is
still a nominal type: fields alone do not select a type from all records in the
program. Supply every required field exactly once.

<!-- example:ergonomic-records -->
```panack
record Service { name: Str, port: Nat }

pure describe({ name, port }: Service, suffix: Str = "!"): Str {
  "${name} listens on ${port}${suffix}"
}

pure offset(base: Nat, amount: Nat = base + 1): Nat { base + amount }

main(): Void {
  name = "catalogue"
  service: Service = { name, port: 8082 }
  moved = { ..service, port: 9000 }
  { name: label, port } = moved
  print("${label}: ${port}")
  print(service.port)
  print(describe(moved, suffix: "."))
  print(describe({ name: "inline", port: 8080 }))
  print(offset(amount: 3, base: 10))
  print(offset(10))
  callback = @offset
  print(callback(10, 3))
}
```
<!-- end-example -->

Output:

<!-- output:ergonomic-records -->
```text
catalogue: 9000
8082
catalogue listens on 9000.
inline listens on 8080!
13
21
13
```

`{ name }` is shorthand for `{ name: name }`: it reads the visible binding.
`{ ..service, port: 9000 }` creates another record of the same type. The original
is unchanged; omitted fields keep their original values. Fields evaluate once
in written order, with the update's base evaluated first. Guards still apply to
the complete updated value. This is not field mutation.

Destructuring binds selected fields as fresh immutable locals. `name: label`
renames the binding; it does not change the field. Omitted fields are allowed.
The same syntax works in `for { name, port } in services { ... }` and in typed
parameters, as `describe` demonstrates. Nested and mutable destructuring are
not supported. A destructured parameter is one positional argument; its fields
do not become named arguments.

### Name arguments at the call

Labels come from declared parameter names. Positional arguments must come first;
named arguments can then appear in any order. Supplied arguments evaluate once
in written order, followed by omitted defaults in declaration order.

Defaults must be pure and can refer to earlier parameters. They are evaluated
when omitted, not when an explicit `None()` is supplied. Names used in a default
resolve where the function was declared. Changing a parameter name can therefore
break named callers, including callers in another package.

### Call a function value directly

`callback(10, 3)` and `callback.call(10, 3)` both work. A declared function still
needs `@offset` when passed as a value. Callable types carry positional argument
types, not declaration labels or defaults: the callback above requires both
arguments even though `offset(10)` can use a default.

A returned closure can be called with `factory()(argument)`. For a callable
record field, write `(record.callback)(argument)`; ordinary `record.callback(...)`
uses method lookup. Strings do not become callable function names. Async
callbacks still require `await`, and pure code still needs a pure callable.

## Keep text and local updates readable

<!-- example:ergonomic-text -->
```panack
import stdlib/format as format

record Job { name: Str, completed: Nat }

main(): Void {
  job: Job = { name: "catalogue", completed: 2 }
  mut total: Nat = 0
  for value in [1, 2, 3, 4] {
    if value == 2 { continue }
    if value == 4 { break }
    total += value
  }
  mut remaining: Nat = 2
  while remaining > 0 { remaining-- }
  mut label = "ready"
  label += "!"
  print("${job.name}: next ${job.completed + 1}; total ${total}; ${label}")
  print("""
    Summary
      ${job.name}
    Remaining: ${remaining}
    Share: ${format.decimal(1 / 3, places: 2)}
    """)
}
```
<!-- end-example -->

Output:

<!-- output:ergonomic-text -->
```text
catalogue: next 3; total 4; ready!
Summary
  catalogue
Remaining: 0
Share: 0.33
```

Interpolation accepts scalar expressions, including fields, indexes, arithmetic
and calls. Placeholders evaluate once, left to right, under normal effect rules.
Records and collections are not automatically rendered as scalar text. Indexes
still need to be in bounds. To produce literal `${name}`, use `"$" + "{name}"`.

Triple-quote delimiters occupy their own lines. The common spaces/tabs at the
start of content lines are removed; extra indentation and intentional blank
lines remain. There is no automatic first or last newline. Source CRLF becomes
LF, while interpolated values keep their own whitespace.

`+=`, `-=`, `*=`, `/=` and `%=` apply to mutable locals using their ordinary
operators. String `+=` concatenates. The type and guards stay fixed; integer
division does not silently round to fit a local. `++` and `--` are statements
for `Nat`/`Int`, not expressions or prefix operators. A Nat decrement needs an
underflow proof, as supplied by `remaining > 0`. Fields and array elements cannot
be mutated this way. Write `-(-value)` for double negation.

Decimal formatting rounds to text without changing exact numeric values. The
default is half-even; `stdlib/format` also offers explicit rounding modes. This
is an ordinary function call inside interpolation, not a separate interpolation
mini-language. See the [format reference](../reference/decimal-formatting.md).

## Cleanup stays visible

The [temporary-note program](../../examples/async_temporary_note.panack) is a
complete filesystem example. Its important boundary is the ordinary `=` here:

```panack
result = await write_and_read(file)
await files.remove_file(file) or cleanup {
  result or original {
    return Error("${original}\nCleanup also failed: ${cleanup.render()}")
  }
  return Error(cleanup.render())
}
result
```

This fragment saves either work outcome, attempts removal, then returns the work
result or reports cleanup failure, retaining both errors when both operations
fail. Replacing the first `=` with `<-` would return early on work failure and
skip the removal. There is no finally block, defer or exception unwinding.
Cancellation, traps and process exit gain no implicit cleanup guarantee.

## Move existing code gradually

| Existing code | Useful replacement | Preserve this decision |
| --- | --- | --- |
| Nested success/error `match` | `<-` and an explicit recovery arm | Which function exits and how errors convert |
| `Option` match for a default | `??` | Missing input versus invalid input; lazy fallback |
| Repeated record constructor name | Contextual literal | The expected named type and all required fields |
| Reconstructing a record with one changed field | `{ ..original, field: value }` | Guard validity; the original stays unchanged |
| Temporary locals used only for string interpolation | `${expression}` | Evaluation order, effects and bounds |
| Repeated assignment arithmetic | A compound local update | Fixed types, guards and underflow checks |

Do not mechanically replace every match. Keep one when several variants matter,
when it produces a value clearly, or when explicit cleanup needs the whole Result.
The [typed HTTP services](TYPED_HTTP.md), [developer tools](DEVELOPER_TOOLS.md) and
[crawler](CRAWLING.md) show these forms in complete practical programs.
