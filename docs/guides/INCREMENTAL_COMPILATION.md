# Incremental compilation

Use `--incremental` when checking or compiling a project repeatedly. Panackelty
reuses previous compiler work when its inputs still match. This is available in
alpha.16.

```sh
panack check --incremental main.panack
panack compile --incremental main.panack -o main.bc
```

For a project with a manifest:

```sh
panack compile --incremental --project panack.json -o main.bc
```

Each command finishes normally. You don't need to start a watcher or manage a
background service.

## What happens after an edit?

Panackelty checks the current source and toolchain before reusing earlier work.
An unchanged build can reuse its compiled result. After an edit, Panackelty
rechecks affected code and can reuse unaffected module work. Changes to shared
declarations or dependencies may require more work than a function-body edit.

Incremental compilation does not cache program execution. Running a program still
runs it with the current arguments and environment.

## Where is the cache?

Panackelty manages it under `$XDG_CACHE_HOME/panackelty/compiler`, or
`$HOME/.cache/panackelty/compiler` when `XDG_CACHE_HOME` is unset.

Missing, damaged or incompatible cache entries cause fresh compilation. You can
delete the cache safely; the next command rebuilds the work it needs.

For cache formats, invalidation rules and implementation measurements, see
[compiler reuse internals](../internals/COMPILER_PERSISTENT_REUSE.md).
