# A scoped worker

`main.panack` starts a task with `21`, joins its result, leaves the scope and
prints `42`. The scope owns every admitted task and waits for them before returning.
The task body is ordinary Panackelty code. No crawler or native test driver is needed.

This is a development example for the public worker implementation. The checked-in
compiler seed supports it; published alpha.20 does not. From the repository root:

```sh
make native
./bin/panack run examples/concurrency/scoped_worker/main.panack
./bin/panack compile examples/concurrency/scoped_worker/main.panack -o build/scoped-worker.bc
./panack-vm check build/scoped-worker.bc
./panack-vm run build/scoped-worker.bc
```

The output is `42` followed by a newline. The focused worker route also compiles
this file into verified saved bytecode, removes the source copy and checks the same
output. Run `sh tests/worker_foundation.sh` for that route.

`scope` and `join` are async. `spawn`, `cancel` and `cancel_scope` are ordinary
operations: they return control to the owner between VM dispatches, without
running a child inline. Spawn refuses exhausted capacity instead of waiting.
Joining consumes a task's retained outcome and allows its record to be reused.
Task handles are scoped capabilities, not numeric IDs.

The default policy is `FailurePolicy.CancelOnError`. Choose
`FailurePolicy.Isolate` when the body should inspect a task's typed failure and
recover. An unjoined task failure still fails the scope under Isolate.

The current implementation supports named handlers, transferable captures,
worker-created work, cancellation and deadlines. Execution is cooperative in
one VM. For nested scopes and supported host I/O, see the
[worker guide](../../../docs/guides/WORKERS.md). Unsupported worker operations
produce a scope fault. The console write in this example runs after the scope
has finished.

For bounded typed messaging, see the [producer/consumer example](../typed_channels/README.md).
