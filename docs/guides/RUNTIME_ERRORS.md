# Finding a runtime failure in source

`panack run --source-errors` adds source locations and retained call frames to a
runtime trap. It keeps the original error, runs the application once, and reports
context on stderr after the application stops. This is an opt-in development
feature; ordinary `run` commands keep their existing execution path.

## Start with a source file

Save this as `items.panack`:

```panack
pure pick(items: [Nat], index: Nat): Nat {
  items[index]
}
main(): Void { print(pick([7], 2)) }
```

Run it with:

```sh
panack run --source-errors items.panack
```

The first line remains the VM's original error:

```text
error: VM trap: index is out of bounds
```

The added context identifies `project/items.panack:pick`, line 2, column 3,
with `items[index]` as the expression. The next frame identifies the call in
`main`. Each frame includes its portable file identifier, source range and
instruction coordinate. `source-map: lowered` and `reason: typed lowering`
mean that the instruction is attributed to a source construct; they do not claim
one machine operation per source expression. Shared generic bodies retain their
source declaration. Columns and ranges count Unicode code points.

Application arguments follow `--` so they cannot be mistaken for diagnostic
options:

```sh
panack run --source-errors items.panack -- first-argument "two words"
```

A returned `Error` is still an ordinary value. This mode does not turn handled
errors into traps, catch fatal traps in Panackelty code, or invent a call stack
for an explicit `process.exit`.

## Use a project or saved bytecode

Project source execution uses the normal dependency preparation and resolved
package graph:

```sh
panack run --source-errors --project panack.json -- application-arguments
```

For saved bytecode, supply the sources and map explicitly:

```sh
panack compile items.panack -o items.bc --source-map items.pmap
panack run --source-errors items.bc --source items.panack --source-map items.pmap
```

The corresponding project commands are:

```sh
panack compile --project panack.json -o application.bc --source-map application.pmap
panack run --source-errors --project panack.json application.bc --source-map application.pmap
```

A saved program's metadata is optional: absent or stale sources, a missing map,
or an unavailable project descriptor cannot change a successful execution into a
failure. The diagnostic lookup never fetches dependencies. It verifies the exact
executed artifact, map, source snapshots and resolved graph through one local
replay, then resolves all retained frames together. It never executes the
application again. See [validated source maps](SOURCE_MAPS.md) for the identity,
relocation and stable-source-tree contract.

## What is preserved, and what can be unavailable

Program stdout and stderr remain streaming. Stdin and argument boundaries are
preserved, as are the application's exit code and native signal termination.
The coordinator adds context only after a captured runtime failure. Invalid
bytecode still fails normal decoding and verification before execution.

The private record retains at most 32 frames. A deeper stack is labelled as
truncated. A missing origin is reported explicitly; retained callers are not
presented as the failing expression. A suspended invocation can retain its await
frames, but separate workers and HTTP handlers do not acquire an invented parent
stack. A failure inside separately invoked bytecode is labelled unavailable
rather than being attributed to the outer artifact.

Malformed reports, changed sources, failed replay and oversized context leave
the original error and status intact. The whole frame batch is rejected if any
coordinate is invalid. Rendered context is limited to 32 KiB, and failure replay
has a 60-second deadline. Optional map preparation can fall back to ordinary
compilation; failure reporting never causes the application to run twice.

## Cost and private files

Source mode prepares an artifact and map before execution. Saved mode copies the
explicit artifact and available map into an invocation-owned directory. Native
capture is enabled only for that execution; success does not replay compilation.
After a failure, validated replay still has compilation-scale cost. This is why
the mode is explicit rather than enabled for every run.

The directory has owner-only access, and its files have owner-only permissions.
Maps contain source text. The report contains artifact identity and numeric
coordinates, with no source paths, locals or argument values. Its descriptor is
close-on-exec before application code runs, so subprocesses do not inherit it.
Normal completion and handled termination remove the private files. SIGKILL or
machine failure cannot run cleanup; an abandoned `panack-diagnostics.*` directory
in the selected temporary directory remains private and may be removed once its
invocation has ended. No later run discovers or trusts an abandoned report.
