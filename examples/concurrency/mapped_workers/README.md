# Inspect several files

This example reads up to 64 files, with four cooperative workers, and reports
sizes or readable errors in argument order. Each read is limited to 1 MiB.
An unreadable file does not discard successful results from other files.

From the development checkout with its matching compiler and VM:

```sh
PANACKELTY_STDLIB_PATH="$PWD/src/stdlib" ./panack-vm run bootstrap/compiler-v10.bc run examples/concurrency/mapped_workers/main.panack README.md CONTRIBUTING.md
```

`workers.map` handles the producer, channels, task cleanup and bounded report.
The handler is an ordinary async function. `CollectErrors` keeps file errors as
per-item data; a scope fault or exhausted budget fails the whole map. Report order
does not promise effect order or parallel CPU execution. The current native
filesystem backend may perform individual reads synchronously.

See [the API reference](../../../docs/reference/worker-map.md) for stop-on-error,
claim semantics, limits and nested scopes. Use a streaming pool for a large file
inventory whose results should be published as they arrive.
