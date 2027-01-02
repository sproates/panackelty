# Run commands concurrently

This development example needs a native toolchain containing PW4 process workers
and a POSIX `/bin/sh`. From the repository root:

```sh
./panack-vm run bootstrap/compiler-v10.bc run examples/concurrency/process_workers/main.panack
```

It prints `first command; second command`. The scope spawns both commands before
joining either. A join suspends its caller; it does not stop the other command
from running. Output is collected by each subprocess and printed after the scope
returns, so completion order cannot scramble the report.

The `Command` record makes the environment, working directory, timeout and output
limit explicit. This example uses an empty environment and fixed shell snippets.
For variable input, prefer passing executable arguments directly rather than
interpolating untrusted input into a shell script.

Workers use `stdlib/process/async.run`. Process launch/timeout errors remain typed
`ProcessError` values. A nonzero exit is a successful process invocation with an
`Exited(code)` termination; the example chooses to turn it into a task error.
Joining a failed task returns `JoinError.Failed(error)`.

`workers.cancel(task)` requests cancellation. `await workers.join(task)` waits
until the task's subprocess producer has released its data and reaped its owned
child/process group. Cancelling a task awaiting a nested scope also cancels that
scope's processes; unrelated tasks continue. Cancellation cannot undo effects a
command already performed.

Async sleeps from `stdlib/time/async` also suspend just their task. Scopes enforce
their inherited deadlines while processes or timers are pending. There are still
only four retained subprocess operations process-wide: extra admissions return a
resource-limit error, rather than silently creating an unbounded process pool.

These are cooperative Panackelty tasks; external commands can run concurrently
on the operating system. This is not a claim of parallel Panackelty bytecode.
Browser workers do not acquire native process access. Native workers can also
use asynchronous filesystem and console operations. This example writes its final
report after the scope returns to keep the output order deterministic. Joins wait
for owned cleanup, including abandoned I/O and staged directories. A blocked host
syscall can delay cleanup beyond cancellation or a scope deadline; cancellation
does not roll back effects.
